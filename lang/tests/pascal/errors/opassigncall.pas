// error: 14: '+=' needs a left side that calls nothing; write x := x + y
program OpAssignCall;
var
  A: array[1..3] of Integer;
  N: Integer;

function Next: Integer;
begin
  N := N + 1;
  Result := N;
end;

begin
  A[Next] += 1;
end.
