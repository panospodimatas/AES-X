program pcharsys;

{ SysUtils' PChar routines }

{$mode objfpc}{$H+}
uses SysUtils;
var b, c: array[0..40] of Char; p: PChar; s: string;
begin
  s := 'hello world'; StrPCopy(b, s); WriteLn(StrLen(b), b); StrPLCopy(c, s, 5); WriteLn(c, StrLen(c));
  StrCopy(c, 'ab'); StrCat(c, 'cd'); StrLCat(c, 'efgh', 6); WriteLn(c); WriteLn(StrComp('a', 'b') < 0, StrIComp('AbC', 'aBc'), StrLComp('abcd', 'abxx', 2), StrLIComp('ABx', 'aby', 2));
  WriteLn(StrScan(b, 'o'), '|', StrRScan(b, 'o'), '|', StrPos(b, 'wor')); WriteLn(StrUpper(b), StrLower(b)); p := StrNew('copy'); WriteLn(p); StrDispose(p); p := StrAlloc(10); StrCopy(p, 'x'); WriteLn(StrEnd(p) - p); StrDispose(p);
  WriteLn(StrLCopy(b, 'abcdef', 3), StrECopy(b, 'xyz') - PChar(@b)); s := StrPas(b); WriteLn(s); StrPCopy(b, ''); WriteLn(StrLen(b));
end.
