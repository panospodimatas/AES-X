program shiftconst;
{ Constants shifted past 32 bits }
{$MODE DELPHI}
const K = 1 shl 40; K31 = 1 shl 31; KN = -1 shl 4; KR = $FF00000000 shr 32; M = 2147483647 + 1; N = 65536 * 65536; O = -2147483647 - 2; P = 1 shl 63;
procedure Values;
var I: Integer; L: Int64; Q: QWord;
begin
  WriteLn(K, ' ', K31, ' ', KN, ' ', KR, ' ', M, ' ', N, ' ', O, ' ', P);
  WriteLn(1 shl 40, ' ', 1 shl 40 + 0, ' ', 1 shl 32 - 1, ' ', 3 shl 31, ' ', -1 shr 60);
  L := 1 shl 35; WriteLn(L); L := 65536 * 65536; WriteLn(L); Q := 1 shl 63; WriteLn(Q); I := 1; L := Int64(I) shl 40; WriteLn(L);
  I := 33; L := Int64(1) shl I; WriteLn(L); WriteLn(not 0, ' ', 5 and $FFFFFFFFFF, ' ', 1 shl 40 div 1024);
end;
procedure Bits;
var I: Integer; C: Cardinal; W: Word; L: Int64;
begin
  C := 1 shl 31; WriteLn(C); I := Integer(1 shl 31); WriteLn(I); I := 1 shl 30; WriteLn(I, ' ', I and (1 shl 30) <> 0);
  I := -5; WriteLn(I and (1 shl 31) <> 0); W := 1 shl 15; WriteLn(W); C := $FFFFFFFF; WriteLn(C and (1 shl 31)); L := (1 shl 31) or 1; WriteLn(L);
  I := 1 shl 31; WriteLn(I);
end;
begin
  Values; Bits;
end.
