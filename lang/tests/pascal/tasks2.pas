program tasks2;
// not: web tos (a page has no threads; the Atari would work an hour)
{ System.Threading: many loops and tasks }
uses SysUtils, Threading, SyncObjs, Diagnostics;
function Work(N: Integer): Integer;
var K: Integer;
begin
  Result := 0; for K := 2 to N do begin if N mod K = 0 then Inc(Result, K); end;
end;
var I, S1, S2, R: Integer; W: TStopwatch; A, B: Int64; F: IFuture<Integer>;
begin
  W := TStopwatch.StartNew; S1 := 0; for I := 1 to 20000 do Inc(S1, Work(I)); A := W.ElapsedMilliseconds;
  W := TStopwatch.StartNew; S2 := 0; TParallel.For(1, 20000, procedure(I: Integer) begin TInterlocked.Add(S2, Work(I)); end); B := W.ElapsedMilliseconds;
  WriteLn(S1 = S2);
  for R := 1 to 300 do begin
    S2 := 0; TParallel.For(1, 50, procedure(I: Integer) begin TInterlocked.Add(S2, I); end); if S2 <> 1275 then WriteLn('wrong');
    F := TTask.Future<Integer>(function: Integer begin Result := R; end); if F.Value <> R then WriteLn('wrong value ', R); end;
  F := nil; for R := 1 to 20000 do TTask.Run(procedure begin TInterlocked.Increment(S1); end);
  WriteLn('end');
end.
