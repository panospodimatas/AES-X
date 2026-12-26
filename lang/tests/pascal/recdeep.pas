program recdeep;

{ nested variant records, constref, UniqueString }

{$mode objfpc}{$H+}
type
  TDeep = packed record
    Kind: Byte;
    case Byte of
      0: (A: LongWord);
      1: (B: packed record
            case Byte of
              0: (C: Word);
              1: (D: packed record
                    E: Byte;
                    case Byte of
                      0: (F: Byte);
                      1: (G: packed record H, I: Byte; case Boolean of False: (J: Byte); True: (K: array[0..1] of Byte); end);
                  end);
          end);
      2: (L: array[0..5] of Byte);
  end;
  PLong = ^LongInt;
function Sum(constref R: TDeep): Integer;
begin
  Result := R.L[0] + R.L[1] + R.L[2];
end;
procedure Forget(var P: Pointer);
begin
  P := nil;
end;
var
  D: TDeep; I: Integer; S, T: AnsiString; P: PChar; N: LongInt; Q: PLong;
begin
  for I := 0 to 5 do D.L[I] := I + 1;
  WriteLn(SizeOf(D), ' ', D.B.D.E, ' ', D.B.D.F, ' ', D.B.D.G.H, ' ', D.B.D.G.I, ' ', D.B.D.G.J, ' ', D.B.D.G.K[1], ' ', Sum(D));
  S := 'abc'; S := S + 'def'; T := S; UniqueString(T); P := PChar(T); P[0] := 'X'; WriteLn(S, ' ', T);
  N := 5; Q := @N; WriteLn(Q^); Forget(Pointer(Q)); WriteLn(Q = nil);
end.
