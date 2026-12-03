{ The Graph unit without Crt: shapes, fills, text and palettes in three modes; what it
  measures printed, a frame left at each CloseGraph }
program Graph1;

{$MODE FPC}

uses Graph;

var
  Gd, Gm: SmallInt;
  Lo, Hi: SmallInt;
  I: Integer;
  P: array[1..5] of PointType;
  Pal: PaletteType;
  View: ViewPortType;
  Text: TextSettingsType;
  Arcs: ArcCoordsType;
  Buf: Pointer;
  Size: LongInt;
  R, G, B: SmallInt;

procedure Shapes;
const
  Styles: array[0..3] of Word = (SolidLn, DottedLn, CenterLn, DashedLn);
begin
  SetColor(White);
  Rectangle(0, 0, GetMaxX, GetMaxY);
  for I := 0 to 3 do
  begin
    SetLineStyle(Styles[I], 0, NormWidth);
    Line(10, 10 + I * 8, 150, 10 + I * 8);
    SetLineStyle(Styles[I], 0, ThickWidth);
    Line(160, 10 + I * 8, 300, 10 + I * 8);
  end;
  SetLineStyle(UserBitLn, $F0F0, NormWidth);
  Line(10, 45, 300, 45);
  SetLineStyle(SolidLn, 0, NormWidth);
  for I := 0 to 11 do
  begin
    SetFillStyle(I, I + 1);
    Bar(10 + I * 25, 55, 30 + I * 25, 80);
  end;
  SetFillStyle(HatchFill, Yellow);
  Bar3D(320, 30, 380, 80, 12, TopOn);
  SetColor(LightRed);
  Circle(440, 55, 25);
  Arc(500, 55, 45, 225, 25);
  GetArcCoords(Arcs);
  WriteLn('arc ', Arcs.X, ',', Arcs.Y, ' from ', Arcs.XStart, ',', Arcs.YStart, ' to ', Arcs.XEnd, ',', Arcs.YEnd);
  Ellipse(570, 55, 0, 360, 40, 15);
  SetFillStyle(SolidFill, Green);
  PieSlice(60, 140, 30, 330, 40);
  SetFillStyle(LtSlashFill, Cyan);
  Sector(160, 140, 0, 180, 45, 25);
  SetFillStyle(SolidFill, Magenta);
  FillEllipse(260, 140, 40, 20);
  P[1].X := 320; P[1].Y := 100; P[2].X := 400; P[2].Y := 110; P[3].X := 380; P[3].Y := 180;
  P[4].X := 330; P[4].Y := 170; P[5].X := 320; P[5].Y := 100;
  SetFillStyle(InterleaveFill, LightBlue);
  FillPoly(4, P);
  SetColor(Yellow);
  DrawPoly(5, P);
  { flood fill: a box, filled from inside }
  SetColor(White);
  Rectangle(420, 100, 500, 180);
  Line(420, 100, 500, 180);
  SetFillStyle(SolidFill, Brown);
  FloodFill(480, 120, White);
  WriteLn('pixel ', GetPixel(480, 120), ' ', GetPixel(440, 160), ' ', GetPixel(420, 100));
  { an image, put back four ways }
  Size := ImageSize(420, 100, 500, 180);
  GetMem(Buf, Size);
  GetImage(420, 100, 500, 180, Buf^);
  PutImage(520, 100, Buf^, NormalPut);
  PutImage(530, 110, Buf^, XORPut);
  FreeMem(Buf, Size);
  WriteLn('image ', Size);
end;

procedure Texts;
const
  Names: array[0..10] of String[12] = ('Default', 'Triplex', 'Small', 'SansSerif', 'Gothic', 'Script',
    'Simplex', 'TriplexScr', 'Complex', 'European', 'Bold');
var
  Y: Integer;
begin
  Y := 200;
  for I := 0 to 10 do
  begin
    SetTextStyle(I, HorizDir, 1 + Ord(I > 0) * 2);
    SetColor(9 + I mod 6);
    OutTextXY(10, Y, Names[I] + ' ABC xyz 123');
    WriteLn(Names[I], ': ', TextWidth('ABC xyz'), ' x ', TextHeight('ABC xyz'));
    Y := Y + TextHeight('H') + 6;
  end;
  SetTextStyle(SansSerifFont, VertDir, 2);
  SetTextJustify(CenterText, CenterText);
  OutTextXY(GetMaxX - 40, 300, 'Vertical');
  SetUserCharSize(3, 1, 1, 1);
  SetTextStyle(TriplexFont, HorizDir, UserCharSize);
  OutTextXY(450, 240, 'Wide');
  GetTextSettings(Text);
  WriteLn('text ', Text.Font, ' ', Text.Direction, ' ', Text.CharSize, ' ', Text.Horiz, ' ', Text.Vert);
  SetTextStyle(DefaultFont, HorizDir, 2);
  SetTextJustify(RightText, BottomText);
  OutTextXY(GetMaxX - 4, GetMaxY - 4, 'Right');
  SetTextJustify(LeftText, TopText);
  { a viewport clips }
  SetViewPort(450, 300, 600, 380, ClipOn);
  GetViewSettings(View);
  WriteLn('view ', View.X1, ',', View.Y1, ' ', View.X2, ',', View.Y2, ' ', View.Clip);
  SetColor(LightGreen);
  Circle(70, 40, 60);
  SetViewPort(0, 0, GetMaxX, GetMaxY, ClipOn);
end;

begin
  Gd := Detect;
  InitGraph(Gd, Gm, '');
  if GraphResult <> grOk then
  begin
    WriteLn('no graphics');
    Halt(1);
  end;
  WriteLn(GetDriverName, ' ', GetModeName(Gm), ': ', GetMaxX + 1, ' x ', GetMaxY + 1, ', ', GetMaxColor + 1, ' colours');
  GetModeRange(Gd, Lo, Hi);
  WriteLn('modes ', Lo, '..', Hi, ', max ', GetMaxMode);
  Shapes;
  Texts;
  GetPalette(Pal);
  WriteLn('palette ', Pal.Size, ': ', Pal.Colors[6].Red, ' ', Pal.Colors[6].Green, ' ', Pal.Colors[6].Blue);
  CloseGraph;

  { 256 colours: a ramp of grey made with SetRGBPalette }
  Gd := D8bit;
  Gm := m320x200;
  InitGraph(Gd, Gm, '');
  WriteLn(GetModeName(Gm), ': ', GetMaxX + 1, ' x ', GetMaxY + 1, ', ', GetMaxColor + 1, ' colours');
  for I := 0 to 255 do
  begin
    SetColor(I);
    Line(I + 32, 20, I + 32, 90);
  end;
  for I := 16 to 31 do
    SetRGBPalette(I, I * 8, 0, 255 - I * 8);
  GetRGBPalette(20, R, G, B);
  WriteLn('rgb 20: ', R, ' ', G, ' ', B);
  for I := 0 to 15 do
  begin
    SetFillStyle(SolidFill, 16 + I);
    Bar(32 + I * 16, 110, 46 + I * 16, 180);
  end;
  CloseGraph;

  { CGA's four colours, the background set }
  Gd := CGA;
  Gm := CGAC1;
  InitGraph(Gd, Gm, '');
  WriteLn(GetModeName(Gm), ': ', GetMaxX + 1, ' x ', GetMaxY + 1, ', ', GetMaxColor + 1, ' colours');
  SetBkColor(Blue);
  for I := 1 to 3 do
  begin
    SetColor(I);
    Circle(60 + I * 60, 100, 50);
    SetFillStyle(SolidFill, I);
    FloodFill(60 + I * 60, 100, I);
  end;
  CloseGraph;

  { errors }
  Gd := VGA;
  Gm := 7;
  InitGraph(Gd, Gm, '');
  I := GraphResult;
  WriteLn('VGA mode 7: ', I, ' ', GraphErrorMsg(I));
end.
