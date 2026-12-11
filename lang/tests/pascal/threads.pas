program Threads;
// not: web (a page has no threads: BeginThread raises EThread)
{ P16: threads -- BeginThread and WaitForThreadTerminate, interlocked operations, critical
  sections, threadvar, RTL events, TThread (Execute, WaitFor, ReturnValue, Synchronize, Queue,
  OnTerminate, FatalException, Terminate), SyncObjs' TCriticalSection and TEvent. Its .out is
  what Free Pascal 3.2.2 prints. }

{$mode objfpc}{$H+}

uses
  SysUtils, Classes, SyncObjs;

type
  TSummer = class(TThread)
  private
    FFrom, FTo: Integer;
  protected
    procedure Execute; override;
  public
    constructor Create(AFrom, ATo: Integer);
  end;

  TReporter = class(TThread)
  private
    FStep: Integer;
    procedure Report;
  protected
    procedure Execute; override;
  end;

  TFailer = class(TThread)
  protected
    procedure Execute; override;
  end;

  TWaiter = class(TThread)
  protected
    procedure Execute; override;
  end;

  TWatcher = class
    Ended: Integer;
    procedure ThreadEnded(Sender: TObject);
  end;

var
  Shared: LongInt;
  Big: Int64;
  Total: Int64;
  Lock: TCriticalSection;
  Section: TRTLCriticalSection;
  Plain: Int64;
  Steps: string;
  Go: PRTLEvent;
  Started: TEvent;

threadvar
  Mine: Integer;

function Counter(P: Pointer): PtrInt;
var
  I: Integer;
begin
  Mine := PtrInt(P);
  for I := 1 to 100000 do
  begin
    InterlockedIncrement(Shared);
    InterlockedExchangeAdd64(Big, 2);
  end;
  EnterCriticalSection(Section);
  for I := 1 to 1000 do
    Plain := Plain + 1;
  LeaveCriticalSection(Section);
  Result := Mine * 10;
end;

function Sleeper(P: Pointer): PtrInt;
begin
  RTLEventWaitFor(Go);
  Result := 7;
end;

constructor TSummer.Create(AFrom, ATo: Integer);
begin
  FFrom := AFrom;
  FTo := ATo;
  inherited Create(False);
end;

procedure TSummer.Execute;
var
  I: Integer;
  S: Int64;
begin
  S := 0;
  for I := FFrom to FTo do
    S := S + I;
  Lock.Enter;
  Total := Total + S;
  Lock.Leave;
  ReturnValue := FTo - FFrom + 1;
end;

procedure TReporter.Report;
begin
  Steps := Steps + IntToStr(FStep) + ' ';
end;

procedure TReporter.Execute;
var
  I: Integer;
begin
  for I := 1 to 3 do
  begin
    FStep := I;
    Synchronize(@Report);
  end;
end;

procedure TFailer.Execute;
begin
  raise EConvertError.Create('bad number');
end;

procedure TWaiter.Execute;
begin
  Started.SetEvent;
  while not Terminated do
    Sleep(1);
  ReturnValue := 99;
end;

procedure TWatcher.ThreadEnded(Sender: TObject);
begin
  Inc(Ended);
end;

var
  H: array[0..3] of TThreadID;
  I: Integer;
  Sums: array[0..3] of TSummer;
  R: TReporter;
  F: TFailer;
  W: TWaiter;
  Watch: TWatcher;
  Done: LongInt;
begin
  { BeginThread, interlocked operations, a critical section, threadvar }
  InitCriticalSection(Section);
  Mine := 5;
  for I := 0 to 3 do
    H[I] := BeginThread(@Counter, Pointer(PtrInt(I + 1)));
  for I := 0 to 3 do
  begin
    WaitForThreadTerminate(H[I], 0);
    CloseThread(H[I]);
  end;
  DoneCriticalSection(Section);
  WriteLn('interlocked: ', Shared, ' ', Big, ' plain: ', Plain, ' main''s threadvar: ', Mine);
  WriteLn('exchange: ', InterlockedExchange(Shared, 3), ' ', InterlockedCompareExchange(Shared, 9, 3), ' ',
    InterlockedCompareExchange(Shared, 1, 3), ' ', Shared);
  { an RTL event }
  Go := RTLEventCreate;
  H[0] := BeginThread(@Sleeper, nil);
  WriteLn('still waiting: ', WaitForThreadTerminate(H[0], 50) <> 0);
  RTLEventSetEvent(Go);
  WriteLn('waited: ', WaitForThreadTerminate(H[0], 0));
  CloseThread(H[0]);
  RTLEventDestroy(Go);
  { TThread: four sums under a critical section }
  Lock := TCriticalSection.Create;
  for I := 0 to 3 do
    Sums[I] := TSummer.Create(I * 1000 + 1, (I + 1) * 1000);
  Done := 0;
  for I := 0 to 3 do
  begin
    Done := Done + LongInt(Sums[I].WaitFor);
    Sums[I].Free;
  end;
  WriteLn('sum: ', Total, ' counted: ', Done);
  Lock.Free;
  { Synchronize: the main thread runs Report while it waits }
  R := TReporter.Create(False);
  R.WaitFor;
  WriteLn('synchronized: ', Steps);
  R.Free;
  { an exception in Execute: FatalException; OnTerminate through Synchronize }
  Watch := TWatcher.Create;
  F := TFailer.Create(True);
  F.OnTerminate := @Watch.ThreadEnded;
  F.Start;
  F.WaitFor;
  WriteLn('fatal: ', F.FatalException.ClassName, ' ', Exception(F.FatalException).Message, ' ended: ', Watch.Ended);
  F.Free;
  { Terminate: the thread looks at Terminated }
  Started := TEvent.Create(nil, True, False, '');
  W := TWaiter.Create(False);
  WriteLn('started: ', Started.WaitFor(5000) = wrSignaled);
  W.Terminate;
  WriteLn('terminated: ', W.WaitFor, ' ', W.Finished);
  W.Free;
  WriteLn('timeout: ', Started.WaitFor(0) = wrSignaled);
  Started.ResetEvent;
  WriteLn('after reset: ', Started.WaitFor(10) = wrTimeout);
  Started.Free;
  Watch.Free;
end.
