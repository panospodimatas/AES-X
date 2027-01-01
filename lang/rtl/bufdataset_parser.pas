unit BufDataset_Parser;
{ gxPascal's BufDataset_Parser: a dataset's Filter ("Price > 10 and Name = 'A*'"), with the operators
  and functions of Free Pascal's unit of that name:
    + - * /   = <> < > <= >=   NOT AND OR   ( )
    STR(N[, width[, digits]])  LEFT(S, n)  SUBSTR(S, start, n)  UPPER(S)  LOWER(S)  DTOS(date)
  A string may start or end with * for any text there (unless foNoPartialCompare is set). Null is 0
  or ''. Added here: fields of the other types with a value, dates against dates and texts, [a name]
  in brackets, True and False; and what filters of Delphi's TClientDataSet have:
    LIKE 'A_b%' [ESCAPE '/']   IN (1, 2)   IS [NOT] NULL   = NULL   = BLANK
    SUBSTRING(S, start[, n])  TRIM(S)  TRIMLEFT(S)  TRIMRIGHT(S)
    YEAR(D)  MONTH(D)  DAY(D)  HOUR(D)  MINUTE(D)  SECOND(D)  DATE(D)  TIME(D)  GETDATE() }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, SysUtils, DB, FmtBCD;

type
  EParserException = class(Exception);
  TExpressionType = (etInteger, etString, etBoolean, etLargeInt, etFloat, etDateTime, etLeftBracket,
    etRightBracket, etComma, etUnknown);

  TBufDatasetParser = class(TObject)
  private
    FDataset: TDataSet;
    FExpression: string;
    FCaseInsensitive: Boolean;
    FPartialMatch: Boolean;
    FRoot: TObject;
    FText: string;
    FNumber: Double;
    FInt: Int64;
    FBool: Boolean;
    procedure SetCaseInsensitive(AValue: Boolean);
    procedure SetPartialMatch(AValue: Boolean);
    function GetResultType: TExpressionType;
    function GetResultLen: Integer;
  public
    constructor Create(ADataset: TDataSet);
    destructor Destroy; override;
    procedure ClearExpressions; virtual;
    procedure ParseExpression(AExpression: string); virtual;
    { The value for the record that Dataset is at: a Boolean, a text, ... as ResultType says }
    function ExtractFromBuffer(Buffer: TRecordBuffer): PChar; virtual;
    { Whether that is True, or neither 0 nor '' }
    function Accepts: Boolean;
    { The same as a Variant; Null when a field in it is null }
    function Value: Variant;
    property Dataset: TDataSet read FDataset;
    property Expression: string read FExpression;
    property ResultType: TExpressionType read GetResultType;
    property ResultLen: Integer read GetResultLen;
    property CaseInsensitive: Boolean read FCaseInsensitive write SetCaseInsensitive;
    property PartialMatch: Boolean read FPartialMatch write SetPartialMatch;
  end;

implementation

uses
  DBConst, DateUtils, Variants;

type
  TNodeKind = (nkConst, nkField, nkNeg, nkAdd, nkSub, nkMul, nkDiv, nkEQ, nkNE, nkLT, nkGT, nkLE, nkGE,
    nkNot, nkAnd, nkOr, nkStr, nkLeft, nkSubstr, nkUpper, nkLower, nkDtos, nkIsNull, nkLike, nkIn, nkTrim,
    nkTrimLeft, nkTrimRight, nkYear, nkMonth, nkDay, nkHour, nkMinute, nkSecond, nkDate, nkTime, nkNow);
  { what a value is: with etInteger, etFloat, etString, etBoolean and etDateTime only }
  TNodeValue = record
    I: Int64;
    F: Double;
    S: string;
  end;

  { a part of the expression, with its own parts }
  TNode = class
    Kind: TNodeKind;
    ValueType: TExpressionType;
    Value: TNodeValue;
    Field: TField;
    Parts: array[0..2] of TNode;
    { IN's: comparisons with Parts[0], which they don't own }
    List: array of TNode;
    constructor Create(AKind: TNodeKind; AType: TExpressionType; A: TNode = nil; B: TNode = nil; C: TNode = nil);
    destructor Destroy; override;
  end;

  TReader = class
    Parser: TBufDatasetParser;
    Text: string;
    P: Integer;
    { the token at hand: a word, a sign, or a constant with its node }
    Token: string;
    IsWord: Boolean;
    IsName: Boolean;
    Constant: TNode;
    destructor Destroy; override;
    procedure Next;
    procedure ReadQuoted;
    procedure ReadNumber;
    procedure ReadName;
    procedure ReadSign;
    function Accept(const S: string): Boolean;
    procedure Expect(const S: string);
    function ReadOr: TNode;
    function ReadAnd: TNode;
    function ReadNot: TNode;
    function ReadCompare: TNode;
    function ReadLike(Left: TNode): TNode;
    function ReadIn(Left: TNode): TNode;
    function IsNullWord: Boolean;
    function ReadSum: TNode;
    function ReadProduct: TNode;
    function Combine(Kind: TNodeKind; Left: TNode): TNode;
    function ReadFactor: TNode;
    function ReadCall(const AName: string): TNode;
    function ReadField(const AName: string): TNode;
  end;

const
  Numbers = [etInteger, etFloat];

{ --- the parts --- }

constructor TNode.Create(AKind: TNodeKind; AType: TExpressionType; A: TNode; B: TNode; C: TNode);
begin
  inherited Create;
  Kind := AKind;
  ValueType := AType;
  Parts[0] := A;
  Parts[1] := B;
  Parts[2] := C;
end;

destructor TNode.Destroy;
var
  I: Integer;
begin
  for I := 0 to 2 do
    Parts[I].Free;
  for I := 0 to High(List) do
  begin
    List[I].Parts[0] := nil;
    List[I].Free;
  end;
  inherited Destroy;
end;

{ --- the values --- }

procedure FieldValue(Field: TField; AType: TExpressionType; out V: TNodeValue);
begin
  V.I := 0;
  V.F := 0;
  V.S := '';
  if Field.IsNull then
    Exit;
  case AType of
    etString: V.S := Field.AsString;
    etInteger: V.I := Field.AsLargeInt;
    etBoolean: V.I := Ord(Field.AsBoolean);
    etDateTime: V.F := Field.AsDateTime;
  else
    V.F := Field.AsFloat;
  end;
end;

{ S against Pattern, which may have a * before it, after it or both }
function TextMatches(S, Pattern: string; CaseInsensitive: Boolean): Boolean;
var
  L: Integer;
begin
  if CaseInsensitive then
  begin
    S := AnsiUpperCase(S);
    Pattern := AnsiUpperCase(Pattern);
  end;
  L := Length(Pattern);
  if (L > 0) and (Pattern[1] = '*') then
  begin
    if Pattern[L] = '*' then
      Result := (L < 3) or (Pos(Copy(Pattern, 2, L - 2), S) > 0)
    else
      Result := (Length(S) >= L - 1) and (Copy(S, Length(S) - L + 2, L - 1) = Copy(Pattern, 2, L - 1));
  end
  else if (L > 0) and (Pattern[L] = '*') then
    Result := Copy(S, 1, L - 1) = Copy(Pattern, 1, L - 1)
  else
    Result := S = Pattern;
end;

function AsNumber(const V: TNodeValue; AType: TExpressionType): Double;
begin
  if AType in [etInteger, etBoolean] then
    Result := V.I
  else
    Result := V.F;
end;

{ < 0, 0 or > 0 }
function Compare(const A, B: TNodeValue; N: TNode; CaseInsensitive: Boolean): Integer;
var
  X, Y: Double;
  T: TExpressionType;
begin
  T := N.Parts[0].ValueType;
  if T = etString then
  begin
    if CaseInsensitive then
      Exit(AnsiCompareText(A.S, B.S));
    Exit(AnsiCompareStr(A.S, B.S));
  end;
  if (T in [etInteger, etBoolean]) and (N.Parts[1].ValueType = T) then
    Exit(Ord(A.I > B.I) - Ord(A.I < B.I));
  X := AsNumber(A, T);
  Y := AsNumber(B, N.Parts[1].ValueType);
  Result := Ord(X > Y) - Ord(X < Y);
end;

function Calculate(N: TNode; const A, B: TNodeValue): TNodeValue;
var
  X, Y: Double;
begin
  Result.I := 0;
  Result.F := 0;
  Result.S := '';
  if N.ValueType = etString then
    Result.S := A.S + B.S
  else if N.ValueType = etInteger then
    case N.Kind of
      nkAdd: Result.I := A.I + B.I;
      nkSub: Result.I := A.I - B.I;
      nkMul: Result.I := A.I * B.I;
      nkDiv:
        if B.I <> 0 then
          Result.I := A.I div B.I;
    end
  else
  begin
    X := AsNumber(A, N.Parts[0].ValueType);
    Y := AsNumber(B, N.Parts[1].ValueType);
    case N.Kind of
      nkAdd: Result.F := X + Y;
      nkSub: Result.F := X - Y;
      nkMul: Result.F := X * Y;
      nkDiv:
        if Y <> 0 then
          Result.F := X / Y;
    end;
  end;
end;

{ STR's text: right-aligned in Width when given, cut to it }
function NumberText(N: TNode; const A, B, C: TNodeValue): string;
var
  Width, Digits: Integer;
begin
  Width := 18;
  if N.Parts[1] <> nil then
    Width := B.I;
  Digits := 0;
  if N.Parts[2] <> nil then
    Digits := C.I;
  if N.Parts[0].ValueType = etInteger then
  begin
    Result := IntToStr(A.I);
    if N.Parts[1] <> nil then
      Result := StringOfChar(' ', Width - Length(Result)) + Copy(Result, 1, Width);
    if N.Parts[2] <> nil then
      Result := Result + '.' + StringOfChar('0', Digits);
    Exit;
  end;
  Str(A.F: 0: Digits, Result);
  if (N.Parts[1] <> nil) and (Length(Result) < Width) then
    Result := StringOfChar(' ', Width - Length(Result)) + Result;
  Result := Copy(Result, 1, Width);
end;

{ The length of the character at P }
function CharAt(const S: string; P: Integer): Integer;
begin
  Result := 1;
  while (P + Result <= Length(S)) and (S[P + Result] in [#$80..#$BF]) do
    Inc(Result);
end;

{ SQL's LIKE, from character I of S and J of Pattern on: % any text, _ any character }
function IsLike(const S, Pattern, Escape: string; I, J: Integer): Boolean;
begin
  while J <= Length(Pattern) do
  begin
    if (Escape <> '') and (Pattern[J] = Escape[1]) and (J < Length(Pattern)) then
      Inc(J)
    else if Pattern[J] = '%' then
    begin
      while (J <= Length(Pattern)) and (Pattern[J] = '%') do
        Inc(J);
      if J > Length(Pattern) then
        Exit(True);
      while I <= Length(S) do
      begin
        if IsLike(S, Pattern, Escape, I, J) then
          Exit(True);
        Inc(I, CharAt(S, I));
      end;
      Exit(False);
    end
    else if Pattern[J] = '_' then
    begin
      if I > Length(S) then
        Exit(False);
      Inc(I, CharAt(S, I));
      Inc(J);
      Continue;
    end;
    if (I > Length(S)) or (S[I] <> Pattern[J]) then
      Exit(False);
    Inc(I);
    Inc(J);
  end;
  Result := I > Length(S);
end;

{ The part of a date that the node asks for }
function DatePart(N: TNode; D: TDateTime): Integer;
begin
  case N.Kind of
    nkYear: Result := YearOf(D);
    nkMonth: Result := MonthOf(D);
    nkDay: Result := DayOf(D);
    nkHour: Result := HourOf(D);
    nkMinute: Result := MinuteOf(D);
  else
    Result := SecondOf(D);
  end;
end;

function Evaluate(N: TNode; P: TBufDatasetParser): TNodeValue;
var
  A, B, C: TNodeValue;
  I: Integer;
begin
  if N.Kind = nkConst then
    Exit(N.Value);
  Result.I := 0;
  Result.F := 0;
  Result.S := '';
  if N.Kind = nkField then
  begin
    FieldValue(N.Field, N.ValueType, Result);
    Exit;
  end;
  if N.Kind = nkIsNull then
  begin
    Result.I := Ord(N.Field.IsNull);
    Exit;
  end;
  if N.Kind = nkNow then
  begin
    Result.F := Now;
    Exit;
  end;
  if N.Kind = nkIn then
  begin
    for I := 0 to High(N.List) do
      if Evaluate(N.List[I], P).I <> 0 then
        Result.I := 1;
    Exit;
  end;
  A := Evaluate(N.Parts[0], P);
  if (N.Kind = nkAnd) and (A.I = 0) or (N.Kind = nkOr) and (A.I <> 0) then
    Exit(A);
  if N.Parts[1] <> nil then
    B := Evaluate(N.Parts[1], P);
  if N.Parts[2] <> nil then
    C := Evaluate(N.Parts[2], P);
  case N.Kind of
    nkNeg:
      begin
        Result.I := -A.I;
        Result.F := -A.F;
      end;
    nkAdd..nkDiv: Result := Calculate(N, A, B);
    nkEQ:
      if (N.Parts[0].ValueType = etString) and P.PartialMatch then
        Result.I := Ord(TextMatches(A.S, B.S, P.CaseInsensitive))
      else
        Result.I := Ord(Compare(A, B, N, P.CaseInsensitive) = 0);
    nkNE: Result.I := Ord(Compare(A, B, N, P.CaseInsensitive) <> 0);
    nkLT: Result.I := Ord(Compare(A, B, N, P.CaseInsensitive) < 0);
    nkGT: Result.I := Ord(Compare(A, B, N, P.CaseInsensitive) > 0);
    nkLE: Result.I := Ord(Compare(A, B, N, P.CaseInsensitive) <= 0);
    nkGE: Result.I := Ord(Compare(A, B, N, P.CaseInsensitive) >= 0);
    nkNot: Result.I := Ord(A.I = 0);
    nkAnd, nkOr: Result := B;
    nkStr: Result.S := NumberText(N, A, B, C);
    nkLeft: Result.S := Copy(A.S, 1, B.I);
    nkSubstr:
      if N.Parts[2] = nil then
        Result.S := Copy(A.S, B.I, Length(A.S))
      else
        Result.S := Copy(A.S, B.I, C.I);
    nkUpper: Result.S := AnsiUpperCase(A.S);
    nkLower: Result.S := AnsiLowerCase(A.S);
    nkDtos: Result.S := FormatDateTime('yyyymmdd', A.F);
    nkLike:
      if P.CaseInsensitive then
        Result.I := Ord(IsLike(AnsiUpperCase(A.S), AnsiUpperCase(B.S), C.S, 1, 1))
      else
        Result.I := Ord(IsLike(A.S, B.S, C.S, 1, 1));
    nkTrim: Result.S := Trim(A.S);
    nkTrimLeft: Result.S := TrimLeft(A.S);
    nkTrimRight: Result.S := TrimRight(A.S);
    nkYear..nkSecond: Result.I := DatePart(N, A.F);
    nkDate: Result.F := DateOf(A.F);
    nkTime: Result.F := TimeOf(A.F);
  end;
end;

{ --- reading --- }

destructor TReader.Destroy;
begin
  Constant.Free;
  inherited Destroy;
end;

procedure TReader.ReadQuoted;
var
  Quote: Char;
  S: string;
begin
  Quote := Text[P];
  Inc(P);
  S := '';
  while P <= Length(Text) do
  begin
    if Text[P] = Quote then
    begin
      Inc(P);
      if (P > Length(Text)) or (Text[P] <> Quote) then
        Break;
    end;
    S := S + Text[P];
    Inc(P);
  end;
  Constant := TNode.Create(nkConst, etString);
  Constant.Value.S := S;
end;

procedure TReader.ReadNumber;
var
  Start, Code: Integer;
  S: string;
begin
  Start := P;
  while (P <= Length(Text)) and (Text[P] in ['0'..'9']) do
    Inc(P);
  if (P <= Length(Text)) and (Text[P] in ['.', 'e', 'E']) then
  begin
    if Text[P] = '.' then
      Inc(P);
    while (P <= Length(Text)) and (Text[P] in ['0'..'9']) do
      Inc(P);
    if (P <= Length(Text)) and (Text[P] in ['e', 'E']) then
    begin
      Inc(P);
      if (P <= Length(Text)) and (Text[P] in ['+', '-']) then
        Inc(P);
      while (P <= Length(Text)) and (Text[P] in ['0'..'9']) do
        Inc(P);
    end;
    S := Copy(Text, Start, P - Start);
    Constant := TNode.Create(nkConst, etFloat);
    Val(S, Constant.Value.F, Code);
  end
  else
  begin
    S := Copy(Text, Start, P - Start);
    Constant := TNode.Create(nkConst, etInteger);
    Val(S, Constant.Value.I, Code);
  end;
  if Code <> 0 then
    raise EParserException.CreateFmt('"%s" is not a number', [S]);
end;

procedure TReader.ReadName;
var
  Start: Integer;
begin
  if Text[P] = '[' then
  begin
    Start := P + 1;
    while (P <= Length(Text)) and (Text[P] <> ']') do
      Inc(P);
    Token := Copy(Text, Start, P - Start);
    Inc(P);
    IsName := True;
  end
  else
  begin
    Start := P;
    while (P <= Length(Text)) and (Text[P] in ['a'..'z', 'A'..'Z', '_', '0'..'9', #$80..#$FF]) do
      Inc(P);
    Token := Copy(Text, Start, P - Start);
  end;
  IsWord := True;
end;

procedure TReader.ReadSign;
begin
  Token := Text[P];
  Inc(P);
  if P > Length(Text) then
    Exit;
  if (Token[1] in ['<', '>', '!']) and (Text[P] = '=') or (Token = '<') and (Text[P] = '>') then
  begin
    Token := Token + Text[P];
    Inc(P);
  end;
end;

procedure TReader.Next;
begin
  FreeAndNil(Constant);
  Token := '';
  IsWord := False;
  IsName := False;
  while (P <= Length(Text)) and (Text[P] <= ' ') do
    Inc(P);
  if P > Length(Text) then
    Exit;
  case Text[P] of
    '''', '"': ReadQuoted;
    '0'..'9', '.': ReadNumber;
    'a'..'z', 'A'..'Z', '_', '[', #$80..#$FF: ReadName;
  else
    ReadSign;
  end;
end;

function TReader.Accept(const S: string): Boolean;
begin
  Result := not IsName and (Token <> '') and SameText(Token, S);
  if Result then
    Next;
end;

procedure TReader.Expect(const S: string);
begin
  if Accept(S) then
    Exit;
  if Token = '' then
    raise EParserException.CreateFmt('"%s" missing in "%s"', [S, Text]);
  raise EParserException.CreateFmt('"%s" expected before "%s" in "%s"', [S, Token, Text]);
end;

procedure Need(N: TNode; Types: array of TExpressionType; const What: string);
var
  I: Integer;
begin
  for I := 0 to High(Types) do
    if (N <> nil) and (N.ValueType = Types[I]) then
      Exit;
  raise EParserException.CreateFmt('%s cannot be used with a value of this type', [What]);
end;

function TReader.ReadOr: TNode;
begin
  Result := ReadAnd;
  try
    while Accept('OR') do
    begin
      Result := TNode.Create(nkOr, etBoolean, Result);
      Result.Parts[1] := ReadAnd;
      Need(Result.Parts[0], [etBoolean], 'OR');
      Need(Result.Parts[1], [etBoolean], 'OR');
    end;
  except
    Result.Free;
    raise;
  end;
end;

function TReader.ReadAnd: TNode;
begin
  Result := ReadNot;
  try
    while Accept('AND') do
    begin
      Result := TNode.Create(nkAnd, etBoolean, Result);
      Result.Parts[1] := ReadNot;
      Need(Result.Parts[0], [etBoolean], 'AND');
      Need(Result.Parts[1], [etBoolean], 'AND');
    end;
  except
    Result.Free;
    raise;
  end;
end;

function TReader.ReadNot: TNode;
begin
  if not Accept('NOT') then
    Exit(ReadCompare);
  Result := TNode.Create(nkNot, etBoolean);
  try
    Result.Parts[0] := ReadNot;
    Need(Result.Parts[0], [etBoolean], 'NOT');
  except
    Result.Free;
    raise;
  end;
end;

{ A text compared with a date: a date }
procedure TextToDate(N: TNode);
begin
  if N.Kind <> nkConst then
    Need(N, [etDateTime], 'The comparison');
  N.Value.F := StrToDateTime(N.Value.S);
  N.ValueType := etDateTime;
end;

procedure CheckCompared(N: TNode);
var
  A, B: TNode;
begin
  A := N.Parts[0];
  B := N.Parts[1];
  if (A.ValueType = etDateTime) and (B.ValueType = etString) then
    TextToDate(B)
  else if (B.ValueType = etDateTime) and (A.ValueType = etString) then
    TextToDate(A);
  if A.ValueType in Numbers + [etDateTime] then
    Need(B, [etInteger, etFloat, etDateTime], 'The comparison')
  else
    Need(B, [A.ValueType], 'The comparison');
end;

{ NULL or BLANK, where no field has that name }
function TReader.IsNullWord: Boolean;
begin
  Result := IsWord and not IsName and (SameText(Token, 'NULL') or SameText(Token, 'BLANK')) and
    (Parser.Dataset.FindField(Token) = nil);
  if Result then
    Next;
end;

function TReader.ReadLike(Left: TNode): TNode;
begin
  Result := TNode.Create(nkLike, etBoolean, Left);
  try
    Result.Parts[1] := ReadSum;
    if Accept('ESCAPE') then
      Result.Parts[2] := ReadFactor
    else
      Result.Parts[2] := TNode.Create(nkConst, etString);
    Need(Left, [etString], 'LIKE');
    Need(Result.Parts[1], [etString], 'LIKE');
    Need(Result.Parts[2], [etString], 'ESCAPE');
  except
    Result.Parts[0] := nil;
    Result.Free;
    raise;
  end;
end;

function TReader.ReadIn(Left: TNode): TNode;
var
  N: TNode;
begin
  Result := TNode.Create(nkIn, etBoolean, Left);
  try
    Expect('(');
    repeat
      N := TNode.Create(nkEQ, etBoolean, Left);
      SetLength(Result.List, Length(Result.List) + 1);
      Result.List[High(Result.List)] := N;
      N.Parts[1] := ReadSum;
      CheckCompared(N);
    until not Accept(',');
    Expect(')');
  except
    Result.Parts[0] := nil;
    Result.Free;
    raise;
  end;
end;

{ Left, or that it isn't so }
function Turned(Left: TNode; Negated: Boolean): TNode;
begin
  Result := Left;
  if Negated then
    Result := TNode.Create(nkNot, etBoolean, Left);
end;

{ That a field has no value, in place of the field }
function NullTest(Left: TNode; Negated: Boolean): TNode;
var
  N: TNode;
begin
  if Left.Kind <> nkField then
    raise EParserException.Create('Only a field can be compared with NULL');
  N := TNode.Create(nkIsNull, etBoolean);
  N.Field := Left.Field;
  Left.Free;
  Result := Turned(N, Negated);
end;

function TReader.ReadCompare: TNode;
var
  Kind: TNodeKind;
  Negated: Boolean;
begin
  Result := ReadSum;
  try
    if Accept('IS') then
    begin
      Negated := Accept('NOT');
      if not IsNullWord then
        Expect('NULL');
      Exit(NullTest(Result, Negated));
    end;
    Negated := Accept('NOT');
    if Accept('LIKE') then
      Exit(Turned(ReadLike(Result), Negated));
    if Accept('IN') then
      Exit(Turned(ReadIn(Result), Negated));
    if Negated then
      Expect('LIKE');
    repeat
      if Accept('=') then
        Kind := nkEQ
      else if Accept('<>') or Accept('!=') then
        Kind := nkNE
      else if Accept('<=') then
        Kind := nkLE
      else if Accept('>=') then
        Kind := nkGE
      else if Accept('<') then
        Kind := nkLT
      else if Accept('>') then
        Kind := nkGT
      else
        Exit;
      if (Kind in [nkEQ, nkNE]) and IsNullWord then
      begin
        Result := NullTest(Result, Kind = nkNE);
        Continue;
      end;
      Result := TNode.Create(Kind, etBoolean, Result);
      Result.Parts[1] := ReadSum;
      CheckCompared(Result);
    until False;
  except
    Result.Free;
    raise;
  end;
end;

{ Left, the sign and what comes after it: a product after + or -, one factor after * or / }
function TReader.Combine(Kind: TNodeKind; Left: TNode): TNode;
var
  A, B: TNode;
begin
  Result := TNode.Create(Kind, etFloat, Left);
  try
    if Kind in [nkAdd, nkSub] then
      Result.Parts[1] := ReadProduct
    else
      Result.Parts[1] := ReadFactor;
    A := Result.Parts[0];
    B := Result.Parts[1];
    if (Kind = nkAdd) and (A.ValueType = etString) then
    begin
      Need(B, [etString], '+');
      Result.ValueType := etString;
      Exit;
    end;
    Need(A, [etInteger, etFloat, etDateTime], 'The arithmetic');
    Need(B, [etInteger, etFloat, etDateTime], 'The arithmetic');
    if (A.ValueType = etInteger) and (B.ValueType = etInteger) then
      Result.ValueType := etInteger;
  except
    Result.Free;
    raise;
  end;
end;

{ * and / before + and -, and from the left. (Free Pascal's parser takes them all alike and from the
  right: Id - 1 - 1 is Id there) }
function TReader.ReadSum: TNode;
begin
  Result := ReadProduct;
  repeat
    if Accept('+') then
      Result := Combine(nkAdd, Result)
    else if Accept('-') then
      Result := Combine(nkSub, Result)
    else
      Exit;
  until False;
end;

function TReader.ReadProduct: TNode;
begin
  Result := ReadFactor;
  repeat
    if Accept('*') then
      Result := Combine(nkMul, Result)
    else if Accept('/') then
      Result := Combine(nkDiv, Result)
    else
      Exit;
  until False;
end;

function TReader.ReadFactor: TNode;
var
  AName: string;
begin
  if Accept('+') then
    Exit(ReadFactor);
  if Accept('-') then
  begin
    Result := TNode.Create(nkNeg, etFloat);
    try
      Result.Parts[0] := ReadFactor;
      Need(Result.Parts[0], [etInteger, etFloat], '-');
      Result.ValueType := Result.Parts[0].ValueType;
    except
      Result.Free;
      raise;
    end;
    Exit;
  end;
  if Accept('(') then
  begin
    Result := ReadOr;
    try
      Expect(')');
    except
      Result.Free;
      raise;
    end;
    Exit;
  end;
  if Constant <> nil then
  begin
    Result := Constant;
    Constant := nil;
    Next;
    Exit;
  end;
  if not IsWord then
  begin
    if Token = '' then
      raise EParserException.CreateFmt('A value is missing in "%s"', [Text]);
    raise EParserException.CreateFmt('A value expected before "%s" in "%s"', [Token, Text]);
  end;
  AName := Token;
  if IsName then
  begin
    Next;
    Exit(ReadField(AName));
  end;
  Next;
  if Token = '(' then
    Result := ReadCall(AName)
  else
    Result := ReadField(AName);
end;

function TReader.ReadCall(const AName: string): TNode;
const
  Names: array[0..21] of string = ('STR', 'LEFT', 'SUBSTR', 'SUBS', 'UPPERCASE', 'UPPER', 'LOWERCASE',
    'LOWER', 'DTOS', 'SUBSTRING', 'TRIM', 'TRIMLEFT', 'TRIMRIGHT', 'YEAR', 'MONTH', 'DAY', 'HOUR', 'MINUTE',
    'SECOND', 'DATE', 'TIME', 'GETDATE');
  Kinds: array[0..21] of TNodeKind = (nkStr, nkLeft, nkSubstr, nkSubstr, nkUpper, nkUpper, nkLower,
    nkLower, nkDtos, nkSubstr, nkTrim, nkTrimLeft, nkTrimRight, nkYear, nkMonth, nkDay, nkHour, nkMinute,
    nkSecond, nkDate, nkTime, nkNow);
var
  I, Count: Integer;
begin
  I := High(Names);
  while (I >= 0) and not SameText(AName, Names[I]) do
    Dec(I);
  if I < 0 then
    raise EParserException.CreateFmt('Unknown function "%s"', [AName]);
  Result := TNode.Create(Kinds[I], etString);
  try
    Next;
    if Result.Kind in [nkYear..nkSecond] then
      Result.ValueType := etInteger
    else if Result.Kind in [nkDate, nkTime, nkNow] then
      Result.ValueType := etDateTime;
    if Result.Kind = nkNow then
    begin
      Expect(')');
      Exit;
    end;
    Count := 0;
    repeat
      if Count = 3 then
        Expect(')');
      Result.Parts[Count] := ReadOr;
      Inc(Count);
    until not Accept(',');
    Expect(')');
    case Result.Kind of
      nkStr: Need(Result.Parts[0], [etInteger, etFloat], AName);
      nkDtos, nkYear..nkTime: Need(Result.Parts[0], [etDateTime], AName);
    else
      Need(Result.Parts[0], [etString], AName);
    end;
    if Result.Kind in [nkLeft, nkSubstr] then
      Need(Result.Parts[1], [etInteger], AName);
    if (Result.Kind = nkSubstr) and ((Result.Parts[2] <> nil) or not SameText(AName, 'SUBSTRING')) then
      Need(Result.Parts[2], [etInteger], AName);
  except
    Result.Free;
    raise;
  end;
end;

function TReader.ReadField(const AName: string): TNode;
var
  Field: TField;
  T: TExpressionType;
begin
  Field := Parser.Dataset.FindField(AName);
  if Field = nil then
  begin
    if SameText(AName, 'True') or SameText(AName, 'False') then
    begin
      Result := TNode.Create(nkConst, etBoolean);
      Result.Value.I := Ord(SameText(AName, 'True'));
      Exit;
    end;
    raise EDatabaseError.CreateFmt(SErrIndexBasedOnUnkField, [AName]);
  end;
  case Field.DataType of
    ftString, ftFixedChar, ftWideString, ftFixedWideChar, ftGuid, ftMemo, ftWideMemo, ftFmtMemo:
      T := etString;
    ftBoolean: T := etBoolean;
    ftFloat, ftCurrency, ftBCD, ftFMTBcd: T := etFloat;
    ftAutoInc, ftInteger, ftSmallint, ftWord, ftLargeint: T := etInteger;
    ftDate, ftDateTime, ftTime: T := etDateTime;
  else
    raise EDatabaseError.CreateFmt(SErrIndexBasedOnInvField, [AName, Fieldtypenames[Field.DataType]]);
  end;
  Result := TNode.Create(nkField, T);
  Result.Field := Field;
end;

{ --- the parser --- }

constructor TBufDatasetParser.Create(ADataset: TDataSet);
begin
  inherited Create;
  FDataset := ADataset;
  FCaseInsensitive := True;
end;

destructor TBufDatasetParser.Destroy;
begin
  ClearExpressions;
  inherited Destroy;
end;

procedure TBufDatasetParser.ClearExpressions;
begin
  FreeAndNil(FRoot);
  FExpression := '';
end;

procedure TBufDatasetParser.ParseExpression(AExpression: string);
var
  R: TReader;
  Root: TNode;
begin
  ClearExpressions;
  R := TReader.Create;
  try
    R.Parser := Self;
    R.Text := AExpression;
    R.P := 1;
    R.Next;
    Root := R.ReadOr;
    if (R.Token <> '') or (R.Constant <> nil) then
    begin
      Root.Free;
      raise EParserException.CreateFmt('An operator expected in "%s"', [AExpression]);
    end;
    FRoot := Root;
    FExpression := AExpression;
  finally
    R.Free;
  end;
end;

procedure TBufDatasetParser.SetCaseInsensitive(AValue: Boolean);
begin
  FCaseInsensitive := AValue;
end;

procedure TBufDatasetParser.SetPartialMatch(AValue: Boolean);
begin
  FPartialMatch := AValue;
end;

function TBufDatasetParser.GetResultType: TExpressionType;
begin
  Result := etUnknown;
  if FRoot <> nil then
    Result := TNode(FRoot).ValueType;
end;

function TBufDatasetParser.GetResultLen: Integer;
begin
  case ResultType of
    etBoolean: Result := 1;
    etString: Result := Length(FText);
  else
    Result := 8;
  end;
end;

function TBufDatasetParser.ExtractFromBuffer(Buffer: TRecordBuffer): PChar;
var
  V: TNodeValue;
begin
  if FRoot = nil then
    Exit(nil);
  V := Evaluate(TNode(FRoot), Self);
  case ResultType of
    etString:
      begin
        FText := V.S;
        Result := PChar(FText);
      end;
    etBoolean:
      begin
        FBool := V.I <> 0;
        Result := PChar(@FBool);
      end;
    etInteger:
      begin
        FInt := V.I;
        Result := PChar(@FInt);
      end;
  else
    FNumber := V.F;
    Result := PChar(@FNumber);
  end;
end;

function HasNull(N: TNode): Boolean;
var
  I: Integer;
begin
  Result := False;
  if N.Kind = nkField then
    Exit(N.Field.IsNull);
  for I := 0 to High(N.Parts) do
    if (N.Parts[I] <> nil) and HasNull(N.Parts[I]) then
      Result := True;
end;

function TBufDatasetParser.Value: Variant;
var
  V: TNodeValue;
begin
  if (FRoot = nil) or HasNull(TNode(FRoot)) then
    Exit(Null);
  V := Evaluate(TNode(FRoot), Self);
  case ResultType of
    etString: Result := V.S;
    etBoolean: Result := V.I <> 0;
    etInteger: Result := V.I;
    etDateTime: Result := VarFromDateTime(V.F);
  else
    Result := V.F;
  end;
end;

function TBufDatasetParser.Accepts: Boolean;
var
  V: TNodeValue;
begin
  if FRoot = nil then
    Exit(True);
  V := Evaluate(TNode(FRoot), Self);
  Result := (V.I <> 0) or (V.F <> 0) or (V.S <> '');
end;

end.
