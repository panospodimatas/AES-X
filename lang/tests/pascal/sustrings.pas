program sustrings;
{ SysUtils' string helper: S.Split, S.IndexOf, string.Join ... (indexes from 0) }
{$IFDEF FPC}{$MODESWITCH TYPEHELPERS}{$ENDIF}
uses SysUtils;

procedure Show(const Title: string; const A: TStringArray);
var
  I: Integer;
  S: string;
begin
  S := '';
  for I := 0 to High(A) do
    S := S + '[' + A[I] + ']';
  WriteLn(Title, ' ', Length(A), ' ', S);
end;

var
  S, T: string;
  A: TStringArray;
  M: SizeInt;
  C: TCharArray;
begin
  S := 'Hello, World';
  WriteLn(S.Length, ' ', S.Chars[0], S.Chars[7]);
  WriteLn(S.IndexOf('o'), ' ', S.IndexOf('o', 5), ' ', S.IndexOf('World'), ' ', S.IndexOf('xyz'), ' ', S.IndexOf('o', 5, 3));
  WriteLn(S.LastIndexOf('o'), ' ', S.LastIndexOf('o', 7), ' ', S.LastIndexOf('l'), ' ', S.LastIndexOf('lo'));
  WriteLn(S.IndexOfAny([',', 'W']), ' ', S.LastIndexOfAny(['l', 'H']), ' ', S.IndexOfAny(['World', 'll'], 0, 12, M), ' ', M);
  WriteLn(S.Contains('lo, W'), ' ', S.Contains(''), ' ', S.StartsWith('hello'), ' ', S.StartsWith('hello', True), ' ',
    S.EndsWith('World'), ' ', S.EndsWith('WORLD', True));
  WriteLn(S.ToUpper, ' ', S.ToLower, ' ', S.Substring(7), ' ', S.Substring(0, 5), ' ', S.Insert(5, '!'));
  WriteLn(S.Remove(5), '|', S.Remove(5, 2), '|', S.Replace('l', 'L'), '|', S.Replace('World', 'There'));
  WriteLn('[', '  x y  '.Trim, '][', '  x y  '.TrimLeft, '][', '  x y  '.TrimRight, '][', 'xxhixx'.Trim(['x']), ']');
  WriteLn('[', 'ab'.PadLeft(5), '][', 'ab'.PadRight(5, '.'), '][', 'abcdef'.PadLeft(3), ']');
  WriteLn('it''s'.QuotedString, ' ', '''it''''s'''.DeQuotedString, ' ', 'abc'.QuotedString('"'));
  WriteLn(S.CountChar('l'), ' ', S.IsEmpty, ' ', ''.IsEmpty, ' ', string.IsNullOrEmpty(''), ' ',
    string.IsNullOrWhiteSpace('  '), ' ', string.Empty = '');
  WriteLn(string.Join(', ', ['a', 'b', 'c']), ' ', string.Join('-', ['a', 'b', 'c', 'd'], 1, 2));
  WriteLn(string.Compare('a', 'b') < 0, ' ', string.Compare('A', 'a', True), ' ', string.CompareOrdinal('b', 'a') > 0, ' ',
    'abc'.CompareTo('abc'), ' ', 'abc'.Equals('abc'), ' ', string.Equals('x', 'y'));
  WriteLn(string.Create('*', 4), ' ', '42'.ToInteger + 1, ' ', '-7'.ToInt64, ' ', 'True'.ToBoolean, ' ',
    string.Parse(12), ' ', string.Parse(True));
  WriteLn(S.LastDelimiter(', '), ' ', S.IsDelimiter(',', 5), ' ', 'a{b}c'.Format([]), ' ', 'x=%d'.Format([5]));
  Show('split1', 'a,b,,c'.Split([',']));
  Show('split2', 'a,b,,c'.Split([','], TStringSplitOptions.ExcludeEmpty));
  Show('split3', 'a,b,'.Split([',']));
  Show('split4', 'a,b,'.Split([','], TStringSplitOptions.ExcludeLastEmpty));
  Show('split5', ''.Split([',']));
  Show('split6', 'a;b,c d'.Split([';', ',', ' ']));
  Show('split7', 'a,b,c,d'.Split([','], 2));
  Show('split8', 'one--two--three'.Split(['--']));
  Show('split9', 'a,"b,c",d'.Split([','], '"'));
  Show('split10', 'x(1,2),y'.Split([','], '(', ')'));
  Show('split11', ',a,'.Split([',']));
  T := 'a b';
  A := T.Split([' ']);
  WriteLn(Length(A), ' ', A[1]);
  C := 'abc'.ToCharArray;
  WriteLn(Length(C), ' ', C[2]);
  WriteLn('abcabc'.IndexOfUnQuoted('c', '"', '"'), ' ', '"c"abc'.IndexOfUnQuoted('c', '"', '"'));
  WriteLn(S.GetHashCode = S.GetHashCode, ' ', 'abc'.TrimEnd(['c']), ' ', 'abc'.TrimStart(['a']));
end.
