program Enumerators;
{ P6b: for..in through GetEnumerator: an object's, a record's, an interface's, the RTL's }

uses
  SysUtils, Classes;

type
  { a class whose enumerator is an object: freed after the loop, also by Break }
  TRangeEnum = class;

  TRange = class
  private
    FLo, FHi: Integer;
  public
    constructor Create(ALo, AHi: Integer);
    function GetEnumerator: TRangeEnum;
  end;

  TRangeEnum = class
  private
    FCur, FHi: Integer;
  public
    constructor Create(ALo, AHi: Integer);
    destructor Destroy; override;
    function MoveNext: Boolean;
    property Current: Integer read FCur;
  end;

  { a record whose enumerator is a record }
  TWordEnum = record
    FText: string;
    FPos: Integer;
    FWord: string;
    function MoveNext: Boolean;
    property Current: string read FWord;
  end;

  TWords = record
    Text: string;
    function GetEnumerator: TWordEnum;
  end;

  IDigits = interface
    function MoveNext: Boolean;
    function GetCurrent: Integer;
    property Current: Integer read GetCurrent;
  end;

  TDigits = class(TInterfacedObject, IDigits)
  private
    FN: Integer;
  public
    constructor Create(N: Integer);
    function MoveNext: Boolean;
    function GetCurrent: Integer;
  end;

  TNumber = class
    Value: Integer;
    function GetEnumerator: IDigits;
  end;

var
  Freed: Integer;

constructor TRange.Create(ALo, AHi: Integer);
begin
  FLo := ALo;
  FHi := AHi;
end;

function TRange.GetEnumerator: TRangeEnum;
begin
  Result := TRangeEnum.Create(FLo, FHi);
end;

constructor TRangeEnum.Create(ALo, AHi: Integer);
begin
  FCur := ALo - 1;
  FHi := AHi;
end;

destructor TRangeEnum.Destroy;
begin
  Inc(Freed);
  inherited;
end;

function TRangeEnum.MoveNext: Boolean;
begin
  Inc(FCur);
  Result := FCur <= FHi;
end;

function TWordEnum.MoveNext: Boolean;
var
  Start: Integer;
begin
  while (FPos <= Length(FText)) and (FText[FPos] = ' ') do
    Inc(FPos);
  Start := FPos;
  while (FPos <= Length(FText)) and (FText[FPos] <> ' ') do
    Inc(FPos);
  FWord := Copy(FText, Start, FPos - Start);
  Result := FWord <> '';
end;

function TWords.GetEnumerator: TWordEnum;
begin
  Result.FText := Text;
  Result.FPos := 1;
  Result.FWord := '';
end;

constructor TDigits.Create(N: Integer);
begin
  inherited Create;
  FN := N;
end;

function TDigits.MoveNext: Boolean;
begin
  Result := FN > 0;
end;

function TDigits.GetCurrent: Integer;
begin
  Result := FN mod 10;
  FN := FN div 10;
end;

function TNumber.GetEnumerator: IDigits;
begin
  Result := TDigits.Create(Value);
end;

var
  R: TRange;
  W: TWords;
  N: TNumber;
  L: TStringList;
  List: TList;
  I: Integer;
  S: string;
begin
  R := TRange.Create(3, 6);
  for var X in TRange(R) do
    Write(X, ' ');
  WriteLn;
  for I in R do
  begin
    if I = 5 then
      Break;
    Write(I, ' ');
  end;
  WriteLn('freed ', Freed);
  R.Free;

  W.Text := '  for  in   records ';
  for S in W do
    Write('[', S, ']');
  WriteLn;

  N := TNumber.Create;
  N.Value := 1234;
  for var D in N do
    Write(D);
  WriteLn;
  N.Free;

  L := TStringList.Create;
  L.Add('alpha');
  L.Add('beta');
  for S in L do
    Write(UpperCase(S), ' ');
  WriteLn;
  List := TList.Create;
  List.Add(L);
  List.Add(nil);
  for var P in List do
    Write(P = nil, ' ');
  WriteLn;
  List.Free;
  L.Free;
end.
