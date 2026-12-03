// error: 18: no operator Multiply takes TVec and TVec
program NoOperator;

type
  TVec = record
    X: Integer;
    class operator Add(const A, B: TVec): TVec;
  end;

class operator TVec.Add(const A, B: TVec): TVec;
begin
  Result.X := A.X + B.X;
end;

var
  A: TVec;
begin
  A := A * A;
end.
