program strptr;
{ Pointer(S) is the address of S's characters, nil for an empty string }
{$MODE DELPHI}{$H+}
var S, T: string; P: Pointer; B: array[0..9] of Char;
begin
  S := 'hello' + ParamStr(5);
  P := Pointer(S);
  FillChar(B, SizeOf(B), 0);
  Move(P^, B, 5); WriteLn(B);
  FillChar(B, SizeOf(B), 0);
  Move(Pointer(S)^, B, 5); WriteLn(B);
  WriteLn(PChar(P));
  WriteLn(string(P));
  WriteLn(PChar(Pointer(S)));
  WriteLn(Pointer(S) = Pointer(PChar(S)));
  T := S; WriteLn(Pointer(S) = Pointer(T));
  Pointer(S) := nil; WriteLn('[', S, ']', T);
  Pointer(S) := Pointer(T); Pointer(T) := nil; WriteLn(S, '[', T, ']');
  SetLength(T, 4); Move(Pointer(S)^, Pointer(T)^, 4); WriteLn(T, Length(T));
  T := 'lit'; P := Pointer(T); WriteLn(string(P), PChar(P)); S := ''; WriteLn(Pointer(S) = nil);
end.
