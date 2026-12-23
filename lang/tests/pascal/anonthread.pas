program anonthread;
// not: web (a page has no threads: BeginThread raises EThread)
uses SysUtils, Classes;
{ (gxPascal only: Free Pascal 3.2.2 has no anonymous methods or TProc; checked by hand) }
var
  N: Integer;
  T: TThread;
  I: Integer;
  F: TFunc<Integer, Integer>;
  Pr: TPredicate<string>;
  P2: TProc<string, Integer>;
begin
  N := 0;
  T := TThread.CreateAnonymousThread(procedure begin N := 42 end);
  T.Start;
  for I := 1 to 500 do
    if N = 0 then
      Sleep(10);
  WriteLn('anon thread ', N);
  F := function(X: Integer): Integer begin Result := X * X end;
  Pr := function(S: string): Boolean begin Result := Length(S) > 2 end;
  P2 := procedure(S: string; K: Integer) begin WriteLn(S, K) end;
  P2('k=', F(7));
  WriteLn(Pr('ab'), ' ', Pr('abc'));
end.
