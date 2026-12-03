unit UGeom;

interface

type
  TPoint2 = record
    X, Y: Integer;
  end;

function MakePoint(X, Y: Integer): TPoint2;
function Distance(const P: TPoint2): Double;
function Describe(const P: TPoint2): string;

implementation

function MakePoint(X, Y: Integer): TPoint2;
begin
  Result.X := X;
  Result.Y := Y;
end;

function Distance(const P: TPoint2): Double;
begin
  Distance := Sqrt(Sqr(P.X) + Sqr(P.Y));
end;

function Describe(const P: TPoint2): string;
var
  SX, SY: string;
begin
  Str(P.X, SX);
  Str(P.Y, SY);
  Describe := '(' + SX + ', ' + SY + ')';
end;

initialization
  WriteLn('UGeom ready');
finalization
  WriteLn('UGeom done');
end.
