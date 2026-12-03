program Hello;

const
  Greeting = 'Hello, Pascal';
  N = 10;

type
  TPoint = record
    X, Y: Integer;
  end;
  TColor = (Red, Green, Blue);

var
  I, Sum: Integer;
  S: string;
  P: TPoint;
  C: TColor;
  R: Real;
  Ch: Char;
  A: array[1..5] of Integer;

function Square(X: Integer): Integer;
begin
  Square := X * X;
end;

function Fact(N: Integer): Int64;
begin
  if N <= 1 then
    Result := 1
  else
    Result := N * Fact(N - 1);
end;

procedure Swap(var A, B: Integer);
var
  T: Integer;
begin
  T := A;
  A := B;
  B := T;
end;

begin
  WriteLn(Greeting);
  Sum := 0;
  for I := 1 to N do
    Sum := Sum + Square(I);
  WriteLn('Sum of squares: ', Sum);
  WriteLn('10! = ', Fact(10));
  S := 'abc';
  S := S + 'def' + '!';
  WriteLn(S, ' has ', Length(S), ' characters');
  P.X := 3;
  P.Y := 4;
  Swap(P.X, P.Y);
  WriteLn('P = (', P.X, ', ', P.Y, ')');
  for C := Red to Blue do
    Write(Ord(C), ' ');
  WriteLn;
  R := 1.5;
  WriteLn(R:8:3, ' ', Sqrt(2.0):0:5);
  Ch := 'A';
  Inc(Ch);
  WriteLn('Ch = ', Ch, ' ', Chr(Ord(Ch) + 1));
  for I := Low(A) to High(A) do
    A[I] := I * 10;
  I := 0;
  repeat
    Inc(I);
  until A[I] >= 30;
  WriteLn('first >= 30 at ', I);
  case Sum of
    0..100: WriteLn('small');
    385: WriteLn('just right');
  else
    WriteLn('big');
  end;
  WriteLn(Copy(S, 2, 3), ' ', Pos('d', S), ' ', UpCase('q'));
end.
