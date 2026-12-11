program Threads2;
// not: web (a page has no threads: BeginThread raises EThread)
{ P16 in Delphi's mode: TSemaphore, TInterlocked, AtomicIncrement, TThread.Queue (run by
  WaitFor's CheckSynchronize), FreeOnTerminate, TThread.CurrentThread, ExceptObject }

uses
  SysUtils, Classes, SyncObjs;

type
  TQueuer = class(TThread)
  protected
    procedure Execute; override;
  public
    procedure Tell;
  end;

  TSelfFree = class(TThread)
  protected
    procedure Execute; override;
  end;

var
  Gate: TSemaphore;
  Inside, Most, Counter, Told: Integer;
  Big: Int64;
  Done: TEvent;
  Seen: Boolean;

function Gated(P: Pointer): NativeInt;
var
  N: Integer;
begin
  Gate.Acquire;
  N := TInterlocked.Increment(Inside);
  if N > Most then
    TInterlocked.Exchange(Most, N);
  Sleep(20);
  TInterlocked.Decrement(Inside);
  Gate.Release;
  Result := 0;
end;

procedure TQueuer.Tell;
begin
  Inc(Told);
end;

procedure TQueuer.Execute;
var
  I: Integer;
begin
  for I := 1 to 5 do
    Queue(Tell);
  Seen := TThread.CurrentThread = Self;
end;

procedure TSelfFree.Execute;
begin
  Done.SetEvent;
end;

var
  H: array[0..3] of TThreadID;
  I: Integer;
  Q: TQueuer;
  T: TSelfFree;
begin
  Gate := TSemaphore.Create(2, 2);
  for I := 0 to 3 do
    H[I] := BeginThread(Gated, nil);
  for I := 0 to 3 do
  begin
    WaitForThreadTerminate(H[I], 0);
    CloseThread(H[I]);
  end;
  WriteLn('semaphore: at most ', Most, ' inside');
  Gate.Free;
  WriteLn('atomic: ', AtomicIncrement(Counter), ' ', AtomicIncrement(Counter, 5), ' ', AtomicDecrement(Counter), ' ',
    AtomicCmpExchange(Counter, 1, 5), ' ', Counter, ' ', TInterlocked.Add(Big, 10), ' ', TInterlocked.CompareExchange(Big, 3, 10), ' ', Big);
  Q := TQueuer.Create(False);
  Q.WaitFor;
  WriteLn('queued: ', Told, ' current thread: ', Seen);
  Q.Free;
  Done := TEvent.Create;
  T := TSelfFree.Create(True);
  T.FreeOnTerminate := True;
  T.Start;
  WriteLn('self-freeing thread ran: ', Done.WaitFor(5000) = wrSignaled);
  Sleep(50);
  Done.Free;
  try
    raise EAbort.Create('stop');
  except
    WriteLn('handling: ', ExceptObject.ClassName, ' ', Exception(ExceptObject).Message);
  end;
  WriteLn('outside: ', ExceptObject = nil);
end.
