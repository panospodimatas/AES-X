// runtime: Runtime error 2
program NoFile;
var T: Text;
begin
  Assign(T, 'npt_surely_missing.txt');
  Reset(T);
  WriteLn('not here');
end.
