program PackedRec;
{ P9: packed records have no padding (binary files' records: Free Pascal's quad demo's) }

type
  TPacked = packed record
    Start: LongInt;
    X, Y: Byte;
  end;
  TPadded = record
    Start: LongInt;
    X, Y: Byte;
  end;
  TMixed = packed record
    B: Byte;
    W: Word;
    Q: Int64;
  end;
  TNested = record
    Tag: Byte;
    Inner: TPacked;
  end;

var
  A: array[0..2] of TPacked;
  M: TMixed;
  N: TNested;
  P: PByte;
  I: Integer;

begin
  WriteLn(SizeOf(TPacked), ' ', SizeOf(TPadded), ' ', SizeOf(TMixed), ' ', SizeOf(A), ' ', SizeOf(TNested));
  for I := 0 to 2 do
  begin
    A[I].Start := 1000 * (I + 1);
    A[I].X := I;
    A[I].Y := 10 + I;
  end;
  { the bytes as a file has them: 6 a record }
  P := @A;
  Inc(P, 6);
  WriteLn(P^, ' ', PLongInt(P)^);
  WriteLn(A[2].Start, ' ', A[2].X, ' ', A[2].Y);
  M.B := 1;
  M.W := 515;
  M.Q := 123456789012;
  WriteLn(M.B, ' ', M.W, ' ', M.Q);
  N.Tag := 7;
  N.Inner := A[1];
  WriteLn(N.Tag, ' ', N.Inner.Start, ' ', N.Inner.Y);
end.
