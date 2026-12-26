program fpcnames;
{$MODE OBJFPC}{$H+}
{ small things of Free Pascal's: <> from a record's =, Classes' points and rectangles, a property that reads a field of
  a record, a function's result that is a method, GetMem(n), shifts that keep the sign, bytes behind a pointer,
  a character of a list's string }
uses SysUtils, Classes;
type
  TPair = record A, B: Integer; end;
  TInner = record N: Integer; P: TPoint; end;
  TNumber = function(X: Integer): Integer of object;
  TPlain = function(X: Integer): Integer;
  TThing = class
  private
    FIn: TInner;
    FPick: Integer;
    function Twice(X: Integer): Integer;
    function Square(X: Integer): Integer;
  protected
    function Decide: TNumber; virtual;
  public
    Method: TNumber;
    procedure Choose(N: Integer);
    property N: Integer read FIn.N write FIn.N;
    property X: Integer read FIn.P.X write FIn.P.X;
    property Where: TPoint read FIn.P;
  end;

operator = (const L, R: TPair): Boolean;
begin
  Result := (L.A = R.A) and (L.B = R.B);
end;

function TThing.Twice(X: Integer): Integer;
begin
  Result := X * 2;
end;

function TThing.Square(X: Integer): Integer;
begin
  Result := X * X;
end;

function TThing.Decide: TNumber;
begin
  if FPick = 0 then
    Result := @Twice
  else
    Result := @Square;
end;

procedure TThing.Choose(N: Integer);
begin
  FPick := N;
  Method := Decide;
end;

function Ten(X: Integer): Integer;
begin
  Result := X * 10;
end;

function Which: TPlain;
begin
  Result := @Ten;
end;

var
  P, Q: TPair;
  T: TThing;
  F: TPlain;
  B: PByte;
  A: PByteArray;
  W: PWordArray;
  I: Integer;
  R: TRect;
  S: TSmallPoint;
  L: TStringList;
begin
  P.A := 1; P.B := 2; Q := P;
  Write(P = Q, ' ', P <> Q, ' ');
  Q.B := 3;
  WriteLn(P = Q, ' ', P <> Q);
  T := TThing.Create;
  T.N := 5; T.X := 6;
  WriteLn(T.N, ' ', T.X, ' ', T.Where.X, ' ', T.Where.Y);
  T.Choose(0); Write(T.Method(7), ' ');
  T.Choose(1); WriteLn(T.Method(7));
  T.Free;
  F := Which();
  WriteLn(F(4));
  B := GetMem(10);
  for I := 0 to 9 do B[I] := I * 20;
  A := PByteArray(B);
  W := PWordArray(GetMem(4));
  W^[1] := 65535;
  WriteLn(A^[9], ' ', A^[0], ' ', W^[1]);
  FreeMem(B); FreeMem(W);
  WriteLn(SarLongint(-1000, 3), ' ', SarLongint(-1), ' ', SarLongint(1000, 3), ' ', SarSmallint(-300, 4), ' ', SarShortint(-100, 2), ' ', SarInt64(-5000000000, 8));
  R := Rect(1, 2, 3, 4);
  Write(R.Left, R.Top, R.Right, R.Bottom, ' ');
  R := Bounds(1, 2, 3, 4);
  WriteLn(R.Left, R.Top, R.Right, R.Bottom, ' ', PointsEqual(Point(1, 2), Point(1, 2)), ' ', PointsEqual(Point(1, 2), Point(2, 1)));
  S := SmallPoint(-3, 9);
  WriteLn(S.X, ' ', S.Y, ' ', InvalidPoint(-1, -1), ' ', InvalidPoint(0, 5));
  L := TStringList.Create;
  L.Add('hello');
  L.Add('world');
  I := 1;
  Write(L[I][2], ' ', L.Strings[0][5], ' ', Ord(L[0][1]), ' ', L[0][1] in ['h'], ' ');
  case L[I][1] of
    'w': WriteLn('w');
  else
    WriteLn('?');
  end;
  L.Free;
end.
