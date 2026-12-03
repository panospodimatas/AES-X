// error: 10: the types of the generic 'Twice' cannot be inferred from these arguments: give them (Twice<...>)
program GenNoInfer;

function Twice<T, U>(const A: T): T;
begin
  Result := A;
end;

begin
  WriteLn(Twice(1));
end.
