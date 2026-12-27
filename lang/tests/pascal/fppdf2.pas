program fppdf2;
{$IFDEF FPC}{$MODE OBJFPC}{$H+}{$ENDIF}
{ fpPDF: what goes into the file: a TrueType font, whole or only the glyphs used, pictures, what an archive wants }
uses SysUtils, Classes, ZStream, FPImage, FPWriteJPEG, fpParseTTF, fpFontTextMapping, fpTTF, fpPDF;

{$I tinyfont.inc}
{$I pdfread.inc}

const
  { alpha, B, an A with an acute, the euro }
  Sample = #$CE#$B1'B'#$C3#$81#$E2#$82#$AC;

procedure FontPdf(Options: TPDFOptions; const Wanted: array of string);
var
  D: TPDFDocument;
  P: TPDFPage;
  S: string;
  F: Integer;
begin
  D := TPDFDocument.Create(nil);
  D.Options := Options + [poNoTrailerID];
  D.StartDocument;
  F := D.AddFont('tiny1.ttf', 'Tiny Test');
  P := D.Pages.AddPage;
  D.Sections.AddSection.AddPage(P);
  P.SetFont(F, 20);
  P.WriteText(10, 20, 'AB ' + Sample, 0, True, False);
  P.WriteText(10, 40, 'B', 0);
  S := PdfText(D);
  ShowPdf(S, Wanted);
  WriteLn('the same again: ', PdfText(D) = S);
  D.Free;
end;

function Picture(W, H: Integer; Clear, Gray: Boolean): TFPMemoryImage;
var
  X, Y: Integer;
begin
  Result := TFPMemoryImage.Create(W, H);
  for Y := 0 to H - 1 do
    for X := 0 to W - 1 do
      if Gray then
        Result.Colors[X, Y] := FPColor($4000 + X * $1111, $4000 + X * $1111, $4000 + X * $1111)
      else if Clear then
        Result.Colors[X, Y] := FPColor(X * $1111, Y * $1111, $8080, $FFFF - X * $1111)
      else
        Result.Colors[X, Y] := FPColor(X * $1111, Y * $1111, $8080);
end;

procedure SaveJpeg(const FileName: string; Gray: Boolean);
var
  I: TFPMemoryImage;
  W: TFPWriterJPEG;
begin
  I := Picture(16, 8, False, Gray);
  W := TFPWriterJPEG.Create;
  W.GrayScale := Gray;
  I.SaveToFile(FileName, W);
  W.Free;
  I.Free;
end;

procedure ShowBytes(const B: TBytes);
var
  I: Integer;
begin
  for I := 0 to High(B) do
    Write(IntToHex(B[I], 2));
  WriteLn;
end;

procedure Pictures(Options: TPDFOptions);
var
  D: TPDFDocument;
  P: TPDFPage;
  I: TPDFImageItem;
  S: string;
  K: Integer;
begin
  D := TPDFDocument.Create(nil);
  D.Options := Options + [poNoTrailerID];
  D.StartDocument;
  P := D.Pages.AddPage;
  D.Sections.AddSection.AddPage(P);
  P.UnitOfMeasure := uomPixels;
  for K := 0 to 1 do
  begin
    I := D.Images.AddImageItem;
    I.Image := Picture(3, 2, K = 1, False);
    I.OwnsImage := True;
    P.DrawImageRawSize(10 + 100 * K, 100, 3, 2, K);
  end;
  WriteLn(D.Images.AddFromFile('fppdf2.jpg', True), ' ', D.Images.AddFromFile('fppdf2g.jpg', True), ' ',
    D.Images.AddFromFile('fppdf2g.jpg', False));
  P.DrawImage(10, 200, 32, 16, 2);
  P.DrawImage(10, 300, 32, 16, 3, 90);
  for K := 0 to D.Images.Count - 1 do
    Write(D.Images[K].Width, 'x', D.Images[K].Height, ' ', D.Images[K].HasMask, '; ');
  WriteLn;
  ShowBytes(D.Images[0].StreamedData);
  ShowBytes(D.Images[1].StreamedMask);
  S := PdfText(D);
  ShowPdf(S, ['/Page ', '/XObject', '/Length ']);
  D.Free;
end;

procedure Archive;
var
  D: TPDFDocument;
  P: TPDFPage;
  S: string;
begin
  D := TPDFDocument.Create(nil);
  D.Infos.Title := 'Title & more';
  D.Infos.Author := Sample;
  D.Infos.Producer := 'test';
  D.Infos.ApplicationName := 'app';
  D.Infos.Keywords := 'one two';
  D.Infos.CreationDate := EncodeDate(2020, 1, 2) + EncodeTime(3, 4, 5, 0);
  D.Options := [poMetadataEntry, poUTF16Info, poCompressText];
  D.StartDocument;
  D.AddPDFA1sRGBOutputIntent;
  P := D.Pages.AddPage;
  D.Sections.AddSection.AddPage(P);
  S := PdfText(D);
  ShowPdf(Copy(S, 1, Pos('/ID', S) - 1) + Copy(S, Pos(#13#10'startxref', S), MaxInt), ['/OutputIntent', '/N 3']);
  { but for the date, which has the machine's time zone }
  WriteLn(StringReplace(Copy(S, Pos('/Title', S), Pos('/CreationDate', S) - Pos('/Title', S)), #13#10, ' ', [rfReplaceAll]),
    Copy(S, Pos('/Keywords', S), 19));
  WriteLn(Pos('<dc:title><rdf:Alt><rdf:li xml:lang="x-default">Title &amp; more<', S) > 0, ' ',
    Pos('<xmp:CreateDate>2020-01-02T03:04:05', S) > 0, ' ', Pos('/CreationDate (D:20200102030405', S) > 0, ' ',
    Pos('/ID [<', S) > 0);
  D.Free;
end;

begin
  MakeFont('tiny1.ttf', 'Tiny Test', '', 64);
  FontPdf([], ['/Font', '/Length ']);
  FontPdf([poSubsetFont, poCompressText, poCompressFonts], ['/Font', '/Length1', '/Contents']);
  gTTFontCache.Clear;
  SaveJpeg('fppdf2.jpg', False);
  SaveJpeg('fppdf2g.jpg', True);
  Pictures([]);
  Pictures([poUseImageTransparency, poUseRawJPEG]);
  Archive;
  DeleteFile('tiny1.ttf');
  DeleteFile('fppdf2.jpg');
  DeleteFile('fppdf2g.jpg');
end.
