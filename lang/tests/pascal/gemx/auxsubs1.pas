PROGRAM AuxTest;
{$I AUXSUBS.PAS}
VAR h, m, s, mo, d, y: Short_Integer;
    w: Short_Integer;
    l, hz: Long_Integer;
    c: C_String;
    p: Str255;
    f: Text;
    e: Short_Integer;
BEGIN
  w := 1234;
  l := Addr_Integer(w);
  WriteLn('wpeek ', WPeek(l));
  WPoke(l, 4321);
  WriteLn('w ', w);
  LPoke(l, 0);
  hz := LPeek($4BA);
  WriteLn('hz200 positive ', hz >= 0);
  Get_Date(mo, d, y);
  WriteLn('year ok ', y >= 2026);
  P_To_Cstr('Atari', c);
  C_To_Pstr(c, p);
  WriteLn('back ', p, ' ', Length(p));
  IO_Check(False);
  Reset(f, '/no/such/file');
  e := IO_Result;
  WriteLn('io error ', e <> 0);
  GotoXY(0, 0);
  InverseVideo;
  Write('inverse');
  NormVideo;
  WriteLn;
END.
