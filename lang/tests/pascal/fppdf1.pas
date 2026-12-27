program fppdf1;
{$IFDEF FPC}{$MODE OBJFPC}{$H+}{$ENDIF}
{ fpPDF: a document with the fonts every reader has: its pages, texts, lines, shapes, links and outline }
uses SysUtils, Classes, ZStream, FPImage, fpPDF;

{$I pdfread.inc}

var
  D: TPDFDocument;
  P: TPDFPage;
  S: TPDFSection;
  Paper: TPDFPaper;
  Points: array[0..2] of TPDFCoord;
  Helv, Times, Style, I: Integer;
  First: string;
begin
  D := TPDFDocument.Create(nil);
  D.Infos.Title := 'A (first) one';
  D.Infos.Author := #$CE#$A0#$CE#$AC#$CE#$BD#$CE#$BF#$CF#$82;
  D.Infos.Producer := 'test';
  D.Options := [poNoTrailerID, poOutLine];
  D.PageLayout := lTwo;
  D.StartDocument;
  Helv := D.AddFont('Helvetica');
  Times := D.AddFont('Times-Bold');
  Style := D.AddLineStyleDef(2, clRed, ppsDash);
  WriteLn(Helv, ' ', Times, ' ', Style, ' ', D.AddFont('Helvetica'));

  S := D.Sections.AddSection;
  S.Title := 'Texts';
  P := D.Pages.AddPage;
  S.AddPage(P);
  P.SetFont(Helv, 12);
  P.SetColor(clBlue, False);
  P.WriteText(20, 30, 'Hello (you) \ me');
  P.WriteText(20, 40, 'gr'#$C3#$BC#$C3#$9F' '#$E2#$82#$AC, 90);
  P.SetFont(Times, 10);
  P.WriteText(20, 50, 'under', 0, True, False);
  P.WriteText(20, 60, 'through', 30, False, True);
  P.AddExternalLink(20, 70, 50, 10, 'http://example.org/a b', False);
  P.DrawLineStyle(10, 10, 100, 10, Style);

  S := D.Sections.AddSection;
  S.Title := 'Shapes';
  P := D.Pages.AddPage;
  S.AddPage(P);
  P.UnitOfMeasure := uomPixels;
  P.PaperType := ptCustom;
  Paper.W := 200;
  Paper.H := 100;
  P.Paper := Paper;
  P.SetColor(clGreen);
  P.SetPenStyle(ppsDot, 1);
  P.DrawRect(10, 90, 30, 20, 1, False, True);
  P.DrawRect(50, 90, 30, 20, 1, True, True, 45);
  P.DrawRoundedRect(90, 90, 30, 20, 5, 2, True, False);
  P.DrawEllipse(130, 90, 30, 20, 1, True, False);
  Points[0] := PDFCoord(1, 1);
  Points[1] := PDFCoord(20, 1);
  Points[2] := PDFCoord(10, 15);
  P.DrawPolygon(Points, 0.5);
  P.FillStrokePath;
  P.DrawPolyLine(Points, 0.5);
  P.StrokePath;
  P.MoveTo(5, 5);
  P.CubicCurveTo(10, 10, 20, 10, 25, 5, 1);
  P.PushGraphicsStack;
  P.DrawPolygon(Points, 1);
  P.ClipPath;
  P.ResetPath;
  P.PopGraphicsStack;
  P := D.Pages.AddPage;
  S.AddPage(P);
  P.PaperType := ptA5;
  P.Orientation := ppoLandscape;
  WriteLn(P.Paper.W, ' ', P.GetPaperHeight:0:1, ' ', D.Pages.Count, ' ', D.Sections.Count, ' ', S.PageCount);

  First := PdfText(D);
  ShowPdf(First, ['']);
  WriteLn('the same again: ', PdfText(D) = First);
  D.Free;

  { every paper's size in points, both ways }
  D := TPDFDocument.Create(nil);
  D.Options := [poPageOriginAtTop];
  P := D.Pages.AddPage;
  P.UnitOfMeasure := uomPixels;
  for I := Ord(ptA4) to Ord(High(TPDFPaperType)) do
  begin
    P.PaperType := TPDFPaperType(I);
    Write(P.Paper.W, 'x', P.Paper.H, ' ');
  end;
  WriteLn;
  try
    P.SetFont(3, 10);
    P.WriteText(1, 1, 'x');
    WriteLn(PdfText(D) <> '');
  except
    on E: Exception do
      WriteLn(E is EPDF);
  end;
  D.Free;
end.
