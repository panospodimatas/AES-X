program Strings;
var
  S, T: string;
  I, Code: Integer;
  R: Double;
  C: Char;
begin
  S := 'Hello';
  T := S;
  T[1] := 'J';
  WriteLn(S, ' ', T);
  S := S + ', ' + 'world';
  WriteLn(S, ' ', Length(S));
  WriteLn(Copy(S, 8, 5), '|', Copy(S, 100, 2), '|');
  WriteLn(Pos('world', S), ' ', Pos('xyz', S));
  Delete(S, 6, 7);
  WriteLn(S);
  Insert(' there', S, 6);
  WriteLn(S);
  SetLength(S, 5);
  WriteLn(S, ' ', Length(S));
  WriteLn(UpperCase('MixEd'), ' ', LowerCase('MixEd'));
  WriteLn(StringOfChar('*', 5));
  Str(42:6, T);
  WriteLn('[', T, ']');
  Str(3.14159:0:2, T);
  WriteLn('[', T, ']');
  Val('123', I, Code);
  WriteLn(I, ' ', Code);
  Val('12x', I, Code);
  WriteLn(I, ' ', Code);
  Val('2.5', R, Code);
  WriteLn(R:0:1, ' ', Code);
  C := 'x';
  S := C;
  S := S + C + 'y';
  WriteLn(S);
  if 'abc' < 'abd' then WriteLn('less');
  if S = 'xxy' then WriteLn('equal');
  S := '';
  for I := 1 to 3 do
    S := S + Chr(Ord('a') + I - 1);
  WriteLn(S, ' ', S[2]);
  WriteLn(Concat('a', 'b', 'c'));
  WriteLn('It''s ', #65#66, ' ', ^G = #7);
end.
