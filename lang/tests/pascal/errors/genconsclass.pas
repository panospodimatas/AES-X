// error: 12: Pick's T must be a class (it is Integer)
program GenConsClass;

function Pick<T: class>(A: T): T;
begin
  Result := A;
end;

var
  I: Integer;
begin
  I := Pick<Integer>(1);
end.
