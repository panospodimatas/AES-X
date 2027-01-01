program dynarrays;
{ dynamic arrays as values: constructors, +, Insert, Delete, Concat }
uses SysUtils;
type
  T = array of string;
  M = array of array of Integer;
procedure P(const A: T); begin Write(Length(A), ' '); end;
procedure Show(const A: T);
var S: string;
begin
  for S in A do Write(S, ',');
  WriteLn;
end;
function Three: T;
begin
  Result := ['1', '2', '3'];
end;
var A, C: T; B: TArray<Integer>; D: M; Y: TBytes; I: Integer; O: TArray<TArray<string>>;
begin
  A := ['x', 'y'];
  B := [1, 2];
  B := B + [3, B[0]];
  A := A + ['z' + IntToStr(Length(B))];
  C := A;
  P(['a', 'b']);
  P([]);
  P(T.Create('q'));
  P(nil);
  WriteLn;
  Show(['0'] + A + Three);
  Insert('new', A, 1);
  Insert(['p', 'q'], A, 99);
  Show(A);
  Show(C);
  Delete(A, 0, 2);
  Show(A);
  Delete(A, 1, 100);
  Show(A);
  D := [[1, 2], [3], []];
  WriteLn(Length(D), Length(D[0]), Length(D[1]), Length(D[2]), ' ', D[0][1]);
  Insert([7, 8], D, 0);
  WriteLn(Length(D), D[0][1]);
  Y := TBytes.Create($41, $42);
  Y := Concat(Y, [$43]);
  for I in Y do Write(I, ' ');
  B := TArray<Integer>.Create(5, 6, 7);
  WriteLn(B[2], Length(TArray<string>.Create()));
  O := [['a'], ['b', 'c']];
  WriteLn(O[1][1]);
  A := [];
  WriteLn(Length(A));
end.
