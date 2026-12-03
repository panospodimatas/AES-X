program Units;
{ units: interface and implementation, initialization and finalization, typed constants, qualified names }
uses
  UGeom, UCount;

const
  Primes: array[1..5] of Integer = (2, 3, 5, 7, 11);
  Title: string = 'Units';
  Origin: TPoint2 = (X: 1; Y: 2);

var
  P: TPoint2;
  I: Integer;

begin
  WriteLn(Title, ' ', Primes[3] + Primes[5]);
  P := MakePoint(3, 4);
  WriteLn(Distance(P):0:1, ' ', UGeom.Distance(Origin):0:3);
  for I := 1 to 3 do
    Bump;
  WriteLn('count ', Count, ' ', Calls);
  WriteLn(Describe(P));
end.
