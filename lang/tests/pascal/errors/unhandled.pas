// runtime: Exception EBoom: it went boom
program Unhandled;
type
  EBoom = class(Exception);
begin
  WriteLn('before');
  raise EBoom.Create('it went boom');
  WriteLn('after');
end.
