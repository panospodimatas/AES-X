program PackedCast;
{ a packed record's fields at odd addresses, seen as other types: a 68000 reads no word there }

type
  TFunc = function(X: LongInt): LongInt;
  TPoint = packed record
    X, Y: LongInt;
  end;
  TPair = array[0..1] of LongInt;
  TOther = array[1..2] of LongInt;
  TInner = packed record
    B: Byte;
    P: Pointer;
  end;
  PRec = ^TRec;
  TRec = packed record
    B: Byte;
    P: Pointer;
    L: LongInt;
    A: TPair;
    S: TInner;
    D: array[0..1] of TPoint;
  end;

function Twice(X: LongInt): LongInt;
begin
  Result := X * 2;
end;


var
  R: TRec;
  Q: PRec;
  O: TOther;
  F: TFunc;
begin
  Q := @R;
  Q^.P := @Twice;
  Q^.S.P := @Twice;
  WriteLn(TFunc(Q^.P)(21), ' ', TFunc(Q^.S.P)(4));
  F := TFunc(Q^.P);
  WriteLn(F(5));
  Pointer(F) := Q^.S.P;
  WriteLn(F(6));
  Q^.L := 7;
  Inc(LongWord(Q^.L), 3);
  WriteLn(Q^.L);
  Q^.A[0] := 11;
  Q^.A[1] := 12;
  O := TOther(Q^.A);
  WriteLn(O[1], ' ', O[2]);
  TOther(Q^.A)[2] := 13;
  WriteLn(Q^.A[1]);
  Q^.D[1].Y := 14;
  LongWord(Q^.D[1].Y) := LongWord(Q^.D[1].Y) + 1;
  WriteLn(Q^.D[1].Y);
  WriteLn(PtrUInt(Q^.P) = PtrUInt(@Twice));
end.
