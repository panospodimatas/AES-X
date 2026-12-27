{ fppdf's pages, and what a document has besides them: sections, fonts, pictures, line styles. }

{ TPDFMatrix }

function TPDFMatrix.Transform(APoint: TPDFCoord): TPDFCoord;
begin
  Result := Transform(APoint.X, APoint.Y);
end;

function TPDFMatrix.Transform(X, Y: TPDFFloat): TPDFCoord;
begin
  Result.X := _00 * X + _20;
  Result.Y := _11 * Y + _21;
end;

function TPDFMatrix.ReverseTransform(APoint: TPDFCoord): TPDFCoord;
begin
  Result.X := (APoint.X - _20) / _00;
  Result.Y := (APoint.Y - _21) / _11;
end;

procedure TPDFMatrix.SetXScalation(const AValue: TPDFFloat);
begin
  _00 := AValue;
end;

procedure TPDFMatrix.SetYScalation(const AValue: TPDFFloat);
begin
  _11 := AValue;
end;

procedure TPDFMatrix.SetXTranslation(const AValue: TPDFFloat);
begin
  _20 := AValue;
end;

procedure TPDFMatrix.SetYTranslation(const AValue: TPDFFloat);
begin
  _21 := AValue;
end;

{ TPDFPage }

constructor TPDFPage.Create(const ADocument: TPDFDocument);
begin
  inherited Create(ADocument);
  FLastFontColor := clBlack;
  FPaperType := ptA4;
  FUnitOfMeasure := uomMillimeters;
  if Assigned(ADocument) then
  begin
    FPaperType := ADocument.DefaultPaperType;
    FOrientation := ADocument.DefaultOrientation;
    FUnitOfMeasure := ADocument.DefaultUnitOfMeasure;
  end;
  FMatrix._00 := 1;
  FMatrix._20 := 0;
  CalcPaperSize;
  AdjustMatrix;
  FAnnots := CreateAnnotList;
end;

destructor TPDFPage.Destroy;
begin
  FObjects.Free;
  FAnnots.Free;
  inherited Destroy;
end;

function TPDFPage.CreateAnnotList: TPDFAnnotList;
begin
  Result := TPDFAnnotList.Create(Document);
end;

procedure TPDFPage.CalcPaperSize;
var
  P: TPDFPaper;
  A, B: Integer;
begin
  if FPaperType = ptCustom then
    Exit;
  A := 0;
  B := 1;
  if FOrientation = ppoLandscape then
  begin
    A := 1;
    B := 0;
  end;
  P.H := PDFPaperSizes[FPaperType, A];
  P.W := PDFPaperSizes[FPaperType, B];
  P.Printable.T := PDFPaperPrintables[FPaperType, A];
  P.Printable.L := PDFPaperPrintables[FPaperType, B];
  P.Printable.R := PDFPaperPrintables[FPaperType, 2 + A];
  P.Printable.B := PDFPaperPrintables[FPaperType, 2 + B];
  FPaper := P;
end;

procedure TPDFPage.SetOrientation(AValue: TPDFPaperOrientation);
begin
  if FOrientation = AValue then
    Exit;
  FOrientation := AValue;
  CalcPaperSize;
  AdjustMatrix;
end;

procedure TPDFPage.SetPaperType(AValue: TPDFPaperType);
begin
  if FPaperType = AValue then
    Exit;
  FPaperType := AValue;
  CalcPaperSize;
  AdjustMatrix;
end;

procedure TPDFPage.SetPaper(const AValue: TPDFPaper);
begin
  FPaper := AValue;
  AdjustMatrix;
end;

procedure TPDFPage.SetUnitOfMeasure(AValue: TPDFUnitOfMeasure);
begin
  if FUnitOfMeasure = AValue then
    Exit;
  FUnitOfMeasure := AValue;
  AdjustMatrix;
end;

procedure TPDFPage.AdjustMatrix;
begin
  FMatrix._11 := 1;
  FMatrix._21 := 0;
  if Assigned(Document) and (poPageOriginAtTop in Document.Options) then
  begin
    FMatrix._11 := -1;
    FMatrix._21 := GetPaperHeight;
  end;
end;

function TPDFPage.GetPaperHeight: TPDFFloat;
begin
  case FUnitOfMeasure of
    uomMillimeters: Result := PDFTomm(FPaper.H);
    uomCentimeters: Result := PDFtoCM(FPaper.H);
    uomInches: Result := PDFtoInches(FPaper.H);
  else
    Result := FPaper.H;
  end;
end;

procedure TPDFPage.DoUnitConversion(var APoint: TPDFCoord);
begin
  case FUnitOfMeasure of
    uomMillimeters: APoint := PDFCoord(mmToPDF(APoint.X), mmToPDF(APoint.Y));
    uomCentimeters: APoint := PDFCoord(cmToPDF(APoint.X), cmToPDF(APoint.Y));
    uomInches: APoint := PDFCoord(InchesToPDF(APoint.X), InchesToPDF(APoint.Y));
  end;
end;

{ a position on the page, on the paper }
function TPDFPage.Place(X, Y: TPDFFloat): TPDFCoord;
begin
  Result := FMatrix.Transform(X, Y);
  DoUnitConversion(Result);
end;

{ and a size }
function TPDFPage.Extent(W, H: TPDFFloat): TPDFCoord;
begin
  Result := PDFCoord(W, H);
  DoUnitConversion(Result);
end;

{ What comes next is turned around APos, which is 0, 0 for it; AddTurned adds it and ends that. }
function TPDFPage.Turn(const ADegrees: Single; var APos: TPDFCoord): Boolean;
var
  A: Single;

  function Num(V: Double): string;
  begin
    Result := FormatFloat(PDF_NUMBER_MASK, V, Dots) + ' ';
  end;

begin
  Result := ADegrees <> 0;
  if not Result then
    Exit;
  A := DegToRad(-ADegrees);
  AddObject(TPDFPushGraphicsStack.Create(Document));
  AddObject(TPDFFreeFormString.Create(Document, Num(Cos(A)) + Num(-Sin(A)) + Num(Sin(A)) + Num(Cos(A)) +
    Format('%.4f %.4f cm', [APos.X, APos.Y], Dots) + CRLF));
  APos := PDFCoord(0, 0);
end;

procedure TPDFPage.AddTurned(AObject: TPDFObject; ATurned: Boolean);
begin
  AddObject(AObject);
  if ATurned then
    AddObject(TPDFPopGraphicsStack.Create(Document));
end;

function TPDFPage.GetO(AIndex: Integer): TPDFObject;
begin
  if FObjects = nil then
    raise EListError.CreateFmt(SBadPage, [AIndex]);
  Result := TPDFObject(FObjects[AIndex]);
end;

function TPDFPage.GetObjectCount: Integer;
begin
  Result := 0;
  if Assigned(FObjects) then
    Result := FObjects.Count;
end;

function TPDFPage.HasImages: Boolean;
var
  I: Integer;
begin
  for I := 0 to ObjectCount - 1 do
    if FObjects[I] is TPDFImage then
      Exit(True);
  Result := False;
end;

procedure TPDFPage.AddObject(AObject: TPDFObject);
begin
  if FObjects = nil then
    FObjects := TObjectList.Create(True);
  FObjects.Add(AObject);
end;

procedure TPDFPage.SetFont(AFontIndex: Integer; AFontSize: Integer);
begin
  FLastFont := Document.CreateEmbeddedFont(Self, AFontIndex, AFontSize);
  AddObject(FLastFont);
end;

procedure TPDFPage.SetColor(AColor: TARGBColor; AStroke: Boolean);
begin
  if not AStroke then
    FLastFontColor := AColor;
  AddObject(Document.CreateColor(AColor, AStroke));
end;

procedure TPDFPage.SetPenStyle(AStyle: TPDFPenStyle; const ALineWidth: TPDFFloat);
begin
  AddObject(Document.CreateLineStyle(AStyle, ALineWidth));
end;

procedure TPDFPage.SetLineStyle(AIndex: Integer; AStroke: Boolean);
begin
  SetLineStyle(Document.LineStyles[AIndex], AStroke);
end;

procedure TPDFPage.SetLineStyle(S: TPDFLineStyleDef; AStroke: Boolean);
begin
  SetColor(S.Color, AStroke);
  SetPenStyle(S.PenStyle, S.LineWidth);
end;

procedure TPDFPage.CreateStdFontText(X, Y: TPDFFloat; AText: AnsiString; const AFont: TPDFEmbeddedFont;
  const ADegrees: Single; const AUnderline: Boolean; const AStrikethrough: Boolean);
begin
  AddObject(TPDFText.Create(Document, X, Y, AText, AFont, ADegrees, AUnderline, AStrikethrough));
end;

procedure TPDFPage.CreateTTFFontText(X, Y: TPDFFloat; AText: UTF8String; const AFont: TPDFEmbeddedFont;
  const ADegrees: Single; const AUnderline: Boolean; const AStrikethrough: Boolean);
begin
  Document.Fonts[AFont.FontIndex].AddTextToMappingList(AText);
  AddObject(TPDFUTF8Text.Create(Document, X, Y, AText, AFont, ADegrees, AUnderline, AStrikethrough));
end;

procedure TPDFPage.WriteText(X, Y: TPDFFloat; AText: UTF8String; const ADegrees: Single; const AUnderline: Boolean;
  const AStrikethrough: Boolean);
var
  P: TPDFCoord;
begin
  if FLastFont = nil then
    raise EPDF.Create(SNoFont);
  P := Place(X, Y);
  if Document.Fonts[FLastFont.FontIndex].IsStdFont then
    CreateStdFontText(P.X, P.Y, AText, FLastFont, ADegrees, AUnderline, AStrikethrough)
  else
    CreateTTFFontText(P.X, P.Y, AText, FLastFont, ADegrees, AUnderline, AStrikethrough);
end;

procedure TPDFPage.WriteText(APos: TPDFCoord; AText: UTF8String; const ADegrees: Single; const AUnderline: Boolean;
  const AStrikethrough: Boolean);
begin
  WriteText(APos.X, APos.Y, AText, ADegrees, AUnderline, AStrikethrough);
end;

procedure TPDFPage.DrawLine(X1, Y1, X2, Y2, ALineWidth: TPDFFloat; const AStroke: Boolean);
var
  A, B: TPDFCoord;
begin
  A := Place(X1, Y1);
  B := Place(X2, Y2);
  AddObject(TPDFLineSegment.Create(Document, ALineWidth, A.X, A.Y, B.X, B.Y, AStroke));
end;

procedure TPDFPage.DrawLine(APos1, APos2: TPDFCoord; ALineWidth: TPDFFloat; const AStroke: Boolean);
begin
  DrawLine(APos1.X, APos1.Y, APos2.X, APos2.Y, ALineWidth, AStroke);
end;

procedure TPDFPage.DrawLineStyle(X1, Y1, X2, Y2: TPDFFloat; AStyle: Integer);
var
  S: TPDFLineStyleDef;
begin
  S := Document.LineStyles[AStyle];
  SetLineStyle(S);
  DrawLine(X1, Y1, X2, Y2, S.LineWidth);
end;

procedure TPDFPage.DrawLineStyle(APos1, APos2: TPDFCoord; AStyle: Integer);
begin
  DrawLineStyle(APos1.X, APos1.Y, APos2.X, APos2.Y, AStyle);
end;

procedure TPDFPage.DrawRect(const X, Y, W, H, ALineWidth: TPDFFloat; const AFill, AStroke: Boolean;
  const ADegrees: Single);
var
  P, Size: TPDFCoord;
  Turned: Boolean;
begin
  P := Place(X, Y);
  Size := Extent(W, H);
  Turned := Turn(ADegrees, P);
  AddTurned(Document.CreateRectangle(P.X, P.Y, Size.X, Size.Y, ALineWidth, AFill, AStroke), Turned);
end;

procedure TPDFPage.DrawRect(const APos: TPDFCoord; const W, H, ALineWidth: TPDFFloat; const AFill, AStroke: Boolean;
  const ADegrees: Single);
begin
  DrawRect(APos.X, APos.Y, W, H, ALineWidth, AFill, AStroke, ADegrees);
end;

procedure TPDFPage.DrawRoundedRect(const X, Y, W, H, ARadius, ALineWidth: TPDFFloat; const AFill, AStroke: Boolean;
  const ADegrees: Single);
var
  P, Size: TPDFCoord;
  Turned: Boolean;
begin
  P := Place(X, Y);
  Size := Extent(W, H);
  Turned := Turn(ADegrees, P);
  AddTurned(Document.CreateRoundedRectangle(P.X, P.Y, Size.X, Size.Y, Extent(ARadius, 0).X, ALineWidth, AFill,
    AStroke), Turned);
end;

procedure TPDFPage.DrawImageRawSize(const X, Y: TPDFFloat; const APixelWidth, APixelHeight, ANumber: Integer;
  const ADegrees: Single);
var
  P: TPDFCoord;
  Turned: Boolean;
begin
  P := Place(X, Y);
  Turned := Turn(ADegrees, P);
  AddTurned(Document.CreateImage(P.X, P.Y, APixelWidth, APixelHeight, ANumber), Turned);
end;

procedure TPDFPage.DrawImageRawSize(const APos: TPDFCoord; const APixelWidth, APixelHeight, ANumber: Integer;
  const ADegrees: Single);
begin
  DrawImageRawSize(APos.X, APos.Y, APixelWidth, APixelHeight, ANumber, ADegrees);
end;

procedure TPDFPage.DrawImage(const X, Y: TPDFFloat; const AWidth, AHeight: TPDFFloat; const ANumber: Integer;
  const ADegrees: Single);
var
  P, Size: TPDFCoord;
  Turned: Boolean;
begin
  P := Place(X, Y);
  Size := Extent(AWidth, AHeight);
  Turned := Turn(ADegrees, P);
  AddTurned(Document.CreateImage(P.X, P.Y, Size.X, Size.Y, ANumber), Turned);
end;

procedure TPDFPage.DrawImage(const APos: TPDFCoord; const AWidth, AHeight: TPDFFloat; const ANumber: Integer;
  const ADegrees: Single);
begin
  DrawImage(APos.X, APos.Y, AWidth, AHeight, ANumber, ADegrees);
end;

procedure TPDFPage.DrawEllipse(const APosX, APosY, AWidth, AHeight, ALineWidth: TPDFFloat; const AFill: Boolean;
  AStroke: Boolean; const ADegrees: Single);
var
  P, Size: TPDFCoord;
  Turned: Boolean;
begin
  P := Place(APosX, APosY);
  Size := Extent(AWidth, AHeight);
  Turned := Turn(ADegrees, P);
  AddTurned(TPDFEllipse.Create(Document, P.X, P.Y, Size.X, Size.Y, ALineWidth, AFill, AStroke), Turned);
end;

procedure TPDFPage.DrawEllipse(const APos: TPDFCoord; const AWidth, AHeight, ALineWidth: TPDFFloat;
  const AFill: Boolean; AStroke: Boolean; const ADegrees: Single);
begin
  DrawEllipse(APos.X, APos.Y, AWidth, AHeight, ALineWidth, AFill, AStroke, ADegrees);
end;

procedure TPDFPage.DrawPolygon(const APoints: array of TPDFCoord; const ALineWidth: TPDFFloat);
begin
  DrawPolyLine(APoints, ALineWidth);
  ClosePath;
end;

procedure TPDFPage.DrawPolyLine(const APoints: array of TPDFCoord; const ALineWidth: TPDFFloat);
var
  I: Integer;
begin
  if Length(APoints) < 2 then
    Exit;
  MoveTo(APoints[0]);
  for I := 1 to High(APoints) do
    DrawLine(APoints[I - 1], APoints[I], ALineWidth, False);
end;

procedure TPDFPage.ResetPath;
begin
  AddObject(TPDFResetPath.Create(Document));
end;

procedure TPDFPage.ClipPath;
begin
  AddObject(TPDFClipPath.Create(Document));
end;

procedure TPDFPage.ClosePath;
begin
  AddObject(TPDFClosePath.Create(Document));
end;

procedure TPDFPage.ClosePathStroke;
begin
  AddObject(TPDFFreeFormString.Create(Document, 's' + CRLF));
end;

procedure TPDFPage.StrokePath;
begin
  AddObject(TPDFStrokePath.Create(Document));
end;

procedure TPDFPage.FillStrokePath;
begin
  AddObject(TPDFFreeFormString.Create(Document, 'B' + CRLF));
end;

procedure TPDFPage.FillEvenOddStrokePath;
begin
  AddObject(TPDFFreeFormString.Create(Document, 'B*' + CRLF));
end;

procedure TPDFPage.PushGraphicsStack;
begin
  AddObject(TPDFPushGraphicsStack.Create(Document));
end;

procedure TPDFPage.PopGraphicsStack;
begin
  AddObject(TPDFPopGraphicsStack.Create(Document));
end;

procedure TPDFPage.MoveTo(x, y: TPDFFloat);
begin
  AddObject(TPDFMoveTo.Create(Document, Place(x, y)));
end;

procedure TPDFPage.MoveTo(APos: TPDFCoord);
begin
  MoveTo(APos.X, APos.Y);
end;

procedure TPDFPage.CubicCurveTo(const xCtrl1, yCtrl1, xCtrl2, yCtrl2, xTo, yTo, ALineWidth: TPDFFloat;
  AStroke: Boolean);
begin
  AddObject(TPDFCurveC.Create(Document, Place(xCtrl1, yCtrl1), Place(xCtrl2, yCtrl2), Place(xTo, yTo), ALineWidth,
    AStroke));
end;

procedure TPDFPage.CubicCurveTo(ACtrl1, ACtrl2, ATo: TPDFCoord; const ALineWidth: TPDFFloat; AStroke: Boolean);
begin
  CubicCurveTo(ACtrl1.X, ACtrl1.Y, ACtrl2.X, ACtrl2.Y, ATo.X, ATo.Y, ALineWidth, AStroke);
end;

procedure TPDFPage.CubicCurveToV(xCtrl2, yCtrl2, xTo, yTo: TPDFFloat; const ALineWidth: TPDFFloat; AStroke: Boolean);
begin
  AddObject(TPDFCurveV.Create(Document, Place(xCtrl2, yCtrl2), Place(xTo, yTo), ALineWidth, AStroke));
end;

procedure TPDFPage.CubicCurveToV(ACtrl2, ATo: TPDFCoord; const ALineWidth: TPDFFloat; AStroke: Boolean);
begin
  CubicCurveToV(ACtrl2.X, ACtrl2.Y, ATo.X, ATo.Y, ALineWidth, AStroke);
end;

procedure TPDFPage.CubicCurveToY(xCtrl1, yCtrl1, xTo, yTo: TPDFFloat; const ALineWidth: TPDFFloat; AStroke: Boolean);
begin
  AddObject(TPDFCurveY.Create(Document, Place(xCtrl1, yCtrl1), Place(xTo, yTo), ALineWidth, AStroke));
end;

procedure TPDFPage.CubicCurveToY(ACtrl1, ATo: TPDFCoord; const ALineWidth: TPDFFloat; AStroke: Boolean);
begin
  CubicCurveToY(ACtrl1.X, ACtrl1.Y, ATo.X, ATo.Y, ALineWidth, AStroke);
end;

procedure TPDFPage.AddExternalLink(const APosX, APosY, AWidth, AHeight: TPDFFloat; const AURI: string;
  ABorder: Boolean);
var
  P, Size: TPDFCoord;
begin
  P := Place(APosX, APosY);
  Size := Extent(AWidth, AHeight);
  Annots.Add(TPDFAnnot.Create(Document, P.X, P.Y, Size.X, Size.Y, AURI, ABorder));
end;

{ TPDFPages }

constructor TPDFPages.Create(const ADocument: TPDFDocument);
begin
  inherited Create(ADocument);
  FList := TFPObjectList.Create;
  FPageClass := TPDFPage;
end;

destructor TPDFPages.Destroy;
begin
  FList.Free;
  inherited Destroy;
end;

function TPDFPages.GetP(AIndex: Integer): TPDFPage;
begin
  if (AIndex < 0) or (AIndex >= FList.Count) then
    raise EListError.CreateFmt(SBadPage, [AIndex]);
  Result := TPDFPage(FList[AIndex]);
end;

function TPDFPages.GetPageCount: Integer;
begin
  Result := FList.Count;
end;

function TPDFPages.AddPage: TPDFPage;
begin
  Result := FPageClass.Create(Document);
  Add(Result);
end;

procedure TPDFPages.Add(APage: TPDFPage);
begin
  FList.Add(APage);
end;

{ Links }

constructor TPDFAnnot.Create(const ADocument: TPDFDocument);
begin
  inherited Create(ADocument);
end;

constructor TPDFAnnot.Create(const ADocument: TPDFDocument; const ALeft, ABottom, AWidth, AHeight: TPDFFloat;
  const AURI: string; const ABorder: Boolean);
begin
  Create(ADocument);
  FLeft := ALeft;
  FBottom := ABottom;
  FWidth := AWidth;
  FHeight := AHeight;
  FURI := AURI;
  FBorder := ABorder;
end;

destructor TPDFAnnotList.Destroy;
begin
  FList.Free;
  inherited Destroy;
end;

function TPDFAnnotList.GetAnnot(AIndex: Integer): TPDFAnnot;
begin
  if (AIndex < 0) or (AIndex >= Count) then
    raise EListError.CreateFmt(SBadAnnot, [AIndex]);
  Result := TPDFAnnot(FList[AIndex]);
end;

function TPDFAnnotList.AddAnnot: TPDFAnnot;
begin
  Result := TPDFAnnot.Create(Document);
  Add(Result);
end;

procedure TPDFAnnotList.Add(AAnnot: TPDFAnnot);
begin
  if FList = nil then
    FList := TFPObjectList.Create;
  FList.Add(AAnnot);
end;

function TPDFAnnotList.Count: Integer;
begin
  Result := 0;
  if Assigned(FList) then
    Result := FList.Count;
end;

{ Sections }

destructor TPDFSection.Destroy;
begin
  FPages.Free;
  inherited Destroy;
end;

procedure TPDFSection.AddPage(APage: TPDFPage);
begin
  if FPages = nil then
    FPages := TFPList.Create;
  FPages.Add(APage);
end;

function TPDFSection.GetP(AIndex: Integer): TPDFPage;
begin
  if (AIndex < 0) or (AIndex >= PageCount) then
    raise EPDF.Create(SBadSectionPage);
  Result := TPDFPage(FPages[AIndex]);
end;

function TPDFSection.GetPC: Integer;
begin
  Result := 0;
  if Assigned(FPages) then
    Result := FPages.Count;
end;

function TPDFSectionList.GetS(AIndex: Integer): TPDFSection;
begin
  Result := TPDFSection(Items[AIndex]);
end;

function TPDFSectionList.AddSection: TPDFSection;
begin
  Result := TPDFSection(Add);
end;

{ Line styles }

procedure TPDFLineStyleDef.Assign(Source: TPersistent);
begin
  if Source is TPDFLineStyleDef then
  begin
    FLineWidth := TPDFLineStyleDef(Source).LineWidth;
    FColor := TPDFLineStyleDef(Source).Color;
    FPenStyle := TPDFLineStyleDef(Source).PenStyle;
  end
  else
    inherited Assign(Source);
end;

function TPDFLineStyleDefs.GetI(AIndex: Integer): TPDFLineStyleDef;
begin
  Result := TPDFLineStyleDef(Items[AIndex]);
end;

function TPDFLineStyleDefs.AddLineStyleDef: TPDFLineStyleDef;
begin
  Result := TPDFLineStyleDef(Add);
end;

{ Fonts }

destructor TPDFFont.Destroy;
begin
  FTextMappingList.Free;
  FTrueTypeFile.Free;
  FSubsetFont.Free;
  inherited Destroy;
end;

procedure TPDFFont.SetFontFilename(AValue: string);
begin
  if FFontFilename = AValue then
    Exit;
  FFontFilename := AValue;
  FreeAndNil(FTextMappingList);
  FreeAndNil(FTrueTypeFile);
  if AValue = '' then
    Exit;
  FTextMappingList := TTextMappingList.Create;
  FTrueTypeFile := TTFFileInfo.Create;
  FTrueTypeFile.LoadFromFile(AValue);
  FTrueTypeFile.PrepareFontDefinition('cp1252', True);
end;

procedure TPDFFont.GenerateSubsetFont;
var
  S: TFontSubsetter;
begin
  FreeAndNil(FSubsetFont);
  S := TFontSubsetter.Create(FTrueTypeFile, FTextMappingList);
  try
    FSubsetFont := TMemoryStream.Create;
    S.SaveToStream(FSubsetFont);
  finally
    S.Free;
  end;
end;

procedure TPDFFont.AddTextToMappingList(const AText: UnicodeString);
var
  Units: TWordArray;
  I: Integer;
begin
  Units := UTF16Units(AText);
  for I := 0 to High(Units) do
    if not FTextMappingList.ContainsCharID(Units[I]) then
      FTextMappingList.Add(Units[I], FTrueTypeFile.GetGlyphIndex(Units[I]));
end;

function TPDFFont.GetGlyphIndices(const AText: UnicodeString): AnsiString;
var
  Units: TWordArray;
  I: Integer;
begin
  Result := '';
  Units := UTF16Units(AText);
  for I := 0 to High(Units) do
    if FTextMappingList.ContainsCharID(Units[I]) then
      Result := Result + IntToHex(FTrueTypeFile.GetGlyphIndex(Units[I]), 4);
end;

function TPDFFontDefs.GetF(AIndex: Integer): TPDFFont;
begin
  Result := TPDFFont(Items[AIndex]);
end;

function TPDFFontDefs.FindFont(const AName: string): Integer;
begin
  for Result := 0 to Count - 1 do
    if GetF(Result).Name = AName then
      Exit;
  Result := -1;
end;

function TPDFFontDefs.AddFontDef: TPDFFont;
begin
  Result := TPDFFont(Add);
end;

{ Pictures }

destructor TPDFImageItem.Destroy;
begin
  if FOwnsImage then
    FImage.Free;
  inherited Destroy;
end;

procedure TPDFImageItem.SetImage(AValue: TFPCustomImage);
begin
  if FImage = AValue then
    Exit;
  if FOwnsImage then
    FImage.Free;
  FImage := AValue;
  FOwnsImage := False;
  FStreamed := nil;
  FStreamedMask := nil;
  FColors := 0;
end;

procedure TPDFImageItem.DetachImage;
begin
  FImage := nil;
end;

function TPDFImageItem.GetWidth: Integer;
begin
  Result := FWidth;
  if Assigned(FImage) then
    Result := FImage.Width;
end;

function TPDFImageItem.GetHeight: Integer;
begin
  Result := FHeight;
  if Assigned(FImage) then
    Result := FImage.Height;
end;

function TPDFImageItem.GetStreamed: TBytes;
begin
  if (Length(FStreamed) = 0) and Assigned(FImage) then
    if Collection.Owner is TPDFDocument then
      CreateStreamedData(TPDFDocument(Collection.Owner).ImageStreamOptions)
    else
      CreateStreamedData([isoCompressed, isoTransparent]);
  Result := FStreamed;
end;

function TPDFImageItem.GetStreamedMask: TBytes;
begin
  GetStreamed; { makes both }
  Result := FStreamedMask;
end;

function TPDFImageItem.GetHasMask: Boolean;
begin
  Result := Length(FStreamedMask) > 0;
end;

procedure TPDFImageItem.SetStreamed(AValue: TBytes);
begin
  FStreamed := AValue;
end;

procedure TPDFImageItem.SetStreamedMask(const AValue: TBytes; const ACompression: TPDFImageCompression);
begin
  FStreamedMask := AValue;
  FCompressionMask := ACompression;
end;

procedure TPDFImageItem.CreateStreamedData(AUseCompression: Boolean);
begin
  if AUseCompression then
    CreateStreamedData([isoCompressed])
  else
    CreateStreamedData([]);
end;

{ Three bytes a pixel, a row after the other from the top; what can be seen through: a mask, or white behind it. }
procedure TPDFImageItem.CreateStreamedData(aOptions: TPDFImageStreamOptions);
var
  Pixels, Mask: TBytes;
  C: TFPColor;
  X, Y, N: Integer;
  Clear: Boolean; { a pixel can be seen through }

  function Packed_(const B: TBytes): TBytes;
  var
    M: TMemoryStream;
    Z: TCompressionStream;
  begin
    if not (isoCompressed in aOptions) or (Length(B) = 0) then
      Exit(B);
    M := TMemoryStream.Create;
    try
      Z := TCompressionStream.Create(clDefault, M);
      try
        Z.WriteBuffer(B[0], Length(B));
      finally
        Z.Free;
      end;
      SetLength(Result, M.Size);
      M.Position := 0;
      M.ReadBuffer(Result[0], M.Size);
    finally
      M.Free;
    end;
  end;

begin
  FWidth := FImage.Width;
  FHeight := FImage.Height;
  FColors := 0;
  N := 0;
  SetLength(Pixels, FWidth * FHeight * 3);
  if isoTransparent in aOptions then
    SetLength(Mask, FWidth * FHeight);
  Clear := False;
  for Y := 0 to FHeight - 1 do
    for X := 0 to FWidth - 1 do
    begin
      C := FImage.Colors[X, Y];
      if isoTransparent in aOptions then
        Mask[N] := C.Alpha shr 8
      else if C.Alpha < $FFFF then
        C := AlphaBlend(colWhite, C);
      Clear := Clear or (C.Alpha < $FFFF);
      Pixels[3 * N] := C.Red shr 8;
      Pixels[3 * N + 1] := C.Green shr 8;
      Pixels[3 * N + 2] := C.Blue shr 8;
      Inc(N);
    end;
  if not (Clear and (isoTransparent in aOptions)) then
    Mask := nil;
  FCompression := icNone;
  if isoCompressed in aOptions then
    FCompression := icDeflate;
  FCompressionMask := FCompression;
  FStreamed := Packed_(Pixels);
  FStreamedMask := Packed_(Mask);
end;

function TPDFImageItem.WriteStream(const AStreamedData: TBytes; AStream: TStream): Int64;
begin
  Result := Length(AStreamedData);
  TPDFObject.WriteString(CRLF + 'stream' + CRLF, AStream);
  if Result > 0 then
    AStream.WriteBuffer(AStreamedData[0], Result);
  TPDFObject.WriteString(CRLF + 'endstream', AStream);
end;

function TPDFImageItem.WriteImageStream(AStream: TStream): Int64;
begin
  Result := WriteStream(FStreamed, AStream);
end;

function TPDFImageItem.WriteMaskStream(AStream: TStream): Int64;
begin
  Result := WriteStream(FStreamedMask, AStream);
end;

function TPDFImageItem.Equals(AImage: TFPCustomImage): Boolean;
var
  X, Y: Integer;
begin
  if (AImage = nil) or (FImage = nil) or (AImage.Width <> FImage.Width) or (AImage.Height <> FImage.Height) then
    Exit(False);
  for Y := 0 to FImage.Height - 1 do
    for X := 0 to FImage.Width - 1 do
      if FImage.Colors[X, Y] <> AImage.Colors[X, Y] then
        Exit(False);
  Result := True;
end;

constructor TPDFImages.Create(AOwner: TPDFDocument; AItemClass: TCollectionItemClass);
begin
  inherited Create(AItemClass);
  FOwner := AOwner;
end;

function TPDFImages.GetOwner: TPersistent;
begin
  Result := FOwner;
end;

function TPDFImages.GetI(AIndex: Integer): TPDFImageItem;
begin
  Result := TPDFImageItem(Items[AIndex]);
end;

function TPDFImages.AddImageItem: TPDFImageItem;
begin
  Result := TPDFImageItem(Add);
end;

{ The colours of a JPEG file: 3 of a pixel, 1 (grey), 4 (CMYK), or -4: CMYK as Adobe's programs write it, where no
  ink is 255. 0: cannot tell. }
function JPEGColors(const B: TBytes): Integer;
var
  I, Size: Integer;
  Adobe: Boolean;
begin
  Result := 0;
  Adobe := False;
  I := 2;
  while I + 9 < Length(B) do
  begin
    if B[I] <> $FF then
      Exit;
    if B[I + 1] = $FF then { a byte between two parts }
    begin
      Inc(I);
      Continue;
    end;
    Size := B[I + 2] shl 8 or B[I + 3];
    case B[I + 1] of
      $EE: Adobe := (Size >= 12) and (B[I + 4] = Ord('A')) and (B[I + 5] = Ord('d')) and (B[I + 6] = Ord('o'));
      $C0..$C3, $C5..$C7, $C9..$CB, $CD..$CF:
        begin
          Result := B[I + 9];
          if (Result = 4) and Adobe then
            Result := -4;
          Exit;
        end;
      $D9, $DA: Exit;
    end;
    Inc(I, Size + 2);
  end;
end;

function TPDFImages.AddJPEGStream(const AStream: TStream; Width, Height: Integer): Integer;
var
  Item: TPDFImageItem;
  B: TBytes;
begin
  SetLength(B, AStream.Size - AStream.Position);
  if Length(B) > 0 then
    AStream.ReadBuffer(B[0], Length(B));
  Item := AddImageItem;
  Item.FWidth := Width;
  Item.FHeight := Height;
  Item.FCompression := icJPEG;
  Item.FColors := JPEGColors(B);
  Item.FStreamed := B;
  Result := Count - 1;
end;

function TPDFImages.AddFromStream(const AStream: TStream; Handler: TFPCustomImageReaderClass;
  KeepImage: Boolean): Integer;
var
  Item: TPDFImageItem;
  Img: TFPMemoryImage;
  Reader: TFPCustomImageReader;
  Size: TPoint;
begin
  if Handler = nil then
    raise EPDF.Create(SNoReader);
  if (poUseRawJPEG in FOwner.Options) and Handler.InheritsFrom(TFPReaderJPEG) then
  begin
    Size := Handler.ImageSize(AStream);
    if Size.X > 0 then
      Exit(AddJPEGStream(AStream, Size.X, Size.Y));
  end;
  Img := TFPMemoryImage.Create(0, 0);
  try
    Reader := Handler.Create;
    try
      Img.LoadFromStream(AStream, Reader);
    finally
      Reader.Free;
    end;
  except
    Img.Free;
    raise;
  end;
  Item := AddImageItem;
  Item.Image := Img;
  Item.OwnsImage := True;
  if not KeepImage then
  begin
    Item.CreateStreamedData(FOwner.ImageStreamOptions);
    Item.DetachImage;
    Item.OwnsImage := False;
    Img.Free;
  end;
  Result := Count - 1;
end;

function TPDFImages.AddFromFile(const AFileName: string; KeepImage: Boolean): Integer;
var
  F: TFileStream;
  Reader: TFPCustomImageReaderClass;
begin
  F := TFileStream.Create(AFileName, fmOpenRead or fmShareDenyNone);
  try
    Reader := TFPCustomImage.FindReaderFromFileName(AFileName);
    if Reader = nil then
      Reader := TFPCustomImage.FindReaderFromStream(F);
    Result := AddFromStream(F, Reader, KeepImage);
  finally
    F.Free;
  end;
end;
