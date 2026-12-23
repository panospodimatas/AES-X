program Json1;
{ Free Pascal's fpjson: the kinds of data, numbers as Free Pascal decides them, AsJSON and FormatJSON,
  float text, escaping, FindPath and GetPath, typed properties, conversions and their errors, Clone,
  arrays and objects changed, CreateJSONObject, for-in, Get and Find, Iterate, Sort, instance types }

uses
  SysUtils, Classes, Variants, fpjson, jsonparser;

type
  TMyString = class(TJSONString);

  TWalker = class
    Seen: Integer;
    procedure OnItem(Item: TJSONData; Data: TObject; var Continue: Boolean);
    procedure OnMember(const AName: TJSONStringType; Item: TJSONData; Data: TObject; var Continue: Boolean);
  end;

procedure TWalker.OnItem(Item: TJSONData; Data: TObject; var Continue: Boolean);
begin
  Inc(Seen);
  WriteLn('  item ', Item.AsJSON);
  Continue := Seen < 2;
end;

procedure TWalker.OnMember(const AName: TJSONStringType; Item: TJSONData; Data: TObject; var Continue: Boolean);
begin
  WriteLn('  member ', AName, ' = ', Item.AsJSON);
end;

{ the bytes of a string, for text that is not ASCII }
function Hex(const S: RawByteString): string;
var
  I: Integer;
begin
  Result := '';
  for I := 1 to Length(S) do
    Result := Result + IntToHex(Ord(S[I]), 2);
end;

{ text of several lines, a line at a time (CR LF between them; anything else shown) }
procedure Show(const Title: string; const S: string);
var
  Rest, Line: string;
  P: Integer;
begin
  WriteLn(Title, ':');
  Rest := S;
  repeat
    P := Pos(sLineBreak, Rest);    { (FormatJSON's line breaks: CR LF on Windows, LF elsewhere) }
    if P > 0 then
    begin
      Line := Copy(Rest, 1, P - 1);
      Delete(Rest, 1, P + Length(sLineBreak) - 1);
    end
    else
    begin
      Line := Rest;
      Rest := '';
    end;
    Line := StringReplace(Line, #9, '<TAB>', [rfReplaceAll]);
    Line := StringReplace(Line, #13, '<CR>', [rfReplaceAll]);
    Line := StringReplace(Line, #10, '<LF>', [rfReplaceAll]);
    WriteLn('|', Line, '|');
  until (P = 0);
end;

function Kind(D: TJSONData): string;
begin
  if D = nil then
    Result := 'nil'
  else
  begin
    Result := D.ClassName + ' ' + JSONTypeName(D.JSONType);
    if D is TJSONNumber then
      Result := Result + ' nt' + IntToStr(Ord(TJSONNumber(D).NumberType));
  end;
end;

procedure Number(const S: string);
var
  D: TJSONData;
begin
  D := GetJSON(S);
  WriteLn(S, ' -> ', Kind(D), ' ', D.AsJSON);
  D.Free;
end;

procedure Fails(const What: string; E: Exception);
begin
  WriteLn(What, ': ', E.ClassName, ': ', E.Message);
end;

function CompareNumbers(Item1, Item2: Pointer): Integer;
begin
  Result := TJSONData(Item1).AsInteger - TJSONData(Item2).AsInteger;
end;

const
  Sample = '{"name":"gx","list":[1,2.5,"three",true,false,null,{"deep":[[],{}]}],"empty":{},"none":[],' +
    '"obj":{"a":1,"b":{"c":"d"}}}';

  FloatTexts: array[0..12] of string = ('0.1', '-1.5', '100', '1e-10', '2.675', '1e22', '1e23', '12345678901234567890',
    '1000000000000000.25', '1000000000000001.25', '9007199254740993', '4.9e-324', '-0');
  Paths: array[0..16] of string = ('name', 'list', 'list[0]', 'list[6].deep[1]', 'obj.b.c', '.obj.a', '..obj.a', 'obj.b',
    'list[9]', 'list[x]', 'list[]', 'list[1', 'obj.x.y', 'nothing', 'obj.b.c.d', 'obj[0]', '');
  BadPaths: array[0..6] of string = ('obj.a', 'obj.x.y', 'list[9]', 'list[x]', 'nothing', 'obj.b.c.d', 'a.b.cde');
  BadInts: array[0..3] of string = ('abc', '', '1.5', '99999999999999999999');

var
  D, E, F: TJSONData;
  O, O2: TJSONObject;
  A: TJSONArray;
  En: TJSONEnum;
  W: TWalker;
  MS: TMemoryStream;
  S: string;
  I: Integer;
  V: Variant;
  Num: TJSONNumber;
  Str: TJSONString;
  Arr: TJSONArray;
  Ob: TJSONObject;
  Bo: TJSONBoolean;
  Old: TJSONDataClass;
{ (each section its own procedure: on the web, Emscripten's setjmp makes one routine with many try blocks
  grow past what WebAssembly takes) }

procedure Kinds;
begin
  WriteLn('-- kinds');
  D := GetJSON(Sample);
  O := D as TJSONObject;
  WriteLn(Kind(D), ' count ', D.Count);
  for I := 0 to O.Count - 1 do
    WriteLn('  ', O.Names[I], ': ', Kind(O.Items[I]));
  A := O.Arrays['list'];
  for I := 0 to A.Count - 1 do
    WriteLn('  [', I, '] ', Kind(A[I]), ' null=', A[I].IsNull);

end;

procedure Numbers;
begin
  WriteLn('-- numbers');
  Number('0');
  Number('-0');
  Number('2147483647');
  Number('2147483648');
  Number('-2147483647');
  Number('-2147483648');
  Number('9223372036854775807');
  Number('9223372036854775808');
  Number('18446744073709551615');
  Number('18446744073709551616');
  Number('-9223372036854775808');
  Number('-9223372036854775809');
  Number('1.5');
  Number('-0.1');
  Number('1e5');
  Number('1E-3');
  Number('123.456e10');
  Number('6.02214076e23');
  Number('1e400');
  Number('.5');
  Number('0.30000000000000004');
  Number('5e-324');
  Number('1.7976931348623157e308');

end;

procedure AsJSONs;
begin
  WriteLn('-- AsJSON');
  WriteLn(D.AsJSON);
  TJSONData.CompressedJSON := True;
  WriteLn(D.AsJSON);
  TJSONObject.UnquotedMemberNames := True;
  WriteLn(D.AsJSON);
  TJSONData.CompressedJSON := False;
  WriteLn(D.AsJSON);
  TJSONObject.UnquotedMemberNames := False;
  WriteLn(TJSONData.CompressedJSON, ' ', TJSONObject.UnquotedMemberNames);

end;

procedure FormatJSONs;
begin
  WriteLn('-- FormatJSON');
  Show('default', D.FormatJSON);
  Show('AsJSONFormat', D.FormatJSON(AsJSONFormat));
  Show('AsCompressedJSON', D.FormatJSON(AsCompressedJSON));
  Show('AsCompactJSON', D.FormatJSON(AsCompactJSON));
  Show('tabs', D.FormatJSON([foUseTabchar], 1));
  Show('indent 4, single-line arrays', D.FormatJSON([foSingleLineArray], 4));
  Show('indent 0, single-line objects', D.FormatJSON([foSingleLineObject], 0));
  Show('unquoted', O.Objects['obj'].FormatJSON([foDoNotQuoteMembers]));
  Show('skip white space', D.FormatJSON([foSkipWhiteSpace]));
  Show('skip white space only leading', D.FormatJSON([foSkipWhiteSpace, foSkipWhiteSpaceOnlyLeading, foSingleLineObject]));
  Show('scalar', A[1].FormatJSON);
  E := GetJSON('[]');
  Show('empty array', E.FormatJSON);
  E.Free;
  E := GetJSON('{}');
  Show('empty object', E.FormatJSON);
  E.Free;

end;

procedure Floats;
begin
  WriteLn('-- floats');
  E := CreateJSON(TJSONFloat(0));
  for I := 0 to High(FloatTexts) do
  begin
    S := FloatTexts[I];
    E.AsString := S;
    WriteLn('  ', S, ' -> ', E.AsString, ' ', E.AsJSON);
  end;
  E.AsFloat := 2.5;
  WriteLn('  2.5 AsInteger ', E.AsInteger, ' AsInt64 ', E.AsInt64, ' AsBoolean ', E.AsBoolean);
  E.AsFloat := 3.5;
  WriteLn('  3.5 AsInteger ', E.AsInteger, ' AsQWord ', E.AsQWord);
  E.AsFloat := -2.5;
  WriteLn('  -2.5 AsInteger ', E.AsInteger);
  try
    E.AsString := '1,5';
  except
    on X: Exception do
      Fails('  float 1,5', X);
  end;
  E.Free;

end;

procedure Escaping;
begin
  WriteLn('-- escaping');
  S := 'a"b\c/d'#8#9#10#12#13#1#31#127'e';
  WriteLn(StringToJSONString(S));
  WriteLn(StringToJSONString(S, True));
  E := CreateJSON(TJSONStringType('x/y"z'));
  WriteLn(E.AsJSON);
  TJSONString.StrictEscaping := True;
  WriteLn(E.AsJSON);
  TJSONString.StrictEscaping := False;
  E.Free;
  WriteLn(Hex(JSONStringToString('a\"b\\c\/d\b\t\n\f\r|')));
  WriteLn(Hex(JSONStringToString('\u0041|\u00e9|\u20AC|\ud83d\ude00|x')));
  WriteLn(Hex(JSONStringToString('\u0041\u0042')));
  WriteLn(Hex(JSONStringToString('\ud83d\ude00x')));
  WriteLn(Hex(JSONStringToString('a\u00e9b\x\')));
  WriteLn(Hex(JSONStringToString('\ud800|\udc00|')));
  try
    JSONStringToString('ab\u12G4');
  except
    on X: Exception do
      Fails('bad \u', X);
  end;
  try
    JSONStringToString('ab\u12');
  except
    on X: Exception do
      Fails('short \u', X);
  end;

end;

procedure PathsTest;
begin
  WriteLn('-- paths');
  for I := 0 to High(Paths) do
  begin
    S := Paths[I];
    E := D.FindPath(S);
    if E = nil then
      WriteLn('  ', S, ': nil')
    else
      WriteLn('  ', S, ': ', E.AsJSON);
  end;
  for I := 0 to High(BadPaths) do
    try
      S := BadPaths[I];
      E := D.GetPath(S);
      WriteLn('  get ', S, ': ', E.AsJSON);
    except
      on X: Exception do
        Fails('  get ' + S, X);
    end;
  WriteLn('  ', A.FindPath('[2]').AsJSON, ' ', A.FindPath('[6].deep').AsJSON);

end;

procedure TypedProperties;
begin
  WriteLn('-- typed properties');
  O2 := TJSONObject.Create;
  O2.Integers['i'] := 42;
  O2.Int64s['i64'] := 12345678901;
  O2.QWords['q'] := QWord(18446744073709551615);
  O2.Floats['f'] := 0.25;
  O2.Strings['s'] := '17';
  O2.Booleans['b'] := True;
  O2.Nulls['n'] := True;
  O2.Arrays['a'] := TJSONArray.Create([1, 2]);
  O2.Objects['o'] := TJSONObject.Create(['k', 'v']);
  O2.UnicodeStrings['u'] := 'uni';
  WriteLn(O2.AsJSON);
  WriteLn(O2.Integers['i'], ' ', O2.Int64s['i64'], ' ', O2.QWords['q'], ' ', O2.Floats['f']:0:2, ' ', O2.Strings['s'], ' ',
    O2.Booleans['b'], ' ', O2.Nulls['n'], ' ', O2.Nulls['s'], ' ', O2.Arrays['a'].Count, ' ', O2.Objects['o'].Strings['k'],
    ' ', O2.UnicodeStrings['u']);
  WriteLn(JSONTypeName(O2.Types['i']), ' ', JSONTypeName(O2.Types['n']), ' ', JSONTypeName(O2.Types['o']));
  WriteLn(O2.Integers['s'], ' ', O2.Int64s['s'], ' ', O2.QWords['s'], ' ', O2.Floats['s']:0:1, ' ', O2.Strings['i'], ' ',
    O2.Strings['b'], ' ', O2.Integers['b'], ' ', O2.Strings['f'], ' ', O2.Integers['f']);
  O2.Integers['i'] := 7;
  O2.Strings['b'] := 'replaced';
  WriteLn(O2.AsJSON);
  WriteLn(O2['i'].AsJSON, ' ', O2.Elements['s'].AsJSON);
  O2['new'] := CreateJSON(Int64(5));
  WriteLn(O2['new'].ClassName, ' ', O2.Count);
  try
    O2['missing'].AsJSON;
  except
    on X: Exception do
      Fails('missing member', X);
  end;
  try
    O2.Nulls['n'] := False;
  except
    on X: Exception do
      Fails('Nulls false', X);
  end;
  try
    WriteLn(O2.Arrays['s'].Count);
  except
    on X: Exception do
      Fails('Arrays of a string', X);
  end;
  O2.Free;
  A := TJSONArray.Create;
  A.Add(1);
  A.Add('2');
  A.Add(True);
  A.Add;
  A.Integers[0] := 10;
  A.Strings[1] := '20';
  A.Floats[2] := 1.25;
  A.Booleans[3] := False;
  A.Int64s[4] := 99;
  A.QWords[5] := 100;
  A.Arrays[6] := TJSONArray.Create;
  A.Objects[7] := TJSONObject.Create;
  WriteLn(A.AsJSON, ' ', A.Count);
  WriteLn(A.Integers[0], ' ', A.Strings[1], ' ', A.Integers[1], ' ', A.Floats[2]:0:2, ' ', A.Booleans[3], ' ', A.Int64s[4], ' ',
    A.QWords[5], ' ', A.Nulls[3], ' ', JSONTypeName(A.Types[6]), ' ', A.Arrays[6].Count, ' ', A.Objects[7].Count);
  try
    A.Integers[20] := 1;
  except
    on X: Exception do
      Fails('index 20', X);
  end;
  try
    WriteLn(A[-1].AsJSON);
  except
    on X: Exception do
      Fails('index -1', X);
  end;
  try
    WriteLn(A.Objects[0].Count);
  except
    on X: Exception do
      Fails('Objects of a number', X);
  end;
  A.Free;

end;

procedure Conversions;
begin
  WriteLn('-- conversions');
  E := CreateJSON(TJSONStringType('42'));
  WriteLn(E.AsInteger, ' ', E.AsInt64, ' ', E.AsQWord, ' ', E.AsFloat:0:1);
  E.AsString := 'true';
  WriteLn(E.AsBoolean);
  E.AsString := '0';
  WriteLn(E.AsBoolean);
  E.AsString := '$1F';
  WriteLn(E.AsInteger, ' ', E.AsQWord);
  E.AsString := '18446744073709551615';
  WriteLn(E.AsQWord);
  E.AsBoolean := True;
  WriteLn(E.AsString);
  E.AsInteger := -3;
  WriteLn(E.AsString);
  E.AsInt64 := Int64(1) shl 40;
  WriteLn(E.AsString);
  E.AsQWord := QWord(18446744073709551615);
  WriteLn(E.AsString);
  E.AsString := '1.5e2';
  WriteLn(E.AsFloat:0:1);
  for I := 0 to High(BadInts) do
  begin
    S := BadInts[I];
    E.AsString := S;
    try
      WriteLn(E.AsInteger);
    except
      on X: Exception do
        Fails('  AsInteger of "' + S + '"', X);
    end;
    try
      WriteLn(E.AsInt64);
    except
      on X: Exception do
        Fails('  AsInt64 of "' + S + '"', X);
    end;
    try
      WriteLn(E.AsQWord);
    except
      on X: Exception do
        Fails('  AsQWord of "' + S + '"', X);
    end;
    try
      WriteLn(E.AsBoolean);
    except
      on X: Exception do
        Fails('  AsBoolean of "' + S + '"', X);
    end;
  end;
  E.AsString := 'abc';
  try
    WriteLn(E.AsFloat);
  except
    on X: Exception do
      Fails('  AsFloat of "abc"', X);
  end;
  E.Free;
  E := CreateJSON(True);
  WriteLn(E.AsString, ' ', E.AsInteger, ' ', E.AsInt64, ' ', E.AsQWord, ' ', E.AsFloat:0:1, ' ', E.AsJSON);
  E.AsInteger := 0;
  WriteLn(E.AsString, ' ', E.AsBoolean);
  E.AsString := 'TRUE';
  WriteLn(E.AsBoolean);
  E.AsFloat := 0.5;
  WriteLn(E.AsBoolean);
  try
    E.AsString := 'yes';
  except
    on X: Exception do
      Fails('  boolean from "yes"', X);
  end;
  E.Free;
  E := CreateJSON(1000);
  WriteLn(E.AsString, ' ', E.AsFloat:0:1, ' ', E.AsBoolean, ' ', E.AsInt64, ' ', E.AsQWord);
  E.AsFloat := 7.5;
  WriteLn(E.AsInteger);
  E.AsInt64 := 4294967297;
  WriteLn(E.AsInteger);
  E.AsString := '-12';
  WriteLn(E.AsInteger);
  try
    E.AsString := '12x';
  except
    on X: Exception do
      Fails('  integer from "12x"', X);
  end;
  E.Free;
  E := CreateJSON(Int64(-5));
  WriteLn(E.AsString, ' ', E.AsQWord, ' ', E.AsInteger, ' ', E.ClassName);
  E.AsString := '9223372036854775807';
  WriteLn(E.AsInt64);
  E.Free;
  E := CreateJSON(QWord(18446744073709551615));
  WriteLn(E.AsString, ' ', E.AsInt64, ' ', E.AsInteger, ' ', E.ClassName);
  E.AsInt64 := -1;
  WriteLn(E.AsString);
  E.AsString := '$FF';
  WriteLn(E.AsString);
  E.Free;
  E := CreateJSON;
  WriteLn(E.AsJSON, ' ', E.IsNull, ' ', E.ClassName);
  try
    WriteLn(E.AsString);
  except
    on X: Exception do
      Fails('  null AsString', X);
  end;
  try
    WriteLn(E.AsInteger);
  except
    on X: Exception do
      Fails('  null AsInteger', X);
  end;
  try
    E.AsInteger := 1;
  except
    on X: Exception do
      Fails('  null := 1', X);
  end;
  try
    E.AsString := 'x';
  except
    on X: Exception do
      Fails('  null := ''x''', X);
  end;
  try
    E.Value := 1;
  except
    on X: Exception do
      Fails('  null Value := 1', X);
  end;
  E.Free;
  E := GetJSON('[1]');
  try
    WriteLn(E.AsInteger);
  except
    on X: Exception do
      Fails('  array AsInteger', X);
  end;
  try
    E.AsString := '';
  except
    on X: Exception do
      Fails('  array AsString :=', X);
  end;
  try
    V := E.Value;
  except
    on X: Exception do
      Fails('  array Value', X);
  end;
  E.Free;
  E := GetJSON('{}');
  try
    WriteLn(E.AsFloat);
  except
    on X: Exception do
      Fails('  object AsFloat', X);
  end;
  try
    E.AsBoolean := True;
  except
    on X: Exception do
      Fails('  object AsBoolean :=', X);
  end;
  E.Free;

end;

procedure Values;
begin
  WriteLn('-- values');
  E := GetJSON('[7, 12345678901, 18446744073709551615, "txt", true, null]');
  for I := 0 to E.Count - 1 do
  begin
    V := E.Items[I].Value;
    WriteLn('  ', VarType(V), ' ', VarIsNull(V), ' ', VarToStr(V));
  end;
  E.Items[0].Value := 8;
  E.Items[1].Value := 23;
  E.Items[3].Value := 'set';
  E.Items[4].Value := False;
  WriteLn('  ', E.AsJSON);
  E.Free;

end;

procedure Clones;
begin
  WriteLn('-- clone');
  E := D.Clone;
  WriteLn(E.AsJSON = D.AsJSON, ' ', E.ClassName);
  TJSONObject(E).Strings['name'] := 'copy';
  TJSONObject(E).Arrays['list'].Delete(0);
  WriteLn(TJSONObject(D).Strings['name'], ' ', TJSONObject(E).Strings['name'], ' ', TJSONObject(D).Arrays['list'].Count, ' ',
    TJSONObject(E).Arrays['list'].Count);
  F := TJSONObject(D).Arrays['list'].Items[1].Clone;
  WriteLn(F.ClassName, ' ', F.AsJSON);
  F.Free;
  E.Free;

end;

procedure Arrays;
begin
  WriteLn('-- arrays');
  A := TJSONArray.Create(['a', 1, 2.5, True, nil, Int64(9000000000)]);
  WriteLn(A.AsJSON);
  for I := 0 to A.Count - 1 do
    WriteLn('  ', Kind(A[I]));
  WriteLn(A.Add(TJSONArray.Create), ' ', A.Add(TJSONObject.Create), ' ', A.Add(Int64(5)), ' ', A.Add(QWord(6)), ' ',
    A.Add(TJSONFloat(0.5)), ' ', A.Add(False), ' ', A.Add('s'), ' ', A.Add);
  WriteLn(A.AsJSON);
  A.Delete(0);
  A.Exchange(0, 1);
  A.Move(0, 3);
  WriteLn(A.AsJSON);
  E := A.Extract(0);
  WriteLn(E.AsJSON, ' ', A.Count);
  A.Insert(0, E);
  A.Insert(1, 77);
  A.Insert(2, 'ins');
  A.Insert(3, True);
  A.Insert(4, TJSONFloat(1.5));
  A.Insert(5, Int64(-7));
  A.Insert(6, QWord(8));
  A.Insert(7);
  A.Insert(8, TJSONArray.Create([1]));
  A.Insert(9, TJSONObject.Create(['z', 0]));
  WriteLn(A.AsJSON, ' ', A.Count);
  E := A[1];
  WriteLn(A.IndexOf(E), ' ', A.IndexOf(nil));
  A.Remove(E);
  WriteLn(A.IndexOf(E), ' ', A.Count);
  E := A.Extract(A[0]);
  WriteLn(E.AsJSON);
  E.Free;
  F := A.Arrays[6];
  try
    A.Add(TJSONArray(F));
  except
    on X: Exception do
      Fails('array twice', X);
  end;
  F := A.Objects[7];
  try
    A.Insert(0, TJSONObject(F));
  except
    on X: Exception do
      Fails('object twice', X);
  end;
  try
    A.Insert(99, 1);
  except
    on X: Exception do
      Fails('insert at 99', X);
  end;
  try
    A.Delete(99);
  except
    on X: Exception do
      Fails('delete 99', X);
  end;
  try
    A.Exchange(0, 50);
  except
    on X: Exception do
      Fails('exchange 0 50', X);
  end;
  try
    A.Move(-1, 0);
  except
    on X: Exception do
      Fails('move -1', X);
  end;
  try
    A.Extract(42);
  except
    on X: Exception do
      Fails('extract 42', X);
  end;
  A.Items[0] := CreateJSON(TJSONStringType('replaced'));
  A.Items[A.Count] := CreateJSON(TJSONStringType('appended'));
  WriteLn(A.AsJSON);
  W := TWalker.Create;
  A.Iterate(W.OnItem, nil);
  W.Free;
  A.Clear;
  WriteLn(A.AsJSON, ' ', A.Count);
  A.Free;
  A := TJSONArray.Create([5, 3, 9, 1, 7, 3, 8, 2]);
  A.Sort(@CompareNumbers);
  WriteLn(A.AsJSON);
  A.Free;

end;

procedure Objects;
begin
  WriteLn('-- objects');
  O := CreateJSONObject(['a', 1, 'b', 'x', 'c', True, 'd', 2.5, 'e', nil, 'f', Int64(5), 'g', CreateJSONArray([1, 'two']),
    'h', 'c', 'i', CreateJSONObject([])]);
  WriteLn(O.AsJSON);
  WriteLn(O.Add('j', 1), ' ', O.Add('k', 'str'), ' ', O.Add('l', True), ' ', O.Add('m', TJSONFloat(1.5)), ' ',
    O.Add('n', Int64(1) shl 33), ' ', O.Add('o', QWord(3)), ' ', O.Add('p'), ' ', O.Add('q', TJSONArray.Create), ' ',
    O.Add('r', CreateJSON(False)));
  WriteLn(O.AsJSON);
  try
    O.Add('a', 2);
  except
    on X: Exception do
      Fails('duplicate', X);
  end;
  WriteLn(O.IndexOfName('d'), ' ', O.IndexOfName('D'), ' ', O.IndexOfName('D', True), ' ', O.IndexOfName('zz', True));
  WriteLn(O.IndexOf(O['c']), ' ', O.IndexOf(nil));
  O.Delete(0);
  O.Delete('k');
  O.Delete('not there');
  O.Remove(O['b']);
  WriteLn(O.AsJSON, ' ', O.Count);
  E := O.Extract('c');
  WriteLn(E.AsJSON, ' ', O.Count);
  E.Free;
  E := O.Extract(0);
  WriteLn(E.AsJSON, ' ', O.Count, ' ', O.Names[0]);
  E.Free;
  WriteLn(O.Extract('nope') = nil);
  try
    O.Delete(100);
  except
    on X: Exception do
      Fails('delete 100', X);
  end;
  try
    WriteLn(O.Names[100]);
  except
    on X: Exception do
      Fails('name 100', X);
  end;
  try
    WriteLn(O.Items[-1].AsJSON);
  except
    on X: Exception do
      Fails('item -1', X);
  end;
  O.Items[0] := CreateJSON(TJSONStringType('changed'));
  WriteLn(O.AsJSON);
  WriteLn('get: ', O.Get('m', TJSONFloat(0)):0:2, ' ', O.Get('j', 0), ' ', O.Get('n', Int64(0)), ' ', O.Get('o', QWord(0)), ' ',
    O.Get('l', False), ' ', O.Get('h', TJSONStringType('')), ' ', O.Get('q', TJSONArray(nil)) <> nil, ' ',
    O.Get('i', TJSONObject(nil)) <> nil);
  WriteLn('defaults: ', O.Get('zz', TJSONFloat(1.5)):0:2, ' ', O.Get('h', 12), ' ', O.Get('zz', Int64(-1)), ' ',
    O.Get('zz', QWord(2)), ' ', O.Get('j', True), ' ', O.Get('j', TJSONStringType('dflt')), ' ',
    O.Get('j', TJSONArray(nil)) = nil, ' ', O.Get('q', TJSONObject(nil)) = nil);
  WriteLn('variant: ', VarToStr(O.Get('j')), ' ', VarToStr(O.Get('h')), ' ', VarIsNull(O.Get('zz')), ' ', VarIsNull(O.Get('p')));
  WriteLn('find: ', O.Find('j') <> nil, ' ', O.Find('zz') = nil, ' ', O.Find('j', jtString) = nil, ' ', O.Find('h', jtString) <> nil);
  WriteLn('find out: ', O.Find('j', E), ' ', E.AsJSON);
  Num := nil;
  Str := nil;
  Arr := nil;
  Ob := nil;
  Bo := nil;
  WriteLn('  ', O.Find('j', Num), ' ', Num <> nil, ' ', O.Find('j', Str), ' ', Str = nil, ' ', O.Find('h', Str), ' ', Str.AsString);
  WriteLn('  ', O.Find('q', Arr), ' ', Arr.Count, ' ', O.Find('i', Ob), ' ', Ob.Count, ' ', O.Find('l', Bo), ' ', Bo.AsBoolean,
    ' ', O.Find('zz', Bo));
  W := TWalker.Create;
  O.Iterate(W.OnMember, nil);
  W.Free;
  O.Clear;
  WriteLn(O.AsJSON, ' ', O.Count);
  O.Free;
  for I := 0 to 3 do
    try
      case I of
        0: O := CreateJSONObject(['a', 1, 'b']);
        1: O := CreateJSONObject([1, 2]);
        2: O := CreateJSONObject(['', 2]);
        3: O := CreateJSONObject(['p', Pointer(D)]);
      end;
      O.Free;
    except
      on X: Exception do
        Fails('object of array of const ' + IntToStr(I), X);
    end;
  MS := TMemoryStream.Create;
  try
    A := CreateJSONArray([1, MS]);
  except
    on X: Exception do
      Fails('array of a stream', X);
  end;
  A := CreateJSONArray(['x', 'y', nil]);
  WriteLn(A.AsJSON);
  A.Free;
  O := TJSONObject.Create;
  for I := 1 to 40 do
    O.Add('k' + IntToStr(I), I * I);
  WriteLn(O.Count, ' ', O.Integers['k1'], ' ', O.Integers['k17'], ' ', O.Integers['k40'], ' ', O.IndexOfName('k33'));
  for I := 1 to 35 do
    O.Delete('k' + IntToStr(I));
  WriteLn(O.AsJSON, ' ', O.IndexOfName('k38'), ' ', O.Find('k3') = nil);
  O.Free;

end;

procedure ForIn;
begin
  WriteLn('-- for in');
  for En in TJSONObject(D) do
    WriteLn('  ', En.Key, ' ', En.KeyNum, ' ', En.Value.JSONType = jtArray);
  for En in TJSONObject(D).Arrays['list'] do
    WriteLn('  ', En.Key, ' ', En.KeyNum, ' ', En.Value.AsJSON);
  E := CreateJSON(3);
  for En in E do
    WriteLn('  scalar "', En.Key, '" ', En.KeyNum, ' ', En.Value.AsJSON);
  E.Free;

end;

procedure Dump;
begin
  WriteLn('-- dump');
  MS.Clear;
  D.DumpJSON(MS);
  SetLength(S, MS.Size);
  Move(MS.Memory^, PChar(S)^, MS.Size);
  WriteLn(S);
  MS.Free;

end;

procedure InstanceTypes;
begin
  WriteLn('-- instance types');
  WriteLn(GetJSONInstanceType(jitString).ClassName, ' ', GetJSONInstanceType(jitNumberQWord).ClassName);
  Old := SetJSONInstanceType(jitString, TMyString);
  WriteLn(Old.ClassName);
  E := GetJSON('["a", {"b": "c"}]');
  A := CreateJSONArray(['q']);
  WriteLn(E.Items[0].ClassName, ' ', TJSONObject(E.Items[1]).Items[0].ClassName, ' ', A.Items[0].ClassName);
  A.Free;
  F := E.Items[0].Clone;
  WriteLn(F.ClassName);
  F.Free;
  E.Free;
  SetJSONInstanceType(jitString, TJSONString);
  try
    SetJSONInstanceType(jitArray, TJSONObject);
  except
    on X: Exception do
      Fails('wrong class', X);
  end;
  try
    SetJSONInstanceType(jitNull, nil);
  except
    on X: Exception do
      Fails('nil class', X);
  end;
  for I := Ord(Low(TJSONType)) to Ord(High(TJSONType)) do
    Write(JSONTypeName(TJSONType(I)), ' ');
  WriteLn;
  D.Free;
end;

begin
  Kinds;
  Numbers;
  AsJSONs;
  FormatJSONs;
  Floats;
  Escaping;
  PathsTest;
  TypedProperties;
  Conversions;
  Values;
  Clones;
  Arrays;
  Objects;
  ForIn;
  Dump;
  InstanceTypes;
end.
