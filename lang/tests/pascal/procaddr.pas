program ProcAddr;
{ Delphi's @ on a procedure variable: the routine it holds; @@P the variable itself;
  @P := a Pointer sets it (GetProcAddress's way) }

type
  TFunc = function(X: Integer): Integer;

function Twice(X: Integer): Integer;
begin
  Result := 2 * X;
end;

var
  F, G: TFunc;
  P, Q: Pointer;
begin
  F := Twice;
  P := @F;
  Q := @@F;
  WriteLn(P = Pointer(@Twice), ' ', Q <> P, ' ', Q = @@F);
  @G := P;
  WriteLn(G(21));
end.
