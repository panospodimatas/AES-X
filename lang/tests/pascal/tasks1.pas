program tasks1;
// not: web (a page has no threads)
{ System.Threading: tasks, futures, parallel loops }
uses System.SysUtils, System.Classes, System.SyncObjs, System.Threading, System.Diagnostics;
type
  TObj = class
    Sum: Integer;
    procedure Each(Sender: TObject; I: Integer);
    procedure Once(Sender: TObject);
  end;
procedure TObj.Each(Sender: TObject; I: Integer); begin TInterlocked.Add(Sum, I); end;
procedure TObj.Once(Sender: TObject); begin Sum := -1; end;
function Fib(N: Integer): Integer;
begin
  if N < 2 then Result := N else Result := Fib(N - 1) + Fib(N - 2);
end;
{ tasks that wait for tasks }
function PFib(N: Integer): Integer;
var A: IFuture<Integer>;
begin
  if N < 8 then Exit(Fib(N));
  A := TTask.Future<Integer>(function: Integer begin Result := PFib(N - 1); end); A.Start;
  Result := PFib(N - 2) + A.Value;
end;
var
  T, T2: ITask; F: IFuture<string>; N, I: Integer; Ts: array of ITask; O: TObj; R: TParallel.TLoopResult; Seen: array[1..1000] of Integer; Ok: Boolean; Main: TThreadID; E1: EAggregateException; X: Exception; W: TStopwatch;
begin
  Main := GetCurrentThreadId; N := 0;
  T := TTask.Run(procedure begin Sleep(20); N := 5; end);
  WriteLn(T.Wait, ' ', N, ' ', T.Status = TTaskStatus.Completed);
  T := TTask.Create(procedure begin N := 6; end); WriteLn(Ord(T.Status), ' ', N); T.Start; T.Wait(5000); WriteLn(N);
  F := TTask.Future<string>(function: string begin Result := 'future ' + IntToStr(N); end); WriteLn(F.Value, ' ', F.Value);
  SetLength(Ts, 50); N := 0; for I := 0 to High(Ts) do Ts[I] := TTask.Run(procedure begin TInterlocked.Increment(N); end);
  WriteLn(TTask.WaitForAll(Ts), ' ', N); Ts := nil;
  WriteLn(PFib(20));
  { errors }
  T := TTask.Run(procedure begin raise EConvertError.Create('bad'); end);
  for I := 1 to 2 do try T.Wait; except on E: EAggregateException do WriteLn(E.Message, ': ', E.Count, ' ', E[0].ClassName, ' ', E.InnerExceptions[0].Message); end;
  WriteLn(T.Status = TTaskStatus.Exception);
  T2 := TTask.Run(procedure begin raise EAbort.Create('two'); end);
  try TTask.WaitForAll([T, T2]); except on E: EAggregateException do for X in E do WriteLn(X.ClassName, ' ', X.Message); end;
  { cancelling }
  T := TTask.Create(procedure begin while True do begin TTask.CurrentTask.CheckCanceled; Sleep(1); end; end); T.Start; Sleep(20); T.Cancel; WriteLn(T.Status = TTaskStatus.Canceled);
  try T.Wait; except on E: Exception do WriteLn(E.ClassName); end;
  try TTask.CurrentTask; except on E: Exception do WriteLn(E.ClassName); end;
  WriteLn(TTask.WaitForAny([TTask.Run(procedure begin Sleep(300); end), TTask.Run(procedure begin Sleep(5); end)]));
  T := TTask.Run(procedure begin Sleep(200); end); WriteLn(T.Wait(10), ' ', T.Wait);
  { the main thread helps those it waits for }
  T := TTask.Run(procedure begin TThread.Synchronize(nil, procedure begin N := Ord(GetCurrentThreadId = Main); end); end); T.Wait; WriteLn(N);
  { loops }
  R := TParallel.For(1, 1000, procedure(I: Integer) begin Inc(Seen[I]); end); Ok := True; for I := 1 to 1000 do if Seen[I] <> 1 then Ok := False; WriteLn(Ok, ' ', R.Completed);
  N := 0; TParallel.For(10, 1, 100, procedure(I: Integer) begin TInterlocked.Add(N, I); end); WriteLn(N);
  N := 0; TParallel.For(5, 4, procedure(I: Integer) begin N := 1; end); WriteLn(N);
  R := TParallel.For(1, 1000000, procedure(I: Integer; S: TParallel.TLoopState) begin if I = 500 then S.Break; end); WriteLn(R.Completed, ' ', R.LowestBreakIteration);
  R := TParallel.For(1, 1000000, procedure(I: Integer; S: TParallel.TLoopState) begin if I = 7 then S.Stop; end); WriteLn(R.Completed);
  try TParallel.For(1, 100, procedure(I: Integer) begin if I = 50 then raise ERangeError.Create('fifty'); end); except on E: EAggregateException do WriteLn(E.Count >= 1, ' ', E[0].Message); end;
  O := TObj.Create; TParallel.For(nil, 1, 100, O.Each); WriteLn(O.Sum); TTask.Run(nil, O.Once).Wait; WriteLn(O.Sum); O.Free;
  N := 0; TParallel.For(1, 10, procedure(I: Integer) begin TParallel.For(1, 10, procedure(J: Integer) begin TInterlocked.Add(N, I * J); end); end); WriteLn(N);
  N := 0; TParallel.Join([procedure begin TInterlocked.Add(N, 1); end, procedure begin TInterlocked.Add(N, 10); end, procedure begin TInterlocked.Add(N, 100); end]).Wait; WriteLn(N);
  { sleepers: more threads come }
  W := TStopwatch.StartNew; SetLength(Ts, TThreadPool.Default.MinWorkerThreads + 2); for I := 0 to High(Ts) do Ts[I] := TTask.Run(procedure begin Sleep(1500); end); TTask.WaitForAll(Ts); WriteLn(W.ElapsedMilliseconds < 2900); Ts := nil;
end.
