program regex2;

{ Free Pascal's regexpr unit: TRegExpr's methods and properties -- Exec, ExecPos, ExecNext, InputString,
  Replace with and without $0..$9 and braced substitution, Substitute, Split, modifiers through ModifierStr and
  the Modifier* properties, separators -- the stand-alone functions, and the errors (ERegExpr, its message,
  ErrorCode and CompilerErrorPos, LastError) }

uses
  SysUtils, Classes, regexpr;

type
  TUpper = class
    Count: Integer;
    function Repl(ARegExpr: TRegExpr): string;
  end;

function TUpper.Repl(ARegExpr: TRegExpr): string;
begin
  Inc(Count);
  Result := '<' + UpperCase(ARegExpr.Match[1]) + IntToStr(Count) + '>';
end;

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

{ the line break Replace makes of \n (UseOsLineEndOnReplace): sLineBreak, CR LF on Windows, LF elsewhere -- shown as
  <EOL>, so the output is every system's (the inputs here have no CR or LF of their own) }
function EolVis(const S: string): string;
begin
  Result := Vis(StringReplace(S, sLineBreak, '<EOL>', [rfReplaceAll]));
end;

procedure ShowList(const What: string; L: TStrings);
var
  I: Integer;
begin
  Write(What, ' ', L.Count, ':');
  for I := 0 to L.Count - 1 do
    Write(' "', Vis(L[I]), '"');
  WriteLn;
end;

procedure ShowError(E: Exception; R: TRegExpr);
begin
  Write(E.ClassName, ': ', E.Message);
  if E is ERegExpr then
    Write(' | code ', ERegExpr(E).ErrorCode, ' pos ', ERegExpr(E).CompilerErrorPos);
  if R <> nil then
  begin
    Write(' | LastError ', R.LastError);
    Write(' then ', R.LastError, ' CompilerErrorPos ', R.CompilerErrorPos);
  end;
  WriteLn;
end;

procedure BadExpr(const Re: string);
var
  R: TRegExpr;
begin
  R := TRegExpr.Create;
  try
    Write('"', Vis(Re), '": ');
    try
      R.Expression := Re;
      R.Exec('abc');
      WriteLn('compiled');
    except
      on E: Exception do
        ShowError(E, R);
    end;
  finally
    R.Free;
  end;
end;

procedure Rep(const Re, S, T: string; Subst: Boolean);
var
  R: TRegExpr;
begin
  R := TRegExpr.Create(Re);
  try
    WriteLn(Vis(Re), ' | ', Vis(S), ' | ', Vis(T), ' | ', Subst, ' => "', EolVis(R.Replace(S, T, Subst)), '"');
  finally
    R.Free;
  end;
end;

const
  Subs: array[0..12] of string = ('(a(b)c)(d)', 'x(a|b)y', '(a', 'a)', '[a', '(?:a)(b)', '(?:a(b))', 'a\(b\)(c)',
    '[(]a(b)', '(?x)(a#)'#10'(b)', '#(a)', '([)])', '');

var
  R: TRegExpr;
  N: Integer;
  L: TStringList;
  U: TUpper;
  I: Integer;
  S: string;

begin
  WriteLn('-- version and defaults');
  WriteLn(TRegExpr.VersionMajor, '.', TRegExpr.VersionMinor);
  R := TRegExpr.Create;
  WriteLn('ModifierStr ', R.ModifierStr, ' I', R.ModifierI, ' R', R.ModifierR, ' S', R.ModifierS, ' G',
    R.ModifierG, ' M', R.ModifierM, ' X', R.ModifierX);
  WriteLn('SpaceChars "', Vis(R.SpaceChars), '" WordChars "', R.WordChars, '"');
  WriteLn('LineSeparators "', Vis(R.LineSeparators), '" LinePairedSeparator "', Vis(R.LinePairedSeparator), '"');
  WriteLn('UseOsLineEndOnReplace ', R.UseOsLineEndOnReplace, ' SlowChecksSizeMax ', R.SlowChecksSizeMax,
    ' EmptyInputRaisesError ', R.EmptyInputRaisesError);
  WriteLn('SubExprMatchCount before any Exec ', R.SubExprMatchCount, ' MatchPos[0] ', R.MatchPos[0]);
  WriteLn('ErrorMsg ', R.ErrorMsg(0), ' / ', R.ErrorMsg(103), ' / ', R.ErrorMsg(1007), ' / ', R.ErrorMsg(9999));

  WriteLn('-- modifiers');
  R.ModifierStr := 'i-s';
  WriteLn(R.ModifierStr);
  R.ModifierStr := 'mx';
  WriteLn(R.ModifierStr);
  R.ModifierI := False;
  R.ModifierG := False;
  WriteLn(R.ModifierStr);
  R.ModifierStr := 'IRSGMX';
  WriteLn(R.ModifierStr);
  R.ModifierStr := '-irsgmx';
  WriteLn(R.ModifierStr);
  R.ModifierStr := '';
  WriteLn(R.ModifierStr);
  try
    R.ModifierStr := 'iz';
  except
    on E: Exception do
      ShowError(E, R);
  end;
  WriteLn('after bad ModifierStr: ', R.ModifierStr);
  R.Free;

  WriteLn('-- Exec, ExecPos, ExecNext, InputString');
  R := TRegExpr.Create('(\d)(\d)?');
  R.InputString := 'a1b22c333';
  WriteLn('Exec ', R.Exec, ' ', R.MatchPos[0], ' ', R.MatchLen[0], ' ', R.Match[0], ' count ', R.SubExprMatchCount,
    ' [2] ', R.MatchPos[2], ' ', R.MatchLen[2], ' "', R.Match[2], '"');
  WriteLn('Exec(4) ', R.Exec(4), ' ', R.MatchPos[0], ' ', R.Match[0]);
  WriteLn('ExecPos(5) ', R.ExecPos(5), ' ', R.MatchPos[0], ' ', R.Match[0], ' ', R.Match[1], ' ', R.Match[2]);
  WriteLn('ExecPos ', R.ExecPos, ' ', R.MatchPos[0]);
  WriteLn('ExecPos(2, True) ', R.ExecPos(2, True), ' ', R.MatchPos[0]);
  WriteLn('ExecPos(3, True) ', R.ExecPos(3, True), ' ', R.MatchPos[0], ' count ', R.SubExprMatchCount);
  WriteLn('ExecPos(7, False, True) ', R.ExecPos(7, False, True), ' ', R.MatchPos[0], ' ', R.Match[0]);
  WriteLn('ExecPos(5, False, True) ', R.ExecPos(5, False, True), ' ', R.MatchPos[0], ' ', R.Match[0]);
  WriteLn('ExecPos(10) ', R.ExecPos(10), ' ExecPos(11) ', R.ExecPos(11));
  WriteLn('Match[7] "', R.Match[7], '" MatchPos[7] ', R.MatchPos[7], ' MatchLen[7] ', R.MatchLen[7]);
  if R.Exec('x9y88') then
    repeat
      WriteLn('  loop ', R.MatchPos[0], ' ', R.MatchLen[0], ' ', R.Match[0], ' ', R.MatchPos[1], ' ', R.MatchPos[2]);
    until not R.ExecNext;
  WriteLn('after the loop ', R.MatchPos[0], ' ', R.SubExprMatchCount);
  R.Exec('x9');
  R.InputString := 'z7';
  WriteLn('InputString clears: ', R.MatchPos[0], ' ', R.InputString, ' then Exec ', R.Exec, ' ', R.Match[0]);
  WriteLn('Exec('''') ', R.Exec(''), ' ', R.SubExprMatchCount);
  R.Expression := 'a*';
  WriteLn('a* on '''' ', R.Exec(''), ' on b ', R.Exec('b'), ' ', R.MatchPos[0], ' ', R.MatchLen[0]);
  try
    R.ExecNext;
    WriteLn('ExecNext ', R.MatchPos[0]);
    R.ExecNext;
    WriteLn('ExecNext ', R.MatchPos[0]);
    R.ExecNext;
  except
    on E: Exception do
      ShowError(E, R);
  end;
  try
    R.Exec('abc');
    R.ExecPos(0);
  except
    on E: Exception do
      ShowError(E, R);
  end;
  R.EmptyInputRaisesError := True;
  try
    R.Exec('');
  except
    on E: Exception do
      ShowError(E, R);
  end;
  R.Free;

  R := TRegExpr.Create;
  try
    R.Exec('abc');
  except
    on E: Exception do
      ShowError(E, R);
  end;
  R.Expression := '(';
  try
    R.Compile;
  except
    on E: Exception do
      ShowError(E, R);
  end;
  R.Expression := 'b(c)';
  R.Compile;
  WriteLn('Compile ok, LastError ', R.LastError, ' Exec ', R.Exec('abc'), ' ', R.Match[1]);
  R.Free;

  WriteLn('-- 89 groups');
  S := '';
  for I := 1 to 89 do
    S := S + '(.)';
  R := TRegExpr.Create(S);
  S := '';
  for I := 1 to 90 do
    S := S + Chr(Ord('0') + I mod 10);
  WriteLn(R.Exec(S), ' ', R.SubExprMatchCount, ' ', R.Match[1], R.Match[10], R.Match[89], ' ', R.MatchPos[89]);
  R.Free;
  S := '';
  for I := 1 to 90 do
    S := S + '(a)';
  BadExpr(S);
  S := '';
  for I := 1 to 89 do
    S := S + '(?:a)';
  BadExpr(S + '(a)');

  WriteLn('-- compile errors');
  BadExpr('(');
  BadExpr('(a');
  BadExpr('a)');
  BadExpr('[a');
  BadExpr('[');
  BadExpr('*a');
  BadExpr('a|*');
  BadExpr('+');
  BadExpr('a**');
  BadExpr('a*?+');
  BadExpr('a???');
  BadExpr('a{2}{3}');
  BadExpr('a{x}');
  BadExpr('x{');
  BadExpr('a{2');
  BadExpr('a{2,x}');
  BadExpr('a{,2}');
  BadExpr('a{3,2}');
  BadExpr('a{123456789}');
  BadExpr('a{1,123456789}');
  BadExpr('\');
  BadExpr('ab\');
  BadExpr('[\');
  BadExpr('[z-a]');
  BadExpr('[a-\d]');
  BadExpr('[a-\x40]');
  BadExpr('\xZZ');
  BadExpr('\x4');
  BadExpr('\x4G');
  BadExpr('\x');
  BadExpr('\x{123}');
  BadExpr('\x{12');
  BadExpr('\x{1G}');
  BadExpr('\c1');
  BadExpr('\c');
  BadExpr('(?#abc');
  BadExpr('(?z)');
  BadExpr('(?i');
  BadExpr('(?i:abc)');
  BadExpr('(?=a)');
  BadExpr('(a*)*');
  BadExpr('(a|)+');
  BadExpr('(a?){2}');
  BadExpr('^*');
  BadExpr('\b+');
  BadExpr('(?:a');
  BadExpr('a(b(c)');
  BadExpr('a b *');

  WriteLn('-- separators');
  R := TRegExpr.Create('^\w');
  R.ModifierM := True;
  R.LineSeparators := #10;
  if R.Exec('a'#13'b'#10'c'#13#10'd') then
    repeat
      Write(' ', R.MatchPos[0]);
    until not R.ExecNext;
  WriteLn;
  R.LinePairedSeparator := '';
  WriteLn('pair "', R.LinePairedSeparator, '"');
  if R.Exec('a'#13'b'#10'c'#13#10'd') then
    repeat
      Write(' ', R.MatchPos[0]);
    until not R.ExecNext;
  WriteLn;
  R.LineSeparators := '';
  if R.Exec('a'#13'b'#10'c'#13#10'd') then
    repeat
      Write(' ', R.MatchPos[0]);
    until not R.ExecNext;
  WriteLn;
  try
    R.LinePairedSeparator := 'aa';
  except
    on E: Exception do
      ShowError(E, R);
  end;
  try
    R.LinePairedSeparator := 'abc';
  except
    on E: Exception do
      ShowError(E, R);
  end;
  R.LinePairedSeparator := #10#13;
  WriteLn('pair "', Vis(R.LinePairedSeparator), '"');
  R.Free;
  R := TRegExpr.Create;
  R.WordChars := R.WordChars + '-';
  R.Expression := '\w+';
  WriteLn(R.Exec('  foo-bar baz'), ' ', R.Match[0]);
  R.SpaceChars := ' ';
  R.Expression := '\s+';
  WriteLn(R.Exec('a'#9'b  c'), ' ', R.MatchPos[0], ' ', R.MatchLen[0]);
  R.Free;

  WriteLn('-- Replace');
  Rep('abc', 'abc xabcx', 'X', False);
  Rep('(\w+)@(\w+)\.com', 'joe@ex.com, ann@b.com', '$2 at $1 [$0] [$&] [${&}] ${1}x', True);
  Rep('(\w+)@(\w+)\.com', 'joe@ex.com', '$2 at $1', False);
  Rep('(\w+)@(\w+)\.com', 'joe@ex.com', '$12 ${12} $3 $ $a ${ ${1 ${x} \$1 \\', True);
  Rep('(a)(b)?', 'ab a', '[$1|$2]', True);
  Rep('(\w)(\w*)', 'hello world', '\u$1$2 \U$1$2\E \l$1 \L$2', True);
  Rep('(\w+)', 'Hello World', '\L$1-\U$1-\uabc-\Uab-\lXY', True);
  Rep('(\w+)', 'ab', '\u\l$1 \U\t$1', True);
  Rep('(\w+)', 'ab', 'a\tb\nc\rd\fe\ag\eh', True);
  Rep('x*', 'abc', '-', False);
  Rep('a*', 'baaac', 'X', False);
  Rep('\b', 'ab cd', '|', False);
  Rep('\s+', '  a  b  ', ' ', False);
  Rep('(\d+)', 'a1b22', '<$1$1>', True);
  Rep('é', 'café é', 'e', False);
  Rep('(.)', 'ab', '$1$', True);
  Rep('(.)', 'ab', '\', True);
  U := TUpper.Create;
  R := TRegExpr.Create('(\w)\w*');
  WriteLn('ReplaceEx "', R.ReplaceEx('one two three', U.Repl), '"');
  WriteLn('Replace(func) "', R.Replace('four five', U.Repl), '"');
  WriteLn('Substitute "', R.Substitute('[$0/$1]'), '" after Exec ', R.Exec('xyz'), ' "', R.Substitute('[$0/$1]'),
    '"');
  R.Free;
  U.Free;

  WriteLn('-- stand-alone functions');
  WriteLn(ExecRegExpr('^\d+$', '123'), ' ', ExecRegExpr('^\d+$', '12a'), ' ', ExecRegExpr('a*', ''), ' ',
    ExecRegExpr('(?i)ABC', 'xabcx'));
  WriteLn('"', ReplaceRegExpr('a+', 'caaandy aa', 'A'), '"');
  WriteLn('"', ReplaceRegExpr('(a+)', 'caaandy', '<$1>'), '"');
  WriteLn('"', ReplaceRegExpr('(a+)', 'caaandy', '<$1>', True), '"');
  WriteLn('"', ReplaceRegExpr('(A+)', 'caaandy', '<$1>', [rroModifierI, rroUseSubstitution]), '"');
  WriteLn('"', ReplaceRegExpr('(a+)', 'caaandy', '<$1>', [rroModifierG, rroUseSubstitution]), '"');
  WriteLn('"', ReplaceRegExpr('(a+)', 'caaandy', '<$1>', [rroUseSubstitution]), '"');
  WriteLn('"', ReplaceRegExpr('<.+>', '<a><b>', '()', []), '"');
  WriteLn('"', ReplaceRegExpr('a.b', 'a'#10'b axb', '-', [rroModifierG]), '"');
  WriteLn('"', ReplaceRegExpr('a.b', 'a'#10'b axb', '-', [rroModifierG, rroModifierS]), '"');
  WriteLn('"', Vis(ReplaceRegExpr(',', 'a,b', '\n', [rroUseSubstitution])), '"');
  WriteLn('"', EolVis(ReplaceRegExpr(',', 'a,b', '\n', [rroUseSubstitution, rroUseOsLineEnd])), '"');
  WriteLn('"', Vis(ReplaceRegExpr('^', 'a'#10'b', '> ', [rroModifierM, rroModifierG])), '"');
  WriteLn('"', ReplaceRegExpr('a b', 'ab a b', '-', [rroModifierX, rroModifierG]), '"');
  WriteLn('"', QuoteRegExprMetaChars('abc$cd.(x)[y]{z}|\^*+?-/'), '"');
  WriteLn('"', QuoteRegExprMetaChars(''), '" "', QuoteRegExprMetaChars('plain'), '"');
  WriteLn(ExecRegExpr(QuoteRegExprMetaChars('1+1=2?'), 'is 1+1=2?'));

  WriteLn('-- Split');
  L := TStringList.Create;
  R := TRegExpr.Create(',');
  R.Split('a,b,,c', L);
  ShowList('split ,', L);
  R.Split('x,y', L);
  ShowList('split again (adds)', L);
  R.Free;
  SplitRegExpr('\s*;\s*', 'a ; b;c ;', L);
  ShowList('SplitRegExpr', L);
  SplitRegExpr('x*', 'abc', L);
  SplitRegExpr('x*', 'abc', L);
  ShowList('SplitRegExpr x*', L);
  SplitRegExpr(',', 'no commas', L);
  ShowList('no match', L);
  SplitRegExpr(',', '', L);
  ShowList('empty', L);
  SplitRegExpr('(\d)', 'a1b2c', L);
  ShowList('groups', L);

  WriteLn('-- RegExprSubExpressions');
  for N := 0 to High(Subs) do
  begin
    S := Subs[N];
    I := RegExprSubExpressions(S, L);
    Write(Vis(S), ' => ', I, ':');
    for I := 0 to L.Count - 1 do
      Write(' "', Vis(L[I]), '" ', PtrInt(L.Objects[I]) and $FFFF, '/', (PtrInt(L.Objects[I]) shr 16) and $FFFF);
    WriteLn;
  end;
  I := RegExprSubExpressions('#(a)', L, True);
  WriteLn('#(a) extended => ', I, ' ', L.Count);
  L.Free;
end.
