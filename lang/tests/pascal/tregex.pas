program tregex;
{ TRegEx, TMatch, TPerlRegEx }
uses System.SysUtils, System.Classes, System.RegularExpressions, System.RegularExpressionsCore;
type
  TUp = class
    N: Integer;
    function Up(const M: TMatch): string;
  end;
function TUp.Up(const M: TMatch): string;
begin
  Inc(N);
  Result := '<' + IntToStr(N) + ':' + M.Value.ToUpper + '>';
end;
var
  R: TRegEx; M: TMatch; G: TGroup; U: TUp; S: string; P: TPerlRegEx; L: TStringList;
begin
  WriteLn(TRegEx.IsMatch('order 66', '\d+'), ' ', TRegEx.IsMatch('order', '\d+'), ' ', TRegEx.IsMatch('ABC', 'b', [roIgnoreCase]));
  R := TRegEx.Create('(?<key>\w+)\s*=\s*(?<value>[^;]*)');
  for M in R.Matches('a = 1; bb=two;c =') do
    WriteLn(M.Index, '+', M.Length, ' [', M.Value, '] ', M.Groups['key'].Value, ' -> ', M.Groups['value'].Value, ' ', M.Groups.Count, ' ', M.Groups[1].Index);
  M := TRegEx.Match('12/31/2026', '(\d+)/(\d+)/(\d+)(x)?');
  for G in M.Groups do Write(G.Value, ':', G.Index, ':', G.Length, ':', G.Success, ' ');
  WriteLn;
  WriteLn(M.Result('$3-$1-$2 ${2} \1 $& $$ $x'));
  WriteLn(TRegEx.Replace('John Smith, Ada Lovelace', '(\w+) (\w+)', '$2 $1'));
  WriteLn(TRegEx.Replace('hello big world', '(\w+) (\w+)', '\U1 \F2 \I0'));
  U := TUp.Create;
  WriteLn(TRegEx.Replace('one two three', '\w+', U.Up));
  R := TRegEx.Create('o');
  WriteLn(R.Replace('foo boo', '0', 3), ' ', R.Replace('foo boo', U.Up, 1));
  U.Free;
  for S in TRegEx.Split('a, b;c ,d', '\s*[,;]\s*') do Write('[', S, ']');
  for S in TRegEx.Split('1+2-3', '([+-])') do Write('(', S, ')');
  for S in TRegEx.Create(',').Split('a,b,c,d', 2) do Write('{', S, '}');
  WriteLn;
  WriteLn(TRegEx.Escape('1+1=2? [x]'), ' ', TRegEx.IsMatch('1+1=2? [x]', '^' + TRegEx.Escape('1+1=2? [x]') + '$'), ' ', TRegEx.Escape('*.p?s', True));
  M := TRegEx.Match('b', 'a*'); WriteLn(M.Success, ' ', M.Index, ' ', M.Length, ' [', M.Value, ']');
  WriteLn(TRegEx.Matches('baac', 'a*', []).Count, ' ', TRegEx.Matches('baac', 'a*').Count);
  M := TRegEx.Create('\d+').Match('a1 b22 c333', 4); WriteLn(M.Value); M := M.NextMatch; WriteLn(M.Value); M := M.NextMatch; WriteLn(M.Success);
  M := TRegEx.Create('\d+').Match('a12345', 1, 4); WriteLn(M.Value);
  WriteLn(TRegEx.Replace('éΩж', '\p{L}', '$0.'), ' ', TRegEx.Match('straße ÄÖ', 'äö', [roIgnoreCase]).Value);
  try R := TRegEx.Create('(a'); except on E: ERegularExpressionError do WriteLn(E.Message); end;
  try WriteLn(M.Groups['no'].Value); except on E: ERegularExpressionError do WriteLn(E.Message); end;
  try WriteLn(M.Groups[5].Value); except on E: ERegularExpressionError do WriteLn(E.Message); end;
  P := TPerlRegEx.Create; L := TStringList.Create;
  P.RegEx := '(\w)(\d)'; P.Subject := 'a1 b2 c3'; P.Replacement := '\2\1';
  if P.Match then repeat Write(P.MatchedText, '@', P.MatchedOffset, ' ', P.Groups[1], ' '); until not P.MatchAgain;
  WriteLn(P.ReplaceAll, ' ', P.Subject);
  P.RegEx := ' '; P.Split(L, 0); WriteLn(L.CommaText);
  P.Match; WriteLn('[', P.SubjectLeft, '][', P.SubjectRight, ']'); P.Replacement := '_'; P.Replace; P.MatchAgain; P.Replace; WriteLn(P.Subject);
  P.Free; L.Free;
end.
