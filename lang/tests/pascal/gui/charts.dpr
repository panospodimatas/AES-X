program Charts;
{ hidden: 1 }
{ Charts: what the series have, what is drawn where, the mouse on it }

uses
  SysUtils, Classes, Types, Controls, Forms, Graphics, VclTee.TeEngine, VclTee.Series, VclTee.Chart;

type
  TForm1 = class(TForm)
  public
    procedure Clicked(Sender: TCustomChart; Series: TChartSeries; ValueIndex: Integer; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
    procedure AxisLabel(Sender: TChartAxis; Series: TChartSeries; ValueIndex: Integer; var LabelText: string);
    procedure MarkText(Sender: TChartSeries; ValueIndex: Integer; var MarkText: string);
  end;

  { the mouse's methods are protected }
  TOpenChart = class(TChart);

var
  F: TForm1;
  C: TOpenChart;
  A, B: TChartSeries;
  P: TPieSeries;
  Pic: TBitmap;
  Texts: TStringList;
  I, X, Y, Seen: Integer;
  R: TRect;

procedure TForm1.Clicked(Sender: TCustomChart; Series: TChartSeries; ValueIndex: Integer; Button: TMouseButton;
  Shift: TShiftState; X, Y: Integer);
begin
  WriteLn('click: ', Series.Title, ' ', ValueIndex, ' ', Series.XLabel[ValueIndex]);
end;

procedure TForm1.AxisLabel(Sender: TChartAxis; Series: TChartSeries; ValueIndex: Integer; var LabelText: string);
begin
  if Texts.IndexOf(LabelText) < 0 then
    Texts.Add(LabelText);
end;

procedure TForm1.MarkText(Sender: TChartSeries; ValueIndex: Integer; var MarkText: string);
begin
  MarkText := '<' + MarkText + '>';
end;

{ the axes' texts of a chart drawn 400 x 450: so high that there are as many as there can be, in any system's font }
procedure Draws(const Name: string);
begin
  Texts.Clear;
  Pic := C.TeeCreateBitmap(400, 450);
  Write(Name, ':');
  for I := 0 to Texts.Count - 1 do
    Write(' ', Texts[I]);
  WriteLn;
end;

{ how many of the picture's pixels have a colour }
function Pixels(Colour: TColor): Integer;
begin
  Result := 0;
  for Y := 0 to Pic.Height - 1 do
    for X := 0 to Pic.Width - 1 do
      if Pic.Canvas.Pixels[X, Y] = Colour then
        Inc(Result);
end;

begin
  Application.Initialize;
  Application.CreateForm(TForm1, F);
  Texts := TStringList.Create;
  C := TOpenChart.Create(F);
  C.Parent := F;
  C.SetBounds(0, 0, 400, 250);
  C.OnGetAxisLabel := F.AxisLabel;
  C.OnClickSeries := F.Clicked;

  A := C.AddSeries(TBarSeries);
  A.Title := 'Apples';
  A.Add(12, 'January');
  A.Add(17, 'February');
  A.Add(9, 'March');
  B := TBarSeries.Create(F);
  B.Title := 'Pears';
  C.AddSeries(B);
  B.AddArray([8, 11, 14]);
  WriteLn(C.SeriesCount, ' ', A.Count, ' ', A.YValues.Total:0:0, ' ', A.MaxYValue:0:0, ' ', A.MinYValue:0:0, ' ', B.XValue[2]:0:0);
  WriteLn(IntToHex(A.SeriesColor, 6), ' ', IntToHex(B.SeriesColor, 6), ' ', B.ParentChart = C);
  Draws('beside each other');
  WriteLn('both are seen: ', Pixels(A.SeriesColor) > 2000, ' ', Pixels(B.SeriesColor) > 2000);
  Pic.Free;
  (A as TBarSeries).MultiBar := mbStacked;
  WriteLn((B as TBarSeries).MultiBar = mbStacked);
  Draws('on each other');
  Pic.Free;
  (A as TBarSeries).MultiBar := mbStacked100;
  Draws('as parts');
  Pic.Free;
  (A as TBarSeries).MultiBar := mbSide;
  C.LeftAxis.SetMinMax(0, 40);
  C.LeftAxis.Increment := 20;
  C.LeftAxis.AxisValuesFormat := '0.0';
  Draws('from 0 to 40');
  Pic.Free;
  C.LeftAxis.Automatic := True;
  C.LeftAxis.Increment := 0;
  C.LeftAxis.AxisValuesFormat := '';

  { the mouse }
  Pic := C.TeeCreateBitmap(400, 250);
  Seen := 0;
  for X := 0 to 399 do
    if A.Clicked(X, C.ChartRect.Bottom - 10) = 1 then
      Inc(Seen);
  WriteLn('the second bar is as wide as it is drawn: ', (Seen >= 20) and (Seen <= 30));
  for X := 0 to 399 do
    if A.Clicked(X, C.ChartRect.Bottom - 10) = 1 then
    begin
      C.MouseDown(mbLeft, [], X + 5, C.ChartRect.Bottom - 10);
      Break;
    end;
  Pic.Free;

  { a colour stays with its series }
  A.Free;
  WriteLn(C.SeriesCount, ' ', IntToHex(B.SeriesColor, 6));
  B.SeriesColor := clMaroon;
  B.ValueColor[0] := clNavy;
  B.XLabel[0] := 'one';
  B.Delete(1);
  B.OnGetMarkText := F.MarkText;
  WriteLn(B.Count, ' ', B.YValue[1]:0:0, ' ', B.ValueColor[0] = clNavy, ' ', B.ValueColor[1] = clMaroon, ' ', B.GetMarkText(1));
  B.Free;

  { lines, with a gap; dates }
  A := TLineSeries.Create(F);
  A.ParentChart := C;
  A.AddArray([1, 2, 3]);
  A.AddNull;
  A.Add(2.5);
  WriteLn(A.IsNull(3), ' ', A.Count, ' ', A.MaxYValue:0:1);
  Draws('a line');
  Pic.Free;
  A.Clear;
  A.XValues.DateTime := True;
  A.AddXY(EncodeDate(2027, 1, 1), 5);
  A.AddXY(EncodeDate(2027, 1, 5), 500);
  C.BottomAxis.DateTimeFormat := 'yyyy-mm-dd';
  Draws('dates');
  Pic.Free;
  A.Free;

  { a pie }
  P := TPieSeries.Create(F);
  P.ParentChart := C;
  P.Title := 'Pie';
  P.Add(50, 'half');
  P.Add(30, 'less');
  P.Add(15, 'little');
  P.Add(5, 'least');
  WriteLn(P.GetMarkText(0), ', ', P.GetMarkText(3));
  Draws('a pie');
  WriteLn('its first slice is half of it: ', Abs(Pixels(P.ValueColor[0]) - Pixels(P.ValueColor[1]) - Pixels(P.ValueColor[2]) -
    Pixels(P.ValueColor[3])) < 900);
  R := C.ChartRect;
  WriteLn('right of the middle: ', P.Clicked((R.Left + R.Right) div 2 + 20, (R.Top + R.Bottom) div 2), ', left: ',
    P.Clicked((R.Left + R.Right) div 2 - 20, (R.Top + R.Bottom) div 2 + 20));
  Pic.Free;
  try
    P.YValue[7] := 1;
  except
    on E: ChartException do
      WriteLn(E.Message);
  end;
  C.FreeAllSeries;
  WriteLn(C.SeriesCount);
  Texts.Free;
  F.Free;
end.
