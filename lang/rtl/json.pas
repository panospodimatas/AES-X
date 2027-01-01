unit JSON;
{ gxPascal's own: Delphi's System.JSON - values, objects and arrays made by hand or read from text, found by path and taken
  as any type that fits.  What is put into an object or array is freed with it, unless its Owned is False.

  A text that is no JSON gives nil from ParseJSONValue, or an EJSONParseException where one is asked for. }

{$MODE DELPHI}

interface

uses
  SysUtils, Classes, TypInfo;

type
  EJSONException = class(Exception);

  EJSONParseException = class(EJSONException)
  private
    FPath: string;
    FOffset, FLine, FPosition: Integer;
  public
    property Path: string read FPath;
    { in bytes from 0; the line and the place in it count from 1 }
    property Offset: Integer read FOffset;
    property Line: Integer read FLine;
    property Position: Integer read FPosition;
  end;

  TJSONValue = class;
  TJSONString = class;

  TJSONAncestor = class
  public type
    TJSONOutputOption = (EncodeBelow32, EncodeAbove127);
    TJSONOutputOptions = set of TJSONOutputOption;
  private
    FOwned: Boolean;
  protected
    procedure Put(B: TStringBuilder; Options: TJSONOutputOptions); virtual; abstract;
    { over several lines, its own first one begun }
    procedure PutLines(B: TStringBuilder; Step, Depth: Integer); virtual;
    function IsNull: Boolean; virtual;
  public
    constructor Create;
    { nothing above ASCII's characters, others as \u... }
    function ToJSON: string; overload;
    function ToJSON(Options: TJSONOutputOptions): string; overload;
    function ToString: string; override;
    function Format(Indentation: Integer = 4): string;
    function Value: string; virtual;
    function Clone: TJSONAncestor; virtual; abstract;
    function EstimatedByteSize: Integer; virtual;
    { puts the text's bytes into Data from Offset; the place after them }
    function ToBytes(const Data: TArray<Byte>; Offset: Integer): Integer; virtual;
    property Null: Boolean read IsNull;
    property Owned: Boolean read FOwned write FOwned;
  end;

  TJSONValue = class(TJSONAncestor)
  private
    function GetP(const Path: string): TJSONValue;
  public type
    TJSONParseOption = (IsUTF8, UseBool, RaiseExc);
    TJSONParseOptions = set of TJSONParseOption;
  public
    class function ParseJSONValue(const Data: string; UseBool: Boolean = False; RaiseExc: Boolean = False): TJSONValue; overload; static;
    class function ParseJSONValue(const Data: TArray<Byte>; Offset: Integer; IsUTF8: Boolean = True): TJSONValue; overload; static;
    class function ParseJSONValue(const Data: TArray<Byte>; Offset, ALength: Integer; IsUTF8: Boolean = True): TJSONValue; overload; static;
    class function ParseJSONValueUTF8(const Data: TArray<Byte>; Offset: Integer): TJSONValue; static;
    { 'a.b[2]', 'a["x y"]'; nil where there is none }
    function FindValue(const Path: string): TJSONValue; virtual;
    function TryGetValue<T>(out AValue: T): Boolean; overload;
    function TryGetValue<T>(const APath: string; out AValue: T): Boolean; overload;
    function GetValue<T>(const APath: string = ''): T; overload;
    function GetValue<T>(const APath: string; const ADefaultValue: T): T; overload;
    function AsType<T>: T;
    property P[const Path: string]: TJSONValue read GetP;
  end;

  TJSONString = class(TJSONValue)
  protected
    FValue: string;
    FIsNull: Boolean;
    procedure Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions); override;
    function IsNull: Boolean; override;
  public
    constructor Create; overload;
    constructor Create(const Value: string); overload;
    procedure AddChar(Ch: WideChar);
    function Value: string; override;
    function Clone: TJSONAncestor; override;
  end;

  TJSONNumber = class(TJSONString)
  protected
    procedure Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions); override;
    function GetAsInt: Integer;
    function GetAsInt64: Int64;
    function GetAsDouble: Double;
  public
    constructor Create(const Value: string); overload;
    constructor Create(Value: Integer); overload;
    constructor Create(Value: Int64); overload;
    constructor Create(Value: Double); overload;
    function Clone: TJSONAncestor; override;
    property AsInt: Integer read GetAsInt;
    property AsInt64: Int64 read GetAsInt64;
    property AsDouble: Double read GetAsDouble;
  end;

  TJSONBool = class(TJSONValue)
  private
    FValue: Boolean;
  protected
    procedure Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions); override;
  public
    constructor Create(AValue: Boolean); overload;
    function Value: string; override;
    function Clone: TJSONAncestor; override;
    property AsBoolean: Boolean read FValue;
  end;

  TJSONTrue = class(TJSONBool)
  public
    constructor Create;
    function Clone: TJSONAncestor; override;
  end;

  TJSONFalse = class(TJSONBool)
  public
    constructor Create;
    function Clone: TJSONAncestor; override;
  end;

  TJSONNull = class(TJSONValue)
  protected
    procedure Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions); override;
    function IsNull: Boolean; override;
  public
    function Value: string; override;
    function Clone: TJSONAncestor; override;
  end;

  TJSONPair = class(TJSONAncestor)
  private
    FName: TJSONString;
    FItem: TJSONValue;
    procedure SetName(Value: TJSONString);
    procedure SetItem(Value: TJSONValue);
  protected
    procedure Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions); override;
    procedure PutLines(B: TStringBuilder; Step, Depth: Integer); override;
  public
    constructor Create; overload;
    constructor Create(Str: TJSONString; Value: TJSONValue); overload;
    constructor Create(const Str: string; Value: TJSONValue); overload;
    constructor Create(const Str, Value: string); overload;
    constructor Create(const Str: string; Value: Integer); overload;
    constructor Create(const Str: string; Value: Int64); overload;
    constructor Create(const Str: string; Value: Double); overload;
    constructor Create(const Str: string; Value: Boolean); overload;
    destructor Destroy; override;
    function Clone: TJSONAncestor; override;
    property JsonString: TJSONString read FName write SetName;
    property JsonValue: TJSONValue read FItem write SetItem;
  end;

  TJSONObject = class(TJSONValue)
  public type
    TEnumerator = class
    private
      FObject: TJSONObject;
      FAt: Integer;
    public
      constructor Create(AObject: TJSONObject);
      function GetCurrent: TJSONPair;
      function MoveNext: Boolean;
      property Current: TJSONPair read GetCurrent;
    end;
  private
    FList: TList;
    function GetCount: Integer;
    function GetPair(Index: Integer): TJSONPair;
  protected
    procedure Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions); override;
    procedure PutLines(B: TStringBuilder; Step, Depth: Integer); override;
  public
    constructor Create; overload;
    constructor Create(Pair: TJSONPair); overload;
    destructor Destroy; override;
    function GetEnumerator: TEnumerator;
    function AddPair(Pair: TJSONPair): TJSONObject; overload;
    function AddPair(Str: TJSONString; Val: TJSONValue): TJSONObject; overload;
    function AddPair(const Str: string; Val: TJSONValue): TJSONObject; overload;
    function AddPair(const Str, Val: string): TJSONObject; overload;
    function AddPair(const Str: string; Val: Integer): TJSONObject; overload;
    function AddPair(const Str: string; Val: Int64): TJSONObject; overload;
    function AddPair(const Str: string; Val: Double): TJSONObject; overload;
    function AddPair(const Str: string; Val: Boolean): TJSONObject; overload;
    { the pair, out of the object and the caller's now; nil: none has the name }
    function RemovePair(const PairName: string): TJSONPair;
    function Get(Index: Integer): TJSONPair; overload;
    function Get(const Name: string): TJSONPair; overload;
    function GetValue(const Name: string): TJSONValue; overload;
    function Size: Integer;
    { a text's pairs added to these; the place after it, 0 or less: no JSON object }
    function Parse(const Data: TArray<Byte>; Pos: Integer; UseBool: Boolean = False): Integer;
    function Clone: TJSONAncestor; override;
    property Count: Integer read GetCount;
    property Pairs[Index: Integer]: TJSONPair read GetPair;
    property Values[const Name: string]: TJSONValue read GetValue;
  end;

  TJSONArray = class(TJSONValue)
  public type
    TEnumerator = class
    private
      FArray: TJSONArray;
      FAt: Integer;
    public
      constructor Create(AArray: TJSONArray);
      function GetCurrent: TJSONValue;
      function MoveNext: Boolean;
      property Current: TJSONValue read GetCurrent;
    end;
  private
    FList: TList;
    function GetCount: Integer;
    function GetItem(Index: Integer): TJSONValue;
  protected
    procedure Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions); override;
    procedure PutLines(B: TStringBuilder; Step, Depth: Integer); override;
  public
    constructor Create; overload;
    constructor Create(FirstElem: TJSONValue); overload;
    constructor Create(FirstElem, SecondElem: TJSONValue); overload;
    constructor Create(const FirstElem, SecondElem: string); overload;
    destructor Destroy; override;
    function GetEnumerator: TEnumerator;
    procedure AddElement(Element: TJSONValue);
    function Add(const Element: string): TJSONArray; overload;
    function Add(Element: Integer): TJSONArray; overload;
    function Add(Element: Int64): TJSONArray; overload;
    function Add(Element: Double): TJSONArray; overload;
    function Add(Element: Boolean): TJSONArray; overload;
    function Add(Element: TJSONObject): TJSONArray; overload;
    function Add(Element: TJSONArray): TJSONArray; overload;
    { the element, out of the array and the caller's now }
    function Remove(Index: Integer): TJSONValue;
    procedure SetElements(AList: TList);
    function Get(Index: Integer): TJSONValue;
    function Size: Integer;
    function Clone: TJSONAncestor; override;
    property Count: Integer read GetCount;
    property Items[Index: Integer]: TJSONValue read GetItem;
  end;

{ a value as the type of Info, put at Dest; False: it does not fit (what GetValue's T goes through) }
function JSONValueTo(Value: TJSONValue; Info: PTypeInfo; Dest: Pointer): Boolean;
procedure JSONNoValue(const Path: string; Found: Boolean);
function GetJSONFormat: TFormatSettings;

implementation

uses
  Character, DateUtils;

const
  MaxNesting = 1000;
  Hex: array[0..15] of Char = '0123456789abcdef';

procedure np_rtti_dsetlength(P: Pointer; N: Int64; ElSize: Int64; Ops: Pointer); external;
function np_rtti_ops(Which: LongInt): Pointer; external;

function GetJSONFormat: TFormatSettings;
begin
  Result := DefaultFormatSettings;
  Result.DecimalSeparator := '.';
  Result.ThousandSeparator := #0;
end;

{ TJSONAncestor }

constructor TJSONAncestor.Create;
begin
  inherited Create;
  FOwned := True;
end;

function TJSONAncestor.IsNull: Boolean;
begin
  Result := False;
end;

function TJSONAncestor.Value: string;
begin
  Result := '';
end;

procedure TJSONAncestor.PutLines(B: TStringBuilder; Step, Depth: Integer);
begin
  Put(B, []);
end;

function TJSONAncestor.ToJSON(Options: TJSONOutputOptions): string;
var
  B: TStringBuilder;
begin
  B := TStringBuilder.Create;
  try
    Put(B, Options);
    Result := B.ToString;
  finally
    B.Free;
  end;
end;

function TJSONAncestor.ToJSON: string;
begin
  Result := ToJSON([EncodeBelow32, EncodeAbove127]);
end;

function TJSONAncestor.ToString: string;
begin
  Result := ToJSON([EncodeBelow32]);
end;

function TJSONAncestor.Format(Indentation: Integer): string;
var
  B: TStringBuilder;
begin
  B := TStringBuilder.Create;
  try
    PutLines(B, Indentation, 0);
    Result := B.ToString;
  finally
    B.Free;
  end;
end;

function TJSONAncestor.EstimatedByteSize: Integer;
begin
  Result := Length(ToJSON);
end;

function TJSONAncestor.ToBytes(const Data: TArray<Byte>; Offset: Integer): Integer;
var
  S: string;
  I: Integer;
begin
  S := ToJSON;
  for I := 1 to Length(S) do
    Data[Offset + I - 1] := Ord(S[I]);
  Result := Offset + Length(S);
end;

procedure PutText(B: TStringBuilder; const S: string; Above127: Boolean);
var
  I, From, N: Integer;
  C: LongWord;

  procedure Unit16(V: LongWord);
  begin
    B.Append('\u');
    B.Append(Hex[V shr 12]);
    B.Append(Hex[(V shr 8) and 15]);
    B.Append(Hex[(V shr 4) and 15]);
    B.Append(Hex[V and 15]);
  end;

  procedure Plain;
  begin
    if I > From then
      B.Append(Copy(S, From, I - From));
  end;

begin
  B.Append('"');
  I := 1;
  From := 1;
  while I <= Length(S) do
  begin
    if (S[I] >= ' ') and (S[I] <> '"') and (S[I] <> '\') and ((Ord(S[I]) < 127) or not Above127) then
    begin
      Inc(I);
      Continue;
    end;
    Plain;
    N := 1;
    case S[I] of
      '"': B.Append('\"');
      '\': B.Append('\\');
      #8: B.Append('\b');
      #9: B.Append('\t');
      #10: B.Append('\n');
      #12: B.Append('\f');
      #13: B.Append('\r');
    else
      C := LongWord(ConvertToUtf32(S, I, N));
      if C >= $10000 then
      begin
        Unit16($D800 + (C - $10000) shr 10);
        Unit16($DC00 + (C - $10000) and $3FF);
      end
      else
        Unit16(C);
    end;
    Inc(I, N);
    From := I;
  end;
  Plain;
  B.Append('"');
end;

procedure NewLine(B: TStringBuilder; Blanks: Integer);
begin
  B.Append(sLineBreak);
  B.Append(StringOfChar(' ', Blanks));
end;

{ reading }

type
  TReader = class
  public
    S: string;
    At, Depth: Integer;
    Error, Path: string;
    Bool: Boolean;
    function Fail(const Msg: string): TJSONValue;
    procedure Blank;
    function Text(out V: string): Boolean;
    function Number: TJSONValue;
    function Item: TJSONValue;
    function ReadObject(O: TJSONObject): Boolean;
  end;

function TReader.Fail(const Msg: string): TJSONValue;
begin
  if Error = '' then
    Error := Msg;
  Result := nil;
end;

procedure TReader.Blank;
begin
  while (At <= Length(S)) and (S[At] in [' ', #9, #10, #13]) do
    Inc(At);
end;

function TReader.Text(out V: string): Boolean;
var
  From: Integer;
  C, D: LongWord;

  function Four(out C: LongWord): Boolean;
  var
    I, N: Integer;
  begin
    C := 0;
    Result := At + 3 <= Length(S);
    if Result then
      for I := 0 to 3 do
      begin
        case S[At + I] of
          '0'..'9': N := Ord(S[At + I]) - 48;
          'A'..'F': N := Ord(S[At + I]) - 55;
          'a'..'f': N := Ord(S[At + I]) - 87;
        else
          Exit(False);
        end;
        C := C * 16 + LongWord(N);
      end;
    if Result then
      Inc(At, 4);
  end;

begin
  V := '';
  Result := False;
  Inc(At);
  From := At;
  while True do
  begin
    if At > Length(S) then
    begin
      Fail('the string has no end');
      Exit;
    end;
    case S[At] of
      '"':
        begin
          V := V + Copy(S, From, At - From);
          Inc(At);
          Exit(True);
        end;
      #0..#31:
        begin
          Fail('a control character in a string');
          Exit;
        end;
      '\':
        begin
          V := V + Copy(S, From, At - From);
          Inc(At);
          if At > Length(S) then
            Continue;
          Inc(At);
          case S[At - 1] of
            '"', '\', '/': V := V + S[At - 1];
            'b': V := V + #8;
            'f': V := V + #12;
            'n': V := V + #10;
            'r': V := V + #13;
            't': V := V + #9;
            'u':
              begin
                if not Four(C) then
                begin
                  Fail('\u needs four hexadecimal digits');
                  Exit;
                end;
                if (C >= $D800) and (C < $DC00) and (Copy(S, At, 2) = '\u') then
                begin
                  Inc(At, 2);
                  if not Four(D) then
                  begin
                    Fail('\u needs four hexadecimal digits');
                    Exit;
                  end;
                  if (D >= $DC00) and (D < $E000) then
                    C := $10000 + (C - $D800) shl 10 + (D - $DC00)
                  else
                  begin
                    V := V + #$EF#$BF#$BD;
                    C := D;
                  end;
                end;
                { (half of a pair alone is no character) }
                if (C >= $D800) and (C < $E000) then
                  C := $FFFD;
                V := V + ConvertFromUtf32(UCS4Char(C));
              end;
          else
            begin
              Dec(At);
              Fail('unknown escape in a string');
              Exit;
            end;
          end;
          From := At;
        end;
    else
      Inc(At);
    end;
  end;
end;

function TReader.Number: TJSONValue;
var
  From: Integer;

  function Digits: Boolean;
  begin
    Result := (At <= Length(S)) and (S[At] in ['0'..'9']);
    while (At <= Length(S)) and (S[At] in ['0'..'9']) do
      Inc(At);
  end;

begin
  From := At;
  if S[At] = '-' then
    Inc(At);
  if (At <= Length(S)) and (S[At] = '0') then
    Inc(At)
  else if not Digits then
    Exit(Fail('a number needs a digit'));
  if (At <= Length(S)) and (S[At] = '.') then
  begin
    Inc(At);
    if not Digits then
      Exit(Fail('a number needs a digit'));
  end;
  if (At <= Length(S)) and (S[At] in ['e', 'E']) then
  begin
    Inc(At);
    if (At <= Length(S)) and (S[At] in ['+', '-']) then
      Inc(At);
    if not Digits then
      Exit(Fail('a number needs a digit'));
  end;
  Result := TJSONNumber.Create(Copy(S, From, At - From));
end;

{ the pairs from the opening brace on into O }
function TReader.ReadObject(O: TJSONObject): Boolean;
var
  Name: string;
  V: TJSONValue;
begin
  Result := False;
  Inc(At);
  Blank;
  if (At <= Length(S)) and (S[At] = '}') then
  begin
    Inc(At);
    Exit(True);
  end;
  while True do
  begin
    Blank;
    if (At > Length(S)) or (S[At] <> '"') then
    begin
      Fail('a name in "" expected');
      Exit;
    end;
    if not Text(Name) then
      Exit;
    Blank;
    if (At > Length(S)) or (S[At] <> ':') then
    begin
      Fail(''':'' expected');
      Exit;
    end;
    Inc(At);
    V := Item;
    if V = nil then
    begin
      if (Path <> '') and (Path[1] <> '[') then
        Path := '.' + Path;
      Path := Name + Path;
      Exit;
    end;
    O.AddPair(Name, V);
    Blank;
    if (At <= Length(S)) and (S[At] = ',') then
    begin
      Inc(At);
      Continue;
    end;
    if (At > Length(S)) or (S[At] <> '}') then
    begin
      Fail(''','' or ''}'' expected');
      Exit;
    end;
    Inc(At);
    Exit(True);
  end;
end;

function TReader.Item: TJSONValue;
var
  T: string;
  O: TJSONObject;
  A: TJSONArray;
  V: TJSONValue;
begin
  Blank;
  if At > Length(S) then
    Exit(Fail('a value expected'));
  case S[At] of
    '"':
      begin
        if not Text(T) then
          Exit(nil);
        Result := TJSONString.Create(T);
      end;
    '-', '0'..'9': Result := Number;
    '{', '[':
      begin
        Inc(Depth);
        if Depth > MaxNesting then
          Exit(Fail('nested too deep'));
        if S[At] = '{' then
        begin
          O := TJSONObject.Create;
          if not ReadObject(O) then
            FreeAndNil(O);
          Result := O;
        end
        else
        begin
          A := TJSONArray.Create;
          Result := A;
          Inc(At);
          Blank;
          if (At <= Length(S)) and (S[At] = ']') then
            Inc(At)
          else
            while True do
            begin
              V := Item;
              if V = nil then
              begin
                if (Path <> '') and (Path[1] <> '[') then
                  Path := '.' + Path;
                Path := '[' + IntToStr(A.Count) + ']' + Path;
              end
              else
              begin
                A.AddElement(V);
                Blank;
                if (At <= Length(S)) and (S[At] = ',') then
                begin
                  Inc(At);
                  Continue;
                end;
                if (At <= Length(S)) and (S[At] = ']') then
                begin
                  Inc(At);
                  Break;
                end;
                Fail(''','' or '']'' expected');
              end;
              A.Free;
              Exit(nil);
            end;
        end;
        Dec(Depth);
      end;
  else
    if Copy(S, At, 4) = 'true' then
    begin
      Inc(At, 4);
      if Bool then
        Result := TJSONBool.Create(True)
      else
        Result := TJSONTrue.Create;
    end
    else if Copy(S, At, 5) = 'false' then
    begin
      Inc(At, 5);
      if Bool then
        Result := TJSONBool.Create(False)
      else
        Result := TJSONFalse.Create;
    end
    else if Copy(S, At, 4) = 'null' then
    begin
      Inc(At, 4);
      Result := TJSONNull.Create;
    end
    else
      Result := Fail('a value expected');
  end;
end;

{ TJSONValue }

class function TJSONValue.ParseJSONValue(const Data: string; UseBool: Boolean; RaiseExc: Boolean): TJSONValue;
var
  R: TReader;
  E: EJSONParseException;
  I: Integer;
begin
  R := TReader.Create;
  try
    R.S := Data;
    R.At := 1;
    R.Bool := UseBool;
    { (a UTF-8 file's first mark) }
    if Copy(Data, 1, 3) = #$EF#$BB#$BF then
      R.At := 4;
    Result := R.Item;
    if Result <> nil then
    begin
      R.Blank;
      if R.At <= Length(Data) then
      begin
        FreeAndNil(Result);
        R.Fail('text after the value');
      end;
    end;
    if (Result = nil) and RaiseExc then
    begin
      E := EJSONParseException.Create('');
      E.FPath := R.Path;
      E.FOffset := R.At - 1;
      E.FLine := 1;
      E.FPosition := 1;
      for I := 1 to R.At - 1 do
        if (I <= Length(Data)) and (Data[I] = #10) then
        begin
          Inc(E.FLine);
          E.FPosition := 1;
        end
        else
          Inc(E.FPosition);
      E.Message := SysUtils.Format('Error parsing JSON: %s. Path ''%s'', line %d, position %d (offset %d)', [R.Error, R.Path, E.FLine, E.FPosition,
        E.FOffset]);
      raise E;
    end;
  finally
    R.Free;
  end;
end;

class function TJSONValue.ParseJSONValue(const Data: TArray<Byte>; Offset, ALength: Integer; IsUTF8: Boolean): TJSONValue;
var
  S: string;
begin
  if ALength > Length(Data) - Offset then
    ALength := Length(Data) - Offset;
  if (ALength <= 0) or (Offset < 0) then
    Exit(nil);
  if IsUTF8 then
    S := TEncoding.UTF8.GetString(Data, Offset, ALength)
  else
    S := TEncoding.Default.GetString(Data, Offset, ALength);
  Result := ParseJSONValue(S);
end;

class function TJSONValue.ParseJSONValue(const Data: TArray<Byte>; Offset: Integer; IsUTF8: Boolean): TJSONValue;
begin
  Result := ParseJSONValue(Data, Offset, Length(Data) - Offset, IsUTF8);
end;

class function TJSONValue.ParseJSONValueUTF8(const Data: TArray<Byte>; Offset: Integer): TJSONValue;
begin
  Result := ParseJSONValue(Data, Offset, Length(Data) - Offset, True);
end;

function TJSONValue.FindValue(const Path: string): TJSONValue;
var
  At, From, N: Integer;
  Name: string;
  Q: Char;
begin
  Result := Self;
  At := 1;
  while (At <= Length(Path)) and (Result <> nil) do
  begin
    if Path[At] = '[' then
    begin
      Inc(At);
      if At > Length(Path) then
        Exit(nil);
      if Path[At] in ['"', ''''] then
      begin
        Q := Path[At];
        Inc(At);
        From := At;
        while (At <= Length(Path)) and (Path[At] <> Q) do
          Inc(At);
        Name := Copy(Path, From, At - From);
        Inc(At);
        if not (Result is TJSONObject) then
          Exit(nil);
        Result := TJSONObject(Result).GetValue(Name);
      end
      else
      begin
        From := At;
        while (At <= Length(Path)) and (Path[At] <> ']') do
          Inc(At);
        if not (Result is TJSONArray) or not TryStrToInt(Copy(Path, From, At - From), N) or (N < 0) or (N >= TJSONArray(Result).Count) then
          Exit(nil);
        Result := TJSONArray(Result).Items[N];
      end;
      if (At > Length(Path)) or (Path[At] <> ']') then
        Exit(nil);
      Inc(At);
    end
    else
    begin
      if Path[At] = '.' then
        Inc(At);
      From := At;
      while (At <= Length(Path)) and not (Path[At] in ['.', '[']) do
        Inc(At);
      if (At = From) or not (Result is TJSONObject) then
        Exit(nil);
      Result := TJSONObject(Result).GetValue(Copy(Path, From, At - From));
    end;
  end;
end;

procedure JSONNoValue(const Path: string; Found: Boolean);
begin
  if Found then
    raise EJSONException.CreateFmt('The value at ''%s'' cannot be had as this type', [Path]);
  raise EJSONException.CreateFmt('Value ''%s'' not found', [Path]);
end;

function TJSONValue.GetP(const Path: string): TJSONValue;
begin
  Result := FindValue(Path);
  if Result = nil then
    JSONNoValue(Path, False);
end;

function TJSONValue.TryGetValue<T>(const APath: string; out AValue: T): Boolean;
var
  V: TJSONValue;
begin
  AValue := Default(T);
  V := FindValue(APath);
  Result := (V <> nil) and JSONValueTo(V, TypeInfo(T), @AValue);
end;

function TJSONValue.TryGetValue<T>(out AValue: T): Boolean;
begin
  AValue := Default(T);
  Result := JSONValueTo(Self, TypeInfo(T), @AValue);
end;

function TJSONValue.GetValue<T>(const APath: string): T;
var
  V: TJSONValue;
begin
  Result := Default(T);
  V := FindValue(APath);
  if (V = nil) or not JSONValueTo(V, TypeInfo(T), @Result) then
    JSONNoValue(APath, V <> nil);
end;

function TJSONValue.GetValue<T>(const APath: string; const ADefaultValue: T): T;
var
  V: TJSONValue;
begin
  Result := Default(T);
  V := FindValue(APath);
  if (V = nil) or not JSONValueTo(V, TypeInfo(T), @Result) then
    Result := ADefaultValue;
end;

function TJSONValue.AsType<T>: T;
begin
  Result := Default(T);
  if not JSONValueTo(Self, TypeInfo(T), @Result) then
    JSONNoValue('', True);
end;

function JSONValueTo(Value: TJSONValue; Info: PTypeInfo; Dest: Pointer): Boolean;
var
  D: PTypeData;
  S: string;
  F: Double;
  N: Int64;
  I: Integer;
  B: Boolean;
  When: TDateTime;
  A: TJSONArray;
  Ops: Pointer;
begin
  Result := False;
  D := GetTypeData(Info);
  S := Value.Value;
  case Info^.Kind of
    tkClass:
      begin
        Result := Value.InheritsFrom(D^.ClassType);
        if Result then
          PPointer(Dest)^ := Pointer(Value)
        else
          Result := Value is TJSONNull; { (nil) }
      end;
    tkAString, tkLString, tkWString, tkUString:
      begin
        Result := not (Value is TJSONObject) and not (Value is TJSONArray);
        if Value.Null then
          S := '';
        if Result then
          PString(Dest)^ := S;
      end;
    tkChar:
      begin
        Result := (Value is TJSONString) and (Length(S) = 1);
        if Result then
          PChar(Dest)^ := S[1];
      end;
    tkBool:
      begin
        Result := (Value is TJSONBool) or (Value is TJSONString);
        if Value is TJSONBool then
          B := TJSONBool(Value).AsBoolean
        else
          Result := Result and TryStrToBool(S, B);
        if Result then
          PBoolean(Dest)^ := B;
      end;
    tkInteger, tkInt64, tkQWord:
      begin
        if not (Value is TJSONString) then
          Exit;
        Result := TryStrToInt64(S, N);
        { 1E3, 5.0: whole all the same }
        if not Result and (Value is TJSONNumber) and TryStrToFloat(S, F, GetJSONFormat) and (Frac(F) = 0) and (Abs(F) < 9.2E18) then
        begin
          N := Trunc(F);
          Result := True;
        end;
        if Result then
          case D^.OrdType of
            otSByte, otUByte: PByte(Dest)^ := Byte(N);
            otSWord, otUWord: PWord(Dest)^ := Word(N);
            otSLong, otULong:
              if Info^.Kind = tkInteger then
              begin
                if (D^.OrdType = otSLong) and ((N < Low(LongInt)) or (N > High(LongInt))) then
                  Exit(False);
                PLongWord(Dest)^ := LongWord(N);
              end
              else
                PInt64(Dest)^ := N;
          else
            PInt64(Dest)^ := N;
          end;
      end;
    tkEnumeration:
      begin
        if Value is TJSONNumber then
          I := TJSONNumber(Value).AsInt
        else if Value is TJSONString then
          I := GetEnumValue(Info, S)
        else
          Exit;
        Result := (I >= D^.MinValue) and (I <= D^.MaxValue);
        if Result then
          case D^.OrdType of
            otSByte, otUByte: PByte(Dest)^ := Byte(I);
            otSWord, otUWord: PWord(Dest)^ := Word(I);
          else
            PLongInt(Dest)^ := I;
          end;
      end;
    tkFloat:
      begin
        if not (Value is TJSONString) then
          Exit;
        Result := TryStrToFloat(S, F, GetJSONFormat);
        if not Result and ((Info = TypeInfo(TDateTime)) or (Info = TypeInfo(TDate)) or (Info = TypeInfo(TTime))) then
        begin
          Result := TryISO8601ToDate(S, When);
          F := When;
        end;
        if Result then
          case D^.FloatType of
            ftSingle: PSingle(Dest)^ := F;
            ftCurr: PCurrency(Dest)^ := F;
            ftComp: PInt64(Dest)^ := Round(F);
          else
            PDouble(Dest)^ := F;
          end;
      end;
    tkDynArray:
      begin
        if Value is TJSONNull then
          Exit(True);
        if not (Value is TJSONArray) then
          Exit;
        A := TJSONArray(Value);
        case D^.ElType2^.Kind of
          tkAString, tkLString, tkWString, tkUString: Ops := np_rtti_ops(0);
          tkInteger, tkInt64, tkQWord, tkFloat, tkBool, tkEnumeration, tkClass, tkChar: Ops := nil;
        else
          Exit;
        end;
        np_rtti_dsetlength(Dest, A.Count, D^.elSize, Ops);
        for I := 0 to A.Count - 1 do
          if not JSONValueTo(A.Items[I], D^.ElType2, PPByte(Dest)^ + I * D^.elSize) then
            Exit;
        Result := True;
      end;
  end;
end;

{ TJSONString }

constructor TJSONString.Create;
begin
  inherited Create;
  FIsNull := True;
end;

constructor TJSONString.Create(const Value: string);
begin
  inherited Create;
  FValue := Value;
end;

function TJSONString.IsNull: Boolean;
begin
  Result := FIsNull;
end;

procedure TJSONString.AddChar(Ch: WideChar);
begin
  FIsNull := False;
  FValue := FValue + string(WideString(Ch));
end;

function TJSONString.Value: string;
begin
  Result := FValue;
end;

procedure TJSONString.Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions);
begin
  if FIsNull then
    B.Append('null')
  else
    PutText(B, FValue, TJSONAncestor.TJSONOutputOption.EncodeAbove127 in Options);
end;

function TJSONString.Clone: TJSONAncestor;
begin
  if FIsNull then
    Result := TJSONString.Create
  else
    Result := TJSONString.Create(FValue);
end;

{ TJSONNumber }

constructor TJSONNumber.Create(const Value: string);
begin
  inherited Create(Value);
end;

constructor TJSONNumber.Create(Value: Integer);
begin
  inherited Create(IntToStr(Value));
end;

constructor TJSONNumber.Create(Value: Int64);
begin
  inherited Create(IntToStr(Value));
end;

constructor TJSONNumber.Create(Value: Double);
begin
  inherited Create(FloatToStr(Value, GetJSONFormat));
end;

procedure TJSONNumber.Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions);
begin
  B.Append(FValue);
end;

function TJSONNumber.Clone: TJSONAncestor;
begin
  Result := TJSONNumber.Create(FValue);
end;

function TJSONNumber.GetAsInt64: Int64;
begin
  if not JSONValueTo(Self, TypeInfo(Int64), @Result) then
    raise EConvertError.CreateFmt('''%s'' is not a valid integer value', [FValue]);
end;

function TJSONNumber.GetAsInt: Integer;
begin
  if not JSONValueTo(Self, TypeInfo(Integer), @Result) then
    raise EConvertError.CreateFmt('''%s'' is not a valid integer value', [FValue]);
end;

function TJSONNumber.GetAsDouble: Double;
begin
  Result := StrToFloat(FValue, GetJSONFormat);
end;

{ TJSONBool }

constructor TJSONBool.Create(AValue: Boolean);
begin
  inherited Create;
  FValue := AValue;
end;

function TJSONBool.Value: string;
begin
  if FValue then
    Result := 'true'
  else
    Result := 'false';
end;

procedure TJSONBool.Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions);
begin
  B.Append(Value);
end;

function TJSONBool.Clone: TJSONAncestor;
begin
  Result := TJSONBool.Create(FValue);
end;

constructor TJSONTrue.Create;
begin
  inherited Create(True);
end;

function TJSONTrue.Clone: TJSONAncestor;
begin
  Result := TJSONTrue.Create;
end;

constructor TJSONFalse.Create;
begin
  inherited Create(False);
end;

function TJSONFalse.Clone: TJSONAncestor;
begin
  Result := TJSONFalse.Create;
end;

{ TJSONNull }

function TJSONNull.IsNull: Boolean;
begin
  Result := True;
end;

function TJSONNull.Value: string;
begin
  Result := 'null';
end;

procedure TJSONNull.Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions);
begin
  B.Append('null');
end;

function TJSONNull.Clone: TJSONAncestor;
begin
  Result := TJSONNull.Create;
end;

{ TJSONPair }

constructor TJSONPair.Create;
begin
  inherited Create;
end;

constructor TJSONPair.Create(Str: TJSONString; Value: TJSONValue);
begin
  inherited Create;
  FName := Str;
  FItem := Value;
end;

constructor TJSONPair.Create(const Str: string; Value: TJSONValue);
begin
  Create(TJSONString.Create(Str), Value);
end;

constructor TJSONPair.Create(const Str, Value: string);
begin
  Create(TJSONString.Create(Str), TJSONString.Create(Value));
end;

constructor TJSONPair.Create(const Str: string; Value: Integer);
begin
  Create(TJSONString.Create(Str), TJSONNumber.Create(Value));
end;

constructor TJSONPair.Create(const Str: string; Value: Int64);
begin
  Create(TJSONString.Create(Str), TJSONNumber.Create(Value));
end;

constructor TJSONPair.Create(const Str: string; Value: Double);
begin
  Create(TJSONString.Create(Str), TJSONNumber.Create(Value));
end;

constructor TJSONPair.Create(const Str: string; Value: Boolean);
begin
  Create(TJSONString.Create(Str), TJSONBool.Create(Value));
end;

destructor TJSONPair.Destroy;
begin
  SetName(nil);
  SetItem(nil);
  inherited Destroy;
end;

procedure TJSONPair.SetName(Value: TJSONString);
begin
  if Value = FName then
    Exit;
  if (FName <> nil) and FName.Owned then
    FName.Free;
  FName := Value;
end;

procedure TJSONPair.SetItem(Value: TJSONValue);
begin
  if Value = FItem then
    Exit;
  if (FItem <> nil) and FItem.Owned then
    FItem.Free;
  FItem := Value;
end;

procedure TJSONPair.Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions);
begin
  if FName <> nil then
    FName.Put(B, Options);
  B.Append(':');
  if FItem <> nil then
    FItem.Put(B, Options)
  else
    B.Append('null');
end;

procedure TJSONPair.PutLines(B: TStringBuilder; Step, Depth: Integer);
begin
  if FName <> nil then
    FName.Put(B, []);
  B.Append(': ');
  if FItem <> nil then
    FItem.PutLines(B, Step, Depth)
  else
    B.Append('null');
end;

function TJSONPair.Clone: TJSONAncestor;
var
  P: TJSONPair;
begin
  P := TJSONPair.Create;
  if FName <> nil then
    P.FName := TJSONString(FName.Clone);
  if FItem <> nil then
    P.FItem := TJSONValue(FItem.Clone);
  Result := P;
end;

{ TJSONObject }

constructor TJSONObject.TEnumerator.Create(AObject: TJSONObject);
begin
  inherited Create;
  FObject := AObject;
  FAt := -1;
end;

function TJSONObject.TEnumerator.GetCurrent: TJSONPair;
begin
  Result := FObject.Pairs[FAt];
end;

function TJSONObject.TEnumerator.MoveNext: Boolean;
begin
  Inc(FAt);
  Result := FAt < FObject.Count;
end;

constructor TJSONObject.Create;
begin
  inherited Create;
  FList := TList.Create;
end;

constructor TJSONObject.Create(Pair: TJSONPair);
begin
  Create;
  if Pair <> nil then
    AddPair(Pair);
end;

destructor TJSONObject.Destroy;
var
  I: Integer;
begin
  if FList <> nil then
    for I := 0 to FList.Count - 1 do
      if (FList[I] <> nil) and TJSONPair(FList[I]).Owned then
        TJSONPair(FList[I]).Free;
  FList.Free;
  inherited Destroy;
end;

function TJSONObject.GetEnumerator: TEnumerator;
begin
  Result := TEnumerator.Create(Self);
end;

function TJSONObject.GetCount: Integer;
begin
  Result := FList.Count;
end;

function TJSONObject.Size: Integer;
begin
  Result := FList.Count;
end;

function TJSONObject.GetPair(Index: Integer): TJSONPair;
begin
  Result := TJSONPair(FList[Index]);
end;

function TJSONObject.Get(Index: Integer): TJSONPair;
begin
  Result := nil;
  if (Index >= 0) and (Index < Count) then
    Result := TJSONPair(FList[Index]);
end;

function TJSONObject.Get(const Name: string): TJSONPair;
var
  I: Integer;
begin
  for I := 0 to FList.Count - 1 do
  begin
    Result := TJSONPair(FList[I]);
    if (Result.FName <> nil) and (Result.FName.FValue = Name) then
      Exit;
  end;
  Result := nil;
end;

function TJSONObject.GetValue(const Name: string): TJSONValue;
var
  P: TJSONPair;
begin
  P := Get(Name);
  Result := nil;
  if P <> nil then
    Result := P.FItem;
end;

function TJSONObject.AddPair(Pair: TJSONPair): TJSONObject;
begin
  if Pair <> nil then
    FList.Add(Pair);
  Result := Self;
end;

function TJSONObject.AddPair(Str: TJSONString; Val: TJSONValue): TJSONObject;
begin
  Result := AddPair(TJSONPair.Create(Str, Val));
end;

function TJSONObject.AddPair(const Str: string; Val: TJSONValue): TJSONObject;
begin
  Result := AddPair(TJSONPair.Create(Str, Val));
end;

function TJSONObject.AddPair(const Str, Val: string): TJSONObject;
begin
  Result := AddPair(TJSONPair.Create(Str, Val));
end;

function TJSONObject.AddPair(const Str: string; Val: Integer): TJSONObject;
begin
  Result := AddPair(TJSONPair.Create(Str, Val));
end;

function TJSONObject.AddPair(const Str: string; Val: Int64): TJSONObject;
begin
  Result := AddPair(TJSONPair.Create(Str, Val));
end;

function TJSONObject.AddPair(const Str: string; Val: Double): TJSONObject;
begin
  Result := AddPair(TJSONPair.Create(Str, Val));
end;

function TJSONObject.AddPair(const Str: string; Val: Boolean): TJSONObject;
begin
  Result := AddPair(TJSONPair.Create(Str, Val));
end;

function TJSONObject.RemovePair(const PairName: string): TJSONPair;
begin
  Result := Get(PairName);
  if Result <> nil then
    FList.Remove(Result);
end;

function TJSONObject.Parse(const Data: TArray<Byte>; Pos: Integer; UseBool: Boolean): Integer;
var
  R: TReader;
begin
  R := TReader.Create;
  try
    R.S := TEncoding.UTF8.GetString(Data, Pos, Length(Data) - Pos);
    R.At := 1;
    R.Bool := UseBool;
    R.Blank;
    if (R.At > Length(R.S)) or (R.S[R.At] <> '{') or not R.ReadObject(Self) then
      Result := -(Pos + R.At - 1)
    else
      Result := Pos + R.At - 1;
  finally
    R.Free;
  end;
end;

procedure TJSONObject.Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions);
var
  I: Integer;
begin
  B.Append('{');
  for I := 0 to FList.Count - 1 do
  begin
    if I > 0 then
      B.Append(',');
    TJSONPair(FList[I]).Put(B, Options);
  end;
  B.Append('}');
end;

procedure TJSONObject.PutLines(B: TStringBuilder; Step, Depth: Integer);
var
  I: Integer;
begin
  B.Append('{');
  for I := 0 to FList.Count - 1 do
  begin
    if I > 0 then
      B.Append(',');
    NewLine(B, (Depth + 1) * Step);
    TJSONPair(FList[I]).PutLines(B, Step, Depth + 1);
  end;
  if FList.Count > 0 then
    NewLine(B, Depth * Step);
  B.Append('}');
end;

function TJSONObject.Clone: TJSONAncestor;
var
  O: TJSONObject;
  I: Integer;
begin
  O := TJSONObject.Create;
  for I := 0 to FList.Count - 1 do
    O.AddPair(TJSONPair(TJSONPair(FList[I]).Clone));
  Result := O;
end;

{ TJSONArray }

constructor TJSONArray.TEnumerator.Create(AArray: TJSONArray);
begin
  inherited Create;
  FArray := AArray;
  FAt := -1;
end;

function TJSONArray.TEnumerator.GetCurrent: TJSONValue;
begin
  Result := FArray.Items[FAt];
end;

function TJSONArray.TEnumerator.MoveNext: Boolean;
begin
  Inc(FAt);
  Result := FAt < FArray.Count;
end;

constructor TJSONArray.Create;
begin
  inherited Create;
  FList := TList.Create;
end;

constructor TJSONArray.Create(FirstElem: TJSONValue);
begin
  Create;
  AddElement(FirstElem);
end;

constructor TJSONArray.Create(FirstElem, SecondElem: TJSONValue);
begin
  Create;
  AddElement(FirstElem);
  AddElement(SecondElem);
end;

constructor TJSONArray.Create(const FirstElem, SecondElem: string);
begin
  Create;
  AddElement(TJSONString.Create(FirstElem));
  AddElement(TJSONString.Create(SecondElem));
end;

destructor TJSONArray.Destroy;
begin
  SetElements(nil);
  inherited Destroy;
end;

{ the list and what is in it are the array's from here on }
procedure TJSONArray.SetElements(AList: TList);
var
  I: Integer;
begin
  if FList <> nil then
    for I := 0 to FList.Count - 1 do
      if (FList[I] <> nil) and TJSONValue(FList[I]).Owned then
        TJSONValue(FList[I]).Free;
  FList.Free;
  FList := AList;
end;

function TJSONArray.GetEnumerator: TEnumerator;
begin
  Result := TEnumerator.Create(Self);
end;

function TJSONArray.GetCount: Integer;
begin
  Result := FList.Count;
end;

function TJSONArray.Size: Integer;
begin
  Result := FList.Count;
end;

function TJSONArray.GetItem(Index: Integer): TJSONValue;
begin
  Result := TJSONValue(FList[Index]);
end;

function TJSONArray.Get(Index: Integer): TJSONValue;
begin
  Result := nil;
  if (Index >= 0) and (Index < Count) then
    Result := TJSONValue(FList[Index]);
end;

procedure TJSONArray.AddElement(Element: TJSONValue);
begin
  if Element <> nil then
    FList.Add(Element);
end;

function TJSONArray.Add(const Element: string): TJSONArray;
begin
  AddElement(TJSONString.Create(Element));
  Result := Self;
end;

function TJSONArray.Add(Element: Integer): TJSONArray;
begin
  AddElement(TJSONNumber.Create(Element));
  Result := Self;
end;

function TJSONArray.Add(Element: Int64): TJSONArray;
begin
  AddElement(TJSONNumber.Create(Element));
  Result := Self;
end;

function TJSONArray.Add(Element: Double): TJSONArray;
begin
  AddElement(TJSONNumber.Create(Element));
  Result := Self;
end;

function TJSONArray.Add(Element: Boolean): TJSONArray;
begin
  AddElement(TJSONBool.Create(Element));
  Result := Self;
end;

function TJSONArray.Add(Element: TJSONObject): TJSONArray;
begin
  AddElement(Element);
  Result := Self;
end;

function TJSONArray.Add(Element: TJSONArray): TJSONArray;
begin
  AddElement(Element);
  Result := Self;
end;

function TJSONArray.Remove(Index: Integer): TJSONValue;
begin
  Result := Get(Index);
  if Result <> nil then
    FList.Delete(Index);
end;

procedure TJSONArray.Put(B: TStringBuilder; Options: TJSONAncestor.TJSONOutputOptions);
var
  I: Integer;
begin
  B.Append('[');
  for I := 0 to FList.Count - 1 do
  begin
    if I > 0 then
      B.Append(',');
    TJSONValue(FList[I]).Put(B, Options);
  end;
  B.Append(']');
end;

procedure TJSONArray.PutLines(B: TStringBuilder; Step, Depth: Integer);
var
  I: Integer;
begin
  B.Append('[');
  for I := 0 to FList.Count - 1 do
  begin
    if I > 0 then
      B.Append(',');
    NewLine(B, (Depth + 1) * Step);
    TJSONValue(FList[I]).PutLines(B, Step, Depth + 1);
  end;
  if FList.Count > 0 then
    NewLine(B, Depth * Step);
  B.Append(']');
end;

function TJSONArray.Clone: TJSONAncestor;
var
  A: TJSONArray;
  I: Integer;
begin
  A := TJSONArray.Create;
  for I := 0 to FList.Count - 1 do
    A.AddElement(TJSONValue(TJSONValue(FList[I]).Clone));
  Result := A;
end;

end.
