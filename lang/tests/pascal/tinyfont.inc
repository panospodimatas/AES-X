{ A TrueType font of eight glyphs, made here: the tests need no font of the machine's. .notdef, the space, A, B, an
  acute accent, the A with it (made of the two), the euro and alpha. }
type
  TFontMaker = class
  private
    FOut: TMemoryStream;
    procedure W(const Values: array of Integer);
    procedure L(Value: LongWord);
    procedure Text(const S: string);
    procedure Shape(const Points: array of Integer);
    procedure Table(const Tag: string; T: TMemoryStream; Index: Integer);
    function NewTable: TMemoryStream;
  public
    procedure Save(const FileName, Family, Style: string; Selection: Integer);
  end;

procedure TFontMaker.W(const Values: array of Integer);
var
  I: Integer;
begin
  for I := 0 to High(Values) do
  begin
    FOut.WriteByte((Values[I] shr 8) and $FF);
    FOut.WriteByte(Values[I] and $FF);
  end;
end;

procedure TFontMaker.L(Value: LongWord);
begin
  W([Integer(Value shr 16), Integer(Value and $FFFF)]);
end;

procedure TFontMaker.Text(const S: string);
begin
  if S <> '' then
    FOut.WriteBuffer(S[1], Length(S));
end;

{ one contour of corners, X and Y in turn }
procedure TFontMaker.Shape(const Points: array of Integer);
var
  I, N, X0, Y0, X1, Y1, Axis, Last: Integer;
begin
  N := Length(Points) div 2;
  X0 := 9999; Y0 := 9999; X1 := -9999; Y1 := -9999;
  for I := 0 to N - 1 do
  begin
    if Points[2 * I] < X0 then X0 := Points[2 * I];
    if Points[2 * I] > X1 then X1 := Points[2 * I];
    if Points[2 * I + 1] < Y0 then Y0 := Points[2 * I + 1];
    if Points[2 * I + 1] > Y1 then Y1 := Points[2 * I + 1];
  end;
  W([1, X0, Y0, X1, Y1, N - 1, 0]);
  for I := 1 to N do
    FOut.WriteByte(1);
  for Axis := 0 to 1 do
  begin
    Last := 0;
    for I := 0 to N - 1 do
    begin
      W([Points[2 * I + Axis] - Last]);
      Last := Points[2 * I + Axis];
    end;
  end;
  if Odd(FOut.Size) then
    FOut.WriteByte(0);
end;

function TFontMaker.NewTable: TMemoryStream;
begin
  FOut := TMemoryStream.Create;
  Result := FOut;
end;

procedure TFontMaker.Table(const Tag: string; T: TMemoryStream; Index: Integer);
var
  At, Size: Integer;
begin
  At := FOut.Size;
  Size := T.Size;
  FOut.Position := 12 + 16 * Index;
  Text(Tag);
  L(0);
  L(At);
  L(Size);
  FOut.Position := At;
  T.Position := 0;
  FOut.CopyFrom(T, Size);
  while FOut.Size mod 4 <> 0 do
    FOut.WriteByte(0);
  T.Free;
end;

procedure TFontMaker.Save(const FileName, Family, Style: string; Selection: Integer);
const
  Tags: array[0..9] of string = ('OS/2', 'cmap', 'glyf', 'head', 'hhea', 'hmtx', 'loca', 'maxp', 'name', 'post');
  NameIDs: array[0..2] of Integer = (1, 4, 6);
var
  T: array[0..9] of TMemoryStream;
  At: array[0..8] of Integer;
  Names: array[0..2] of string;
  I, K: Integer;
begin
  T[0] := NewTable; { OS/2, version 2 }
  W([2, 600, 400, 5, 0, 650, 600, 0, 75, 650, 600, 0, 350, 50, 300, 0, 0, 0, 0, 0, 0]);
  L(0); L(0); L(0); L(0);
  Text('test');
  W([Selection, 32, $20AC, 800, -200, 90, 900, 250]);
  L(1); L(0);
  W([500, 700, 0, 32, 1]);

  T[1] := NewTable; { the characters: a segment each for the space, A and B, the accented A, alpha, the euro }
  W([0, 1, 3, 1]);
  L(12);
  W([4, 16 + 6 * 8 + 2, 0, 12, 8, 2, 4]);
  W([32, 66, $C1, $3B1, $20AC, $FFFF, 0]);
  W([32, 65, $C1, $3B1, $20AC, $FFFF]);
  W([1 - 32, 2 - 65, 0, 7 - $3B1, 6 - $20AC, 1]);
  W([0, 0, 8, 0, 0, 0, 5]);

  T[2] := NewTable;
  At[0] := 0;
  Shape([50, 0, 50, 700, 450, 700, 450, 0]);
  At[1] := FOut.Size;
  At[2] := FOut.Size;
  Shape([0, 0, 300, 700, 600, 0]);
  At[3] := FOut.Size;
  Shape([60, 0, 60, 700, 500, 350]);
  At[4] := FOut.Size;
  Shape([100, 750, 200, 900, 250, 900]);
  At[5] := FOut.Size;
  W([-1, 0, 0, 600, 900, $0023, 2, 0, 0, $0003, 4, 100, 0]); { glyph 2, then glyph 4 to the right }
  At[6] := FOut.Size;
  Shape([20, 100, 20, 600, 480, 350]);
  At[7] := FOut.Size;
  Shape([30, 0, 30, 500, 530, 0]);
  At[8] := FOut.Size;

  T[3] := NewTable; { head }
  L($00010000); L($00018000); L(0); L($5F0F3CF5);
  W([0, 1000]);
  L(0); L(1); L(0); L(2);
  W([0, -200, 600, 900, 0, 8, 2, 0, 0]);
  T[4] := NewTable; { hhea }
  L($00010000);
  W([800, -200, 90, 620, 0, 0, 600, 1, 0, 0, 0, 0, 0, 0, 0, 7]);
  T[5] := NewTable; { hmtx: the last two are as wide }
  W([500, 50, 250, 0, 620, 0, 560, 60, 300, 100, 620, 0, 550, 20, 30]);
  T[6] := NewTable;
  for I := 0 to 8 do
    W([At[I] div 2]);
  T[7] := NewTable;
  L($00010000);
  W([8, 4, 1, 7, 2, 1, 0, 0, 0, 0, 0, 0, 2, 1]);

  Names[0] := Family;
  Names[1] := Trim(Family + ' ' + Style);
  Names[2] := StringReplace(Family, ' ', '', []);
  if Style <> '' then
    Names[2] := Names[2] + '-' + Style;
  T[8] := NewTable;
  W([0, 3, 6 + 3 * 12]);
  K := 0;
  for I := 0 to 2 do
  begin
    W([3, 1, 1033, NameIDs[I], 2 * Length(Names[I]), K]);
    Inc(K, 2 * Length(Names[I]));
  end;
  for I := 0 to 2 do
    for K := 1 to Length(Names[I]) do
      W([Ord(Names[I][K])]);
  T[9] := NewTable;
  L($00030000);
  if Odd(Selection) then
    L($FFF40000) { italic, 12 degrees }
  else
    L(0);
  W([-100, 50]);
  L(0); L(0); L(0); L(0); L(0);

  NewTable;
  L($00010000);
  W([10, 128, 3, 32]);
  for I := 1 to 160 do
    FOut.WriteByte(0);
  for I := 0 to 9 do
    Table(Tags[I], T[I], I);
  FOut.SaveToFile(FileName);
  FOut.Free;
end;

procedure MakeFont(const FileName, Family, Style: string; Selection: Integer);
var
  M: TFontMaker;
begin
  M := TFontMaker.Create;
  M.Save(FileName, Family, Style, Selection);
  M.Free;
end;
