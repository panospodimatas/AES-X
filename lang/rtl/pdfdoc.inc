{ fppdf's document: makes the file's numbered objects and writes them. }

{ What is known of a document }

constructor TPDFInfos.Create;
begin
  inherited Create;
  FProducer := 'gxPascal fpPDF';
end;

procedure TPDFInfos.Assign(Source: TPersistent);
var
  I: TPDFInfos;
begin
  if not (Source is TPDFInfos) then
  begin
    inherited Assign(Source);
    Exit;
  end;
  I := TPDFInfos(Source);
  FApplicationName := I.ApplicationName;
  FAuthor := I.Author;
  FProducer := I.Producer;
  FTitle := I.Title;
  FKeywords := I.Keywords;
  FCreationDate := I.CreationDate;
end;

{ the same in XML, with what says that the file is PDF/A-1b }
procedure TXMPStream.Write(const AStream: TStream);
var
  I: Integer;
  Info: TPDFInfos;

  function Escaped(const S: string): string;
  begin
    Result := StringReplace(S, '&', '&amp;', [rfReplaceAll]);
    Result := StringReplace(Result, '<', '&lt;', [rfReplaceAll]);
    Result := StringReplace(Result, '>', '&gt;', [rfReplaceAll]);
    Result := StringReplace(Result, '"', '&quot;', [rfReplaceAll]);
  end;

  procedure Line(const S: string);
  begin
    WriteString(S + CRLF, AStream);
  end;

  procedure Element(const ATag, AValue: string; const ABefore: string = ''; const AAfter: string = '');
  begin
    if AValue <> '' then
      Line('<' + ATag + '>' + ABefore + Escaped(AValue) + AAfter + '</' + ATag + '>');
  end;

  procedure Start(const AName, ASpace: string);
  begin
    Line('<rdf:Description rdf:about="" xmlns:' + AName + '="' + ASpace + '">');
  end;

  procedure Stop;
  begin
    Line('</rdf:Description>');
  end;

begin
  Info := Document.Infos;
  Line('<?xpacket begin="'#$EF#$BB#$BF'" id="W5M0MpCehiHzreSzNTczkc9d"?>');
  Line('<x:xmpmeta xmlns:x="adobe:ns:meta/">');
  Line('<rdf:RDF xmlns:rdf="http://www.w3.org/1999/02/22-rdf-syntax-ns#">');

  Start('pdfaid', 'http://www.aiim.org/pdfa/ns/id/');
  Element('pdfaid:part', '1');
  Element('pdfaid:conformance', 'B');
  Stop;

  Start('pdf', 'http://ns.adobe.com/pdf/1.3/');
  Element('pdf:Producer', Info.Producer);
  Element('pdf:Keywords', Info.Keywords);
  Stop;

  Start('xmp', 'http://ns.adobe.com/xap/1.0/');
  Element('xmp:CreatorTool', Info.ApplicationName);
  if Info.CreationDate <> 0 then
    Element('xmp:CreateDate', FormatDateTime('yyyy-mm-dd"T"hh:nn:ss', Info.CreationDate) + ZoneText(':', ''));
  Stop;

  if (Info.Title <> '') or (Info.Author <> '') then
  begin
    Start('dc', 'http://purl.org/dc/elements/1.1/');
    Element('dc:title', Info.Title, '<rdf:Alt><rdf:li xml:lang="x-default">', '</rdf:li></rdf:Alt>');
    Element('dc:creator', Info.Author, '<rdf:Seq><rdf:li>', '</rdf:li></rdf:Seq>');
    Stop;
  end;

  Line('</rdf:RDF>');
  Line('</x:xmpmeta>');
  for I := 1 to 21 do { room for a program that changes it in place }
    Line(StringOfChar(' ', 99));
  WriteString('<?xpacket end="w"?>', AStream);
end;

{ A TrueType font's data }

constructor TPDFFontNumBaseObject.Create(const ADocument: TPDFDocument; const AFontNum: Integer);
begin
  inherited Create(ADocument);
  FFontNum := AFontNum;
end;

procedure TPDFToUnicode.Write(const AStream: TStream);
const
  BlockSize = 100; { the most entries a block may have }
var
  List: TTextMappingList;
  Subset: Boolean;
  I, First, Last: Integer;
  Name, Ordering, Block, Glyph: string;
begin
  Subset := poSubsetFont in Document.Options;
  List := Document.Fonts[FontNum].TextMapping;
  if Subset then
  begin
    Ordering := 'UCS';
    Name := 'Adobe-Identity-UCS';
    Block := 'bfrange';
    First := 1; { without the character 0, which each subset has }
  end
  else
  begin
    Ordering := 'Identity';
    Name := Document.Fonts[FontNum].FTrueTypeFile.PostScriptName;
    Block := 'bfchar';
    First := 0;
  end;
  WriteString('/CIDInit /ProcSet findresource begin' + CRLF +
    '12 dict begin' + CRLF +
    'begincmap' + CRLF +
    '/CIDSystemInfo' + CRLF +
    '<</Registry (Adobe)' + CRLF +
    '/Ordering (' + Ordering + ')' + CRLF +
    '/Supplement 0' + CRLF +
    '>> def' + CRLF +
    '/CMapName /' + Name + ' def' + CRLF +
    '/CMapType 2 def' + CRLF +
    '1 begincodespacerange' + CRLF +
    '<0000> <FFFF>' + CRLF +
    'endcodespacerange' + CRLF, AStream);
  while First < List.Count do
  begin
    Last := Min(First + BlockSize, List.Count) - 1;
    WriteString(IntToStr(Last - First + 1) + ' begin' + Block + CRLF, AStream);
    for I := First to Last do
    begin
      Glyph := '<' + IntToHex(List[I].GlyphID, 4) + '> ';
      if Subset then
        Glyph := Glyph + Glyph;
      WriteString(Glyph + '<' + IntToHex(List[I].CharID, 4) + '>' + CRLF, AStream);
    end;
    WriteString('end' + Block + CRLF, AStream);
    First := Last + 1;
  end;
  WriteString('endcmap' + CRLF +
    'CMapName currentdict /CMap defineresource pop' + CRLF +
    'end' + CRLF +
    'end' + CRLF, AStream);
end;

procedure TCIDToGIDMap.Write(const AStream: TStream);
var
  List: TTextMappingList;
  Map: TBytes; { two bytes for each glyph of the font }
  I, G: Integer;
begin
  List := Document.Fonts[FontNum].TextMapping;
  SetLength(Map, (List.GetMaxGlyphID + 1) * 2);
  for I := 0 to List.Count - 1 do
  begin
    G := List[I].GlyphID;
    Map[2 * G] := Hi(Word(List[I].NewGlyphID));
    Map[2 * G + 1] := Lo(Word(List[I].NewGlyphID));
  end;
  AStream.WriteBuffer(Map[0], Length(Map));
end;

procedure TPDFCIDSet.Write(const AStream: TStream);
var
  List: TTextMappingList;
  Bits: TBytes;
  I, G: Integer;
begin
  List := Document.Fonts[FontNum].TextMapping;
  SetLength(Bits, List.GetMaxGlyphID div 8 + 1);
  for I := 0 to List.Count - 1 do
  begin
    G := List[I].GlyphID;
    Bits[G div 8] := Bits[G div 8] or $80 shr (G mod 8);
  end;
  AStream.WriteBuffer(Bits[0], Length(Bits));
end;

constructor TPDFTrueTypeCharWidths.Create(const ADocument: TPDFDocument; const AEmbeddedFontNum: Integer);
begin
  inherited Create(ADocument);
  FEmbeddedFontNum := AEmbeddedFontNum;
end;

procedure TPDFTrueTypeCharWidths.Write(const AStream: TStream);
var
  List: TTextMappingList;
  Info: TFontInfoAccess;
  I: Integer;
begin
  List := Document.Fonts[FEmbeddedFontNum].TextMapping;
  List.Sort;
  Info := TFontInfoAccess(Document.Fonts[FEmbeddedFontNum].FTrueTypeFile);
  for I := 0 to List.Count - 1 do
    WriteString(' ' + IntToStr(List[I].GlyphID) + ' [' +
      IntToStr(Info.ToNatural(Info.GetAdvanceWidth(List[I].GlyphID))) + ']', AStream);
end;

{ TPDFDocument }

constructor TPDFDocument.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FFontFiles := TStringList.Create;
  FLineStyleDefs := CreateLineStyles;
  FSections := CreateSectionList;
  FFonts := CreateFontDefs;
  FInfos := CreatePDFInfos;
  FImages := CreatePDFImages;
  FPages := CreatePDFPages;
  FPageLayout := lSingle;
  FDefaultPaperType := ptA4;
  FDefaultOrientation := ppoPortrait;
  FUnitOfMeasure := uomMillimeters;
  FOptions := [poCompressFonts, poCompressImages];
  FLineCapStyle := plcsRoundCap;
end;

destructor TPDFDocument.Destroy;
begin
  FGlobalXRefs.Free; { its streams have the pages' objects, which are the pages' }
  FTrailer.Free;
  FPages.Free;
  FSections.Free;
  FImages.Free;
  FFonts.Free;
  FInfos.Free;
  FLineStyleDefs.Free;
  FFontFiles.Free;
  inherited Destroy;
end;

procedure TPDFDocument.Reset;
begin
  if FBuilt then
    ClearObjects;
  FLineStyleDefs.Clear;
  FFonts.Clear;
  FImages.Clear;
  FFontFiles.Clear;
  FreeAndNil(FSections);
  FSections := CreateSectionList;
  FreeAndNil(FPages);
  FPages := CreatePDFPages;
end;

procedure TPDFDocument.StartDocument;
begin
  Reset;
  FreeAndNil(FTrailer);
  FreeAndNil(FGlobalXRefs);
  CreateRefTable;
  CreateTrailer;
  FCatalogue := CreateCatalogEntry;
  CreateInfoEntry(poUTF16info in Options);
  if poMetadataEntry in Options then
    CreateMetadataEntry;
  if not (poNoTrailerID in Options) then
    CreateTrailerID;
  CreatePreferencesEntry;
  if FFontDirectory = '' then
    FFontDirectory := ExtractFilePath(ParamStr(0));
end;

procedure TPDFDocument.SetInfos(AValue: TPDFInfos);
begin
  if FInfos <> AValue then
    FInfos.Assign(AValue);
end;

procedure TPDFDocument.SetLineStyles(AValue: TPDFLineStyleDefs);
begin
  if FLineStyleDefs <> AValue then
    FLineStyleDefs.Assign(AValue);
end;

procedure TPDFDocument.SetFontFiles(AValue: TStrings);
begin
  if FFontFiles <> AValue then
    FFontFiles.Assign(AValue);
end;

procedure TPDFDocument.SetFonts(AValue: TPDFFontDefs);
begin
  if FFonts = AValue then
    Exit;
  FFonts.Free;
  FFonts := AValue; { then the document's }
end;

procedure TPDFDocument.SetOptions(aValue: TPDFOptions);
begin
  if poNoEmbeddedFonts in aValue then
    Exclude(aValue, poSubsetFont);
  FOptions := aValue;
end;

function TPDFDocument.ImageStreamOptions: TPDFImageStreamOptions;
begin
  Result := [];
  if poCompressImages in Options then
    Include(Result, isoCompressed);
  if poUseImageTransparency in Options then
    Include(Result, isoTransparent);
end;

function TPDFDocument.IsStandardPDFFont(AFontName: string): Boolean;
begin
  Result := StdFontIndex(AFontName) >= 0;
end;

function TPDFDocument.AddFont(AName: string): Integer;
var
  F: TPDFFont;
begin
  Result := FFonts.FindFont(AName);
  if Result >= 0 then
    Exit;
  F := FFonts.AddFontDef;
  F.Name := AName;
  F.IsStdFont := True;
  Result := FFonts.Count - 1;
end;

function TPDFDocument.AddFont(AFontFile: string; AName: string): Integer;
var
  F: TPDFFont;
begin
  Result := FFonts.FindFont(AName);
  if Result >= 0 then
    Exit;
  if (ExtractFilePath(AFontFile) = '') and (FontDirectory <> '') then
    AFontFile := IncludeTrailingPathDelimiter(FontDirectory) + AFontFile;
  F := FFonts.AddFontDef;
  try
    F.FontFile := AFontFile;
  except
    F.Free;
    raise;
  end;
  F.Name := AName;
  F.IsStdFont := False;
  Result := FFonts.Count - 1;
end;

function TPDFDocument.AddLineStyleDef(ALineWidth: TPDFFloat; AColor: TARGBColor; APenStyle: TPDFPenStyle): Integer;
var
  S: TPDFLineStyleDef;
begin
  S := FLineStyleDefs.AddLineStyleDef;
  S.LineWidth := ALineWidth;
  S.Color := AColor;
  S.PenStyle := APenStyle;
  Result := FLineStyleDefs.Count - 1;
end;

{ What makes the parts }

function TPDFDocument.CreatePDFPages: TPDFPages;
begin
  Result := TPDFPages.Create(Self);
end;

function TPDFDocument.CreateLineStyles: TPDFLineStyleDefs;
begin
  Result := TPDFLineStyleDefs.Create(TPDFLineStyleDef);
end;

function TPDFDocument.CreateFontDefs: TPDFFontDefs;
begin
  Result := TPDFFontDefs.Create(TPDFFont);
end;

function TPDFDocument.CreatePDFImages: TPDFImages;
begin
  Result := TPDFImages.Create(Self, TPDFImageItem);
end;

function TPDFDocument.CreatePDFInfos: TPDFInfos;
begin
  Result := TPDFInfos.Create;
end;

function TPDFDocument.CreateSectionList: TPDFSectionList;
begin
  Result := TPDFSectionList.Create(TPDFSection);
end;

function TPDFDocument.CreateEmbeddedFont(const APage: TPDFPage; AFontIndex, AFontSize: Integer): TPDFEmbeddedFont;
begin
  Result := TPDFEmbeddedFont.Create(Self, APage, AFontIndex, IntToStr(AFontSize));
end;

function TPDFDocument.CreateText(X, Y: TPDFFloat; AText: AnsiString; const AFont: TPDFEmbeddedFont;
  const ADegrees: Single; const AUnderline: Boolean; const AStrikethrough: Boolean): TPDFText;
begin
  Result := TPDFText.Create(Self, X, Y, AText, AFont, ADegrees, AUnderline, AStrikethrough);
end;

function TPDFDocument.CreateText(X, Y: TPDFFloat; AText: UTF8String; const AFont: TPDFEmbeddedFont;
  const ADegrees: Single; const AUnderline: Boolean; const AStrikethrough: Boolean): TPDFUTF8Text;
begin
  Result := TPDFUTF8Text.Create(Self, X, Y, AText, AFont, ADegrees, AUnderline, AStrikethrough);
end;

function TPDFDocument.CreateRectangle(const X, Y, W, H, ALineWidth: TPDFFloat;
  const AFill, AStroke: Boolean): TPDFRectangle;
begin
  Result := TPDFRectangle.Create(Self, X, Y, W, H, ALineWidth, AFill, AStroke);
end;

function TPDFDocument.CreateRoundedRectangle(const X, Y, W, H, ARadius, ALineWidth: TPDFFloat;
  const AFill, AStroke: Boolean): TPDFRoundedRectangle;
begin
  Result := TPDFRoundedRectangle.Create(Self, X, Y, W, H, ARadius, ALineWidth, AFill, AStroke);
end;

function TPDFDocument.CreateColor(AColor: TARGBColor; AStroke: Boolean): TPDFColor;
begin
  Result := TPDFColor.Create(Self, AStroke, AColor);
end;

function TPDFDocument.CreateBoolean(AValue: Boolean): TPDFBoolean;
begin
  Result := TPDFBoolean.Create(Self, AValue);
end;

function TPDFDocument.CreateInteger(AValue: Integer): TPDFInteger;
begin
  Result := TPDFInteger.Create(Self, AValue);
end;

function TPDFDocument.CreateReference(AValue: Integer): TPDFReference;
begin
  Result := TPDFReference.Create(Self, AValue);
end;

function TPDFDocument.CreateString(const AValue: string): TPDFString;
begin
  Result := TPDFString.Create(Self, AValue);
end;

function TPDFDocument.CreateUTF16String(const AValue: UnicodeString; const AFontIndex: Integer): TPDFUTF16String;
begin
  Result := TPDFUTF16String.Create(Self, AValue, AFontIndex);
end;

function TPDFDocument.CreateUTF8String(const AValue: UTF8String; const AFontIndex: Integer): TPDFUTF8String;
begin
  Result := TPDFUTF8String.Create(Self, AValue, AFontIndex);
end;

function TPDFDocument.CreateLineStyle(APenStyle: TPDFPenStyle; const ALineWidth: TPDFFloat): TPDFLineStyle;
begin
  Result := TPDFLineStyle.Create(Self, APenStyle, 0, ALineWidth);
end;

function TPDFDocument.CreateName(AValue: string; const AMustEscape: Boolean): TPDFName;
begin
  Result := TPDFName.Create(Self, AValue, AMustEscape);
end;

function TPDFDocument.CreateStream(OwnsObjects: Boolean): TPDFStream;
begin
  Result := TPDFStream.Create(Self, OwnsObjects);
end;

function TPDFDocument.CreateDictionary: TPDFDictionary;
begin
  Result := TPDFDictionary.Create(Self);
end;

function TPDFDocument.CreateXRef: TPDFXRef;
begin
  Result := TPDFXRef.Create(Self);
end;

function TPDFDocument.CreateArray: TPDFArray;
begin
  Result := TPDFArray.Create(Self);
end;

function TPDFDocument.CreateImage(const ALeft, ABottom, AWidth, AHeight: TPDFFloat; ANumber: Integer): TPDFImage;
begin
  Result := TPDFImage.Create(Self, ALeft, ABottom, AWidth, AHeight, ANumber);
end;

{ The numbered objects }

procedure TPDFDocument.CreateRefTable;
begin
  FGlobalXRefs := TFPObjectList.Create;
  FGlobalXRefs.Add(CreateXRef); { 0 is none }
end;

function TPDFDocument.GetX(AIndex: Integer): TPDFXRef;
begin
  Result := TPDFXRef(FGlobalXRefs[AIndex]);
end;

function TPDFDocument.GetXC: Integer;
begin
  Result := 0;
  if Assigned(FGlobalXRefs) then
    Result := FGlobalXRefs.Count;
end;

function TPDFDocument.CreateGlobalXRef: TPDFXRef;
begin
  if FGlobalXRefs = nil then
    raise EPDF.Create(SNotStarted);
  Result := CreateXRef;
  AddGlobalXRef(Result);
end;

function TPDFDocument.AddGlobalXRef(AXRef: TPDFXRef): Integer;
begin
  Result := FGlobalXRefs.Add(AXRef);
end;

function TPDFDocument.IndexOfGlobalXRef(const AValue: string): Integer;
var
  D: TPDFDictionary;
begin
  for Result := 1 to GlobalXRefCount - 1 do
  begin
    D := GetX(Result).Dict;
    if (D.ElementCount > 0) and (D.Values[0] is TPDFName) and (TPDFName(D.Values[0]).Name = AValue) then
      Exit;
  end;
  Result := -1;
end;

function TPDFDocument.FindGlobalXRef(const AName: string): TPDFXRef;
var
  I: Integer;
begin
  Result := nil;
  I := IndexOfGlobalXRef(AName);
  if I >= 0 then
    Result := GetX(I);
end;

function TPDFDocument.GlobalXRefByName(const AName: string): TPDFXRef;
begin
  Result := FindGlobalXRef(AName);
  if Result = nil then
    raise EPDF.CreateFmt(SNoObject, [AName]);
end;

{ Without what SaveToStream made, for making it again. }
procedure TPDFDocument.ClearObjects;
var
  Catalog: TPDFDictionary;
  I: Integer;
begin
  while GlobalXRefCount > FFixed do
    FGlobalXRefs.Delete(GlobalXRefCount - 1);
  Catalog := GetX(FCatalogue).Dict;
  for I := Catalog.ElementCount - 1 downto 0 do
    case Catalog.Elements[I].FKey.Name of
      'Pages', 'Outlines', 'PageMode': Catalog.FElements.Delete(I);
      'OpenAction': TPDFArray(Catalog.Values[I]).FArray.Clear;
    end;
  FFontFiles.Clear;
  FPageRefs := nil;
  FBuilt := False;
end;

procedure TPDFDocument.CreateTrailer;
begin
  FTrailer := CreateDictionary;
  FTrailer.AddInteger('Size', GlobalXRefCount);
end;

function TPDFDocument.CreateCatalogEntry: Integer;
var
  D: TPDFDictionary;
begin
  D := CreateGlobalXRef.Dict;
  Result := GlobalXRefCount - 1;
  Trailer.AddReference('Root', Result);
  D.AddName('Type', 'Catalog');
  D.AddName('PageLayout', PageLayoutNames[FPageLayout]);
  D.AddElement('OpenAction', CreateArray);
end;

procedure TPDFDocument.CreateInfoEntry(UseUTF16: Boolean);
var
  D: TPDFDictionary;

  procedure Entry(const AKey, AValue: string);
  begin
    if AValue = '' then
      Exit;
    if UseUTF16 then
      D.AddElement(AKey, CreateUTF16String(AValue, -1))
    else
      D.AddString(AKey, AValue);
  end;

begin
  D := CreateGlobalXRef.Dict;
  Trailer.AddReference('Info', GlobalXRefCount - 1);
  Entry('Title', Infos.Title);
  Entry('Author', Infos.Author);
  Entry('Creator', Infos.ApplicationName);
  Entry('Producer', Infos.Producer);
  if Infos.CreationDate <> 0 then
    D.AddString('CreationDate', DateToPdfDate(Infos.CreationDate));
  Entry('Keywords', Infos.Keywords);
end;

procedure TPDFDocument.CreateMetadataEntry;
var
  X: TPDFXRef;
begin
  X := CreateGlobalXRef;
  X.Dict.AddName('Type', 'Metadata');
  X.Dict.AddName('Subtype', 'XML');
  X.FStream := CreateStream(True);
  X.FStream.AddItem(TXMPStream.Create(Self));
  X.FStream.CompressionProhibited := True;
  GetX(Catalogue).Dict.AddReference('Metadata', GlobalXRefCount - 1);
end;

procedure TPDFDocument.CreateTrailerID;
var
  A: TPDFArray;
  S: string;
begin
  S := DateToPdfDate(Now) + IntToStr(GlobalXRefCount) + Infos.Title + Infos.Author + Infos.ApplicationName +
    Infos.Producer + DateToPdfDate(Infos.CreationDate);
  S := MD5Print(MD5String(S));
  A := CreateArray;
  A.AddItem(TPDFRawHexString.Create(Self, S));
  A.AddItem(TPDFRawHexString.Create(Self, S));
  Trailer.AddElement('ID', A);
end;

procedure TPDFDocument.CreatePreferencesEntry;
var
  D: TPDFDictionary;
begin
  D := CreateGlobalXRef.Dict;
  D.AddName('Type', 'ViewerPreferences');
  D.AddElement('FitWindow', CreateBoolean(True));
  GetX(Catalogue).Dict.AddReference('ViewerPreferences', GlobalXRefCount - 1);
end;

procedure TPDFDocument.AddOutputIntent(const Subtype, OutputConditionIdentifier, Info: string; ICCProfile: TStream);
var
  D, Catalog: TPDFDictionary;
  Profile: TPDFXRef;
  Number: Integer;
begin
  if FBuilt then
    ClearObjects;
  D := CreateGlobalXRef.Dict;
  Number := GlobalXRefCount - 1;
  D.AddName('Type', 'OutputIntent');
  D.AddName('S', Subtype);
  D.AddString('OutputConditionIdentifier', OutputConditionIdentifier);
  if Info <> '' then
    D.AddString('Info', Info);
  if Assigned(ICCProfile) then
  begin
    Profile := CreateGlobalXRef;
    Profile.Dict.AddInteger('N', 3); { colours: red, green, blue }
    Profile.FStream := CreateStream(True);
    Profile.FStream.AddItem(TPDFMemoryStream.Create(Self, ICCProfile));
    D.AddReference('DestOutputProfile', GlobalXRefCount - 1);
  end;
  Catalog := GetX(Catalogue).Dict;
  if Catalog.FindValue('OutputIntents') = nil then
    Catalog.AddElement('OutputIntents', CreateArray);
  TPDFArray(Catalog.FindValue('OutputIntents')).AddItem(CreateReference(Number));
end;

procedure TPDFDocument.AddPDFA1sRGBOutputIntent;
var
  S: TStringStream;
begin
  S := TStringStream.Create(DecodeStringBase64(sRGB2014));
  try
    AddOutputIntent('GTS_PDFA1', 'Custom', 'sRGB', S);
  finally
    S.Free;
  end;
end;

{ Pages }

function TPDFDocument.CreatePagesEntry(Parent: Integer): Integer;
var
  D, P: TPDFDictionary;
begin
  D := CreateGlobalXRef.Dict;
  Result := GlobalXRefCount - 1;
  D.AddName('Type', 'Pages');
  D.AddElement('Kids', CreateArray);
  D.AddInteger('Count', 0);
  if Parent = 0 then
  begin
    GetX(Catalogue).Dict.AddReference('Pages', Result);
    Exit;
  end;
  D.AddReference('Parent', Parent);
  P := GetX(Parent).Dict;
  TPDFInteger(P.ValueByName('Count')).Inc;
  TPDFArray(P.ValueByName('Kids')).AddItem(CreateReference(Result));
end;

function TPDFDocument.CreatePageEntry(Parent, PageNum: Integer): Integer;
var
  D, P, Resources: TPDFDictionary;
  Page: TPDFPage;
  A: TPDFArray;
begin
  Page := Pages[PageNum];
  D := CreateGlobalXRef.Dict;
  Result := GlobalXRefCount - 1;
  SetLength(FPageRefs, Length(FPageRefs) + 1);
  FPageRefs[High(FPageRefs)] := Result;
  D.AddName('Type', 'Page');
  D.AddReference('Parent', Parent);
  P := GetX(Parent).Dict;
  TPDFInteger(P.ValueByName('Count')).Inc;
  TPDFArray(P.ValueByName('Kids')).AddItem(CreateReference(Result));
  A := CreateArray;
  A.AddIntArray(Format('0 0 %d %d', [Page.Paper.W, Page.Paper.H]));
  D.AddElement('MediaBox', A);
  CreateAnnotEntries(PageNum, D);
  Resources := CreateDictionary;
  D.AddElement('Resources', Resources);
  A := CreateArray;
  Resources.AddElement('ProcSet', A);
  A.AddItem(CreateName('PDF'));
  A.AddItem(CreateName('Text'));
  A.AddItem(CreateName('ImageC'));
  if Fonts.Count > 0 then
    Resources.AddElement('Font', CreateDictionary);
  if Page.HasImages then
    Resources.AddElement('XObject', CreateDictionary);
end;

{ the page's drawing: the page is the last one made }
function TPDFDocument.CreateContentsEntry(const APageNum: Integer): Integer;
begin
  CreateGlobalXRef.FStream := CreateStream(False);
  Result := GlobalXRefCount - 1;
  GetX(FPageRefs[High(FPageRefs)]).Dict.AddReference('Contents', Result);
end;

procedure TPDFDocument.CreatePageStream(APage: TPDFPage; PageNum: Integer);
var
  I: Integer;
begin
  for I := 0 to APage.ObjectCount - 1 do
    GetX(PageNum).FStream.AddItem(APage.Objects[I]);
end;

{ a font or a picture for all pages (that have pictures) }
procedure TPDFDocument.AddToPages(const ADictionary, AName: string; ANum: Integer);
var
  I: Integer;
  D: TPDFDictionary;
begin
  for I := 0 to High(FPageRefs) do
  begin
    D := TPDFDictionary(GetX(FPageRefs[I]).Dict.ValueByName('Resources'));
    D := TPDFDictionary(D.FindValue(ADictionary));
    if Assigned(D) then
      D.AddReference(AName, ANum);
  end;
end;

procedure TPDFDocument.AddFontNameToPages(const AName: string; ANum: Integer);
begin
  AddToPages('Font', AName, ANum);
end;

function TPDFDocument.GetTotalAnnotsCount: Integer;
var
  I: Integer;
begin
  Result := 0;
  for I := 0 to Pages.Count - 1 do
    Inc(Result, Pages[I].Annots.Count);
end;

procedure TPDFDocument.CreateAnnotEntries(const APageNum: Integer; const APageDict: TPDFDictionary);
var
  A: TPDFArray;
  I: Integer;
begin
  if FAnnotCount = 0 then
    Exit;
  A := CreateArray;
  APageDict.AddElement('Annots', A);
  for I := 0 to Pages[APageNum].Annots.Count - 1 do
    A.AddItem(CreateReference(CreateAnnotEntry(APageNum, I)));
end;

function TPDFDocument.CreateAnnotEntry(const APageNum, AnnotNum: Integer): Integer;
var
  Link: TPDFAnnot;
  D, Action: TPDFDictionary;
  A: TPDFArray;
  URI: string;
  I: Integer;
begin
  Link := Pages[APageNum].Annots[AnnotNum];
  D := CreateGlobalXRef.Dict;
  Result := GlobalXRefCount - 1;
  D.AddName('Type', 'Annot');
  D.AddName('Subtype', 'Link');
  D.AddName('H', 'I'); { inverted while it is clicked }
  A := CreateArray;
  D.AddElement('Border', A);
  if Link.FBorder then
    A.AddIntArray('0 0 1')
  else
    A.AddIntArray('0 0 0');
  A := CreateArray;
  D.AddElement('Rect', A);
  A.AddFreeFormArrayValues(TPDFObject.FloatStr(Link.FLeft) + ' ' + TPDFObject.FloatStr(Link.FBottom) + ' ' +
    TPDFObject.FloatStr(Link.FLeft + Link.FWidth) + ' ' + TPDFObject.FloatStr(Link.FBottom + Link.FHeight));
  Action := CreateDictionary;
  D.AddElement('A', Action);
  Action.AddName('Type', 'Action');
  Action.AddName('S', 'URI');
  URI := '';
  for I := 1 to Length(Link.FURI) do
    if Link.FURI[I] in ['!'..'~'] then
      URI := URI + Link.FURI[I]
    else
      URI := URI + '%' + IntToHex(Ord(Link.FURI[I]), 2);
  Action.AddString('URI', URI);
end;

{ The outline }

function TPDFDocument.CreateOutlines: Integer;
var
  D: TPDFDictionary;
begin
  D := CreateGlobalXRef.Dict;
  Result := GlobalXRefCount - 1;
  D.AddName('Type', 'Outlines');
  D.AddInteger('Count', 0);
end;

function TPDFDocument.CreateOutlineEntry(Parent, SectNo, PageNo: Integer; ATitle: string): Integer;
var
  D: TPDFDictionary;
begin
  if ATitle = '' then
    ATitle := 'Section ' + IntToStr(SectNo);
  if PageNo > -1 then
    ATitle := ATitle + ' Page ' + IntToStr(PageNo);
  D := CreateGlobalXRef.Dict;
  Result := GlobalXRefCount - 1;
  D.AddString('Title', ATitle);
  D.AddReference('Parent', Parent);
  D.AddInteger('Count', 0);
  D.AddElement('Dest', CreateArray);
end;

{ the section's entry, ParentOutLine, in the outline }
function TPDFDocument.CreateSectionOutLine(const SectionIndex, OutLineRoot, ParentOutLine, NextSect,
  PrevSect: Integer): Integer;
var
  Root: TPDFDictionary;
begin
  Result := ParentOutLine;
  Root := GetX(OutLineRoot).Dict;
  TPDFInteger(Root.ValueByName('Count')).Inc;
  if SectionIndex = 0 then
    Root.AddReference('First', ParentOutLine)
  else
  begin
    GetX(NextSect).Dict.AddReference('Next', ParentOutLine);
    GetX(ParentOutLine).Dict.AddReference('Prev', PrevSect);
  end;
  if SectionIndex = Sections.Count - 1 then
    Root.AddReference('Last', ParentOutLine);
end;

{ the page's entry, PageOutLine, in its section's }
function TPDFDocument.CreateSectionPageOutLine(const S: TPDFSection; const PageOutLine, PageIndex, NewPage,
  ParentOutline, NextOutline, PrevOutLine: Integer): Integer;
var
  Section: TPDFDictionary;

  procedure SetDest(D: TPDFDictionary);
  var
    A: TPDFArray;
  begin
    A := TPDFArray(D.ValueByName('Dest'));
    A.AddItem(CreateReference(NewPage));
    A.AddItem(CreateName('Fit'));
  end;

begin
  Result := PageOutLine;
  Section := GetX(ParentOutline).Dict;
  TPDFInteger(Section.ValueByName('Count')).Inc;
  SetDest(GetX(PageOutLine).Dict);
  if PageIndex = 0 then
  begin
    Section.AddReference('First', PageOutLine);
    SetDest(Section);
  end
  else
  begin
    GetX(NextOutline).Dict.AddReference('Next', PageOutLine);
    GetX(PageOutLine).Dict.AddReference('Prev', PrevOutLine);
  end;
  if PageIndex = S.PageCount - 1 then
    Section.AddReference('Last', PageOutLine);
end;

{ all pages, and the outline; the number of the last list of pages }
function TPDFDocument.CreateSectionsOutLine: Integer;
var
  Outline, First: Boolean;
  I, J, N, Total, Root, Tree, Section, LastSection, Entry, LastEntry, Page: Integer;
  S: TPDFSection;
  A: TPDFArray;
begin
  Outline := poOutLine in Options;
  Root := 0;
  Section := 0;
  LastSection := 0;
  if Outline then
  begin
    Root := CreateOutlines;
    GetX(Catalogue).Dict.AddReference('Outlines', Root);
    GetX(Catalogue).Dict.AddName('PageMode', 'UseOutlines');
  end;
  Tree := CreatePagesEntry(0);
  Result := Tree;
  First := True;
  Total := 0;
  N := -1;
  for I := 0 to Sections.Count - 1 do
  begin
    S := Sections[I];
    Inc(Total, S.PageCount);
    if Outline then
    begin
      Section := CreateOutlineEntry(Root, I + 1, -1, S.Title);
      LastSection := CreateSectionOutLine(I, Root, Section, LastSection, LastSection);
      Result := CreatePagesEntry(Tree);
    end;
    LastEntry := 0;
    for J := 0 to S.PageCount - 1 do
    begin
      { the page's place in the document: most often after the one before }
      Inc(N);
      if (N >= Pages.Count) or (Pages[N] <> S.Pages[J]) then
        N := Pages.FList.IndexOf(S.Pages[J]);
      if N < 0 then
        raise EPDF.CreateFmt(SPageNotInDocument, [S.Title]);
      Page := CreatePageEntry(Result, N);
      if First then
      begin
        A := TPDFArray(GetX(Catalogue).Dict.ValueByName('OpenAction'));
        A.AddItem(CreateReference(Page));
        A.AddItem(CreateName('XYZ null null 1', False));
        First := False;
      end;
      CreatePageStream(S.Pages[J], CreateContentsEntry(N));
      if Outline then
      begin
        Entry := CreateOutlineEntry(Section, I + 1, J + 1, S.Title);
        LastEntry := CreateSectionPageOutLine(S, Entry, J, Page, Section, LastEntry, LastEntry);
      end;
    end;
  end;
  TPDFInteger(GetX(Tree).Dict.ValueByName('Count')).Value := Total;
end;

{ Fonts }

function TPDFDocument.GetFontNamePrefix(const AFontNum: Integer): string;
begin
  { six capitals, others for each font }
  Result := 'GRAEA' + Chr(Ord('A') + AFontNum mod 26) + '+';
  Result[5] := Chr(Ord('A') + AFontNum div 26 mod 26);
end;

function TPDFDocument.FontBaseName(AFontNum: Integer): string;
begin
  Result := Fonts[AFontNum].Name;
  if poSubsetFont in Options then
    Result := GetFontNamePrefix(AFontNum) + Result;
end;

procedure TPDFDocument.CreateFontEntries;
var
  I: Integer;
begin
  for I := 0 to Fonts.Count - 1 do
    if IsStandardPDFFont(Fonts[I].Name) and (Fonts[I].FTrueTypeFile = nil) then
      CreateStdFont(Fonts[I].Name, I)
    else if LoadFont(Fonts[I]) then
    begin
      if poSubsetFont in Options then
        Fonts[I].GenerateSubsetFont;
      CreateTTFFont(I);
    end
    else
      CreateTp1Font(I);
end;

function TPDFDocument.LoadFont(AFont: TPDFFont): Boolean;
begin
  if not FileExists(AFont.FontFile) then
    raise EPDF.CreateFmt(SNoFontFile, [AFont.FontFile]);
  Result := Assigned(AFont.FTrueTypeFile);
end;

procedure TPDFDocument.CreateStdFont(EmbeddedFontName: string; EmbeddedFontNum: Integer);
var
  D: TPDFDictionary;
  Name: string;
begin
  D := CreateGlobalXRef.Dict;
  Name := 'F' + IntToStr(EmbeddedFontNum);
  AddFontNameToPages(Name, GlobalXRefCount - 1);
  D.AddName('Type', 'Font');
  D.AddName('Subtype', 'Type1');
  if (EmbeddedFontName <> 'Symbol') and (EmbeddedFontName <> 'ZapfDingbats') then { which have their own }
    D.AddName('Encoding', 'WinAnsiEncoding');
  D.AddInteger('FirstChar', 32);
  D.AddInteger('LastChar', 255);
  D.AddName('BaseFont', EmbeddedFontName);
  D.AddName('Name', Name);
  FontFiles.Add('');
end;

procedure TPDFDocument.CreateTTFFont(const EmbeddedFontNum: Integer);
var
  D: TPDFDictionary;
  A: TPDFArray;
  Name: string;
begin
  D := CreateGlobalXRef.Dict;
  Name := 'F' + IntToStr(EmbeddedFontNum);
  AddFontNameToPages(Name, GlobalXRefCount - 1);
  D.AddName('Type', 'Font');
  D.AddName('Subtype', 'Type0');
  D.AddName('BaseFont', FontBaseName(EmbeddedFontNum));
  D.AddName('Encoding', 'Identity-H');
  D.AddName('Name', Name);
  A := CreateArray;
  A.AddItem(CreateReference(GlobalXRefCount));
  D.AddElement('DescendantFonts', A);
  CreateTTFDescendantFont(EmbeddedFontNum);
  if not (poNoEmbeddedFonts in Options) then
  begin
    D.AddReference('ToUnicode', GlobalXRefCount);
    CreateToUnicode(EmbeddedFontNum);
  end;
  FontFiles.Add(Fonts[EmbeddedFontNum].FTrueTypeFile.Filename);
end;

procedure TPDFDocument.CreateTTFDescendantFont(const EmbeddedFontNum: Integer);
var
  D: TPDFDictionary;
  A: TPDFArray;
begin
  D := CreateGlobalXRef.Dict;
  D.AddName('Type', 'Font');
  D.AddName('Subtype', 'CIDFontType2');
  D.AddName('BaseFont', FontBaseName(EmbeddedFontNum));
  D.AddReference('CIDSystemInfo', GlobalXRefCount);
  CreateTTFCIDSystemInfo;
  D.AddReference('FontDescriptor', GlobalXRefCount);
  CreateFontDescriptor(EmbeddedFontNum);
  A := CreateArray;
  D.AddElement('W', A);
  A.AddItem(TPDFTrueTypeCharWidths.Create(Self, EmbeddedFontNum));
  if poSubsetFont in Options then
    D.AddReference('CIDToGIDMap', CreateCIDToGIDMap(EmbeddedFontNum));
end;

procedure TPDFDocument.CreateTTFCIDSystemInfo;
var
  D: TPDFDictionary;
begin
  D := CreateGlobalXRef.Dict;
  D.AddString('Registry', 'Adobe');
  D.AddString('Ordering', 'Identity');
  D.AddInteger('Supplement', 0);
end;

{ no other fonts than those two kinds: for a descendant }
procedure TPDFDocument.CreateTp1Font(const EmbeddedFontNum: Integer);
begin
  raise EPDF.CreateFmt(SNoStdFont, [Fonts[EmbeddedFontNum].Name]);
end;

procedure TPDFDocument.CreateFontDescriptor(const EmbeddedFontNum: Integer);
var
  D: TPDFDictionary;
  A: TPDFArray;
  Info: TTFFileInfo;
begin
  Info := Fonts[EmbeddedFontNum].FTrueTypeFile;
  D := CreateGlobalXRef.Dict;
  D.AddName('Type', 'FontDescriptor');
  D.AddName('FontName', FontBaseName(EmbeddedFontNum));
  if poSubsetFont in Options then
    D.AddInteger('Flags', 4)
  else
  begin
    D.AddString('FontFamily', Info.FamilyName);
    D.AddInteger('Flags', 32);
  end;
  D.AddInteger('Ascent', Info.Ascender);
  D.AddInteger('Descent', Info.Descender);
  D.AddInteger('CapHeight', Info.CapHeight);
  A := CreateArray;
  D.AddElement('FontBBox', A);
  A.AddIntArray(Info.BBox);
  D.AddInteger('ItalicAngle', Trunc(Info.ItalicAngle));
  D.AddInteger('StemV', Info.StemV);
  D.AddInteger('MissingWidth', Info.MissingWidth);
  if poNoEmbeddedFonts in Options then
    Exit;
  D.AddReference('FontFile2', GlobalXRefCount);
  CreateFontFileEntry(EmbeddedFontNum);
  if poSubsetFont in Options then
  begin
    D.AddReference('CIDSet', GlobalXRefCount);
    CreateCIDSet(EmbeddedFontNum);
  end;
end;

procedure TPDFDocument.CreateToUnicode(const AFontNum: Integer);
var
  X: TPDFXRef;
begin
  X := CreateGlobalXRef;
  X.FStream := CreateStream(True);
  X.FStream.AddItem(TPDFToUnicode.Create(Self, AFontNum));
end;

procedure TPDFDocument.CreateFontFileEntry(const AFontNum: Integer);
var
  X: TPDFXRef;
begin
  X := CreateGlobalXRef;
  X.FData := xdFont;
  X.FNumber := AFontNum;
  if poCompressFonts in Options then
    X.Dict.AddName('Filter', 'FlateDecode');
  if poSubsetFont in Options then
    X.Dict.AddInteger('Length1', Fonts[AFontNum].SubsetFont.Size)
  else
    X.Dict.AddInteger('Length1', Fonts[AFontNum].FTrueTypeFile.OriginalSize);
end;

procedure TPDFDocument.CreateCIDSet(const AFontNum: Integer);
var
  X: TPDFXRef;
begin
  X := CreateGlobalXRef;
  X.FStream := CreateStream(True);
  X.FStream.AddItem(TPDFCIDSet.Create(Self, AFontNum));
end;

function TPDFDocument.CreateCIDToGIDMap(const AFontNum: Integer): Integer;
var
  X: TPDFXRef;
begin
  X := CreateGlobalXRef;
  Result := GlobalXRefCount - 1;
  X.FStream := CreateStream(True);
  X.FStream.AddItem(TCIDToGIDMap.Create(Self, AFontNum));
end;

{ Pictures }

procedure TPDFDocument.CreateImageEntries;
var
  I: Integer;
  D: TPDFDictionary;
begin
  for I := 0 to Images.Count - 1 do
  begin
    Images[I].GetStreamed; { then it is known whether it has a mask }
    CreateImageEntry(Images[I].Width, Images[I].Height, I, D);
    if Images[I].HasMask then
      CreateImageMaskEntry(Images[I].Width, Images[I].Height, I, D);
  end;
end;

procedure TPDFDocument.CreateImageEntry(ImgWidth, ImgHeight, NumImg: Integer; out ImageDict: TPDFDictionary);
var
  X: TPDFXRef;
  A: TPDFArray;
  Name: string;
begin
  X := CreateGlobalXRef;
  X.FData := xdImage;
  X.FNumber := NumImg;
  Name := 'I' + IntToStr(NumImg);
  AddToPages('XObject', Name, GlobalXRefCount - 1);
  ImageDict := X.Dict;
  ImageDict.AddName('Type', 'XObject');
  ImageDict.AddName('Subtype', 'Image');
  ImageDict.AddInteger('Width', ImgWidth);
  ImageDict.AddInteger('Height', ImgHeight);
  case Abs(Images[NumImg].FColors) of
    1: ImageDict.AddName('ColorSpace', 'DeviceGray');
    4: ImageDict.AddName('ColorSpace', 'DeviceCMYK');
  else
    ImageDict.AddName('ColorSpace', 'DeviceRGB');
  end;
  ImageDict.AddInteger('BitsPerComponent', 8);
  if Images[NumImg].FColors = -4 then
  begin
    A := CreateArray;
    A.AddIntArray('1 0 1 0 1 0 1 0');
    ImageDict.AddElement('Decode', A);
  end;
  ImageDict.AddName('Name', Name);
end;

procedure TPDFDocument.CreateImageMaskEntry(ImgWidth, ImgHeight, NumImg: Integer; ImageDict: TPDFDictionary);
var
  X: TPDFXRef;
begin
  X := CreateGlobalXRef;
  X.FData := xdMask;
  X.FNumber := NumImg;
  X.Dict.AddName('Type', 'XObject');
  X.Dict.AddName('Subtype', 'Image');
  X.Dict.AddInteger('Width', ImgWidth);
  X.Dict.AddInteger('Height', ImgHeight);
  X.Dict.AddName('ColorSpace', 'DeviceGray');
  X.Dict.AddInteger('BitsPerComponent', 8);
  X.Dict.AddName('Name', 'M' + IntToStr(NumImg));
  ImageDict.AddReference('SMask', GlobalXRefCount - 1);
end;

{ Writing }

{ a numbered object's dictionary and, if it has any, its data }
procedure TPDFDocument.WriteData(AXRef: TPDFXRef; const AStream: TStream);
var
  D: TPDFDictionary;
  M, Z: TMemoryStream;
  Font: TPDFFont;

  procedure Picture(const AData: TBytes; ACompression: TPDFImageCompression);
  begin
    D.Put('Length', CreateInteger(Length(AData)));
    case ACompression of
      icJPEG: D.Put('Filter', CreateName('DCTDecode'));
      icDeflate: D.Put('Filter', CreateName('FlateDecode'));
    end;
    D.Write(AStream);
  end;

begin
  D := AXRef.Dict;
  if AXRef.FData = xdImage then
  begin
    Picture(Images[AXRef.FNumber].StreamedData, Images[AXRef.FNumber].FCompression);
    Images[AXRef.FNumber].WriteImageStream(AStream);
    Exit;
  end;
  if AXRef.FData = xdMask then
  begin
    Picture(Images[AXRef.FNumber].StreamedMask, Images[AXRef.FNumber].FCompressionMask);
    Images[AXRef.FNumber].WriteMaskStream(AStream);
    Exit;
  end;
  if (AXRef.FData = xdStream) and (AXRef.FStream = nil) then
  begin
    D.Write(AStream);
    Exit;
  end;

  Z := nil;
  M := TMemoryStream.Create;
  try
    if AXRef.FData = xdFont then
    begin
      Font := Fonts[AXRef.FNumber];
      Z := TMemoryStream.Create;
      if poSubsetFont in Options then
        D.Put('Length', CreateInteger(TPDFEmbeddedFont.WriteEmbeddedSubsetFont(Self, AXRef.FNumber, Z)))
      else
      begin
        M.LoadFromFile(Font.FTrueTypeFile.Filename);
        D.Put('Length', CreateInteger(TPDFEmbeddedFont.WriteEmbeddedFont(Self, M, Z)));
      end;
      D.Write(AStream);
      Z.SaveToStream(AStream);
      Exit;
    end;

    CurrentColor := ''; { a page begins with none known }
    CurrentWidth := '';
    AXRef.FStream.Write(M);
    if (poCompressText in Options) and not AXRef.FStream.CompressionProhibited then
    begin
      Z := TMemoryStream.Create;
      CompressStream(M, Z);
      if Z.Size > 0 then
        D.Put('Filter', CreateName('FlateDecode'))
    end;
    if (Z = nil) or (Z.Size = 0) then
    begin
      Z.Free;
      Z := M;
      M := nil;
    end;
    D.Put('Length', CreateInteger(Z.Size));
    D.Write(AStream);
    TPDFObject.WriteString(CRLF + 'stream' + CRLF, AStream);
    Z.SaveToStream(AStream);
    TPDFObject.WriteString(CRLF + 'endstream', AStream);
  finally
    M.Free;
    Z.Free;
  end;
end;

procedure TPDFDocument.WriteObject(const AObject: Integer; const AStream: TStream);
begin
  TPDFObject.WriteString(IntToStr(AObject) + ' 0 obj' + CRLF, AStream);
  WriteData(GetX(AObject), AStream);
  TPDFObject.WriteString(CRLF + 'endobj' + CRLF + CRLF, AStream);
end;

procedure TPDFDocument.WriteXRefTable(const AStream: TStream);
var
  I: Integer;
begin
  for I := 1 to GlobalXRefCount - 1 do
    GetX(I).Write(AStream);
end;

procedure TPDFDocument.SaveToStream(const AStream: TStream);
var
  I: Integer;
  Table: Int64;
begin
  if FGlobalXRefs = nil then
    raise EPDF.Create(SNotStarted);
  if FBuilt then
    ClearObjects;
  FFixed := GlobalXRefCount;
  FBuilt := True;
  FAnnotCount := GetTotalAnnotsCount;
  CreateSectionsOutLine;
  CreateFontEntries;
  CreateImageEntries;
  TPDFInteger(Trailer.ValueByName('Size')).Value := GlobalXRefCount;

  AStream.Position := 0;
  TPDFObject.WriteString(PDF_VERSION + CRLF + PDF_BINARY_BLOB + CRLF, AStream);
  for I := 1 to GlobalXRefCount - 1 do
  begin
    GetX(I).Offset := AStream.Position;
    WriteObject(I, AStream);
  end;
  Table := AStream.Position;
  TPDFObject.WriteString('xref' + CRLF + '0 ' + IntToStr(GlobalXRefCount) + CRLF + FormatPDFInt(0, 10) + ' ' +
    IntToStr(PDF_MAX_GEN_NUM) + ' f' + CRLF, AStream);
  WriteXRefTable(AStream);
  TPDFObject.WriteString('trailer' + CRLF, AStream);
  Trailer.Write(AStream);
  TPDFObject.WriteString(CRLF + 'startxref' + CRLF + IntToStr(Table) + CRLF + PDF_FILE_END, AStream);
end;

procedure TPDFDocument.SaveToFile(const AFileName: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(AFileName, fmCreate);
  try
    SaveToStream(F);
  finally
    F.Free;
  end;
end;
