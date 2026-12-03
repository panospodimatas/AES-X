program Control;
label
  Done;
var
  I, J, N: Integer;
  C: Char;
begin
  for I := 5 downto 1 do
    Write(I);
  WriteLn;
  N := 0;
  for I := 1 to 10 do
  begin
    if I mod 2 = 0 then Continue;
    if I > 7 then Break;
    N := N + I;
  end;
  WriteLn(N);
  I := 0;
  while True do
  begin
    Inc(I);
    if I = 4 then Break;
  end;
  WriteLn(I);
  J := 0;
  repeat
    J := J + 3;
  until J > 10;
  WriteLn(J);
  for C := 'a' to 'e' do
    case C of
      'a', 'e': Write('V');
      'b'..'d': Write('c');
    end;
  WriteLn;
  I := 0;
  if I = 0 then goto Done;
  WriteLn('skipped');
Done:
  WriteLn('done');
  for I := 1 to 3 do
    for J := 1 to 3 do
    begin
      if J = 2 then Break;
      Write(I, J, ' ');
    end;
  WriteLn;
  N := 17;
  case N div 10 of
    0: WriteLn('one digit');
    1: begin WriteLn('teens'); end;
  else
    WriteLn('more');
  end;
  WriteLn(-7 div 2, ' ', -7 mod 2, ' ', 7 shl 2, ' ', 255 shr 4, ' ', 6 xor 3, ' ', not 0);
end.
