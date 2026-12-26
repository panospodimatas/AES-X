program Json3;
{ Free Pascal's fcl-json, more: jsonreader's TJSONConsumerReader and an IJSONConsumer, big and deep documents
  (AsJSON parsed back), many members found and deleted, every kind of array-of-const element, keys and
  values that need escapes }

uses
  SysUtils, Classes, fpjson, jsonscanner, jsonreader, jsonparser;

type
  TConsumer = class(TInterfacedObject, IJSONConsumer)
    Log: string;
    procedure NullValue;
    procedure BooleanValue(const AValue: Boolean);
    procedure NumberValue(const AValue: TJSONStringType);
    procedure FloatValue(const AValue: TJSONFloat);
    procedure Int64Value(const AValue: Int64);
    procedure QWordValue(const AValue: QWord);
    procedure IntegerValue(const AValue: Integer);
    procedure StringValue(const AValue: TJSONStringType);
    procedure KeyName(const AKey: TJSONStringType);
    procedure StartObject;
    procedure EndObject;
    procedure StartArray;
    procedure EndArray;
  end;

procedure TConsumer.NullValue;
begin
  Log := Log + 'N ';
end;

procedure TConsumer.BooleanValue(const AValue: Boolean);
begin
  Log := Log + 'B' + IntToStr(Ord(AValue)) + ' ';
end;

procedure TConsumer.NumberValue(const AValue: TJSONStringType);
begin
  Log := Log + '#' + AValue + ' ';
end;

procedure TConsumer.FloatValue(const AValue: TJSONFloat);
begin
  Log := Log + 'F' + IntToStr(Round(AValue * 100)) + ' ';
end;

procedure TConsumer.Int64Value(const AValue: Int64);
begin
  Log := Log + 'L' + IntToStr(AValue) + ' ';
end;

procedure TConsumer.QWordValue(const AValue: QWord);
begin
  Log := Log + 'Q ';
end;

procedure TConsumer.IntegerValue(const AValue: Integer);
begin
  Log := Log + 'I' + IntToStr(AValue) + ' ';
end;

procedure TConsumer.StringValue(const AValue: TJSONStringType);
begin
  Log := Log + 'S' + AValue + ' ';
end;

procedure TConsumer.KeyName(const AKey: TJSONStringType);
begin
  Log := Log + 'K' + AKey + ' ';
end;

procedure TConsumer.StartObject;
begin
  Log := Log + '{ ';
end;

procedure TConsumer.EndObject;
begin
  Log := Log + '} ';
end;

procedure TConsumer.StartArray;
begin
  Log := Log + '[ ';
end;

procedure TConsumer.EndArray;
begin
  Log := Log + '] ';
end;

var
  C: TConsumer;
  CI: IJSONConsumer;
  R: TJSONConsumerReader;
  D, E: TJSONData;
  O: TJSONObject;
  A: TJSONArray;
  I, N: Integer;
  S, T: string;
  SS: ShortString;
  PC: PChar;
  I64: Int64;
begin
  WriteLn('-- consumer');
  C := TConsumer.Create;
  CI := C;
  R := TJSONConsumerReader.Create('{"a":[1,-2,5000000000,1.25,"x",false,null],"b":{}}', [joUTF8]);
  R.Consumer := CI;
  R.Execute;
  WriteLn(C.Log);
  R.Free;
  CI := nil;

  WriteLn('-- big');
  O := TJSONObject.Create;
  for I := 0 to 999 do
    O.Add('key' + IntToStr(I), CreateJSONArray([I, 'v' + IntToStr(I), I mod 2 = 0]));
  S := O.AsJSON;
  WriteLn(Length(S), ' ', Copy(S, 1, 60));
  D := GetJSON(S);
  WriteLn(D.Count, ' ', D.AsJSON = S, ' ', TJSONObject(D).Arrays['key777'].Strings[1], ' ', TJSONObject(D).IndexOfName('key500'));
  for I := 0 to 899 do
    TJSONObject(D).Delete('key' + IntToStr(I * 1000 div 900));
  WriteLn(D.Count, ' ', TJSONObject(D).Names[0], ' ', TJSONObject(D).IndexOfName('key999'), ' ',
    TJSONObject(D).Find('key0') = nil);
  T := D.FormatJSON([foSingleLineArray, foSkipWhiteSpace]);
  WriteLn(Length(StringReplace(T, sLineBreak, #10, [rfReplaceAll])));    { (its line breaks: sLineBreak's) }
  D.Free;
  O.Free;

  WriteLn('-- deep');
  S := '';
  for I := 1 to 300 do
    S := S + '[{"d":';
  S := S + '"bottom"';
  for I := 1 to 300 do
    S := S + '}]';
  D := GetJSON(S);
  E := D;
  N := 0;
  while E.JSONType = jtArray do
  begin
    E := TJSONObject(E.Items[0]).Elements['d'];
    Inc(N);
  end;
  WriteLn(N, ' ', E.AsString, ' ', D.AsJSON = StringReplace(S, ':', ' : ', [rfReplaceAll]), ' ',
    Length(StringReplace(D.FormatJSON, sLineBreak, #10, [rfReplaceAll])), ' ', D.FindPath('[0].d[0].d[0].d').JSONType = jtArray);
  T := D.FormatJSON(AsCompressedJSON);
  WriteLn(T = S);
  D.Free;

  WriteLn('-- array of const');
  SS := 'short';
  PC := 'pchar';
  I64 := 7;
  S := 'ansi';
  A := CreateJSONArray([SS, PC, S, 'c', 'chars', I64, 2.25, -3, True, nil]);
  WriteLn(A.AsJSON);
  for I := 0 to A.Count - 1 do
    Write(A[I].ClassName, ' ');
  WriteLn;
  A.Free;
  O := CreateJSONObject([SS, 1, PC, 2, S, 3, 'c', 4, 'chars', 5]);
  WriteLn(O.AsJSON);
  O.Free;
  O := TJSONObject.Create(['x', TJSONObject.Create(['y', TJSONArray.Create([1, TJSONObject.Create])])]);
  WriteLn(O.AsJSON);
  O.Free;

  WriteLn('-- escapes in keys and values');
  O := TJSONObject.Create;
  O.Add('quote"key', 'back\slash');
  O.Add('tab'#9'key', 'line'#10'feed');
  O.Add('slash/key', '</script>');
  O.Add('ctl'#1, #31);
  WriteLn(O.AsJSON);
  WriteLn(O.FormatJSON([foSingleLineObject, foDoNotQuoteMembers]));
  D := GetJSON(O.AsJSON);
  WriteLn(D.AsJSON = O.AsJSON, ' ', TJSONObject(D).Strings['tab'#9'key'] = 'line'#10'feed');
  D.Free;
  TJSONString.StrictEscaping := True;
  WriteLn(O.AsJSON);
  TJSONString.StrictEscaping := False;
  O.Free;
end.
