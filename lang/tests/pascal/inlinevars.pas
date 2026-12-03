program InlineVars;
{ P6a: inline variables and constants, for var, for..in over arrays, strings and sets }

type
  TColor = (Red, Green, Blue);
  TColors = set of TColor;
  TDays = array[1..3] of string;
  TInts = array of Integer;

const
  Days: TDays = ('Mon', 'Tue', 'Wed');

function Sum(const A: array of Integer): Integer;
begin
  Result := 0;
  for var X in A do
    Inc(Result, X);
end;

function Numbers: TInts;
begin
  SetLength(Result, 3);
  Result[0] := 10;
  Result[1] := 20;
  Result[2] := 30;
end;

procedure Show;
var
  Total: Integer;
begin
  Total := 0;
  var Count := 3;
  var Name: string := 'loop';
  const Limit = 5;
  for var I := 1 to Count do
  begin
    var Square := I * I;
    Inc(Total, Square);
  end;
  WriteLn(Name, ' ', Total, ' ', Limit);
  begin
    var Name := 'inner';
    WriteLn(Name);
  end;
  WriteLn(Name);
end;

var
  S: string;
  C: Char;
  Col: TColor;
  Cols: TColors;
  D: string;
  N: Integer;
begin
  Show;
  for D in Days do
    Write(D, ' ');
  WriteLn;
  S := 'abc';
  for C in S do
    Write(Ord(C), ' ');
  WriteLn;
  Cols := [Red, Blue];
  for Col in Cols do
    Write(Ord(Col), ' ');
  WriteLn;
  for var X in Numbers do
  begin
    if X = 20 then
      Continue;
    Write(X, ' ');
  end;
  WriteLn;
  for N in Numbers do
  begin
    if N > 10 then
      Break;
    Write(N, ' ');
  end;
  WriteLn;
  WriteLn(Sum([1, 2, 3, 4]));
  var Big := 5000000000;
  var Half := 2.5;
  var Words := 'two words';
  WriteLn(Big, ' ', Half:0:1, ' ', Words, ' ', Length(Words));
  for var Ch in 'xy' do
    Write(Ch, '.');
  WriteLn;
end.
