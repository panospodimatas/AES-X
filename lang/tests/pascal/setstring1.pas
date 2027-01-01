program setstring1;
{$MODE DELPHI}
var R: RawByteString; U: UTF8String; A: AnsiString; B: string; W: UnicodeString;
begin
  SetString(A, PChar('abc'), 2); SetString(B, PChar('abc'), 2); SetString(W, PChar('abc'), 2);
  SetString(U, PChar('abc'), 2); WriteLn(A, B, W, U);
  SetString(R, PChar('abc'), 2); WriteLn(R);
end.
