program PrnTest;
{ A13: Delphi's Printers -- Printer's settings, two pages of everything a canvas draws into
  a PDF file, Abort, AssignPrn, the errors }

uses
  SysUtils, Classes, Types, Graphics, Forms, Dialogs, Printers;

function FileText(const Name: string): string;
var
  F: TFileStream;
begin
  F := TFileStream.Create(Name, fmOpenRead);
  try
    SetLength(Result, F.Size);
    F.ReadBuffer(Result[1], F.Size);
  finally
    F.Free;
  end;
end;

function Many(const What, S: string): Integer;
var
  I: Integer;
begin
  Result := 0;
  for I := 1 to Length(S) - Length(What) + 1 do
    if (S[I] = What[1]) and (Copy(S, I, Length(What)) = What) then
      Inc(Result);
end;

procedure Report(const Name: string);
var
  S: string;
begin
  S := FileText(Name);
  WriteLn(Name, ': ', Copy(S, 1, 8), ' pages ', Many('/Type/Page/', S), ' pictures ', Many('/Type/XObject', S) > 0, ' ',
    Copy(S, Pos('/MediaBox', S), 27), ' upright ', Many('[0 0 595.', S), ' across ', Many('[0 0 841.', S));
end;

procedure Settings;
begin
  Printer.PrinterName := 'PDF file';
  WriteLn(Printer.Printers[Printer.Printers.Count - 1], ' ', Printer.PrinterIndex = Printer.Printers.Count - 1, ' ',
    Printer.Printing, ' ', Printer.PageNumber, ' ', Printer.Copies, ' ', pcOrientation in Printer.Capabilities);
  Printer.PaperSize := 9;
  WriteLn(Printer.XDPI, ' ', Printer.YDPI, ' ', Printer.PageWidth, ' ', Printer.PageHeight, ' ', Ord(Printer.Orientation));
  Printer.Orientation := poLandscape;
  WriteLn(Printer.PageWidth, ' ', Printer.PageHeight, ' ', Ord(Printer.Orientation), ' ', Printer.Canvas.ClipRect.Right);
  Printer.Orientation := poPortrait;
  { a font's points are the paper's }
  Printer.Canvas.Font.Size := 12;
  WriteLn(Printer.Canvas.Font.PixelsPerInch, ' ', Printer.Canvas.Font.Height, ' ', Printer.Canvas.TextHeight('Ag') * 600 > 80 * Printer.YDPI,
    ' ', Printer.Canvas.TextWidth('Wide') * 600 > 150 * Printer.XDPI);
  Printer.Canvas.Font.Height := -200;
  WriteLn(Printer.Canvas.Font.Size, ' ', Printer.Canvas.Pixels[0, 0]);
end;

procedure Errors;
begin
  try
    Printer.NewPage;
  except
    on E: EPrinter do WriteLn(E.ClassName, ': ', E.Message);
  end;
  try
    Printer.PrinterIndex := 9999;
  except
    on E: EPrinter do WriteLn(E.Message);
  end;
  try
    Printer.PrinterName := 'none of that name';
  except
    on E: EPrinter do WriteLn(E.Message);
  end;
  { no file, and nobody to ask }
  try
    Printer.BeginDoc;
  except
    on E: EAbort do WriteLn(E.ClassName, ' ', Printer.Printing);
  end;
  with TPrintDialog.Create(nil) do
    try
      Options := [poPageNums];
      MinPage := 1;
      MaxPage := 9;
      WriteLn('dialog: ', Execute, ' ', Copies);
    finally
      Free;
    end;
end;

procedure Pages;
var
  C: TCanvas;
  B: TBitmap;
  I: Integer;
begin
  Printer.FileName := 'printed.pdf';
  Printer.Title := 'gxPascal prints';
  Printer.BeginDoc;
  WriteLn(Printer.Printing, ' ', Printer.PageNumber);
  try
    Printer.Copies := 2;
  except
    on E: EPrinter do WriteLn(E.Message);
  end;
  C := Printer.Canvas;
  C.Font.Name := 'Arial';
  C.Font.Size := 24;
  C.Font.Style := [fsBold];
  C.TextOut(600, 400, 'gxPascal prints');
  WriteLn(C.PenPos.X = 600 + C.TextWidth('gxPascal prints'), ' ', C.PenPos.Y);
  C.Font.Style := [];
  C.Font.Size := 12;
  C.Font.Color := clBlue;
  C.Brush.Color := clYellow;
  C.TextOut(600, 700, 'Ελληνικά, Grüße, 42 €');
  C.Brush.Style := bsClear;
  C.TextRect(Rect(2400, 700, 3000, 800), 2400, 700, 'cut where it does not fit');
  { lines: each style, a wide one }
  for I := 0 to 4 do
  begin
    C.Pen.Style := TPenStyle(I);
    C.MoveTo(600, 1000 + I * 60);
    C.LineTo(4300, 1000 + I * 60);
  end;
  C.Pen.Style := psSolid;
  C.Pen.Width := 20;
  C.Pen.Color := clRed;
  C.Polyline([Point(600, 1500), Point(1200, 1350), Point(1800, 1500), Point(2400, 1350)]);
  { shapes }
  C.Pen.Width := 8;
  C.Pen.Color := clBlack;
  C.Brush.Color := clAqua;
  C.Rectangle(600, 1700, 1400, 2200);
  C.Ellipse(1600, 1700, 2400, 2200);
  C.RoundRect(2600, 1700, 3400, 2200, 200, 200);
  C.Brush.Color := clLime;
  C.Pie(600, 2400, 1400, 3200, 1400, 2800, 1000, 2400);
  C.Chord(1600, 2400, 2400, 3200, 2400, 2800, 1600, 2800);
  C.Arc(2600, 2400, 3400, 3200, 3400, 2800, 2600, 2800);
  C.Polygon([Point(3600, 2400), Point(4300, 3200), Point(3600, 3200), Point(4300, 2400)]);
  { fills without an outline, side by side: no gap between }
  C.Brush.Color := clMaroon;
  C.FillRect(Rect(600, 3400, 1000, 3600));
  C.Brush.Color := clNavy;
  C.FillRect(Rect(1000, 3400, 1400, 3600));
  C.Brush.Color := clGreen;
  C.FrameRect(Rect(1600, 3400, 2400, 3600));
  C.Pen.Style := psDash;
  C.Pen.Width := 1;
  C.Brush.Style := bsClear;
  C.Rectangle(2600, 3400, 3400, 3600);
  C.Polygon([Point(3600, 3600), Point(3950, 3300), Point(4300, 3600)]);
  C.Pen.Style := psSolid;
  C.Pixels[100, 100] := clRed;
  { a picture: as it is, stretched, a part of it }
  B := TBitmap.Create;
  try
    B.SetSize(40, 30);
    B.Canvas.Brush.Color := clRed;
    B.Canvas.FillRect(Rect(0, 0, 20, 30));
    B.Canvas.Brush.Color := clBlue;
    B.Canvas.FillRect(Rect(20, 0, 40, 30));
    C.Draw(600, 3800, B);
    C.StretchDraw(Rect(1000, 3800, 1800, 4400), B);
    C.CopyRect(Rect(2000, 3800, 2400, 4400), B.Canvas, Rect(10, 0, 30, 30));
  finally
    B.Free;
  end;
  { a page the other way, of its own }
  Printer.NewPage;
  Printer.Orientation := poLandscape;
  WriteLn(Printer.PageNumber, ' ', Printer.PageWidth, ' ', Printer.Canvas.Font.Size, ' ', Printer.Canvas.PenPos.X);
  Printer.Canvas.TextOut(600, 400, 'Across');
  try
    Printer.Orientation := poPortrait;
  except
    on E: EPrinter do WriteLn(E.Message);
  end;
  Printer.EndDoc;
  WriteLn(Printer.Printing, ' ', Printer.PageNumber, ' ', Printer.Aborted);
  Report('printed.pdf');
  { thrown away: no file }
  Printer.Orientation := poPortrait;
  Printer.FileName := 'thrown.pdf';
  Printer.BeginDoc;
  Printer.Canvas.TextOut(100, 100, 'nothing');
  Printer.Abort;
  WriteLn(Printer.Printing, ' ', Printer.Aborted, ' ', FileExists('thrown.pdf'));
end;

procedure AsText;
var
  F: Text;
  I: Integer;
begin
  Printer.FileName := 'text.pdf';
  Printer.Canvas.Font.Name := 'Courier New';
  Printer.Canvas.Font.Size := 10;
  Printer.Canvas.Font.Color := clBlack;
  AssignPrn(F);
  Rewrite(F);
  WriteLn('text: ', Printer.Printing);
  for I := 1 to 80 do
    WriteLn(F, 'Line ', I:3, #9, 'a tab, then ', I * 1.5:8:2);
  Write(F, StringOfChar('w', 200));
  Write(F, #12, 'after a form feed');
  WriteLn(Printer.PageNumber);
  CloseFile(F);
  WriteLn(Printer.Printing);
  Report('text.pdf');
end;

begin
  Settings;
  Errors;
  Pages;
  AsText;
end.
