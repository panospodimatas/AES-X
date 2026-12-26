program proccast;

{ a procedure variable seen as a Pointer, on both sides of an assignment }

{$mode objfpc}
type TF = function(a: Integer): Integer;
function Dbl(a: Integer): Integer; begin Result := a * 2; end;
var f: TF; p: Pointer; g: function(a: Integer): Integer; h: function: Integer;
function Nine: Integer; begin Result := 9; end;
begin
  Pointer(f) := @Dbl; WriteLn(f(4)); p := @Dbl; Pointer(g) := p; WriteLn(g(5)); Pointer(h) := @Nine; WriteLn(h());
  WriteLn(Pointer(f) = p, Pointer(h) <> nil); Pointer(h) := nil; WriteLn(Assigned(h), h = nil);
  CodePointer(f) := nil; WriteLn(Assigned(f));
end.
