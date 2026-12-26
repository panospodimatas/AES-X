program chararrays;

{ arrays of Char and WideChar: comparisons, assignment, with strings }

{$codepage utf8}
var S: AnsiString; T: ShortString; B, C: array[0..9] of Char; W: array[0..9] of WideChar; U: UnicodeString; D: array[1..5] of Char;
begin
  B := 'abc'; C := 'abd'; W := 'abc'; S := 'abc'; T := 'abc'; U := 'abc'; D := 'abcde';
  WriteLn(B = S, B = T, S = B, B = 'abc', B < C, C <> B, B = C, 'abc' = B);
  WriteLn(W = U, U = W, W = 'abc', W = S);
  WriteLn(B > 'abb', B + S, Length(B + T), PChar(B) = S);
  WriteLn(D = 'abcde', D, Length(D), S = D);
  if B = '' then WriteLn('empty') else WriteLn('full');
end.
