program StPas(input, output);
{$MODE STPASCAL}
var
  I: Integer;
  L: Long_Integer;
  S: String;
  B: Boolean;
begin
  I := 0;
  LOOP
    I := I + 1;
    EXIT IF I >= 5;
  END;
  WriteLn(I);
  L := 100000;
  L := L * 3;
  WriteLn(L, ' ', SizeOf(I), ' ', SizeOf(L));
  S := 'ST Pascal';
  WriteLn(S, ' ', SizeOf(S));
  B := (I = 5) & (L > 0) | False;
  WriteLn(B);
  CASE I OF
    1: WriteLn('one');
    OTHERWISE WriteLn('other');
  END;
  WriteLn(Shl(1, 4), ' ', Shr(256, 4));
end.
