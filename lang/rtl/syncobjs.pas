unit SyncObjs;
{ gxPascal's SyncObjs: critical sections, events and a semaphore for threads, and Delphi's
  TInterlocked -- over nprt's threads (npthread.c). Written from Delphi's and Free Pascal's
  documentation. }

{$MODE DELPHI}

interface

uses
  SysUtils;

const
  INFINITE = Cardinal($FFFFFFFF);

type
  TWaitResult = (wrSignaled, wrTimeout, wrAbandoned, wrError, wrIOCompletion);

  TSynchroObject = class
  public
    procedure Acquire; virtual;
    procedure Release; virtual;
    function WaitFor(Timeout: Cardinal = INFINITE): TWaitResult; virtual;
  end;
  THandleObject = class(TSynchroObject);
  ESyncObjectException = class(Exception);

  { Only one thread at a time between Enter and Leave (the same thread may enter again) }
  TCriticalSection = class(TSynchroObject)
  protected
    FSection: TRTLCriticalSection;
  public
    constructor Create;
    destructor Destroy; override;
    procedure Acquire; override;
    procedure Release; override;
    procedure Enter;
    procedure Leave;
    function TryEnter: Boolean;
  end;

  { Set, a waiting thread goes on: a manual one stays set until ResetEvent, else the first
    waiter takes it }
  TEventObject = class(THandleObject)
  private
    FEvent: Pointer;
    FManualReset: Boolean;
  public
    constructor Create(EventAttributes: Pointer; ManualReset, InitialState: Boolean; const Name: string;
      UseComWait: Boolean = False); overload;
    destructor Destroy; override;
    procedure SetEvent;
    procedure ResetEvent;
    procedure Acquire; override;
    function WaitFor(Timeout: Cardinal = INFINITE): TWaitResult; override;
    property ManualReset: Boolean read FManualReset;
  end;

  TEvent = class(TEventObject)
  public
    constructor Create(UseComWait: Boolean = False); overload;
  end;

  TSimpleEvent = class(TEvent);

  { Count threads at a time in: Acquire takes one, Release gives one back }
  TSemaphore = class(THandleObject)
  private
    FLock: TCriticalSection;
    FFree: TEventObject;
    FCount, FMaximum: Integer;
  public
    constructor Create(InitialCount: Integer = 1; MaximumCount: Integer = MaxInt); overload;
    constructor Create(SemaphoreAttributes: Pointer; AInitialCount, AMaximumCount: Integer; const Name: string;
      UseCOMWait: Boolean = False); overload;
    destructor Destroy; override;
    procedure Acquire; override;
    procedure Release; overload; override;
    { the count as it was }
    function Release(AReleaseCount: Integer): Integer; reintroduce; overload;
    function WaitFor(Timeout: Cardinal = INFINITE): TWaitResult; override;
  end;

  { As a critical section, with a time to wait }
  TMutex = class(THandleObject)
  public
    constructor Create(UseCOMWait: Boolean = False); overload;
    constructor Create(MutexAttributes: Pointer; InitialOwner: Boolean; const Name: string; UseCOMWait: Boolean = False); overload;
    procedure Acquire; override;
    procedure Release; override;
    function WaitFor(Timeout: Cardinal = INFINITE): TWaitResult; override;
  end;

  { Delphi's events and semaphores that make no handle of the system's }
  TLightweightEvent = class(TSynchroObject)
  private
    FSet: Boolean;
  public
    constructor Create(InitialState: Boolean = False);
    procedure SetEvent;
    procedure ResetEvent;
    function WaitFor(Timeout: Cardinal = INFINITE): TWaitResult; override;
    property IsSet: Boolean read FSet;
  end;

  TLightweightSemaphore = class(TSynchroObject)
  private
    FCount, FMaximum: Integer;
  public
    constructor Create(AInitialCount: Integer; AMaxCount: Integer = MaxInt);
    procedure Acquire; override;
    procedure Release; overload; override;
    function Release(AReleaseCount: Integer): Integer; reintroduce; overload;
    function WaitFor(Timeout: Cardinal = INFINITE): TWaitResult; override;
    property CurrentCount: Integer read FCount;
  end;

  { Set when its count is down to 0 }
  TCountdownEvent = class(TSynchroObject)
  private
    FInitial, FCount: Integer;
    function GetIsSet: Boolean;
  public
    constructor Create(Count: Integer);
    { True when this was the last }
    function Signal(Count: Integer = 1): Boolean;
    procedure AddCount(Count: Integer = 1);
    function TryAddCount(Count: Integer = 1): Boolean;
    procedure Reset; overload;
    procedure Reset(Count: Integer); overload;
    function WaitFor(Timeout: Cardinal = INFINITE): TWaitResult; override;
    property CurrentCount: Integer read FCount;
    property InitialCount: Integer read FInitial;
    property IsSet: Boolean read GetIsSet;
  end;

  { A condition, waited for with a critical section let go of meanwhile }
  TConditionVariableCS = class(TSynchroObject)
  public
    procedure Acquire; override;
    procedure Release; override;
    procedure ReleaseAll;
    function WaitFor(CriticalSection: TCriticalSection; TimeOut: Cardinal = INFINITE): TWaitResult; reintroduce;
  end;

  { Waiting for something that comes soon: a few turns, then other threads' }
  TSpinWait = record
  private
    FCount: Integer;
    function GetNextSpinCycleWillYield: Boolean;
  public
    procedure Reset;
    procedure SpinCycle;
    class procedure SpinUntil(const ACondition: TFunc<Boolean>); overload; static;
    class function SpinUntil(const ACondition: TFunc<Boolean>; Timeout: LongWord): Boolean; overload; static;
    property Count: Integer read FCount;
    property NextSpinCycleWillYield: Boolean read GetNextSpinCycleWillYield;
  end;

  TSpinLock = record
  private
    FOwner: Int64;
    function GetIsLocked: Boolean;
  public
    constructor Create(EnableThreadTracking: Boolean);
    procedure Enter;
    procedure &Exit(PublishNow: Boolean = True);
    function TryEnter: Boolean; overload;
    function TryEnter(Timeout: LongWord): Boolean; overload;
    property IsLocked: Boolean read GetIsLocked;
  end;

  { Many may read at once, one alone writes }
  TLightweightMREW = record
  private
    FLock: IReadWriteSync;
    function Lock: IReadWriteSync;
  public
    procedure BeginRead;
    procedure EndRead;
    procedure BeginWrite;
    procedure EndWrite;
  end;

  { Delphi's interlocked operations: each gives the new value, Exchange and CompareExchange
    the old one }
  TInterlocked = class
  public
    class function Increment(var Target: Integer): Integer; overload;
    class function Increment(var Target: Int64): Int64; overload;
    class function Decrement(var Target: Integer): Integer; overload;
    class function Decrement(var Target: Int64): Int64; overload;
    class function Add(var Target: Integer; Increment: Integer): Integer; overload;
    class function Add(var Target: Int64; Increment: Int64): Int64; overload;
    class function Exchange(var Target: Integer; Value: Integer): Integer; overload;
    class function Exchange(var Target: Int64; Value: Int64): Int64; overload;
    class function Exchange(var Target: Pointer; Value: Pointer): Pointer; overload;
    class function CompareExchange(var Target: Integer; Value, Comparand: Integer): Integer; overload;
    class function CompareExchange(var Target: Int64; Value, Comparand: Int64): Int64; overload;
    class function CompareExchange(var Target: Pointer; Value, Comparand: Pointer): Pointer; overload;
    class function CompareExchange(var Target: Integer; Value, Comparand: Integer; out Succeeded: Boolean): Integer; overload;
    class function Exchange(var Target: Double; Value: Double): Double; overload;
    class function Exchange<T: class>(var Target: T; Value: T): T; overload;
    class function CompareExchange<T: class>(var Target: T; Value, Comparand: T): T; overload;
    class function Read(var Target: Int64): Int64;
    { the bit as it was }
    class function BitTestAndSet(var Target: Integer; BitOffset: Integer): Boolean;
    class function BitTestAndClear(var Target: Integer; BitOffset: Integer): Boolean;
  end;

implementation

function NPEventCreate(Manual, Initial: LongInt): Pointer; external name 'np_event_create';
procedure NPEventDestroy(E: Pointer); external name 'np_event_destroy';
procedure NPEventSet(E: Pointer); external name 'np_event_set';
procedure NPEventReset(E: Pointer); external name 'np_event_reset';
function NPEventWait(E: Pointer; Timeout: LongInt): LongInt; external name 'np_event_wait';

function WaitTime(Timeout: Cardinal): LongInt;
begin
  if (Timeout = INFINITE) or (Timeout > Cardinal(MaxInt)) then
    Result := -1
  else
    Result := LongInt(Timeout);
end;

{ TSynchroObject }

procedure TSynchroObject.Acquire;
begin
end;

procedure TSynchroObject.Release;
begin
end;

function TSynchroObject.WaitFor(Timeout: Cardinal): TWaitResult;
begin
  Result := wrError;
end;

{ TCriticalSection }

constructor TCriticalSection.Create;
begin
  inherited Create;
  InitCriticalSection(FSection);
end;

destructor TCriticalSection.Destroy;
begin
  DoneCriticalSection(FSection);
  inherited Destroy;
end;

procedure TCriticalSection.Acquire;
begin
  EnterCriticalSection(FSection);
end;

procedure TCriticalSection.Release;
begin
  LeaveCriticalSection(FSection);
end;

procedure TCriticalSection.Enter;
begin
  EnterCriticalSection(FSection);
end;

procedure TCriticalSection.Leave;
begin
  LeaveCriticalSection(FSection);
end;

function TCriticalSection.TryEnter: Boolean;
begin
  Result := TryEnterCriticalSection(FSection) <> 0;
end;

{ TEventObject }

constructor TEventObject.Create(EventAttributes: Pointer; ManualReset, InitialState: Boolean; const Name: string;
  UseComWait: Boolean);
begin
  inherited Create;
  FManualReset := ManualReset;
  FEvent := NPEventCreate(Ord(ManualReset), Ord(InitialState));
end;

destructor TEventObject.Destroy;
begin
  NPEventDestroy(FEvent);
  inherited Destroy;
end;

procedure TEventObject.Acquire;
begin
  WaitFor(INFINITE);
end;

procedure TEventObject.SetEvent;
begin
  NPEventSet(FEvent);
end;

procedure TEventObject.ResetEvent;
begin
  NPEventReset(FEvent);
end;

function TEventObject.WaitFor(Timeout: Cardinal): TWaitResult;
begin
  case NPEventWait(FEvent, WaitTime(Timeout)) of
    0: Result := wrSignaled;
    1: Result := wrTimeout;
  else
    Result := wrError;
  end;
end;

{ TEvent }

constructor TEvent.Create(UseComWait: Boolean);
begin
  inherited Create(nil, True, False, '', UseComWait);
end;

{ TSemaphore }

constructor TSemaphore.Create(InitialCount: Integer; MaximumCount: Integer);
begin
  inherited Create;
  FLock := TCriticalSection.Create;
  FFree := TEventObject.Create(nil, False, InitialCount > 0, '');
  FCount := InitialCount;
  FMaximum := MaximumCount;
end;

constructor TSemaphore.Create(SemaphoreAttributes: Pointer; AInitialCount, AMaximumCount: Integer; const Name: string;
  UseCOMWait: Boolean);
begin
  Create(AInitialCount, AMaximumCount);
end;

destructor TSemaphore.Destroy;
begin
  FFree.Free;
  FLock.Free;
  inherited Destroy;
end;

function TSemaphore.WaitFor(Timeout: Cardinal): TWaitResult;
var
  Took: Boolean;
begin
  repeat
    FLock.Enter;
    Took := FCount > 0;
    if Took then
    begin
      Dec(FCount);
      if FCount > 0 then
        FFree.SetEvent;
    end;
    FLock.Leave;
    if Took then
    begin
      Result := wrSignaled;
      Exit;
    end;
    Result := FFree.WaitFor(Timeout);
  until Result <> wrSignaled;
end;

procedure TSemaphore.Acquire;
begin
  WaitFor(INFINITE);
end;

procedure TSemaphore.Release;
begin
  Release(1);
end;

function TSemaphore.Release(AReleaseCount: Integer): Integer;
var
  Ok: Boolean;
begin
  FLock.Enter;
  Result := FCount;
  Ok := (AReleaseCount > 0) and (AReleaseCount <= FMaximum - FCount);
  if Ok then
  begin
    Inc(FCount, AReleaseCount);
    FFree.SetEvent;
  end;
  FLock.Leave;
  if not Ok then
    raise ESyncObjectException.Create('The semaphore cannot count so far');
end;

{ TMutex }

constructor TMutex.Create(UseCOMWait: Boolean);
begin
  inherited Create;
end;

constructor TMutex.Create(MutexAttributes: Pointer; InitialOwner: Boolean; const Name: string; UseCOMWait: Boolean);
begin
  inherited Create;
  if InitialOwner then
    Acquire;
end;

procedure TMutex.Acquire;
begin
  MonitorEnter(Self);
end;

procedure TMutex.Release;
begin
  MonitorExit(Self);
end;

function TMutex.WaitFor(Timeout: Cardinal): TWaitResult;
begin
  if MonitorEnter(Self, Timeout) then
    Result := wrSignaled
  else
    Result := wrTimeout;
end;

{ What is left of Timeout at Start; False when nothing is }
function TimeLeft(Start: QWord; Timeout: Cardinal; out Left: Cardinal): Boolean;
var
  Gone: QWord;
begin
  Left := Timeout;
  if Timeout = INFINITE then
    Exit(True);
  Gone := GetTickCount64 - Start;
  Result := Gone < Timeout;
  if Result then
    Left := Timeout - Cardinal(Gone)
  else
    Left := 0;
end;

{ TLightweightEvent }

constructor TLightweightEvent.Create(InitialState: Boolean);
begin
  inherited Create;
  FSet := InitialState;
end;

procedure TLightweightEvent.SetEvent;
begin
  MonitorEnter(Self);
  FSet := True;
  MonitorPulseAll(Self);
  MonitorExit(Self);
end;

procedure TLightweightEvent.ResetEvent;
begin
  MonitorEnter(Self);
  FSet := False;
  MonitorExit(Self);
end;

function TLightweightEvent.WaitFor(Timeout: Cardinal): TWaitResult;
var
  Start: QWord;
  Left: Cardinal;
begin
  Start := GetTickCount64;
  MonitorEnter(Self);
  while not FSet and TimeLeft(Start, Timeout, Left) do
    if MonitorWait(Self, Left) then
      Break;
  { (set, or it was and is reset since: this thread saw it) }
  if FSet or TimeLeft(Start, Timeout, Left) then
    Result := wrSignaled
  else
    Result := wrTimeout;
  MonitorExit(Self);
end;

{ TLightweightSemaphore }

constructor TLightweightSemaphore.Create(AInitialCount: Integer; AMaxCount: Integer);
begin
  inherited Create;
  FCount := AInitialCount;
  FMaximum := AMaxCount;
end;

procedure TLightweightSemaphore.Acquire;
begin
  WaitFor(INFINITE);
end;

procedure TLightweightSemaphore.Release;
begin
  Release(1);
end;

function TLightweightSemaphore.Release(AReleaseCount: Integer): Integer;
var
  Ok: Boolean;
begin
  MonitorEnter(Self);
  Result := FCount;
  Ok := (AReleaseCount > 0) and (AReleaseCount <= FMaximum - FCount);
  if Ok then
  begin
    Inc(FCount, AReleaseCount);
    MonitorPulseAll(Self);
  end;
  MonitorExit(Self);
  if not Ok then
    raise ESyncObjectException.Create('The semaphore cannot count so far');
end;

function TLightweightSemaphore.WaitFor(Timeout: Cardinal): TWaitResult;
var
  Start: QWord;
  Left: Cardinal;
begin
  Start := GetTickCount64;
  Result := wrTimeout;
  MonitorEnter(Self);
  while (FCount = 0) and TimeLeft(Start, Timeout, Left) do
    MonitorWait(Self, Left);
  if FCount > 0 then
  begin
    Dec(FCount);
    Result := wrSignaled;
  end;
  MonitorExit(Self);
end;

{ TCountdownEvent }

constructor TCountdownEvent.Create(Count: Integer);
begin
  inherited Create;
  if Count < 0 then
    raise EArgumentOutOfRangeException.Create('The count is below 0');
  FInitial := Count;
  FCount := Count;
end;

function TCountdownEvent.GetIsSet: Boolean;
begin
  Result := FCount = 0;
end;

function TCountdownEvent.Signal(Count: Integer): Boolean;
var
  Ok: Boolean;
begin
  MonitorEnter(Self);
  Ok := (Count > 0) and (Count <= FCount);
  if Ok then
    Dec(FCount, Count);
  Result := Ok and (FCount = 0);
  if Result then
    MonitorPulseAll(Self);
  MonitorExit(Self);
  if not Ok then
    raise EInvalidOpException.Create('The countdown cannot go below 0');
end;

procedure TCountdownEvent.AddCount(Count: Integer);
begin
  if not TryAddCount(Count) then
    raise EInvalidOpException.Create('The countdown is at 0 already');
end;

function TCountdownEvent.TryAddCount(Count: Integer): Boolean;
begin
  MonitorEnter(Self);
  Result := FCount > 0;
  if Result then
    Inc(FCount, Count);
  MonitorExit(Self);
end;

procedure TCountdownEvent.Reset;
begin
  Reset(FInitial);
end;

procedure TCountdownEvent.Reset(Count: Integer);
begin
  MonitorEnter(Self);
  FInitial := Count;
  FCount := Count;
  if Count = 0 then
    MonitorPulseAll(Self);
  MonitorExit(Self);
end;

function TCountdownEvent.WaitFor(Timeout: Cardinal): TWaitResult;
var
  Start: QWord;
  Left: Cardinal;
begin
  Start := GetTickCount64;
  MonitorEnter(Self);
  while (FCount > 0) and TimeLeft(Start, Timeout, Left) do
    MonitorWait(Self, Left);
  if FCount = 0 then
    Result := wrSignaled
  else
    Result := wrTimeout;
  MonitorExit(Self);
end;

{ TConditionVariableCS }

procedure TConditionVariableCS.Acquire;
begin
  raise EInvalidOpException.Create('A condition is waited for with its critical section');
end;

procedure TConditionVariableCS.Release;
begin
  MonitorEnter(Self);
  MonitorPulse(Self);
  MonitorExit(Self);
end;

procedure TConditionVariableCS.ReleaseAll;
begin
  MonitorEnter(Self);
  MonitorPulseAll(Self);
  MonitorExit(Self);
end;

function TConditionVariableCS.WaitFor(CriticalSection: TCriticalSection; TimeOut: Cardinal): TWaitResult;
begin
  { (locked before the section is let go of: no Release in between is missed) }
  MonitorEnter(Self);
  CriticalSection.Leave;
  if MonitorWait(Self, TimeOut) then
    Result := wrSignaled
  else
    Result := wrTimeout;
  MonitorExit(Self);
  CriticalSection.Enter;
end;

{ TSpinWait }

function TSpinWait.GetNextSpinCycleWillYield: Boolean;
begin
  Result := (FCount > 10) or (CPUCount = 1);
end;

procedure TSpinWait.Reset;
begin
  FCount := 0;
end;

procedure TSpinWait.SpinCycle;
var
  I: Integer;
  X: Integer;
begin
  if NextSpinCycleWillYield then
  begin
    if FCount mod 20 = 19 then
      Sleep(1)
    else
      ThreadSwitch;
  end
  else
  begin
    X := 0;
    for I := 1 to 4 shl FCount do
      InterlockedIncrement(X);
  end;
  if FCount < MaxInt then
    Inc(FCount);
end;

class procedure TSpinWait.SpinUntil(const ACondition: TFunc<Boolean>);
begin
  SpinUntil(ACondition, INFINITE);
end;

class function TSpinWait.SpinUntil(const ACondition: TFunc<Boolean>; Timeout: LongWord): Boolean;
var
  W: TSpinWait;
  Start: QWord;
  Left: Cardinal;
begin
  Start := GetTickCount64;
  W.Reset;
  repeat
    Result := ACondition();
    if Result then
      Exit;
    W.SpinCycle;
  until not TimeLeft(Start, Timeout, Left);
  Result := ACondition();
end;

{ TSpinLock: the thread's id, 0 free }

constructor TSpinLock.Create(EnableThreadTracking: Boolean);
begin
  FOwner := 0;
end;

function TSpinLock.GetIsLocked: Boolean;
begin
  Result := FOwner <> 0;
end;

procedure TSpinLock.Enter;
begin
  TryEnter(INFINITE);
end;

function TSpinLock.TryEnter: Boolean;
begin
  Result := TryEnter(0);
end;

function TSpinLock.TryEnter(Timeout: LongWord): Boolean;
var
  W: TSpinWait;
  Start: QWord;
  Left: Cardinal;
  Me: Int64;
begin
  Me := Int64(GetCurrentThreadId);
  if FOwner = Me then
    raise ESyncObjectException.Create('This thread has the lock already');
  Start := GetTickCount64;
  W.Reset;
  repeat
    { (Exit here would be this record's own) }
    Result := InterlockedCompareExchange64(FOwner, Me, 0) = 0;
    if not Result then
      W.SpinCycle;
  until Result or not TimeLeft(Start, Timeout, Left);
end;

procedure TSpinLock.&Exit(PublishNow: Boolean);
begin
  if FOwner <> Int64(GetCurrentThreadId) then
    raise ESyncObjectException.Create('Another thread has the lock');
  InterlockedExchange64(FOwner, 0);
end;

{ TLightweightMREW }

var
  MREWLock: TRTLCriticalSection;

function TLightweightMREW.Lock: IReadWriteSync;
begin
  EnterCriticalSection(MREWLock);
  if FLock = nil then
    FLock := TMultiReadExclusiveWriteSynchronizer.Create;
  Result := FLock;
  LeaveCriticalSection(MREWLock);
end;

procedure TLightweightMREW.BeginRead;
begin
  Lock.BeginRead;
end;

procedure TLightweightMREW.EndRead;
begin
  Lock.EndRead;
end;

procedure TLightweightMREW.BeginWrite;
begin
  Lock.BeginWrite;
end;

procedure TLightweightMREW.EndWrite;
begin
  Lock.EndWrite;
end;

{ TInterlocked }

class function TInterlocked.Increment(var Target: Integer): Integer;
begin
  Result := InterlockedIncrement(Target);
end;

class function TInterlocked.Increment(var Target: Int64): Int64;
begin
  Result := InterlockedIncrement64(Target);
end;

class function TInterlocked.Decrement(var Target: Integer): Integer;
begin
  Result := InterlockedDecrement(Target);
end;

class function TInterlocked.Decrement(var Target: Int64): Int64;
begin
  Result := InterlockedDecrement64(Target);
end;

class function TInterlocked.Add(var Target: Integer; Increment: Integer): Integer;
begin
  Result := InterlockedExchangeAdd(Target, Increment) + Increment;
end;

class function TInterlocked.Add(var Target: Int64; Increment: Int64): Int64;
begin
  Result := InterlockedExchangeAdd64(Target, Increment) + Increment;
end;

class function TInterlocked.Exchange(var Target: Integer; Value: Integer): Integer;
begin
  Result := InterlockedExchange(Target, Value);
end;

class function TInterlocked.Exchange(var Target: Int64; Value: Int64): Int64;
begin
  Result := InterlockedExchange64(Target, Value);
end;

class function TInterlocked.Exchange(var Target: Pointer; Value: Pointer): Pointer;
begin
  Result := InterlockedExchange(Target, Value);
end;

class function TInterlocked.CompareExchange(var Target: Integer; Value, Comparand: Integer): Integer;
begin
  Result := InterlockedCompareExchange(Target, Value, Comparand);
end;

class function TInterlocked.CompareExchange(var Target: Int64; Value, Comparand: Int64): Int64;
begin
  Result := InterlockedCompareExchange64(Target, Value, Comparand);
end;

class function TInterlocked.CompareExchange(var Target: Pointer; Value, Comparand: Pointer): Pointer;
begin
  Result := InterlockedCompareExchange(Target, Value, Comparand);
end;

class function TInterlocked.CompareExchange(var Target: Integer; Value, Comparand: Integer; out Succeeded: Boolean): Integer;
begin
  Result := InterlockedCompareExchange(Target, Value, Comparand);
  Succeeded := Result = Comparand;
end;

class function TInterlocked.Exchange(var Target: Double; Value: Double): Double;
var
  N: Int64 absolute Value;
  O: Int64;
  R: Double absolute O;
begin
  O := InterlockedExchange64(PInt64(@Target)^, N);
  Result := R;
end;

class function TInterlocked.Exchange<T>(var Target: T; Value: T): T;
begin
  Result := T(InterlockedExchange(PPointer(@Target)^, Pointer(Value)));
end;

class function TInterlocked.CompareExchange<T>(var Target: T; Value, Comparand: T): T;
begin
  Result := T(InterlockedCompareExchange(PPointer(@Target)^, Pointer(Value), Pointer(Comparand)));
end;

class function TInterlocked.Read(var Target: Int64): Int64;
begin
  Result := InterlockedExchangeAdd64(Target, 0);
end;

class function TInterlocked.BitTestAndSet(var Target: Integer; BitOffset: Integer): Boolean;
var
  Was, Mask: Integer;
begin
  Mask := 1 shl (BitOffset and 31);
  repeat
    Was := Target;
  until InterlockedCompareExchange(Target, Was or Mask, Was) = Was;
  Result := Was and Mask <> 0;
end;

class function TInterlocked.BitTestAndClear(var Target: Integer; BitOffset: Integer): Boolean;
var
  Was, Mask: Integer;
begin
  Mask := 1 shl (BitOffset and 31);
  repeat
    Was := Target;
  until InterlockedCompareExchange(Target, Was and not Mask, Was) = Was;
  Result := Was and Mask <> 0;
end;

initialization
  InitCriticalSection(MREWLock);

finalization
  DoneCriticalSection(MREWLock);

end.
