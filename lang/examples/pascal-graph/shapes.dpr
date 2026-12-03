{$MODE FPC}
program shapes;

{ A Graph program, as Turbo Pascal's were: the BGI's window, Crt's keys }

uses
  Graph, Crt;

var
  Driver, Mode: SmallInt;
  X, Y, DX, DY, R, Colour: Integer;

begin
  Driver := Detect;
  InitGraph(Driver, Mode, '');
  if GraphResult <> grOk then
  begin
    WriteLn('Graphics: ', GraphErrorMsg(GraphResult));
    Halt(1);
  end;
  SetTextStyle(TriplexFont, HorizDir, 4);
  SetTextJustify(CenterText, TopText);
  SetColor(Yellow);
  OutTextXY(GetMaxX div 2, 8, 'gxPascal + BGI');
  SetTextStyle(DefaultFont, HorizDir, 1);
  OutTextXY(GetMaxX div 2, GetMaxY - 16, 'Any key ends');
  SetViewPort(20, 60, GetMaxX - 20, GetMaxY - 30, ClipOn);
  X := 100;
  Y := 100;
  DX := 3;
  DY := 2;
  R := 20;
  Colour := 1;
  repeat
    { the ball: drawn, shown a moment, its trail left in another colour }
    SetColor(Colour);
    SetFillStyle(SolidFill, Colour);
    FillEllipse(X, Y, R, R);
    Delay(15);
    SetFillStyle(HatchFill, DarkGray);
    SetColor(DarkGray);
    FillEllipse(X, Y, R, R);
    X := X + DX;
    Y := Y + DY;
    if (X < R) or (X > GetMaxX - 40 - R) then
    begin
      DX := -DX;
      Colour := Colour mod 15 + 1;
    end;
    if (Y < R) or (Y > GetMaxY - 90 - R) then
    begin
      DY := -DY;
      Colour := Colour mod 15 + 1;
    end;
  until KeyPressed;
  ReadKey;
  CloseGraph;
end.
