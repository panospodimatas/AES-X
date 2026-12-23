unit jsonparser;

{ gxPascal's RTL: Free Pascal's jsonparser unit -- TJSONParser.Parse makes fpjson's TJSONData of JSON text
  (a string or a stream; Options as jsonscanner's). Its initialization installs the handlers fpjson's GetJSON
  calls, so "uses fpjson, jsonparser" is enough for GetJSON. Errors raise EJSONParser.
  Written from Free Pascal's documentation and the behaviour of its fcl-json. }

{$MODE OBJFPC}{$H+}

interface

uses
  Classes, SysUtils, fpjson, jsonscanner, jsonreader;

type
  TJSONParser = class(TBaseJSONReader)
  private
    FStack: array of TJSONData;
    FStackPos: Integer;
    FStruct: TJSONData;
    FValue: TJSONData;
    FKey: TJSONStringType;
    procedure Pop(aType: TJSONType);
    procedure Push(AValue: TJSONData);
    function NewValue(AValue: TJSONData): TJSONData;
  protected
    procedure KeyValue(const AKey: TJSONStringType); override;
    procedure StringValue(const AValue: TJSONStringType); override;
    procedure NullValue; override;
    procedure FloatValue(const AValue: Double); override;
    procedure BooleanValue(const AValue: Boolean); override;
    procedure NumberValue(const AValue: TJSONStringType); override;
    procedure IntegerValue(const AValue: Integer); override;
    procedure Int64Value(const AValue: Int64); override;
    procedure QWordValue(const AValue: QWord); override;
    procedure StartArray; override;
    procedure StartObject; override;
    procedure EndArray; override;
    procedure EndObject; override;
  public
    function Parse: TJSONData;
  end;

  EJSONParser = jsonreader.EJSONParser;

implementation

resourcestring
  SErrStructure = 'Structural error';

procedure DefJSONParserHandler(AStream: TStream; const AUseUTF8: Boolean; out Data: TJSONData);
var
  P: TJSONParser;
  O: TJSONOptions;
begin
  Data := nil;
  O := [];
  if AUseUTF8 then
    Include(O, joUTF8);
  P := TJSONParser.Create(AStream, O);
  try
    Data := P.Parse;
  finally
    P.Free;
  end;
end;

procedure DefJSONStringParserHandler(const S: TJSONStringType; const AUseUTF8: Boolean; out Data: TJSONData);
var
  P: TJSONParser;
  O: TJSONOptions;
begin
  Data := nil;
  O := [];
  if AUseUTF8 then
    Include(O, joUTF8);
  P := TJSONParser.Create(RawByteString(S), O);
  try
    Data := P.Parse;
  finally
    P.Free;
  end;
end;

procedure TJSONParser.Pop(aType: TJSONType);
begin
  if FStackPos = 0 then
    DoError(SErrStructure);
  if FStruct.JSONType <> aType then
    DoError(SErrStructure);
  Dec(FStackPos);
  FStruct := FStack[FStackPos];
end;

procedure TJSONParser.Push(AValue: TJSONData);
begin
  if FStackPos = Length(FStack) then
    SetLength(FStack, FStackPos + 10);
  FStack[FStackPos] := FStruct;
  Inc(FStackPos);
  FStruct := AValue;
end;

{ a value into the object or array being made; the first one is the result }
function TJSONParser.NewValue(AValue: TJSONData): TJSONData;
begin
  Result := AValue;
  if FStruct is TJSONObject then
  begin
    if not (joIgnoreDuplicates in Options) then
    begin
      try
        TJSONObject(FStruct).Add(FKey, AValue);
      except
        AValue.Free;
        raise;
      end;
    end
    else if TJSONObject(FStruct).IndexOfName(FKey) = -1 then
      TJSONObject(FStruct).Add(FKey, AValue)
    else
      AValue.Free;
    FKey := '';
  end
  else if FStruct is TJSONArray then
    TJSONArray(FStruct).Add(AValue);
  if FValue = nil then
    FValue := AValue;
end;

procedure TJSONParser.KeyValue(const AKey: TJSONStringType);
begin
  if (FStruct is TJSONObject) and (FKey = '') then
    FKey := AKey
  else
    DoError('Duplicatekey or no object');
end;

procedure TJSONParser.StringValue(const AValue: TJSONStringType);
begin
  NewValue(CreateJSON(AValue));
end;

procedure TJSONParser.NullValue;
begin
  NewValue(CreateJSON);
end;

procedure TJSONParser.FloatValue(const AValue: Double);
begin
  NewValue(CreateJSON(TJSONFloat(AValue)));
end;

procedure TJSONParser.BooleanValue(const AValue: Boolean);
begin
  NewValue(CreateJSON(AValue));
end;

procedure TJSONParser.NumberValue(const AValue: TJSONStringType);
begin
end;

procedure TJSONParser.IntegerValue(const AValue: Integer);
begin
  NewValue(CreateJSON(AValue));
end;

procedure TJSONParser.Int64Value(const AValue: Int64);
begin
  NewValue(CreateJSON(AValue));
end;

procedure TJSONParser.QWordValue(const AValue: QWord);
begin
  NewValue(CreateJSON(AValue));
end;

procedure TJSONParser.StartArray;
begin
  Push(NewValue(CreateJSONArray([])));
end;

procedure TJSONParser.StartObject;
begin
  Push(NewValue(CreateJSONObject([])));
end;

procedure TJSONParser.EndArray;
begin
  Pop(jtArray);
end;

procedure TJSONParser.EndObject;
begin
  Pop(jtObject);
end;

function TJSONParser.Parse: TJSONData;
begin
  SetLength(FStack, 0);
  FStackPos := 0;
  FValue := nil;
  FStruct := nil;
  try
    DoExecute;
    Result := FValue;
  except
    FreeAndNil(FValue);
    FStackPos := 0;
    SetLength(FStack, 0);
    raise;
  end;
end;

initialization
  if GetJSONParserHandler = nil then
    SetJSONParserHandler(@DefJSONParserHandler);
  if GetJSONStringParserHandler = nil then
    SetJSONStringParserHandler(@DefJSONStringParserHandler);

finalization
  if GetJSONParserHandler = @DefJSONParserHandler then
    SetJSONParserHandler(nil);
  if GetJSONStringParserHandler = @DefJSONStringParserHandler then
    SetJSONStringParserHandler(nil);
end.
