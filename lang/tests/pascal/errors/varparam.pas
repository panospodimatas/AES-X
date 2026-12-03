// error: 8: the argument for var parameter 'X' must be a variable
program VarParam;
procedure Change(var X: Integer);
begin
  X := 1;
end;
begin
  Change(3);
end.
