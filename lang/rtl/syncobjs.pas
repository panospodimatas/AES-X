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
  end;

  { Only one thread at a time between Enter and Leave (the same thread may enter again) }
  TCriticalSection = class(TSynchroObject)
  private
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
  TEventObject = class(TSynchroObject)
  private
    FEvent: Pointer;
    FManualReset: Boolean;
  public
    constructor Create(EventAttributes: Pointer; ManualReset, InitialState: Boolean; const Name: string;
      UseComWait: Boolean = False); overload;
    destructor Destroy; override;
    procedure SetEvent;
    procedure ResetEvent;
    function WaitFor(Timeout: Cardinal = INFINITE): TWaitResult;
    property ManualReset: Boolean read FManualReset;
  end;

  TEvent = class(TEventObject)
  public
    constructor Create(UseComWait: Boolean = False); overload;
  end;

  TSimpleEvent = class(TEvent);

  { Count threads at a time in: Acquire takes one, Release gives one back }
  TSemaphore = class(TSynchroObject)
  private
    FLock: TCriticalSection;
    FFree: TEventObject;
    FCount: Integer;
  public
    constructor Create(InitialCount: Integer = 1; MaximumCount: Integer = MaxInt);
    destructor Destroy; override;
    procedure Acquire; override;
    procedure Release; override;
    function WaitFor(Timeout: Cardinal = INFINITE): TWaitResult;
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
  FLock.Enter;
  Inc(FCount);
  FFree.SetEvent;
  FLock.Leave;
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

end.
