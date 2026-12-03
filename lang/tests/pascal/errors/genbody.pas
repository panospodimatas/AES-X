// error: 6: TObject and TObject cannot be combined with '+'
program GenBody;

function Twice<T>(const A: T): T;
begin
  Result := A + A;
end;

var
  S: TObject;
begin
  S := Twice<TObject>(nil);
end.
