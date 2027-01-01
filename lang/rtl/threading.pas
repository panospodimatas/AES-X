unit Threading;
{ gxPascal's System.Threading: tasks, futures and parallel loops on a pool of threads. Written from Delphi's documentation.

  A pool has as many threads as the machine runs at once, more when its threads wait for other tasks, or when nothing has got
  on for a while. Where a program has no threads (a web page) a task runs when it is started, a loop in the caller alone.
  The main thread, waiting for a task, runs what tasks hand it (TThread.Synchronize) meanwhile. }

{$MODE DELPHI}

interface

uses
  SysUtils, Classes, SyncObjs, TimeSpan, Variants;

type
  { the errors of tasks, or of a loop's turns, in one }
  EAggregateException = class(Exception)
  private
    FInner: array of Exception;
    function GetCount: Integer;
    function GetInner(Index: Integer): Exception;
  public
    type
      TExceptionEnumerator = class
      private
        FOwner: EAggregateException;
        FIndex: Integer;
        function GetCurrent: Exception;
      public
        function MoveNext: Boolean;
        property Current: Exception read GetCurrent;
      end;
  public
    { the exceptions are this one's from here on }
    constructor Create(const AnException: Exception); overload;
    constructor Create(const AMessage: string; const Exceptions: array of Exception); overload;
    destructor Destroy; override;
    function GetEnumerator: TExceptionEnumerator;
    { the caller's from here on }
    function Extract(Index: Integer): Exception; overload;
    { those Handler says True to are done with; the rest, if any, raised again }
    procedure Handle(const Handler: TFunc<Exception, Boolean>);
    function ToString: string; override;
    property Count: Integer read GetCount;
    property InnerExceptions[Index: Integer]: Exception read GetInner; default;
  end;

  {$SCOPEDENUMS ON}
  TTaskStatus = (Created, WaitingToRun, Running, Completed, WaitingForChildren, Canceled, Exception);
  {$SCOPEDENUMS OFF}

  ITask = interface
    ['{8E2DC915-6BA3-4500-8DF9-B603CA79CF8F}']
    function Start: ITask;
    { True when it is done, False when the time is out; its error as an EAggregateException, EOperationCancelled when it was }
    function Wait(Timeout: LongWord = INFINITE): Boolean; overload;
    function Wait(const Timeout: TTimeSpan): Boolean; overload;
    procedure Cancel;
    { raises EOperationCancelled in a task that was cancelled }
    procedure CheckCanceled;
    function GetStatus: TTaskStatus;
    function GetId: Integer;
    function TaskObject: TObject;
    property Status: TTaskStatus read GetStatus;
    property Id: Integer read GetId;
  end;

  IFuture<T> = interface(ITask)
    function StartFuture: IFuture<T>;
    function GetValue: T;
    { waits until it is there }
    property Value: T read GetValue;
  end;

  TThreadPool = class
  private
    FQueue: array of ITask;
    FHead, FQueued: Integer;
    FThreads, FGone: TList;
    FIdle, FBlocked, FMin, FMax, FTaken: Integer;
    FStop, FNoThreads: Boolean;
    FWatch: TThread;
    procedure Push(const T: ITask);
    function Pop: ITask;
    function AddThread: Boolean;
    procedure Grow;
    procedure FreeGone;
    procedure Add(const T: ITask);
    procedure Block(By: Integer);
    procedure Work(AThread: TThread);
    procedure Watch;
    class function GetDefault: TThreadPool; static;
    class function GetCurrent: TThreadPool; static;
    function GetThreadCount: Integer;
  public
    constructor Create;
    { waits for the tasks that run; those that do not yet never will }
    destructor Destroy; override;
    procedure QueueWorkItem(const WorkerEvent: TProc); overload;
    procedure QueueWorkItem(Sender: TObject; WorkerEvent: TNotifyEvent); overload;
    function SetMinWorkerThreads(Value: Integer): Boolean;
    function SetMaxWorkerThreads(Value: Integer): Boolean;
    property MinWorkerThreads: Integer read FMin;
    property MaxWorkerThreads: Integer read FMax;
    property WorkerThreadCount: Integer read GetThreadCount;
    property IdleWorkerThreadCount: Integer read FIdle;
    property QueuedRequestCount: Integer read FQueued;
    class property Default: TThreadPool read GetDefault;
    { the pool whose thread this is, else the default one }
    class property Current: TThreadPool read GetCurrent;
  end;

  TTask = class(TInterfacedObject, ITask)
  private
    FProc: TProc;
    FEvent: TNotifyEvent;
    FSender: TObject;
    FPool: TThreadPool;
    FStatus: TTaskStatus;
    FCancel, FDone: Boolean;
    FError: Exception;
    FId: Integer;
    function GetStatus: TTaskStatus;
    function GetId: Integer;
    function TaskObject: TObject;
    procedure Execute;
    function WaitDone(Timeout: LongWord): Boolean;
    function TakeError: Exception;
  protected
    procedure DoWork; virtual;
  public
    constructor Create(const Action: TProc); overload;
    constructor Create(const Action: TProc; APool: TThreadPool); overload;
    constructor Create(Sender: TObject; Event: TNotifyEvent); overload;
    constructor Create(Sender: TObject; Event: TNotifyEvent; APool: TThreadPool); overload;
    destructor Destroy; override;
    function Start: ITask;
    function Wait(Timeout: LongWord = INFINITE): Boolean; overload;
    function Wait(const Timeout: TTimeSpan): Boolean; overload;
    procedure Cancel;
    procedure CheckCanceled;
    property Status: TTaskStatus read GetStatus;
    property Id: Integer read FId;
    class function Run(const Action: TProc): ITask; overload; static;
    class function Run(const Action: TProc; APool: TThreadPool): ITask; overload; static;
    class function Run(Sender: TObject; Event: TNotifyEvent): ITask; overload; static;
    class function Future<T>(const Func: TFunc<T>): IFuture<T>; overload; static;
    class function Future<T>(const Func: TFunc<T>; APool: TThreadPool): IFuture<T>; overload; static;
    { the task this code runs in; an error when it runs in none }
    class function CurrentTask: ITask; static;
    class function WaitForAll(const Tasks: array of ITask): Boolean; overload; static;
    class function WaitForAll(const Tasks: array of ITask; Timeout: LongWord): Boolean; overload; static;
    class function WaitForAll(const Tasks: array of ITask; const Timeout: TTimeSpan): Boolean; overload; static;
    { which one was done; -1 when the time is out }
    class function WaitForAny(const Tasks: array of ITask): Integer; overload; static;
    class function WaitForAny(const Tasks: array of ITask; Timeout: LongWord): Integer; overload; static;
    class function WaitForAny(const Tasks: array of ITask; const Timeout: TTimeSpan): Integer; overload; static;
  end;

  TFuture<T> = class(TTask, ITask, IFuture<T>)
  private
    FFunc: TFunc<T>;
    FResult: T;
  protected
    procedure DoWork; override;
  public
    constructor Create(const Func: TFunc<T>; APool: TThreadPool);
    function StartFuture: IFuture<T>;
    function GetValue: T;
    property Value: T read GetValue;
  end;

  TParallel = class
  private type
    { what the threads of a loop share }
    TShared = class
      FNext, FHigh, FStride, FLowestBreak: Int64;
      FParts, FRunning: Integer;
      FBroken, FStopped, FFaulted, FClosed: Boolean;
      FErrors: array of Exception;
      function Take(out First, Last: Int64): Boolean;
    end;
  public type
    { a loop's turn asks and says how it goes on }
    TLoopState = class
    private
      FShared: TShared;
      FIndex: Int64;
      function GetLowestBreak: Variant;
      function Past(Index: Int64): Boolean;
    public
      { no turns after this one that have not begun; those before it still run }
      procedure Break;
      { no more turns at all }
      procedure Stop;
      function ShouldExit: Boolean;
      function Stopped: Boolean;
      function Faulted: Boolean;
      property LowestBreakIteration: Variant read GetLowestBreak;
    end;
    TLoopResult = record
      Completed: Boolean;
      LowestBreakIteration: Variant;
    end;
    TIteratorEvent = procedure(Sender: TObject; AIndex: Integer) of object;
    TIteratorStateEvent = procedure(Sender: TObject; AIndex: Integer; const LoopState: TLoopState) of object;
    TIteratorEvent64 = procedure(Sender: TObject; AIndex: Int64) of object;
    TIteratorStateEvent64 = procedure(Sender: TObject; AIndex: Int64; const LoopState: TLoopState) of object;
  private type
    TPart = reference to procedure(First, Last: Int64; State: TLoopState);
  private
    class procedure DoPart(Shared: TShared; const Part: TPart); static;
    class function Loop(Stride, Low, High: Int64; const Part: TPart; APool: TThreadPool): TLoopResult; static;
  public
    class function &For(ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer>): TLoopResult; overload; static;
    class function &For(ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer>; APool: TThreadPool): TLoopResult; overload; static;
    class function &For(ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer, TLoopState>): TLoopResult; overload; static;
    class function &For(ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer, TLoopState>; APool: TThreadPool): TLoopResult; overload; static;
    class function &For(AStride, ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer>): TLoopResult; overload; static;
    class function &For(AStride, ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer>; APool: TThreadPool): TLoopResult; overload; static;
    class function &For(AStride, ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer, TLoopState>): TLoopResult; overload; static;
    class function &For(AStride, ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer, TLoopState>; APool: TThreadPool): TLoopResult; overload; static;
    class function &For(ALowInclusive, AHighInclusive: Int64; const AIteratorEvent: TProc<Int64>): TLoopResult; overload; static;
    class function &For(ALowInclusive, AHighInclusive: Int64; const AIteratorEvent: TProc<Int64, TLoopState>): TLoopResult; overload; static;
    class function &For(AStride: Integer; ALowInclusive, AHighInclusive: Int64; const AIteratorEvent: TProc<Int64>): TLoopResult; overload; static;
    class function &For(AStride: Integer; ALowInclusive, AHighInclusive: Int64; const AIteratorEvent: TProc<Int64, TLoopState>): TLoopResult; overload; static;
    class function &For(Sender: TObject; ALowInclusive, AHighInclusive: Integer; AIteratorEvent: TIteratorEvent): TLoopResult; overload; static;
    class function &For(Sender: TObject; ALowInclusive, AHighInclusive: Integer; AIteratorEvent: TIteratorStateEvent): TLoopResult; overload; static;
    class function &For(Sender: TObject; ALowInclusive, AHighInclusive: Int64; AIteratorEvent: TIteratorEvent64): TLoopResult; overload; static;
    class function &For(Sender: TObject; ALowInclusive, AHighInclusive: Int64; AIteratorEvent: TIteratorStateEvent64): TLoopResult; overload; static;
    { all of them at the same time; the task (it runs already) is done when they are }
    class function Join(const AProcs: array of TProc): ITask; overload; static;
    class function Join(const AProc1, AProc2: TProc): ITask; overload; static;
  end;

implementation

type
  TPoolThread = class(TThread)
  private
    FPool: TThreadPool;
    FWatcher: Boolean;
  protected
    procedure Execute; override;
  end;

threadvar
  ThisTask: TTask;
  ThisPool: TThreadPool;

var
  DefaultPool: TThreadPool = nil;
  PoolLock: TRTLCriticalSection;
  LastId: Integer = 0;
  { told of every task's end: WaitForAny's }
  Ended: TObject;

const
  IdleTime = 10000;  { ms a thread too many waits for work before it goes }
  WatchTime = 200;   { ms without a task begun before one more thread comes }

function Left(Start: QWord; Timeout: LongWord; out Rest: LongWord): Boolean;
var
  Gone: QWord;
begin
  Rest := Timeout;
  if Timeout = INFINITE then
    Exit(True);
  Gone := GetTickCount64 - Start;
  Result := Gone < Timeout;
  if Result then
    Rest := Timeout - LongWord(Gone)
  else
    Rest := 0;
end;

function Milliseconds(const T: TTimeSpan): LongWord;
begin
  if (T.TotalMilliseconds < 0) or (T.TotalMilliseconds >= INFINITE) then
    Result := INFINITE
  else
    Result := Trunc(T.TotalMilliseconds);
end;

{ The same exception once more, for another who waits }
function CopyOf(E: Exception): Exception;
var
  I: Integer;
  A: EAggregateException;
begin
  if E is EAggregateException then
  begin
    A := EAggregateException.Create(E.Message, []);
    SetLength(A.FInner, Length(EAggregateException(E).FInner));
    for I := 0 to High(A.FInner) do
      A.FInner[I] := CopyOf(EAggregateException(E).FInner[I]);
    Result := A;
  end
  else
    Result := ExceptClass(E.ClassType).Create(E.Message);
end;

{ The error under way as an object of its own }
function Caught: Exception;
var
  O: TObject;
begin
  O := TObject(AcquireExceptionObject);
  if O is Exception then
    Result := Exception(O)
  else
  begin
    Result := Exception.Create('An object of the class ' + O.ClassName + ' was raised');
    O.Free;
  end;
end;

{ EAggregateException }

constructor EAggregateException.Create(const AnException: Exception);
begin
  Create('One or more errors occurred', [AnException]);
end;

constructor EAggregateException.Create(const AMessage: string; const Exceptions: array of Exception);
var
  I: Integer;
begin
  inherited Create(AMessage);
  SetLength(FInner, Length(Exceptions));
  for I := 0 to High(Exceptions) do
    FInner[I] := Exceptions[I];
end;

destructor EAggregateException.Destroy;
var
  I: Integer;
begin
  for I := 0 to High(FInner) do
    FInner[I].Free;
  inherited Destroy;
end;

function EAggregateException.GetCount: Integer;
begin
  Result := Length(FInner);
end;

function EAggregateException.GetInner(Index: Integer): Exception;
begin
  if (Index < 0) or (Index > High(FInner)) then
    raise EArgumentOutOfRangeException.Create('There is no such inner exception');
  Result := FInner[Index];
end;

function EAggregateException.GetEnumerator: TExceptionEnumerator;
begin
  Result := TExceptionEnumerator.Create;
  Result.FOwner := Self;
  Result.FIndex := -1;
end;

function EAggregateException.TExceptionEnumerator.GetCurrent: Exception;
begin
  Result := FOwner.FInner[FIndex];
end;

function EAggregateException.TExceptionEnumerator.MoveNext: Boolean;
begin
  Inc(FIndex);
  Result := FIndex < Length(FOwner.FInner);
end;

function EAggregateException.Extract(Index: Integer): Exception;
var
  I: Integer;
begin
  Result := GetInner(Index);
  for I := Index to High(FInner) - 1 do
    FInner[I] := FInner[I + 1];
  SetLength(FInner, Length(FInner) - 1);
end;

procedure EAggregateException.Handle(const Handler: TFunc<Exception, Boolean>);
var
  I: Integer;
  Rest: EAggregateException;
begin
  Rest := nil;
  I := 0;
  while I < Length(FInner) do
    if Handler(FInner[I]) then
      Inc(I)
    else
    begin
      if Rest = nil then
        Rest := EAggregateException.Create(Message, []);
      SetLength(Rest.FInner, Length(Rest.FInner) + 1);
      Rest.FInner[High(Rest.FInner)] := Extract(I);
    end;
  if Rest <> nil then
    raise Rest;
end;

function EAggregateException.ToString: string;
var
  I: Integer;
begin
  Result := Message;
  for I := 0 to High(FInner) do
    Result := Result + sLineBreak + '#' + IntToStr(I) + ' ' + FInner[I].ToString;
end;

{ TPoolThread }

procedure TPoolThread.Execute;
begin
  ThisPool := FPool;
  if FWatcher then
    FPool.Watch
  else
    FPool.Work(Self);
end;

{ TThreadPool: its own monitor guards it }

constructor TThreadPool.Create;
begin
  inherited Create;
  FThreads := TList.Create;
  FGone := TList.Create;
  FMin := CPUCount;
  if FMin < 2 then
    FMin := 2;
  FMax := FMin * 25;
end;

destructor TThreadPool.Destroy;
var
  T: TThread;
  W: TThread;
begin
  MonitorEnter(Self);
  FStop := True;
  while FQueued > 0 do
    Pop;
  W := FWatch;
  MonitorPulseAll(Self);
  MonitorExit(Self);
  if W <> nil then
  begin
    W.WaitFor;
    W.Free;
  end;
  repeat
    T := nil;
    MonitorEnter(Self);
    if FThreads.Count > 0 then
      T := TThread(FThreads[0]);
    MonitorExit(Self);
    if T <> nil then
      T.WaitFor;
    FreeGone;
  until T = nil;
  FGone.Free;
  FThreads.Free;
  inherited Destroy;
end;

class function TThreadPool.GetDefault: TThreadPool;
begin
  EnterCriticalSection(PoolLock);
  if DefaultPool = nil then
    DefaultPool := TThreadPool.Create;
  Result := DefaultPool;
  LeaveCriticalSection(PoolLock);
end;

class function TThreadPool.GetCurrent: TThreadPool;
begin
  Result := ThisPool;
  if Result = nil then
    Result := GetDefault;
end;

function TThreadPool.GetThreadCount: Integer;
begin
  Result := FThreads.Count;
end;

{ a ring that grows }
procedure TThreadPool.Push(const T: ITask);
var
  I, N: Integer;
begin
  N := Length(FQueue);
  if FQueued = N then
  begin
    SetLength(FQueue, N * 2 + 16);
    { the part before the head goes behind the old end }
    for I := 0 to FHead - 1 do
    begin
      FQueue[N + I] := FQueue[I];
      FQueue[I] := nil;
    end;
    N := Length(FQueue);
  end;
  FQueue[(FHead + FQueued) mod N] := T;
  Inc(FQueued);
end;

function TThreadPool.Pop: ITask;
begin
  Result := FQueue[FHead];
  FQueue[FHead] := nil;
  FHead := (FHead + 1) mod Length(FQueue);
  Dec(FQueued);
end;

{ One more worker; False where there are no threads }
function TThreadPool.AddThread: Boolean;
var
  T: TPoolThread;
begin
  if FNoThreads then
    Exit(False);
  Result := True;
  try
    T := TPoolThread.Create(True);
    T.FPool := Self;
    FThreads.Add(T);
    T.Start;
  except
    on EThread do
    begin
      { (too many: those there are go on with the queue) }
      Result := FThreads.Count > 0;
      FNoThreads := not Result;
    end;
  end;
end;

{ Work is queued: a thread more if none is free for it }
procedure TThreadPool.Grow;
var
  W: TPoolThread;
begin
  if FStop or (FQueued <= FIdle) then
    Exit;
  if FThreads.Count < FMin + FBlocked then
    AddThread
  else if (FWatch = nil) and not FNoThreads then
  begin
    W := TPoolThread.Create(True);
    W.FPool := Self;
    W.FWatcher := True;
    FWatch := W;
    W.Start;
  end;
end;

procedure TThreadPool.FreeGone;
var
  T: TThread;
begin
  repeat
    T := nil;
    MonitorEnter(Self);
    if FGone.Count > 0 then
    begin
      T := TThread(FGone.Last);
      FGone.Delete(FGone.Count - 1);
    end;
    MonitorExit(Self);
    if T <> nil then
    begin
      T.WaitFor;
      T.Free;
    end;
  until T = nil;
end;

procedure TThreadPool.Add(const T: ITask);
var
  Now: Boolean;
begin
  if FGone.Count > 0 then
    FreeGone;
  MonitorEnter(Self);
  Now := FNoThreads;
  if not Now and not FStop then
  begin
    Push(T);
    Grow;
    Now := FNoThreads;
    if Now then
      Pop
    else
      MonitorPulse(Self);
  end;
  MonitorExit(Self);
  if Now then
    TTask(T.TaskObject).Execute;
end;

{ One of the pool's threads begins (1) or ends (-1) to wait for a task }
procedure TThreadPool.Block(By: Integer);
begin
  MonitorEnter(Self);
  Inc(FBlocked, By);
  if By > 0 then
    Grow;
  MonitorExit(Self);
end;

procedure TThreadPool.Work(AThread: TThread);
var
  T: ITask;
  Told: Boolean;
begin
  MonitorEnter(Self);
  repeat
    Told := True;
    while (FQueued = 0) and not FStop and Told do
    begin
      Inc(FIdle);
      if FThreads.Count > FMin then
        Told := MonitorWait(Self, IdleTime)
      else
        MonitorWait(Self, INFINITE);
      Dec(FIdle);
    end;
    if FQueued = 0 then
      Break;
    T := Pop;
    Inc(FTaken);
    MonitorExit(Self);
    TTask(T.TaskObject).Execute;
    T := nil;
    MonitorEnter(Self);
  until False;
  FThreads.Remove(AThread);
  FGone.Add(AThread);
  MonitorExit(Self);
end;

{ While work waits and no thread comes to it (they sleep, or reckon long), one more now and then }
procedure TThreadPool.Watch;
var
  Was: Integer;
  Start: QWord;
  Rest: LongWord;
begin
  MonitorEnter(Self);
  while not FStop and (FQueued > 0) do
  begin
    Was := FTaken;
    Start := GetTickCount64;
    MonitorExit(Self);
    while not FStop and Left(Start, WatchTime, Rest) do
      Sleep(20);
    MonitorEnter(Self);
    if not FStop and (FQueued > 0) and (FTaken = Was) and (FThreads.Count < FMax + FBlocked) then
      AddThread;
  end;
  if not FStop then
  begin
    FGone.Add(FWatch);
    FWatch := nil;
  end;
  MonitorExit(Self);
end;

procedure TThreadPool.QueueWorkItem(const WorkerEvent: TProc);
begin
  TTask.Run(WorkerEvent, Self);
end;

procedure TThreadPool.QueueWorkItem(Sender: TObject; WorkerEvent: TNotifyEvent);
var
  T: ITask;
begin
  T := TTask.Create(Sender, WorkerEvent, Self);
  T.Start;
end;

function TThreadPool.SetMinWorkerThreads(Value: Integer): Boolean;
begin
  Result := (Value >= 0) and (Value <= FMax);
  if Result then
    FMin := Value;
end;

function TThreadPool.SetMaxWorkerThreads(Value: Integer): Boolean;
begin
  Result := (Value >= CPUCount) and (Value >= FMin);
  if Result then
    FMax := Value;
end;

{ TTask: its own monitor guards it }

constructor TTask.Create(const Action: TProc);
begin
  Create(Action, nil);
end;

constructor TTask.Create(const Action: TProc; APool: TThreadPool);
begin
  inherited Create;
  FProc := Action;
  FPool := APool;
  FId := InterlockedIncrement(LastId);
end;

constructor TTask.Create(Sender: TObject; Event: TNotifyEvent);
begin
  Create(Sender, Event, nil);
end;

constructor TTask.Create(Sender: TObject; Event: TNotifyEvent; APool: TThreadPool);
begin
  Create(TProc(nil), APool);
  FSender := Sender;
  FEvent := Event;
end;

destructor TTask.Destroy;
begin
  FError.Free;
  inherited Destroy;
end;

function TTask.TaskObject: TObject;
begin
  Result := Self;
end;

function TTask.GetId: Integer;
begin
  Result := FId;
end;

function TTask.GetStatus: TTaskStatus;
begin
  if FCancel and (FStatus <> TTaskStatus.Exception) then
    Result := TTaskStatus.Canceled
  else
    Result := FStatus;
end;

procedure TTask.DoWork;
begin
  if Assigned(FProc) then
    FProc()
  else if Assigned(FEvent) then
    FEvent(FSender);
end;

function TTask.Start: ITask;
var
  Go: Boolean;
begin
  Result := Self;
  MonitorEnter(Self);
  Go := (FStatus = TTaskStatus.Created) and not FCancel;
  if Go then
    FStatus := TTaskStatus.WaitingToRun;
  MonitorExit(Self);
  if not Go then
  begin
    if FCancel then
      raise EOperationCancelled.Create('The task was cancelled');
    Exit;
  end;
  if FPool = nil then
    FPool := TThreadPool.Current;
  FPool.Add(Result);
end;

{ Run here and now, unless another thread has begun it or it was cancelled }
procedure TTask.Execute;
var
  Go: Boolean;
  Outer: TTask;
  E: Exception;
  How: TTaskStatus;
begin
  MonitorEnter(Self);
  Go := (FStatus = TTaskStatus.WaitingToRun) and not FDone;
  if Go then
    FStatus := TTaskStatus.Running;
  MonitorExit(Self);
  if not Go then
    Exit;
  Outer := ThisTask;
  ThisTask := Self;
  E := nil;
  How := TTaskStatus.Completed;
  try
    DoWork;
  except
    E := Caught;
    if FCancel and (E is EOperationCancelled) then
      FreeAndNil(E)
    else
      How := TTaskStatus.Exception;
  end;
  ThisTask := Outer;
  { what it holds is let go of by the thread that ran it }
  FProc := nil;
  MonitorEnter(Self);
  FError := E;
  FStatus := How;
  FDone := True;
  MonitorPulseAll(Self);
  MonitorExit(Self);
  MonitorEnter(Ended);
  MonitorPulseAll(Ended);
  MonitorExit(Ended);
end;

{ Until it is done, without its error }
function TTask.WaitDone(Timeout: LongWord): Boolean;
var
  Start: QWord;
  Rest: LongWord;
  Main: Boolean;
  Pool: TThreadPool;
  Keep: ITask;
begin
  Keep := Self;
  if FStatus = TTaskStatus.Created then
    if not FCancel then
      Self.Start;
  Pool := ThisPool;
  { a thread of a pool does it itself, rather than wait for another to begin }
  if (Pool <> nil) and not FDone and (Timeout = INFINITE) then
    Execute;
  if FDone then
    Exit(True);
  if ThisTask = Self then
    raise EInvalidOpException.Create('A task cannot wait for itself');
  Main := GetCurrentThreadId = MainThreadID;
  if Pool <> nil then
    Pool.Block(1);
  Start := GetTickCount64;
  try
    repeat
      if Main then
        CheckSynchronize;
      MonitorEnter(Self);
      if not FDone and Left(Start, Timeout, Rest) then
      begin
        if Main and (Rest > 5) then
          Rest := 5;
        MonitorWait(Self, Rest);
      end;
      MonitorExit(Self);
    until FDone or not Left(Start, Timeout, Rest);
  finally
    if Pool <> nil then
      Pool.Block(-1);
  end;
  Result := FDone;
end;

{ Its error for one who waited: itself the first time, then its like }
function TTask.TakeError: Exception;
begin
  MonitorEnter(Self);
  Result := FError;
  if Result <> nil then
    FError := CopyOf(Result);
  MonitorExit(Self);
end;

function TTask.Wait(Timeout: LongWord): Boolean;
var
  E: Exception;
begin
  Result := WaitDone(Timeout);
  if not Result then
    Exit;
  E := TakeError;
  if E is EAggregateException then
    raise E
  else if E <> nil then
    raise EAggregateException.Create(E);
  if FCancel then
    raise EOperationCancelled.Create('The task was cancelled');
end;

function TTask.Wait(const Timeout: TTimeSpan): Boolean;
begin
  Result := Wait(Milliseconds(Timeout));
end;

procedure TTask.Cancel;
begin
  MonitorEnter(Self);
  if not FDone then
  begin
    FCancel := True;
    { one that has not begun is done }
    if FStatus <> TTaskStatus.Running then
      FDone := True;
    MonitorPulseAll(Self);
  end;
  MonitorExit(Self);
  MonitorEnter(Ended);
  MonitorPulseAll(Ended);
  MonitorExit(Ended);
end;

procedure TTask.CheckCanceled;
begin
  if FCancel then
    raise EOperationCancelled.Create('The task was cancelled');
end;

class function TTask.Run(const Action: TProc): ITask;
begin
  Result := Run(Action, nil);
end;

class function TTask.Run(const Action: TProc; APool: TThreadPool): ITask;
begin
  Result := TTask.Create(Action, APool);
  Result.Start;
end;

class function TTask.Run(Sender: TObject; Event: TNotifyEvent): ITask;
begin
  Result := TTask.Create(Sender, Event);
  Result.Start;
end;

class function TTask.Future<T>(const Func: TFunc<T>): IFuture<T>;
begin
  Result := TFuture<T>.Create(Func, nil);
end;

class function TTask.Future<T>(const Func: TFunc<T>; APool: TThreadPool): IFuture<T>;
begin
  Result := TFuture<T>.Create(Func, APool);
end;

class function TTask.CurrentTask: ITask;
begin
  if ThisTask = nil then
    raise EInvalidOpException.Create('This code does not run in a task');
  Result := ThisTask;
end;

class function TTask.WaitForAll(const Tasks: array of ITask): Boolean;
begin
  Result := WaitForAll(Tasks, INFINITE);
end;

class function TTask.WaitForAll(const Tasks: array of ITask; const Timeout: TTimeSpan): Boolean;
begin
  Result := WaitForAll(Tasks, Milliseconds(Timeout));
end;

class function TTask.WaitForAll(const Tasks: array of ITask; Timeout: LongWord): Boolean;
var
  I: Integer;
  Start: QWord;
  Rest: LongWord;
  E: Exception;
  All: EAggregateException;
  Cancelled: Boolean;
begin
  Start := GetTickCount64;
  Result := True;
  for I := 0 to High(Tasks) do
  begin
    Left(Start, Timeout, Rest);
    if not TTask(Tasks[I].TaskObject).WaitDone(Rest) then
      Exit(False);
  end;
  All := nil;
  Cancelled := False;
  for I := 0 to High(Tasks) do
  begin
    E := TTask(Tasks[I].TaskObject).TakeError;
    if E <> nil then
    begin
      if All = nil then
        All := EAggregateException.Create(E)
      else
      begin
        SetLength(All.FInner, Length(All.FInner) + 1);
        All.FInner[High(All.FInner)] := E;
      end;
    end;
    Cancelled := Cancelled or TTask(Tasks[I].TaskObject).FCancel;
  end;
  if All <> nil then
    raise All;
  if Cancelled then
    raise EOperationCancelled.Create('One of the tasks was cancelled');
end;

class function TTask.WaitForAny(const Tasks: array of ITask): Integer;
begin
  Result := WaitForAny(Tasks, INFINITE);
end;

class function TTask.WaitForAny(const Tasks: array of ITask; const Timeout: TTimeSpan): Integer;
begin
  Result := WaitForAny(Tasks, Milliseconds(Timeout));
end;

class function TTask.WaitForAny(const Tasks: array of ITask; Timeout: LongWord): Integer;
var
  Start: QWord;
  Rest: LongWord;
  Main: Boolean;
  Pool: TThreadPool;

  function Which: Integer;
  begin
    for Result := 0 to High(Tasks) do
      if TTask(Tasks[Result].TaskObject).FDone then
        Exit;
    Result := -1;
  end;

begin
  if Length(Tasks) = 0 then
    Exit(-1);
  for Result := 0 to High(Tasks) do
    if Tasks[Result].Status = TTaskStatus.Created then
      Tasks[Result].Start;
  Result := Which;
  if Result >= 0 then
    Exit;
  Main := GetCurrentThreadId = MainThreadID;
  Pool := ThisPool;
  if Pool <> nil then
    Pool.Block(1);
  Start := GetTickCount64;
  try
    repeat
      if Main then
        CheckSynchronize;
      MonitorEnter(Ended);
      Result := Which;
      if (Result < 0) and Left(Start, Timeout, Rest) then
      begin
        if Main and (Rest > 5) then
          Rest := 5;
        MonitorWait(Ended, Rest);
        Result := Which;
      end;
      MonitorExit(Ended);
    until (Result >= 0) or not Left(Start, Timeout, Rest);
  finally
    if Pool <> nil then
      Pool.Block(-1);
  end;
end;

constructor TFuture<T>.Create(const Func: TFunc<T>; APool: TThreadPool);
begin
  inherited Create(TProc(nil), APool);
  FFunc := Func;
end;

procedure TFuture<T>.DoWork;
begin
  FResult := FFunc();
  FFunc := nil;
end;

function TFuture<T>.StartFuture: IFuture<T>;
begin
  Result := Self;
  Start;
end;

function TFuture<T>.GetValue: T;
begin
  Wait;
  Result := FResult;
end;

{ TParallel }

{ The next turns for one thread: many at first, fewer towards the end, so that all end together }
function TParallel.TShared.Take(out First, Last: Int64): Boolean;
var
  N: Int64;
begin
  MonitorEnter(Self);
  Result := (FNext <= FHigh) and not FStopped and not FFaulted and not (FBroken and (FNext > FLowestBreak));
  if Result then
  begin
    N := (FHigh - FNext) div (FParts * 4) + 1;
    if N < FStride then
      N := FStride;
    First := FNext;
    if N > FHigh - FNext then
      Last := FHigh
    else
      Last := FNext + N - 1;
    { (up to the highest number there is) }
    if Last = High(Int64) then
      FHigh := FNext - 1
    else
      FNext := Last + 1;
  end;
  MonitorExit(Self);
end;

function TParallel.TLoopState.Past(Index: Int64): Boolean;
begin
  FIndex := Index;
  Result := FShared.FStopped or FShared.FFaulted or (FShared.FBroken and (Index > FShared.FLowestBreak));
end;

procedure TParallel.TLoopState.Break;
begin
  MonitorEnter(FShared);
  if not FShared.FBroken or (FIndex < FShared.FLowestBreak) then
    FShared.FLowestBreak := FIndex;
  FShared.FBroken := True;
  MonitorExit(FShared);
end;

procedure TParallel.TLoopState.Stop;
begin
  FShared.FStopped := True;
end;

function TParallel.TLoopState.ShouldExit: Boolean;
begin
  Result := Past(FIndex);
end;

function TParallel.TLoopState.Stopped: Boolean;
begin
  Result := FShared.FStopped;
end;

function TParallel.TLoopState.Faulted: Boolean;
begin
  Result := FShared.FFaulted;
end;

function TParallel.TLoopState.GetLowestBreak: Variant;
begin
  if FShared.FBroken then
    Result := FShared.FLowestBreak
  else
    Result := Null;
end;

{ One thread's share of a loop }
class procedure TParallel.DoPart(Shared: TShared; const Part: TPart);
var
  State: TLoopState;
  First, Last: Int64;
  E: Exception;
begin
  State := TLoopState.Create;
  State.FShared := Shared;
  try
    while Shared.Take(First, Last) do
      Part(First, Last, State);
  except
    E := Caught;
    MonitorEnter(Shared);
    Shared.FFaulted := True;
    SetLength(Shared.FErrors, Length(Shared.FErrors) + 1);
    Shared.FErrors[High(Shared.FErrors)] := E;
    MonitorExit(Shared);
  end;
  State.Free;
end;

class function TParallel.Loop(Stride, Low, High: Int64; const Part: TPart; APool: TThreadPool): TLoopResult;
var
  Shared: TShared;
  Help: array of ITask;
  Helper: TProc;
  I, N: Integer;
  All: EAggregateException;
begin
  Result.Completed := True;
  Result.LowestBreakIteration := Null;
  if Low > High then
    Exit;
  if Stride < 1 then
    Stride := 1;
  N := CPUCount;
  if (High - Low >= 0) and ((High - Low) div Stride + 1 < N) then
    N := (High - Low) div Stride + 1;
  Shared := TShared.Create;
  Shared.FNext := Low;
  Shared.FHigh := High;
  Shared.FStride := Stride;
  Shared.FParts := N;
  { the other threads' shares: tasks that may come too late, and then are not waited for }
  Helper := procedure
    begin
      DoPart(Shared, Part);
    end;
  SetLength(Help, N - 1);
  for I := 0 to N - 2 do
    Help[I] := TTask.Run(Helper, APool);
  DoPart(Shared, Part);
  for I := 0 to N - 2 do
    Help[I].Cancel;
  for I := 0 to N - 2 do
    TTask(Help[I].TaskObject).WaitDone(INFINITE);
  Helper := nil;
  Help := nil;
  Result.Completed := not (Shared.FBroken or Shared.FStopped or Shared.FFaulted);
  if Shared.FBroken then
    Result.LowestBreakIteration := Shared.FLowestBreak;
  All := nil;
  if Shared.FErrors <> nil then
  begin
    All := EAggregateException.Create('One or more errors occurred', Shared.FErrors);
    Shared.FErrors := nil;
  end;
  Shared.Free;
  if All <> nil then
    raise All;
end;

class function TParallel.&For(AStride, ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer>; APool: TThreadPool): TLoopResult;
begin
  Result := Loop(AStride, ALowInclusive, AHighInclusive, procedure(First, Last: Int64; State: TLoopState)
    var
      I: Int64;
    begin
      I := First;
      while (I <= Last) and not State.Past(I) do
      begin
        AIteratorEvent(Integer(I));
        Inc(I);
      end;
    end, APool);
end;

class function TParallel.&For(AStride, ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer, TLoopState>; APool: TThreadPool): TLoopResult;
begin
  Result := Loop(AStride, ALowInclusive, AHighInclusive, procedure(First, Last: Int64; State: TLoopState)
    var
      I: Int64;
    begin
      I := First;
      while (I <= Last) and not State.Past(I) do
      begin
        AIteratorEvent(Integer(I), State);
        Inc(I);
      end;
    end, APool);
end;

class function TParallel.&For(ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer>): TLoopResult;
begin
  Result := &For(1, ALowInclusive, AHighInclusive, AIteratorEvent, nil);
end;

class function TParallel.&For(ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer>; APool: TThreadPool): TLoopResult;
begin
  Result := &For(1, ALowInclusive, AHighInclusive, AIteratorEvent, APool);
end;

class function TParallel.&For(ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer, TLoopState>): TLoopResult;
begin
  Result := &For(1, ALowInclusive, AHighInclusive, AIteratorEvent, nil);
end;

class function TParallel.&For(ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer, TLoopState>; APool: TThreadPool): TLoopResult;
begin
  Result := &For(1, ALowInclusive, AHighInclusive, AIteratorEvent, APool);
end;

class function TParallel.&For(AStride, ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer>): TLoopResult;
begin
  Result := &For(AStride, ALowInclusive, AHighInclusive, AIteratorEvent, nil);
end;

class function TParallel.&For(AStride, ALowInclusive, AHighInclusive: Integer; const AIteratorEvent: TProc<Integer, TLoopState>): TLoopResult;
begin
  Result := &For(AStride, ALowInclusive, AHighInclusive, AIteratorEvent, nil);
end;

{ (a turn at the highest Int64 ends the count) }
class function TParallel.&For(AStride: Integer; ALowInclusive, AHighInclusive: Int64; const AIteratorEvent: TProc<Int64>): TLoopResult;
begin
  Result := Loop(AStride, ALowInclusive, AHighInclusive, procedure(First, Last: Int64; State: TLoopState)
    var
      I: Int64;
    begin
      for I := First to Last do
      begin
        if State.Past(I) then
          Exit;
        AIteratorEvent(I);
      end;
    end, nil);
end;

class function TParallel.&For(AStride: Integer; ALowInclusive, AHighInclusive: Int64; const AIteratorEvent: TProc<Int64, TLoopState>): TLoopResult;
begin
  Result := Loop(AStride, ALowInclusive, AHighInclusive, procedure(First, Last: Int64; State: TLoopState)
    var
      I: Int64;
    begin
      for I := First to Last do
      begin
        if State.Past(I) then
          Exit;
        AIteratorEvent(I, State);
      end;
    end, nil);
end;

class function TParallel.&For(ALowInclusive, AHighInclusive: Int64; const AIteratorEvent: TProc<Int64>): TLoopResult;
begin
  Result := &For(1, ALowInclusive, AHighInclusive, AIteratorEvent);
end;

class function TParallel.&For(ALowInclusive, AHighInclusive: Int64; const AIteratorEvent: TProc<Int64, TLoopState>): TLoopResult;
begin
  Result := &For(1, ALowInclusive, AHighInclusive, AIteratorEvent);
end;

class function TParallel.&For(Sender: TObject; ALowInclusive, AHighInclusive: Integer; AIteratorEvent: TIteratorEvent): TLoopResult;
var
  P: TProc<Integer>;
begin
  P := procedure(I: Integer)
    begin
      AIteratorEvent(Sender, I);
    end;
  Result := &For(1, ALowInclusive, AHighInclusive, P, nil);
end;

class function TParallel.&For(Sender: TObject; ALowInclusive, AHighInclusive: Integer; AIteratorEvent: TIteratorStateEvent): TLoopResult;
var
  P: TProc<Integer, TLoopState>;
begin
  P := procedure(I: Integer; S: TLoopState)
    begin
      AIteratorEvent(Sender, I, S);
    end;
  Result := &For(1, ALowInclusive, AHighInclusive, P, nil);
end;

class function TParallel.&For(Sender: TObject; ALowInclusive, AHighInclusive: Int64; AIteratorEvent: TIteratorEvent64): TLoopResult;
var
  P: TProc<Int64>;
begin
  P := procedure(I: Int64)
    begin
      AIteratorEvent(Sender, I);
    end;
  Result := &For(1, ALowInclusive, AHighInclusive, P);
end;

class function TParallel.&For(Sender: TObject; ALowInclusive, AHighInclusive: Int64; AIteratorEvent: TIteratorStateEvent64): TLoopResult;
var
  P: TProc<Int64, TLoopState>;
begin
  P := procedure(I: Int64; S: TLoopState)
    begin
      AIteratorEvent(Sender, I, S);
    end;
  Result := &For(1, ALowInclusive, AHighInclusive, P);
end;

class function TParallel.Join(const AProcs: array of TProc): ITask;
var
  Procs: array of TProc;
  I: Integer;
begin
  SetLength(Procs, Length(AProcs));
  for I := 0 to High(AProcs) do
    Procs[I] := AProcs[I];
  Result := TTask.Run(procedure
    var
      Tasks: array of ITask;
      I: Integer;
    begin
      SetLength(Tasks, Length(Procs));
      for I := 0 to High(Procs) do
        Tasks[I] := TTask.Run(Procs[I]);
      TTask.WaitForAll(Tasks);
    end);
end;

class function TParallel.Join(const AProc1, AProc2: TProc): ITask;
begin
  Result := Join([AProc1, AProc2]);
end;

initialization
  InitCriticalSection(PoolLock);
  Ended := TObject.Create;

finalization
  DefaultPool.Free;
  Ended.Free;
  DoneCriticalSection(PoolLock);

end.
