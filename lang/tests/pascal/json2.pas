program Json2;
{ Free Pascal's jsonparser and jsonscanner: GetJSON and TJSONParser on good and malformed text (the error
  classes, messages and positions), joStrict and the other options, comments, \u escapes and surrogate pairs,
  streams, the scanner's tokens, and jsonreader's TJSONEventReader }

uses
  SysUtils, Classes, fpjson, jsonscanner, jsonreader, jsonparser;

type
  TListener = class
    procedure Key(Sender: TObject; const AKey: TJSONStringType);
    procedure Str(Sender: TObject; const AValue: TJSONStringType);
    procedure Int(Sender: TObject; const AValue: Integer);
    procedure I64(Sender: TObject; const AValue: Int64);
    procedure QW(Sender: TObject; const AValue: QWord);
    procedure Flt(Sender: TObject; const AValue: TJSONFloat);
    procedure Num(Sender: TObject; const AValue: TJSONStringType);
    procedure Bool(Sender: TObject; const AValue: Boolean);
    procedure Nul(Sender: TObject);
    procedure SObj(Sender: TObject);
    procedure EObj(Sender: TObject);
    procedure SArr(Sender: TObject);
    procedure EArr(Sender: TObject);
  end;

procedure TListener.Key(Sender: TObject; const AKey: TJSONStringType);
begin
  WriteLn('  key ', AKey);
end;

procedure TListener.Str(Sender: TObject; const AValue: TJSONStringType);
begin
  WriteLn('  string ', AValue);
end;

procedure TListener.Int(Sender: TObject; const AValue: Integer);
begin
  WriteLn('  integer ', AValue);
end;

procedure TListener.I64(Sender: TObject; const AValue: Int64);
begin
  WriteLn('  int64 ', AValue);
end;

procedure TListener.QW(Sender: TObject; const AValue: QWord);
begin
  WriteLn('  qword ', AValue);
end;

procedure TListener.Flt(Sender: TObject; const AValue: TJSONFloat);
begin
  WriteLn('  float ', AValue:0:3);
end;

procedure TListener.Num(Sender: TObject; const AValue: TJSONStringType);
begin
  WriteLn('  number text ', AValue);
end;

procedure TListener.Bool(Sender: TObject; const AValue: Boolean);
begin
  WriteLn('  boolean ', AValue);
end;

procedure TListener.Nul(Sender: TObject);
begin
  WriteLn('  null');
end;

procedure TListener.SObj(Sender: TObject);
begin
  WriteLn('  {');
end;

procedure TListener.EObj(Sender: TObject);
begin
  WriteLn('  }');
end;

procedure TListener.SArr(Sender: TObject);
begin
  WriteLn('  [');
end;

procedure TListener.EArr(Sender: TObject);
begin
  WriteLn('  ]');
end;

function Hex(const S: RawByteString): string;
var
  I: Integer;
begin
  Result := '';
  for I := 1 to Length(S) do
    Result := Result + IntToHex(Ord(S[I]), 2);
end;

{ control characters made visible }
function Vis(const S: string): string;
var
  I: Integer;
begin
  Result := '';
  for I := 1 to Length(S) do
    if (S[I] < ' ') or (S[I] >= #128) then
      Result := Result + '#' + IntToStr(Ord(S[I]))
    else
      Result := Result + S[I];
end;

procedure Try1(const Title, S: string; Options: TJSONOptions);
var
  P: TJSONParser;
  D: TJSONData;
begin
  P := TJSONParser.Create(S, Options);
  try
    try
      D := P.Parse;
      if D = nil then
        WriteLn(Title, ': nil')
      else
        WriteLn(Title, ': ', D.ClassName, ' ', Vis(D.AsJSON));
      D.Free;
    except
      on E: Exception do
        WriteLn(Title, ': ', E.ClassName, ': ', Vis(E.Message));
    end;
  finally
    P.Free;
  end;
end;

procedure Both(const S: string);
begin
  Try1('[' + Vis(S) + ']', S, [joUTF8]);
  Try1('  strict', S, [joUTF8, joStrict]);
end;

procedure Tokens(const S: string; Options: TJSONOptions);
var
  Sc: TJSONScanner;
  T: TJSONToken;
begin
  WriteLn('tokens of [', Vis(S), ']:');
  Sc := TJSONScanner.Create(S, Options);
  try
    try
      repeat
        T := Sc.FetchToken;
        { (a comment's line breaks are sLineBreak's -- CR LF on Windows, LF elsewhere: shown as <EOL>) }
        if T = tkComment then
          WriteLn('  ', Ord(T), ' "', Vis(StringReplace(Sc.CurTokenString, sLineBreak, '<EOL>', [rfReplaceAll])), '" row ',
            Sc.CurRow, ' col ', Sc.CurColumn, ' line "', Vis(Sc.CurLine), '"')
        else
        WriteLn('  ', Ord(T), ' "', Vis(Sc.CurTokenString), '" row ', Sc.CurRow, ' col ', Sc.CurColumn, ' line "', Vis(Sc.CurLine), '"');
      until T = tkEOF;
    except
      on E: Exception do
        WriteLn('  ', E.ClassName, ': ', Vis(E.Message));
    end;
  finally
    Sc.Free;
  end;
end;

procedure StrHex(const S: string);
var
  D: TJSONData;
  H: string;
begin
  try
    D := GetJSON(S);
    if D is TJSONObject then
      H := 'name ' + Hex(TJSONObject(D).Names[0])
    else
      H := Hex(D.AsString);
    WriteLn(Vis(S), ' -> ', H);
    D.Free;
  except
    on E: Exception do
      WriteLn(Vis(S), ' -> ', E.ClassName, ': ', Vis(E.Message));
  end;
end;

var
  D: TJSONData;
  P: TJSONParser;
  SS: TStringStream;
  MS: TMemoryStream;
  L: TListener;
  R: TJSONEventReader;
  Sc: TJSONScanner;
  I: Integer;
  S: string;
  Old: TJSONStringParserHandler;
  OldS: TJSONParserHandler;

const
  Inputs: array[0..47] of string = (
    '', '   ', '[1,', '[1,]', '[1,2,]', '{"a":1,}', '{"a" 1}', '{1:2}', '[1 2]', '"abc', '[1]x', '[1] x', '[1]]', ']', '}',
    ',', 'tru', 'TRUE', 'Null', 'truex', 'nullnull', '''single''', '{a:1}', '{"a":b}', '01', '-01', '.5', '1.', '1.e5', '1e',
    '1e+', '-', '-x', '1x', '1:', '{"a":1,"a":2}', '"\q"', '"\u12G4"', '"a'#9'b"', '"a'#1'b"', '[1,'#10'  2,'#10'  x]',
    '['#13#10'1,'#13#10'@]', '[1, /* c */ 2]', '// hi'#10'[1]', '{"k":[true,false,null,{}],"n":-12.5e-3}', '  [ ]  ',
    '[{}, [], {"a": [{"b": null}]}]', '["a'#10'b", 1]');

begin
  WriteLn('-- good and bad text');
  for I := 0 to High(Inputs) do
    Both(Inputs[I]);

  WriteLn('-- options');
  Try1('trailing comma ignored', '[1,2,]', [joIgnoreTrailingComma]);
  Try1('trailing comma ignored (object)', '{"a":1,}', [joIgnoreTrailingComma]);
  Try1('trailing comma, strict', '[1,]', [joIgnoreTrailingComma, joStrict]);
  Try1('duplicates ignored', '{"a":1,"b":2,"a":3}', [joIgnoreDuplicates]);
  Try1('comments', '/* lead */ [1, // one' + #10 + ' 2 /* two' + #10 + ' lines */, 3]', [joComments]);
  Try1('comment, no option', '[1, /* c */ 2]', []);
  Try1('bad comment', '[1, /x', [joComments]);
  Try1('comment at end', '[1] // done', [joComments, joStrict]);
  P := TJSONParser.Create('[1]', [joUTF8, joStrict]);
  WriteLn('parser options: ', joStrict in P.Options, ' ', joComments in P.Options);
  P.Options := P.Options + [joComments];
  WriteLn('  then: ', joComments in P.Options);
  P.Free;
  P := TJSONParser.Create('[1]', False);
  WriteLn('use utf8 false: ', joUTF8 in P.Options);
  P.Free;

  WriteLn('-- unicode');
  StrHex('"\u0041\u0062c"');
  StrHex('"\ud83d\ude00"');
  StrHex('"x\ud83d\ude00y\uD83D\uDE00"');
  StrHex('"\ud83d"');
  StrHex('"\ude00|"');
  StrHex('"\ud83d|"');
  StrHex('"\u0000|\u0041\u0000|"');
  StrHex('"\u0041\ud83d\ude00"');
  StrHex('"\u0041\n"');
  StrHex('"a\"b\\c\/d\b\f\n\r\t\''"');
  StrHex('"\u0041"');
  StrHex('"\u004"');
  StrHex('"\');
  StrHex('{"\u0041\ud83d\ude00":1}');

  WriteLn('-- streams');
  SS := TStringStream.Create('{"s":"' + #$C3#$A9 + '","n":[1,2]}');
  D := GetJSON(SS);
  WriteLn(Hex(TJSONObject(D).Strings['s']), ' ', TJSONObject(D).Arrays['n'].Count, ' ', SS.Position);
  D.Free;
  SS.Free;
  SS := TStringStream.Create(#$EF#$BB#$BF'[7]');
  P := TJSONParser.Create(SS, [joUTF8, joBOMCheck]);
  D := P.Parse;
  WriteLn('bom skipped: ', D.AsJSON);
  D.Free;
  P.Free;
  SS.Position := 0;
  P := TJSONParser.Create(SS, [joUTF8]);
  try
    D := P.Parse;
    WriteLn(D.AsJSON);
  except
    on E: Exception do
      WriteLn('bom kept: ', E.ClassName, ': ', Vis(E.Message));
  end;
  P.Free;
  SS.Free;
  MS := TMemoryStream.Create;
  S := 'xx[true, "two"]';
  MS.WriteBuffer(PChar(S)^, Length(S));
  MS.Position := 2;
  P := TJSONParser.Create(MS, True);
  D := P.Parse;
  WriteLn('from position 2: ', D.AsJSON);
  D.Free;
  P.Free;
  MS.Position := 2;
  D := GetJSON(MS, False);
  WriteLn('GetJSON of a stream: ', D.AsJSON);
  D.Free;
  MS.Free;

  WriteLn('-- tokens');
  Tokens('{"a" : [1, -2.5e3, true, false, null, ''q''], b: x}', []);
  Tokens('  [1,'#10'  "two",'#13#10'   3]'#10, [joUTF8]);
  Tokens('/* one'#10'two */ // three'#10'4', [joComments]);
  Tokens('', []);
  Tokens('TRUE trueX nul _id9', []);
  Tokens('[1, @]', []);
  Tokens('"open', []);
  Tokens('"esc\', []);
  Tokens('"a'#10'b" 1', []);
  Sc := TJSONScanner.Create('[1]', True);
  WriteLn('scanner: ', Sc.Strict, ' ', Sc.UseUTF8, ' ', joUTF8 in Sc.Options);
  Sc.Strict := True;
  Sc.UseUTF8 := False;
  WriteLn('  then: ', Sc.Strict, ' ', Sc.UseUTF8, ' ', joStrict in Sc.Options);
  Sc.Free;
  SS := TStringStream.Create('[2]');
  Sc := TJSONScanner.Create(SS, [joStrict]);
  I := Ord(Sc.FetchToken);
  WriteLn('stream scanner: ', I, ' ', Ord(Sc.FetchToken), ' ', Sc.CurTokenString);
  Sc.Free;
  SS.Free;

  WriteLn('-- events');
  L := TListener.Create;
  R := TJSONEventReader.Create('{"a": [1, 3000000000, 18446744073709551615, 2.5, "s", true, null], "o": {}}', [joUTF8]);
  R.OnKeyName := L.Key;
  R.OnStringValue := L.Str;
  R.OnIntegerValue := L.Int;
  R.OnInt64Value := L.I64;
  R.OnQWordValue := L.QW;
  R.OnFloatValue := L.Flt;
  R.OnNumberValue := L.Num;
  R.OnBooleanValue := L.Bool;
  R.OnNullValue := L.Nul;
  R.OnStartObject := L.SObj;
  R.OnEndObject := L.EObj;
  R.OnStartArray := L.SArr;
  R.OnEndArray := L.EArr;
  R.Execute;
  R.Free;
  L.Free;

  WriteLn('-- handlers');
  WriteLn(Assigned(GetJSONParserHandler), ' ', Assigned(GetJSONStringParserHandler));
  Old := SetJSONStringParserHandler(nil);
  D := GetJSON('[3]');
  WriteLn('by the stream handler: ', D.AsJSON);
  D.Free;
  OldS := SetJSONParserHandler(nil);
  try
    D := GetJSON('[4]');
  except
    on E: Exception do
      WriteLn('no handler: ', E.ClassName, ': ', E.Message);
  end;
  SetJSONStringParserHandler(Old);
  SS := TStringStream.Create('[5]');
  D := GetJSON(SS);
  WriteLn('stream, only a string handler: ', D = nil);
  SS.Free;
  SetJSONParserHandler(OldS);
  D := GetJSON('[6]');
  WriteLn('back: ', D.AsJSON);
  D.Free;
end.
