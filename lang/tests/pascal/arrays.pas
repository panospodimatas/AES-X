program Arrays;
type
  TMatrix = array[1..3, 1..3] of Integer;
  TPerson = record
    Name: string;
    Age: Integer;
  end;
var
  M: TMatrix;
  I, J: Integer;
  D, E: array of Integer;
  People: array of TPerson;
  Names: array[0..2] of string;
  Fixed: array['a'..'c'] of Integer;

function Sum(const A: array of Integer): Integer;
var
  K: Integer;
begin
  Result := 0;
  for K := Low(A) to High(A) do
    Result := Result + A[K];
end;

begin
  for I := 1 to 3 do
    for J := 1 to 3 do
      M[I, J] := I * 10 + J;
  WriteLn(M[2, 3], ' ', M[3][1]);
  SetLength(D, 5);
  for I := 0 to High(D) do
    D[I] := I * I;
  WriteLn(Length(D), ' ', Sum(D));
  E := D;
  E[0] := 99;
  WriteLn(D[0], ' ', E[0]);
  SetLength(D, 2);
  WriteLn(Length(D), ' ', Length(E));
  SetLength(People, 2);
  People[0].Name := 'Ann';
  People[0].Age := 30;
  People[1].Name := 'Bob';
  People[1].Age := 25;
  for I := 0 to High(People) do
    WriteLn(People[I].Name, ' ', People[I].Age);
  Names[0] := 'x';
  Names[1] := Names[0] + 'y';
  Names[2] := Names[1] + 'z';
  WriteLn(Names[2]);
  Fixed['b'] := 7;
  WriteLn(Fixed['b'], ' ', Low(Fixed), High(Fixed));
  WriteLn(Sum(M[2]));
end.
