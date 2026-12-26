program regex3;

{ Free Pascal's regexpr unit: how TRegExpr backtracks -- nested and counted loops, what groups hold after a
  loop, lazy loops inside greedy ones, back references into loops, the loop stack's limit, long inputs,
  case-insensitive classes, the extended syntax, CR LF in multi-line mode }

uses
  SysUtils, Classes, regexpr;

function Vis(const S: string): string;
var
  I: Integer;
begin
  Result := '';
  for I := 1 to Length(S) do
    if (S[I] < ' ') or (S[I] >= #127) then
      Result := Result + '\x' + IntToHex(Ord(S[I]), 2)
    else
      Result := Result + S[I];
end;

procedure Show(const Re, S: string; const Mods: string = '');
var
  R: TRegExpr;
  I, N: Integer;
begin
  R := TRegExpr.Create;
  try
    Write(Vis(Re));
    if Mods <> '' then
      Write(' (', Mods, ')');
    Write(' ~ "', Vis(S), '":');
    try
      if Mods <> '' then
        R.ModifierStr := Mods;
      R.Expression := Re;
      N := 0;
      if R.Exec(S) then
        repeat
          Write(' [', R.MatchPos[0], ',', R.MatchLen[0], ' "', Vis(R.Match[0]), '"');
          for I := 1 to R.SubExprMatchCount do
            Write(' ', I, '=', R.MatchPos[I], ',', R.MatchLen[I], ',"', Vis(R.Match[I]), '"');
          Write(']');
          Inc(N);
        until (N > 40) or not R.ExecNext
      else
        Write(' none');
      WriteLn;
    except
      on E: Exception do
        WriteLn(' ', E.ClassName, ': ', E.Message);
    end;
  finally
    R.Free;
  end;
end;

var
  I: Integer;
  Long: string;
  R: TRegExpr;

begin
  WriteLn('-- counted loops');
  Show('(?:a|ab){2}c', 'aabc abac ababc');
  Show('(a|ab){2,3}c', 'aababc');
  Show('(?:(a)|b){3}', 'abab');
  Show('((a)|(b))+', 'abba');
  Show('(a(b)?)+', 'abaab');
  Show('(?:(\d)(\w))+', '1a2b3c');
  Show('((ab){1,2}c){2}', 'abcababc');
  Show('((ab){1,2}?c){2}', 'abcababc');
  Show('(?:x(ab)*?y){2,}', 'xyxababyxaby');
  Show('(a|b)*?b', 'aab');
  Show('(?:a(?:b(?:c)+?)+)+', 'abcbccabc');
  Show('(\w+?)(\d+)', 'abc123');
  Show('(\w+)(\d+)', 'abc123');
  Show('(a+)+b', 'aaab aaa');
  Show('(\w)(\w)?\2', 'abb aa');
  Show('(?:(\w)\1)+', 'aabbcd');
  Show('(\w)*\1', 'abcc');
  Show('(\d{1,2}?)(\d+)', '12345');
  Show('(?:ab|a)(?:bc|c)', 'abc');
  Show('(a{1,2}){2}', 'aaaaa');
  Show('(?:a{2}){2,3}?', 'aaaaaaa');
  Show('((a)\2){2}', 'aaaa');
  Show('(.)(?:x\1)+', 'axaxa bxbxc');
  Long := 'a';
  for I := 1 to 11 do
  begin
    Long := '(' + Long + '){1,2}';
    if I >= 9 then
      Show(Long, 'aaa');
  end;

  WriteLn('-- case-insensitive');
  Show('[^a-c]+', 'AbCxyZ', 'i');
  Show('[a-c]+', 'xAbCx', 'i');
  Show('[A-z]+', '[a_Z]', 'i');
  Show('[_-z]+', 'a_z', 'i');
  Show('[x-Z]', 'x', 'i');
  Show('(?i)[^\W]+', 'Ab_1-z');
  Show('\w+(?i)ABC(?-i)D', 'xxabcD xxabcd');
  Show('(?i)(ab)\1', 'abAB ABab');
  Show('(?i)A{2,}', 'aAAa');
  Show('(?i)a+?b', 'AaAB');

  WriteLn('-- extended syntax');
  Show('a # one'#10'b # two'#13#10'c', 'abc', 'x');
  Show('(?x) \d+ - \d+ ', '12-34');
  Show('[ #]+', 'a #b', 'x');
  Show('a\#b', 'a#b', 'x');
  Show('a b+', 'abb a b', 'x');
  Show('(?x: a b)', 'ab');
  Show('(?x)a b(?-x) c', 'ab c');

  WriteLn('-- multi-line, CR LF');
  Show('^.*$', 'one'#13#10'two'#10#13'three'#13, 'm-s');
  Show('$', 'a'#13#10, 'm');
  Show('^', #13#10'a'#13#10, 'm');
  Show('.', #13#10'x', '-s');
  Show('\v+', #13#10#11#12);
  Show('(?m)$', 'a'#10'b');
  Show('(?m)a$', 'a'#10'a');
  Show('$\n^', 'a'#10'b', 'm');

  WriteLn('-- long inputs');
  Long := StringOfChar('a', 10000) + 'b';
  R := TRegExpr.Create('(?:a|b)*b');
  WriteLn(R.Exec(Long), ' ', R.MatchPos[0], ' ', R.MatchLen[0]);
  R.Expression := '(a)+b';
  WriteLn(R.Exec(Long), ' ', R.MatchLen[0], ' ', R.MatchPos[1]);
  R.Expression := '(?:a{1,3}?)+?b';
  WriteLn(R.Exec(Long), ' ', R.MatchLen[0]);
  R.Expression := '\w+?b';
  WriteLn(R.Exec(Long), ' ', R.MatchLen[0]);
  R.Expression := '(?:aa)*';
  WriteLn(R.Exec(Long), ' ', R.MatchLen[0]);
  R.Expression := 'a*c|b';
  WriteLn(R.Exec(Long), ' ', R.MatchPos[0]);
  Long := '';
  for I := 1 to 2000 do
    Long := Long + 'word' + IntToStr(I) + ' ';
  R.Expression := '(\w+\s?)+$';
  WriteLn(R.Exec(Long), ' ', R.MatchLen[0], ' ', R.Match[1]);
  R.Expression := '\d+';
  I := 0;
  if R.Exec(Long) then
    repeat
      Inc(I);
    until not R.ExecNext;
  WriteLn(I, ' numbers, last at ', R.MatchPos[0]);
  WriteLn(Length(R.Replace(Long, '#', False)), ' ', Copy(R.Replace(Long, '<$0>', True), 1, 40));
  R.Free;
end.
