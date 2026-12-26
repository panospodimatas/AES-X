program regex1;

{ Free Pascal's regexpr unit: every construct of TRegExpr's syntax, each expression run over its input with an
  Exec/ExecNext loop that prints MatchPos, MatchLen and Match[] of the whole match and of every group }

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

begin
  WriteLn('-- literals and escapes');
  Show('abc', 'xxabcxxabcab');
  Show('a\tb', 'a'#9'b ab');
  Show('\x41\x{42}\x{043}', 'zABCD');
  Show('\n', 'a'#10'b'#10);
  Show('\r\n', 'a'#13#10'b');
  Show('\e\f\a', #27#12#7);
  Show('\cA\cz', #1#26);
  Show('\\\.\*\+\?\(\)\[\]\{\}\|\^\$', '\.*+?()[]{}|^$');
  Show('a.c\.', 'abc. a.c. axc.');
  Show('{', 'a{b');
  Show('x{abc', 'x{abc');
  Show('a}b]', 'a}b]');
  Show('\q\%\-', 'q%-');

  WriteLn('-- dot and modifier s');
  Show('a.c', 'abc a'#10'c a'#13'c');
  Show('a.c', 'abc a'#10'c a'#13'c', '-s');
  Show('.+', 'ab'#13#10'cd', '-s');
  Show('(?-s).+', 'ab'#10'cd');
  Show('(?s).+', 'ab'#10'cd', '-s');

  WriteLn('-- classes');
  Show('[abc]+', 'xxbcaxa');
  Show('[^abc]+', 'abxyzc');
  Show('[a-z]+', 'ABC def GHi');
  Show('[0-9a-fA-F]+', 'zz09afAFgg');
  Show('[\d\s]+', 'ab1 2'#9'3cd');
  Show('[^\w]+', 'ab, cd!');
  Show('[\W\d]+', 'ab, 12cd');
  Show('[]a]+', 'x]a]x');
  Show('[a-]+', 'x-a-x');
  Show('[-a]+', 'x-a-x');
  Show('[\]]+', 'a]]b');
  Show('[a\-z]+', 'b-az');
  Show('[\x41-\x43]+', 'ABCD');
  Show('[\n\t]+', 'a'#10#9'b');
  Show('[.*+?]+', 'a.*+?b');
  Show('[\^a]+', 'b^a^b');
  Show('[a^]+', 'b^a^b');
  Show('[\w.-]+@[\w-]+\.\w+', 'mail joe.doe-x@ex-ample.com now');
  Show('[]-]+', '-]-');
  Show('[\s\S]', 'a');
  Show('[\h\v]+', 'a '#9#10#13'b');

  WriteLn('-- class escapes outside []');
  Show('\d+', 'ab123cd45');
  Show('\D+', 'ab123cd45');
  Show('\w+', 'hello, world_42!');
  Show('\W+', 'hello, world_42!');
  Show('\s+', 'a  b'#9#10'c');
  Show('\S+', 'a  b'#9#10'c');
  Show('\h+', 'a '#9'b'#10'c');
  Show('\v+', 'a '#9'b'#10#13'c');
  Show('\H\V', 'ab');

  WriteLn('-- anchors');
  Show('^ab', 'abab');
  Show('ab$', 'abab');
  Show('\Aab', 'abab');
  Show('ab\Z', 'abab');
  Show('^$', 'x');
  Show('\bfoo\b', 'foo foobar barfoo foo');
  Show('\Bo\B', 'foo boot');
  Show('\b', 'ab cd');
  Show('\B', 'ab cd');
  Show('o\z', 'oz o');
  Show('^\w+$', 'one'#10'two'#13#10'three', 'm');
  Show('^', 'a'#10'b'#13#10'c', 'm');
  Show('$', 'a'#10'b'#13#10'c', 'm');
  Show('(?m)^\w', 'a'#10'b'#13'c');
  Show('.$', 'ab'#10'cd', 'm');
  Show('^.+$', 'ab'#10'cd', 'm-s');

  WriteLn('-- groups and alternation');
  Show('(a)(b)?(c)', 'abc ac');
  Show('(1)?2(3)?', '123 12 23 2 7');
  Show('(?:ab)+(c)', 'ababc');
  Show('(a|b)+', 'xabbay');
  Show('((a)|b)+', 'ab');
  Show('cat|dog|bird', 'a dog, a cat, a bird');
  Show('a(b|c)d|e', 'acd e abd');
  Show('(a(b(c)))', 'abc');
  Show('()', 'ab');
  Show('(a|)b', 'ab b');
  Show('x(?:y|z)*', 'xyzzy x');
  Show('(\d+)-(\d+)', 'tel 555-1234 and 9-8');

  WriteLn('-- quantifiers');
  Show('a*', 'baaac');
  Show('a+', 'baaacaa');
  Show('ba?', 'ba b baa');
  Show('a{2}', 'aaaaa');
  Show('a{2,}', 'a aa aaaaa');
  Show('a{1,3}', 'aaaaa');
  Show('a{0}b', 'aab');
  Show('ab{0,1}c', 'ac abc abbc');
  Show('(ab)*', 'ababx');
  Show('(ab)+', 'xababab');
  Show('(ab)?c', 'abc c');
  Show('(ab){2}', 'abababab');
  Show('(ab){1,2}', 'ababab');
  Show('(a|bc){2,}', 'abcaxbcbc');
  Show('[ab]{2,3}', 'abbbaab');
  Show('\d{3}', '12345678');
  Show('x\d*y', 'xy x12y');
  Show('(\w+\s?)+$', 'one two three');

  WriteLn('-- lazy');
  Show('a*?', 'aaa');
  Show('a+?', 'aaa');
  Show('a??b', 'ab b');
  Show('a{2,3}?', 'aaaaaa');
  Show('<.+>', '<a><b>');
  Show('<.+?>', '<a><b>');
  Show('<.*?>', '<><a>');
  Show('(ab)*?c', 'ababc');
  Show('(ab)+?', 'ababab');
  Show('(ab){1,2}?', 'ababab');
  Show('(a|b)??b', 'ab');
  Show('".*?"', 'say "hi" and "bye"');
  Show('<.+>', '<a><b>', '-g');
  Show('(?g)<.+>', '<a><b>', '-g');
  Show('a+(?-g)a+', 'aaaa');

  WriteLn('-- back references');
  Show('(\w)\1', 'hello bookkeeper');
  Show('(a+)b\1', 'aabaa aaba');
  Show('(\w+) \1', 'the the cat cat dog');
  Show('(?i)(a)\1', 'aA Aa');
  Show('(a)\1', 'aA');
  Show('(x)?y\1', 'y xyx');
  Show('\2(a)(b)', 'ab');

  WriteLn('-- inline modifiers');
  Show('(?i)abc', 'ABC aBc');
  Show('a(?i)b(?-i)c', 'aBc aBC ABc');
  Show('(a(?i)b)c', 'aBc aBC');
  Show('a(?i)b|c', 'aB C');
  Show('(?i)[a-c]+', 'xAbCx');
  Show('(?i)[^a-c]+', 'AbCxyZ');
  Show('(?i)\w\d', 'A1');
  Show('abc', 'ABC', 'i');
  Show('(?-i)abc', 'ABC abc', 'i');
  Show('(?x) a b  c # comment', 'abc a b c');
  Show('a b', 'a bab', 'x');
  Show('(?x)a[ ]b', 'a b');
  Show('(?x)a\ b', 'a b');
  Show('(?)a', 'a');
  Show('(?#a comment)b', 'ab');
  Show('(?im-sx)a.', 'A'#10'Ab');
  Show('(?r)a', 'a');

  WriteLn('-- empty matches');
  Show('x*', 'abc');
  Show('x?', 'ab');
  Show('(?:x|)', 'ab');
  Show('a|', 'bab');
  Show('\d*', '12ab3');

  WriteLn('-- non-ASCII (UTF-8 bytes)');
  Show('.', 'é');
  Show('\w+', 'café crème');
  Show('[é]', 'é');
  Show('é+', 'aééb');
  Show('caf.', 'café');
  Show('caf..', 'café');
  Show('[^a-z]+', 'naïve');
  Show('\W', 'ñ');
  Show('Ж+', 'ЖЖ x Ж');
  Show('(?i)é', 'É');
  Show('\bé', ' é');
  Show('[α-ω]', 'β');
  Show('\x{e9}', 'é');
  Show('\xC3\xA9', 'é');
end.
