program ownindex;
{ an element of a function's array: the array released }
type T = array of string;
function F: T;
begin
  Result := ['a' + Chr(66), 'b'];
end;
type C = class
  function G: T;
  property P: T read G;
end;
function C.G: T; begin Result := F; end;
var X: C; S: string;
begin
  X := C.Create;
  WriteLn(Length(F));
  WriteLn(F[0]);
  S := X.P[0];
  for S in F do Write(S);
  WriteLn(X.P[1], S);
  X.Free;
end.
