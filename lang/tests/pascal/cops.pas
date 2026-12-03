program COps;
{ Free Pascal's C operators: += -= *= /= and << >> }
type
  TColor = (Red, Green, Blue);
  TColors = set of TColor;
  TPoint = record
    X, Y: Integer;
  end;
  TCounter = class
  private
    FCount: Integer;
    FTotal: Double;
    procedure SetTotal(V: Double);
  public
    property Count: Integer read FCount write FCount;
    property Total: Double read FTotal write SetTotal;
  end;

procedure TCounter.SetTotal(V: Double);
begin
  WriteLn('SetTotal ', V:0:2);
  FTotal := V;
end;

var
  I: Integer;
  B: Byte;
  Q: Int64;
  R: Double;
  S: string;
  Cs: TColors;
  A: array[1..3] of Integer;
  Pt: TPoint;
  P: ^Integer;
  C: TCounter;
begin
  I := 10;
  I += 5;
  I -= 3;
  I *= 4;
  WriteLn('I = ', I);
  R := 1.5;
  R += I;
  R /= 2;
  R *= 3;
  R -= 0.25;
  WriteLn('R = ', R:0:3);
  S := 'gx';
  S += 'Pascal';
  S += '!';
  WriteLn(S);
  Cs := [Red];
  Cs += [Blue];
  Cs -= [Red];
  Cs *= [Blue, Green];
  WriteLn('Blue in Cs: ', Blue in Cs, ', Red in Cs: ', Red in Cs);
  for I := 1 to 3 do
    A[I] := I;
  I := 2;
  A[I] += 40;
  A[I + 1] *= 7;
  WriteLn('A = ', A[1], ' ', A[2], ' ', A[3]);
  Pt.X := 1;
  Pt.Y := 2;
  Pt.X += 10;
  Pt.Y -= 5;
  WriteLn('Pt = ', Pt.X, ',', Pt.Y);
  New(P);
  P^ := 6;
  P^ *= 7;
  WriteLn('P^ = ', P^);
  Dispose(P);
  C := TCounter.Create;
  { a property is no variable for += (as in Free Pascal); the field behind it is }
  C.FCount += 3;
  C.FCount += 4;
  C.Total := 2.5;
  C.FTotal *= 2;
  WriteLn('Count = ', C.Count, ', Total = ', C.Total:0:2);
  C.Free;
  { << and >> are shl and shr, with their priority (that of * and div) }
  I := 1 << 4;
  WriteLn('1 << 4 = ', I);
  I := 256 >> 2 + 1;
  WriteLn('256 >> 2 + 1 = ', I);
  I := 3 + 1 << 2;
  WriteLn('3 + 1 << 2 = ', I);
  Q := Int64(1) << 40;
  WriteLn('1 << 40 = ', Q);
  Q := Q >> 38;
  WriteLn('>> 38 = ', Q);
  B := $F0;
  B := B >> 4;
  WriteLn('$F0 >> 4 = ', B);
  WriteLn('1 < 2: ', 1 < 2, ', 2 > 1: ', 2 > 1, ', 1 <> 2: ', 1 <> 2);
end.
