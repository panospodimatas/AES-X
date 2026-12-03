// error: 7: for..in needs an array, a string, a set or something with GetEnumerator
program ForInInt;

var
  I, N: Integer;
begin
  for I in N do
    WriteLn(I);
end.
