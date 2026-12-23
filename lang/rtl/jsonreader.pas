unit jsonreader;

{ gxPascal's RTL: Free Pascal's jsonreader unit -- JSON text read token by token into calls. TBaseJSONReader
  parses (DoExecute) and calls its abstract KeyValue, StringValue, IntegerValue ... StartObject, EndArray;
  TJSONEventReader calls events for them, TJSONConsumerReader an IJSONConsumer. A number is an Integer, an
  Int64 or a QWord as Free Pascal decides, else a float. Errors raise EJSONParser with Free Pascal's texts
  ('Error at line %d, Pos %d: ...'). Written from Free Pascal's documentation and the behaviour of its fcl-json. }

{$MODE OBJFPC}{$H+}

interface

uses
  Classes, SysUtils, fpjson, jsonscanner;

type
  TBaseJSONReader = class(TObject)
  private
    FScanner: TJSONScanner;
    function GetOptions: TJSONOptions;
    procedure SetOptions(AValue: TJSONOptions);
  protected
    procedure DoError(const Msg: string);
    procedure DoParse(AtCurrent, AllowEOF: Boolean);
    function GetNextToken: TJSONToken;
    function CurrentTokenString: RawByteString;
    function CurrentToken: TJSONToken;
    procedure KeyValue(const AKey: TJSONStringType); virtual; abstract;
    procedure StringValue(const AValue: TJSONStringType); virtual; abstract;
    procedure NullValue; virtual; abstract;
    procedure FloatValue(const AValue: Double); virtual; abstract;
    procedure BooleanValue(const AValue: Boolean); virtual; abstract;
    procedure NumberValue(const AValue: TJSONStringType); virtual; abstract;
    procedure IntegerValue(const AValue: Integer); virtual; abstract;
    procedure Int64Value(const AValue: Int64); virtual; abstract;
    procedure QWordValue(const AValue: QWord); virtual; abstract;
    procedure StartArray; virtual; abstract;
    procedure StartObject; virtual; abstract;
    procedure EndArray; virtual; abstract;
    procedure EndObject; virtual; abstract;
    procedure ParseArray;
    procedure ParseObject;
    procedure ParseNumber;
    procedure DoExecute;
    property Scanner: TJSONScanner read FScanner;
  public
    constructor Create(Source: TStream; AUseUTF8: Boolean = True); overload;
    constructor Create(const Source: RawByteString; AUseUTF8: Boolean = True); overload;
    constructor Create(Source: TStream; AOptions: TJSONOptions); overload;
    constructor Create(const Source: RawByteString; AOptions: TJSONOptions); overload;
    destructor Destroy; override;
    property Options: TJSONOptions read GetOptions write SetOptions;
  end;

  TOnJSONBoolean = procedure(Sender: TObject; const AValue: Boolean) of object;
  TOnJSONFloat = procedure(Sender: TObject; const AValue: TJSONFloat) of object;
  TOnJSONInt64 = procedure(Sender: TObject; const AValue: Int64) of object;
  TOnJSONQWord = procedure(Sender: TObject; const AValue: QWord) of object;
  TOnJSONInteger = procedure(Sender: TObject; const AValue: Integer) of object;
  TOnJSONString = procedure(Sender: TObject; const AValue: TJSONStringType) of object;
  TOnJSONKey = procedure(Sender: TObject; const AKey: TJSONStringType) of object;

  TJSONEventReader = class(TBaseJSONReader)
  private
    FOnBooleanValue: TOnJSONBoolean;
    FOnEndArray: TNotifyEvent;
    FOnEndObject: TNotifyEvent;
    FOnFloatValue: TOnJSONFloat;
    FOnInt64Value: TOnJSONInt64;
    FOnIntegerValue: TOnJSONInteger;
    FOnKeyName: TOnJSONKey;
    FOnNullValue: TNotifyEvent;
    FOnNumberValue: TOnJSONString;
    FOnQWordValue: TOnJSONQWord;
    FOnStartArray: TNotifyEvent;
    FOnStartObject: TNotifyEvent;
    FOnStringValue: TOnJSONString;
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
    procedure Execute;
    property OnNullValue: TNotifyEvent read FOnNullValue write FOnNullValue;
    property OnBooleanValue: TOnJSONBoolean read FOnBooleanValue write FOnBooleanValue;
    property OnNumberValue: TOnJSONString read FOnNumberValue write FOnNumberValue;
    property OnFloatValue: TOnJSONFloat read FOnFloatValue write FOnFloatValue;
    property OnIntegerValue: TOnJSONInteger read FOnIntegerValue write FOnIntegerValue;
    property OnInt64Value: TOnJSONInt64 read FOnInt64Value write FOnInt64Value;
    property OnQWordValue: TOnJSONQWord read FOnQWordValue write FOnQWordValue;
    property OnStringValue: TOnJSONString read FOnStringValue write FOnStringValue;
    property OnKeyName: TOnJSONKey read FOnKeyName write FOnKeyName;
    property OnStartObject: TNotifyEvent read FOnStartObject write FOnStartObject;
    property OnEndObject: TNotifyEvent read FOnEndObject write FOnEndObject;
    property OnStartArray: TNotifyEvent read FOnStartArray write FOnStartArray;
    property OnEndArray: TNotifyEvent read FOnEndArray write FOnEndArray;
  end;

  IJSONConsumer = interface
    ['{60F9D640-2A69-4AAB-8EE1-0DB6DC614D27}']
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

  TJSONConsumerReader = class(TBaseJSONReader)
  private
    FConsumer: IJSONConsumer;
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
    procedure Execute;
    property Consumer: IJSONConsumer read FConsumer write FConsumer;
  end;

  EJSONParser = class(EParserError);

implementation

resourcestring
  SErrUnexpectedEOF = 'Unexpected EOF encountered.';
  SErrUnexpectedToken = 'Unexpected token (%s) encountered.';
  SErrExpectedColon = 'Expected colon (:), got token "%s".';
  SErrExpectedElementName = 'Expected element name, got token "%s"';
  SExpectedCommaorBraceClose = 'Expected comma (,) or square bracket (]), got token "%s".';
  SErrInvalidNumber = 'Number is not an integer or real number: %s';
  SErrNoScanner = 'No scanner. No source specified ?';
  SErrorAt = 'Error at line %d, Pos %d: ';
  SErrGarbageFound = 'Expected EOF, but got %s';

{ A > B as unsigned numbers (spelt out: gxPascal compares QWords as signed ones) }
function QWordAbove(A, B: QWord): Boolean;
begin
  Result := Int64(A xor QWord($8000000000000000)) > Int64(B xor QWord($8000000000000000));
end;

{ Free Pascal's TryStrToQWord and TryStrToInt64 for a number token (digits, '-', '.', 'e') }
function TokenToQWord(const S: string; out Value: QWord): Boolean;
const
  Limit = 1844674407370955161;   { High(QWord) div 10 }
var
  I, D: Integer;
begin
  Result := False;
  Value := 0;
  if S = '' then
    Exit;
  for I := 1 to Length(S) do
  begin
    if not (S[I] in ['0'..'9']) then
      Exit;
    D := Ord(S[I]) - Ord('0');
    if QWordAbove(Value, Limit) or ((Value = Limit) and (D > 5)) then
      Exit;
    Value := Value * 10 + QWord(D);
  end;
  Result := True;
end;

function TokenToInt64(const S: string; out Value: Int64): Boolean;
var
  Q: QWord;
begin
  Result := False;
  Value := 0;
  if (Length(S) < 2) or (S[1] <> '-') then
  begin
    if TokenToQWord(S, Q) and not QWordAbove(Q, QWord(High(Int64))) then
    begin
      Value := Int64(Q);
      Result := True;
    end;
    Exit;
  end;
  if TokenToQWord(Copy(S, 2, MaxInt), Q) and not QWordAbove(Q, QWord(High(Int64)) + 1) then
  begin
    Value := Int64(QWord(0) - Q);
    Result := True;
  end;
end;

{ ---- TBaseJSONReader ---- }

constructor TBaseJSONReader.Create(Source: TStream; AUseUTF8: Boolean = True);
begin
  inherited Create;
  FScanner := TJSONScanner.Create(Source, [joUTF8]);
  if AUseUTF8 then
    Options := Options + [joUTF8];
end;

constructor TBaseJSONReader.Create(const Source: RawByteString; AUseUTF8: Boolean = True);
begin
  inherited Create;
  FScanner := TJSONScanner.Create(Source, [joUTF8]);
  if AUseUTF8 then
    Options := Options + [joUTF8];
end;

constructor TBaseJSONReader.Create(Source: TStream; AOptions: TJSONOptions);
begin
  inherited Create;
  FScanner := TJSONScanner.Create(Source, AOptions);
end;

constructor TBaseJSONReader.Create(const Source: RawByteString; AOptions: TJSONOptions);
begin
  inherited Create;
  FScanner := TJSONScanner.Create(Source, AOptions);
end;

destructor TBaseJSONReader.Destroy;
begin
  FreeAndNil(FScanner);
  inherited Destroy;
end;

function TBaseJSONReader.GetOptions: TJSONOptions;
begin
  Result := FScanner.Options;
end;

procedure TBaseJSONReader.SetOptions(AValue: TJSONOptions);
begin
  FScanner.Options := AValue;
end;

function TBaseJSONReader.CurrentToken: TJSONToken;
begin
  Result := FScanner.CurToken;
end;

function TBaseJSONReader.CurrentTokenString: RawByteString;
begin
  if CurrentToken in [tkString, tkIdentifier, tkNumber, tkComment] then
    Result := FScanner.CurTokenString
  else
    Result := TokenInfos[CurrentToken];
end;

procedure TBaseJSONReader.DoError(const Msg: string);
var
  S: string;
begin
  S := Format(Msg, [CurrentTokenString]);
  S := Format(SErrorAt, [FScanner.CurRow, FScanner.CurColumn]) + S;
  raise EJSONParser.Create(S);
end;

function TBaseJSONReader.GetNextToken: TJSONToken;
begin
  repeat
    Result := FScanner.FetchToken;
  until not (Result in [tkComment, tkWhitespace]);
end;

procedure TBaseJSONReader.DoExecute;
begin
  if FScanner = nil then
    DoError(SErrNoScanner);
  DoParse(False, True);
  if joStrict in Options then
  begin
    repeat
      GetNextToken;
    until CurrentToken <> tkWhitespace;
    if CurrentToken <> tkEOF then
      DoError(Format(SErrGarbageFound, [CurrentTokenString]));
  end;
end;

procedure TBaseJSONReader.DoParse(AtCurrent, AllowEOF: Boolean);
var
  T: TJSONToken;
begin
  if AtCurrent then
    T := FScanner.CurToken
  else
    T := GetNextToken;
  case T of
    tkEOF:
      if not AllowEOF then
        DoError(SErrUnexpectedEOF);
    tkNull: NullValue;
    tkTrue, tkFalse: BooleanValue(T = tkTrue);
    tkString: StringValue(CurrentTokenString);
    tkCurlyBraceOpen: ParseObject;
    tkCurlyBraceClose: DoError(SErrUnexpectedToken);
    tkSquaredBraceOpen: ParseArray;
    tkSquaredBraceClose: DoError(SErrUnexpectedToken);
    tkNumber: ParseNumber;
    tkComma: DoError(SErrUnexpectedToken);
    tkIdentifier: DoError(SErrUnexpectedToken);
  end;
end;

{ an Integer up to MaxInt (and down to -MaxInt), an Int64 beyond, a QWord above High(Int64), else a float }
procedure TBaseJSONReader.ParseNumber;
var
  I64: Int64;
  QW: QWord;
  F: TJSONFloat;
  S: string;
  Code: Integer;
begin
  S := CurrentTokenString;
  NumberValue(S);
  if TokenToQWord(S, QW) then
  begin
    if QWordAbove(QW, QWord(High(Int64))) then
      QWordValue(QW)
    else if QWordAbove(QW, QWord(MaxInt)) then
      Int64Value(Int64(QW))
    else
      IntegerValue(Integer(QW));
  end
  else if TokenToInt64(S, I64) then
  begin
    if (I64 > MaxInt) or (I64 < -MaxInt) then
      Int64Value(I64)
    else
      IntegerValue(Integer(I64));
  end
  else
  begin
    Code := 0;
    Val(S, F, Code);
    if Code <> 0 then
      DoError(SErrInvalidNumber);
    FloatValue(F);
  end;
end;

{ at the opening brace; on exit at the closing one }
procedure TBaseJSONReader.ParseObject;
var
  T: TJSONToken;
  LastComma: Boolean;
begin
  LastComma := False;
  StartObject;
  T := GetNextToken;
  while T <> tkCurlyBraceClose do
  begin
    if (T <> tkString) and (T <> tkIdentifier) then
      DoError(SErrExpectedElementName);
    KeyValue(CurrentTokenString);
    T := GetNextToken;
    if T <> tkColon then
      DoError(SErrExpectedColon);
    DoParse(False, False);
    T := GetNextToken;
    if not (T in [tkComma, tkCurlyBraceClose]) then
      DoError(SExpectedCommaorBraceClose);
    if T = tkComma then
    begin
      T := GetNextToken;
      LastComma := T = tkCurlyBraceClose;
    end;
  end;
  if LastComma and ((joStrict in Options) or not (joIgnoreTrailingComma in Options)) then
    DoError(SErrUnexpectedToken);
  EndObject;
end;

{ at the opening bracket; on exit at the closing one }
procedure TBaseJSONReader.ParseArray;
var
  T: TJSONToken;
  LastComma: Boolean;
begin
  StartArray;
  LastComma := False;
  repeat
    T := GetNextToken;
    if T <> tkSquaredBraceClose then
    begin
      DoParse(True, False);
      T := GetNextToken;
      if not (T in [tkComma, tkSquaredBraceClose]) then
        DoError(SExpectedCommaorBraceClose);
      LastComma := T = tkComma;
    end;
  until T = tkSquaredBraceClose;
  if LastComma and ((joStrict in Options) or not (joIgnoreTrailingComma in Options)) then
    DoError(SErrUnexpectedToken);
  EndArray;
end;

{ ---- TJSONEventReader ---- }

procedure TJSONEventReader.KeyValue(const AKey: TJSONStringType);
begin
  if Assigned(FOnKeyName) then
    FOnKeyName(Self, AKey);
end;

procedure TJSONEventReader.StringValue(const AValue: TJSONStringType);
begin
  if Assigned(FOnStringValue) then
    FOnStringValue(Self, AValue);
end;

procedure TJSONEventReader.NullValue;
begin
  if Assigned(FOnNullValue) then
    FOnNullValue(Self);
end;

procedure TJSONEventReader.FloatValue(const AValue: Double);
begin
  if Assigned(FOnFloatValue) then
    FOnFloatValue(Self, AValue);
end;

procedure TJSONEventReader.BooleanValue(const AValue: Boolean);
begin
  if Assigned(FOnBooleanValue) then
    FOnBooleanValue(Self, AValue);
end;

procedure TJSONEventReader.NumberValue(const AValue: TJSONStringType);
begin
  if Assigned(FOnNumberValue) then
    FOnNumberValue(Self, AValue);
end;

procedure TJSONEventReader.IntegerValue(const AValue: Integer);
begin
  if Assigned(FOnIntegerValue) then
    FOnIntegerValue(Self, AValue);
end;

procedure TJSONEventReader.Int64Value(const AValue: Int64);
begin
  if Assigned(FOnInt64Value) then
    FOnInt64Value(Self, AValue);
end;

procedure TJSONEventReader.QWordValue(const AValue: QWord);
begin
  if Assigned(FOnQWordValue) then
    FOnQWordValue(Self, AValue);
end;

procedure TJSONEventReader.StartArray;
begin
  if Assigned(FOnStartArray) then
    FOnStartArray(Self);
end;

procedure TJSONEventReader.StartObject;
begin
  if Assigned(FOnStartObject) then
    FOnStartObject(Self);
end;

procedure TJSONEventReader.EndArray;
begin
  if Assigned(FOnEndArray) then
    FOnEndArray(Self);
end;

procedure TJSONEventReader.EndObject;
begin
  if Assigned(FOnEndObject) then
    FOnEndObject(Self);
end;

procedure TJSONEventReader.Execute;
begin
  DoExecute;
end;

{ ---- TJSONConsumerReader ---- }

procedure TJSONConsumerReader.KeyValue(const AKey: TJSONStringType);
begin
  if Assigned(FConsumer) then
    FConsumer.KeyName(AKey);
end;

procedure TJSONConsumerReader.StringValue(const AValue: TJSONStringType);
begin
  if Assigned(FConsumer) then
    FConsumer.StringValue(AValue);
end;

procedure TJSONConsumerReader.NullValue;
begin
  if Assigned(FConsumer) then
    FConsumer.NullValue;
end;

procedure TJSONConsumerReader.FloatValue(const AValue: Double);
begin
  if Assigned(FConsumer) then
    FConsumer.FloatValue(AValue);
end;

procedure TJSONConsumerReader.BooleanValue(const AValue: Boolean);
begin
  if Assigned(FConsumer) then
    FConsumer.BooleanValue(AValue);
end;

procedure TJSONConsumerReader.NumberValue(const AValue: TJSONStringType);
begin
  if Assigned(FConsumer) then
    FConsumer.NumberValue(AValue);
end;

procedure TJSONConsumerReader.IntegerValue(const AValue: Integer);
begin
  if Assigned(FConsumer) then
    FConsumer.IntegerValue(AValue);
end;

procedure TJSONConsumerReader.Int64Value(const AValue: Int64);
begin
  if Assigned(FConsumer) then
    FConsumer.Int64Value(AValue);
end;

procedure TJSONConsumerReader.QWordValue(const AValue: QWord);
begin
  if Assigned(FConsumer) then
    FConsumer.QWordValue(AValue);
end;

procedure TJSONConsumerReader.StartArray;
begin
  if Assigned(FConsumer) then
    FConsumer.StartArray;
end;

procedure TJSONConsumerReader.StartObject;
begin
  if Assigned(FConsumer) then
    FConsumer.StartObject;
end;

procedure TJSONConsumerReader.EndArray;
begin
  if Assigned(FConsumer) then
    FConsumer.EndArray;
end;

procedure TJSONConsumerReader.EndObject;
begin
  if Assigned(FConsumer) then
    FConsumer.EndObject;
end;

procedure TJSONConsumerReader.Execute;
begin
  DoExecute;
end;

end.
