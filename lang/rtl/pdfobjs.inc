{ fppdf's objects: what writes itself into a PDF file. }

const
  PointsPerInch = 72;
  MMPerInch = 25.4;
  { how far a quarter of a circle's control points are, for a radius of 1: 4/3 * (sqrt(2) - 1) }
  Kappa: Single = 0.5522847498;
  { the standard fonts' names, in the order of their widths' and capitals' tables }
  StdFontNames: array[0..13] of string = ('Courier', 'Courier-Bold', 'Courier-Oblique', 'Courier-BoldOblique',
    'Helvetica', 'Helvetica-Bold', 'Helvetica-Oblique', 'Helvetica-BoldOblique', 'Times-Roman', 'Times-Bold',
    'Times-Italic', 'Times-BoldItalic', 'Symbol', 'ZapfDingbats');
  StdCapHeights: array[0..13] of Integer = (562, 562, 562, 562, 718, 718, 718, 718, 662, 676, 653, 669, 673, 692);

{ Units }

function mmToPDF(mm: Single): TPDFFloat;
begin
  Result := mm * (PointsPerInch / MMPerInch);
end;

function PDFTomm(APixels: TPDFFloat): Single;
begin
  Result := APixels * MMPerInch / PointsPerInch;
end;

function cmToPDF(cm: Single): TPDFFloat;
begin
  Result := cm * (PointsPerInch / (MMPerInch / 10));
end;

function PDFtoCM(APixels: TPDFFloat): Single;
begin
  Result := APixels * (MMPerInch / 10) / PointsPerInch;
end;

function InchesToPDF(Inches: Single): TPDFFloat;
begin
  Result := Inches * PointsPerInch;
end;

function PDFtoInches(APixels: TPDFFloat): Single;
begin
  Result := APixels / PointsPerInch;
end;

function PDFCoord(x, y: TPDFFloat): TPDFCoord;
begin
  Result.X := x;
  Result.Y := y;
end;

{ Text }

{ the difference of the clock's time from Greenwich's, as PDF or (ASep a colon) XML has it }
function ZoneText(const ASep, AEnd: string): string;
var
  M: Integer;
begin
  M := GetLocalTimeOffset;
  if M = 0 then
    Exit('Z');
  if M < 0 then
    Result := '+'
  else
    Result := '-';
  M := Abs(M);
  Result := Result + Format('%.2d', [M div 60]) + ASep + Format('%.2d', [M mod 60]) + AEnd;
end;

function DateToPdfDate(const ADate: TDateTime): string;
begin
  Result := FormatDateTime('"D:"yyyymmddhhnnss', ADate) + ZoneText('''', '''');
end;

function FormatPDFInt(const Value: Integer; PadLen: Integer): string;
begin
  Result := IntToStr(Value);
  while Length(Result) < PadLen do
    Result := '0' + Result;
end;

{ a text's UTF-16 units }
function UTF16Units(const S: string): TWordArray;
var
  B: TBytes;
  I: Integer;
begin
  B := TEncoding.BigEndianUnicode.GetBytes(S);
  SetLength(Result, Length(B) div 2);
  for I := 0 to High(Result) do
    Result[I] := B[2 * I] shl 8 or B[2 * I + 1];
end;

function IsASCII(const S: string): Boolean;
var
  I: Integer;
begin
  for I := 1 to Length(S) do
    if S[I] > #127 then
      Exit(False);
  Result := True;
end;

{ The next character of S, a UTF-8 text; -1: these bytes are none. }
function NextChar(const S: string; var I: Integer): Integer;
var
  N, K: Integer;
  C: Byte;
begin
  C := Ord(S[I]);
  Inc(I);
  if C < $80 then
    Exit(C);
  case C of
    $C2..$DF: begin N := 1; Result := C and $1F; end;
    $E0..$EF: begin N := 2; Result := C and $0F; end;
    $F0..$F4: begin N := 3; Result := C and $07; end;
  else
    Exit(-1);
  end;
  for K := 0 to N - 1 do
  begin
    if (I + K > Length(S)) or (Ord(S[I + K]) and $C0 <> $80) then
      Exit(-1);
    Result := Result shl 6 or Ord(S[I + K]) and $3F;
  end;
  Inc(I, N);
end;

{ S in the Western code page (cp1252); as it is, if it is not UTF-8 }
function WinAnsi(const S: string): string;
var
  Names: PTTFEncodingNames;
  Values: PTTFEncodingValues;
  I, C, N: Integer;
begin
  if IsASCII(S) then
    Exit(S);
  GetEncodingTables(tecp1252, Names, Values);
  Result := '';
  I := 1;
  while I <= Length(S) do
  begin
    C := NextChar(S, I);
    if C < 0 then
      Exit(S);
    if (C >= $80) and ((C < $A0) or (C > $FF)) then
    begin
      N := $80;
      while (N < $A0) and (Values^[N] <> C) do
        Inc(N);
      if N < $A0 then
        C := N
      else
        C := Ord('?');
    end;
    Result := Result + Chr(C);
  end;
end;

{ can S be written in the code page a document's own strings have? These characters are the same in cp1252. }
function IsDocText(const S: string): Boolean;
var
  I, C: Integer;
begin
  I := 1;
  while I <= Length(S) do
  begin
    C := NextChar(S, I);
    if C < 0 then
      Exit(True); { not UTF-8: as it is }
    if (C >= $80) and ((C <= $A0) or (C = $AD) or (C > $FF)) then
      Exit(False);
  end;
  Result := True;
end;

function StdFontIndex(const AName: string): Integer;
begin
  for Result := 0 to High(StdFontNames) do
    if StdFontNames[Result] = AName then
      Exit;
  Result := -1;
end;

{ a character's width in a standard font, in thousandths of the size }
function StdCharWidth(AFont: Integer; AChar: Char): Integer;
var
  C: Byte;
begin
  C := Ord(AChar);
  if C < 32 then
    Exit(0);
  case AFont of
    0..3: Result := 600;
    4, 6: Result := HelveticaWidths[C];
    5, 7: Result := HelveticaBoldWidths[C];
    8: Result := TimesRomanWidths[C];
    9: Result := TimesBoldWidths[C];
    10: Result := TimesItalicWidths[C];
    11: Result := TimesBoldItalicWidths[C];
    12: Result := SymbolWidths[C];
  else
    Result := ZapfDingbatsWidths[C];
  end;
end;

{ Compressed data }

procedure CompressStream(AFrom: TStream; ATo: TStream; ACompressLevel: TCompressionLevel; ASkipHeader: Boolean);
var
  C: TCompressionStream;
begin
  if AFrom.Size = 0 then
  begin
    ATo.Size := 0;
    Exit;
  end;
  C := TCompressionStream.Create(ACompressLevel, ATo, ASkipHeader);
  try
    AFrom.Position := 0;
    C.CopyFrom(AFrom, AFrom.Size);
  finally
    C.Free;
  end;
end;

procedure CompressString(const AFrom: string; var ATo: string);
var
  Source, Dest: TStringStream;
begin
  Dest := nil;
  Source := TStringStream.Create(AFrom);
  try
    Dest := TStringStream.Create('');
    CompressStream(Source, Dest);
    ATo := Dest.DataString;
  finally
    Dest.Free;
    Source.Free;
  end;
end;

procedure DecompressStream(AFrom: TStream; ATo: TStream);
var
  D: TDecompressionStream;
  Buffer: array[0..4095] of Byte;
  N: Integer;
begin
  if AFrom.Size = 0 then
  begin
    ATo.Size := 0;
    Exit;
  end;
  AFrom.Position := 0;
  D := TDecompressionStream.Create(AFrom, False);
  try
    repeat
      N := D.Read(Buffer, SizeOf(Buffer));
      if N > 0 then
        ATo.WriteBuffer(Buffer, N);
    until N <= 0;
  finally
    D.Free;
  end;
end;

{ TPDFObject }

constructor TPDFObject.Create(const ADocument: TPDFDocument);
begin
  inherited Create;
  if Assigned(ADocument) then
    Inc(ADocument.FObjectCount);
end;

class function TPDFObject.FloatStr(F: TPDFFloat): string;
begin
  if Round(F * 100) mod 100 = 0 then
    Str(F:4:0, Result)
  else
    Str(F:4:2, Result);
  Result := Trim(Result);
end;

procedure TPDFObject.Write(const AStream: TStream);
begin
  { nothing: a descendant's work }
end;

class procedure TPDFObject.WriteString(const AValue: RawByteString; AStream: TStream);
begin
  if AValue <> '' then
    AStream.WriteBuffer(AValue[1], Length(AValue));
end;

{ TPDFDocumentObject }

constructor TPDFDocumentObject.Create(const ADocument: TPDFDocument);
begin
  inherited Create(ADocument);
  FDocument := ADocument;
  if Assigned(ADocument) then
    FLineCapStyle := ADocument.LineCapStyle;
end;

procedure TPDFDocumentObject.SetWidth(AWidth: TPDFFloat; AStream: TStream);
var
  S: string;
begin
  S := FloatStr(AWidth) + ' w';
  if S = Document.CurrentWidth then
    Exit;
  WriteString(IntToStr(Ord(FLineCapStyle)) + ' J' + CRLF + S + CRLF, AStream);
  Document.CurrentWidth := S;
end;

{ fills the path that was made and draws its line }
procedure TPDFDocumentObject.Paint(AFill, AStroke: Boolean; AStream: TStream);
begin
  if AFill and AStroke then
    WriteString('b' + CRLF, AStream)
  else if AFill then
    WriteString('f' + CRLF, AStream)
  else if AStroke then
    WriteString('S' + CRLF, AStream);
end;

{ TPDFBoolean, TPDFInteger, TPDFReference }

constructor TPDFBoolean.Create(const ADocument: TPDFDocument; const AValue: Boolean);
begin
  inherited Create(ADocument);
  FValue := AValue;
end;

procedure TPDFBoolean.Write(const AStream: TStream);
begin
  if FValue then
    WriteString('true', AStream)
  else
    WriteString('false', AStream);
end;

constructor TPDFInteger.Create(const ADocument: TPDFDocument; const AValue: Integer);
begin
  inherited Create(ADocument);
  FInt := AValue;
end;

procedure TPDFInteger.Inc;
begin
  FInt := FInt + 1;
end;

procedure TPDFInteger.Write(const AStream: TStream);
begin
  WriteString(IntToStr(FInt), AStream);
end;

constructor TPDFReference.Create(const ADocument: TPDFDocument; const AValue: Integer);
begin
  inherited Create(ADocument);
  FValue := AValue;
end;

procedure TPDFReference.Write(const AStream: TStream);
begin
  WriteString(IntToStr(FValue) + ' 0 R', AStream);
end;

{ TPDFName }

constructor TPDFName.Create(const ADocument: TPDFDocument; const AValue: string; const AMustEscape: Boolean);
begin
  inherited Create(ADocument);
  FName := AValue;
  FMustEscape := AMustEscape;
end;

function TPDFName.Escaped: string;
var
  I: Integer;
begin
  Result := '';
  for I := 1 to Length(FName) do
    if FName[I] in ['!'..'~'] - ['#', '%', '(', ')', '/', '<', '>', '[', ']', '{', '}'] then
      Result := Result + FName[I]
    else
      Result := Result + '#' + IntToHex(Ord(FName[I]), 2);
end;

procedure TPDFName.Write(const AStream: TStream);
begin
  if FName = '' then
    Exit;
  if FMustEscape then
    WriteString('/' + Escaped, AStream)
  else
    WriteString('/' + FName, AStream);
end;

{ The strings }

function TPDFAbstractString.InsertEscape(const AValue: string): string;
var
  I: Integer;
begin
  Result := '';
  for I := 1 to Length(AValue) do
  begin
    if AValue[I] in ['(', ')', '\'] then
      Result := Result + '\';
    Result := Result + AValue[I];
  end;
end;

constructor TPDFString.Create(const ADocument: TPDFDocument; const AValue: AnsiString);
begin
  inherited Create(ADocument);
  FValue := InsertEscape(AValue);
end;

procedure TPDFString.Write(const AStream: TStream);
begin
  WriteString('(' + WinAnsi(FValue) + ')', AStream);
end;

constructor TPDFUTF16String.Create(const ADocument: TPDFDocument; const AValue: UnicodeString;
  const AFontIndex: Integer);
begin
  inherited Create(ADocument);
  FValue := AValue;
  FFontIndex := AFontIndex;
end;

procedure TPDFUTF16String.Write(const AStream: TStream);
var
  B: TBytes;
  I, C: Integer;
  S, Digits: string;
begin
  if (FFontIndex >= 0) and not Document.Fonts[FFontIndex].IsStdFont then
    S := '<' + Document.Fonts[FFontIndex].GetGlyphIndices(FValue) + '>'
  else if IsASCII(FValue) then
    S := '(' + InsertEscape(FValue) + ')'
  else
  begin
    S := '(\376\377'; { the mark of UTF-16 }
    B := TEncoding.BigEndianUnicode.GetBytes(FValue);
    for I := 0 to High(B) do
    begin
      C := B[I];
      Digits := '';
      repeat
        Digits := Chr(Ord('0') + C and 7) + Digits;
        C := C shr 3;
      until C = 0;
      S := S + '\' + Digits;
    end;
    S := S + ')';
  end;
  WriteString(S, AStream);
end;

constructor TPDFRawHexString.Create(const ADocument: TPDFDocument; const AValue: string);
begin
  inherited Create(ADocument);
  FValue := AValue;
end;

procedure TPDFRawHexString.Write(const AStream: TStream);
begin
  WriteString('<' + FValue + '>', AStream);
end;

constructor TPDFUTF8String.Create(const ADocument: TPDFDocument; const AValue: UTF8String; const AFontIndex: Integer);
begin
  inherited Create(ADocument);
  FValue := AValue;
  FFontIndex := AFontIndex;
end;

procedure TPDFUTF8String.Write(const AStream: TStream);
begin
  WriteString('<' + Document.Fonts[FFontIndex].GetGlyphIndices(FValue) + '>', AStream);
end;

constructor TPDFFreeFormString.Create(const ADocument: TPDFDocument; const AValue: string);
begin
  inherited Create(ADocument);
  FValue := AValue;
end;

procedure TPDFFreeFormString.Write(const AStream: TStream);
begin
  WriteString(FValue, AStream);
end;

{ TPDFArray }

constructor TPDFArray.Create(const ADocument: TPDFDocument);
begin
  inherited Create(ADocument);
  FArray := TFPObjectList.Create;
end;

destructor TPDFArray.Destroy;
begin
  FArray.Free;
  inherited Destroy;
end;

procedure TPDFArray.AddItem(const AValue: TPDFObject);
begin
  FArray.Add(AValue);
end;

procedure TPDFArray.AddIntArray(S: string);
var
  P: Integer;
begin
  S := Trim(S);
  while S <> '' do
  begin
    P := Pos(' ', S);
    if P = 0 then
      P := Length(S) + 1;
    AddItem(Document.CreateInteger(StrToInt(Copy(S, 1, P - 1))));
    S := TrimLeft(Copy(S, P, Length(S)));
  end;
end;

procedure TPDFArray.AddFreeFormArrayValues(S: string);
begin
  AddItem(TPDFFreeFormString.Create(Document, S));
end;

procedure TPDFArray.Write(const AStream: TStream);
var
  I: Integer;
begin
  WriteString('[', AStream);
  for I := 0 to FArray.Count - 1 do
  begin
    if I > 0 then
      WriteString(' ', AStream);
    TPDFObject(FArray[I]).Write(AStream);
  end;
  WriteString(']', AStream);
end;

{ TPDFStream, TPDFMemoryStream }

constructor TPDFStream.Create(const ADocument: TPDFDocument; OwnsObjects: Boolean);
begin
  inherited Create(ADocument);
  FItems := TFPObjectList.Create(OwnsObjects);
end;

destructor TPDFStream.Destroy;
begin
  FItems.Free;
  inherited Destroy;
end;

procedure TPDFStream.AddItem(const AValue: TPDFObject);
begin
  FItems.Add(AValue);
end;

procedure TPDFStream.Write(const AStream: TStream);
var
  I: Integer;
begin
  for I := 0 to FItems.Count - 1 do
    TPDFObject(FItems[I]).Write(AStream);
end;

constructor TPDFMemoryStream.Create(const ADocument: TPDFDocument; AStream: TStream);
begin
  inherited Create(ADocument);
  FBuffer := TMemoryStream.Create;
  FBuffer.LoadFromStream(AStream);
end;

destructor TPDFMemoryStream.Destroy;
begin
  FBuffer.Free;
  inherited Destroy;
end;

procedure TPDFMemoryStream.Write(const AStream: TStream);
begin
  FBuffer.SaveToStream(AStream);
end;

{ TPDFEmbeddedFont }

constructor TPDFEmbeddedFont.Create(const ADocument: TPDFDocument; const APage: TPDFPage; const AFont: Integer;
  const ASize: string);
begin
  inherited Create(ADocument);
  FTxtFont := AFont;
  FTxtSize := ASize;
  FPage := APage;
end;

function TPDFEmbeddedFont.GetPointSize: Integer;
begin
  Result := StrToInt(FTxtSize);
end;

procedure TPDFEmbeddedFont.Write(const AStream: TStream);
begin
  WriteString('/F' + IntToStr(FTxtFont) + ' ' + FTxtSize + ' Tf' + CRLF, AStream);
end;

{ ASrc as an object's data; its size in the file }
class function TPDFEmbeddedFont.WriteData(const ADocument: TPDFDocument; ASrc, AStream: TStream): Int64;
var
  Packed_: TMemoryStream;
  Start: Int64;
begin
  WriteString(CRLF + 'stream' + CRLF, AStream);
  Start := AStream.Position;
  if poCompressFonts in ADocument.Options then
  begin
    Packed_ := TMemoryStream.Create;
    try
      CompressStream(ASrc, Packed_);
      Packed_.SaveToStream(AStream);
    finally
      Packed_.Free;
    end;
  end
  else
  begin
    ASrc.Position := 0;
    AStream.CopyFrom(ASrc, ASrc.Size);
  end;
  Result := AStream.Position - Start;
  WriteString(CRLF + 'endstream', AStream);
end;

class function TPDFEmbeddedFont.WriteEmbeddedFont(const ADocument: TPDFDocument; const Src: TMemoryStream;
  const AStream: TStream): Int64;
begin
  Result := WriteData(ADocument, Src, AStream);
end;

class function TPDFEmbeddedFont.WriteEmbeddedSubsetFont(const ADocument: TPDFDocument; const AFontNum: Integer;
  const AOutStream: TStream): Int64;
begin
  if ADocument.Fonts[AFontNum].SubsetFont = nil then
    raise EPDF.CreateFmt(SNoSubset, [ADocument.Fonts[AFontNum].Name]);
  Result := WriteData(ADocument, ADocument.Fonts[AFontNum].SubsetFont, AOutStream);
end;

{ Text }

constructor TPDFBaseText.Create(const ADocument: TPDFDocument);
begin
  inherited Create(ADocument);
  FColor := clBlack;
end;

procedure TPDFBaseText.Place(const AX, AY: TPDFFloat; const AFont: TPDFEmbeddedFont; const ADegrees: Single;
  const AUnderline, AStrikethrough: Boolean);
begin
  FX := AX;
  FY := AY;
  FFont := AFont;
  FDegrees := ADegrees;
  FUnderline := AUnderline;
  FStrikeThrough := AStrikethrough;
  if Assigned(AFont) and Assigned(AFont.Page) then
    FColor := AFont.Page.FLastFontColor;
end;

procedure TPDFBaseText.Measure(const AText: string; out AWidth, AHeight: Single);
var
  Info: TTFFileInfo;
  Units: TWordArray;
  I, W: Integer;
  Size: Double;
begin
  AWidth := 0;
  AHeight := 0;
  Info := Document.Fonts[Font.FontIndex].FTrueTypeFile;
  if Info = nil then
    Exit;
  Units := UTF16Units(AText);
  W := 0;
  for I := 0 to High(Units) do
    Inc(W, Info.GetAdvanceWidth(Info.GetGlyphIndex(Units[I])));
  Size := Font.PointSize / Info.Head.UnitsPerEm;
  AWidth := W * Size;
  AHeight := Info.CapHeight * Size;
end;

{ AString at the text's place; and the lines under and through AText, which it shows }
procedure TPDFBaseText.WriteText(AString: TPDFObject; const AText: string; AStream: TStream);
var
  Turned: string;
  A, W, H: Single;
begin
  Turned := '1 0 0 1';
  if Degrees <> 0 then
  begin
    A := DegToRad(-Degrees);
    Turned := FloatStr(Cos(A)) + ' ' + FloatStr(-Sin(A)) + ' ' + FloatStr(Sin(A)) + ' ' + FloatStr(Cos(A));
  end;
  WriteString('BT' + CRLF, AStream);
  if Degrees <> 0 then
    WriteString(Turned + ' ' + FloatStr(X) + ' ' + FloatStr(Y) + ' Tm' + CRLF, AStream)
  else
    WriteString(FloatStr(X) + ' ' + FloatStr(Y) + ' TD' + CRLF, AStream);
  AString.Write(AStream);
  WriteString(' Tj' + CRLF + 'ET' + CRLF, AStream);
  if not (Underline or StrikeThrough) then
    Exit;

  if AText = '' then
    Exit;
  Measure(AText, W, H);
  WriteString('q ' + Turned + ' ' + FloatStr(X) + ' ' + FloatStr(Y) + ' cm' + CRLF, AStream);
  WriteString(FloatStr(H / 12) + ' w ' + TPDFColor.Command(True, Color) + CRLF, AStream);
  if Underline then
    WriteString('0 -1.5 m ' + FloatStr(W) + ' -1.5 l S' + CRLF, AStream);
  if StrikeThrough then
    WriteString('0 ' + FloatStr(H / 2) + ' m ' + FloatStr(W) + ' ' + FloatStr(H / 2) + ' l S' + CRLF, AStream);
  WriteString('Q' + CRLF, AStream);
end;

constructor TPDFText.Create(const ADocument: TPDFDocument; const AX, AY: TPDFFloat; const AText: AnsiString;
  const AFont: TPDFEmbeddedFont; const ADegrees: Single; const AUnderline: Boolean; const AStrikethrough: Boolean);
begin
  inherited Create(ADocument);
  Place(AX, AY, AFont, ADegrees, AUnderline, AStrikethrough);
  FText := AText;
  FString := ADocument.CreateString(AText);
end;

destructor TPDFText.Destroy;
begin
  FString.Free;
  inherited Destroy;
end;

procedure TPDFText.Measure(const AText: string; out AWidth, AHeight: Single);
var
  Name, S: string;
  F, I, W: Integer;
begin
  Name := Document.Fonts[Font.FontIndex].Name;
  F := StdFontIndex(Name);
  if F < 0 then
    raise EPDF.CreateFmt(SNoStdFont, [Name]);
  S := WinAnsi(AText);
  W := 0;
  for I := 1 to Length(S) do
    Inc(W, StdCharWidth(F, S[I]));
  AWidth := W * Font.PointSize / 1000;
  AHeight := StdCapHeights[F] * Font.PointSize / 1000;
end;

procedure TPDFText.Write(const AStream: TStream);
begin
  WriteText(FString, FText, AStream);
end;

constructor TPDFUTF8Text.Create(const ADocument: TPDFDocument; const AX, AY: TPDFFloat; const AText: UTF8String;
  const AFont: TPDFEmbeddedFont; const ADegrees: Single; const AUnderline: Boolean; const AStrikethrough: Boolean);
begin
  inherited Create(ADocument);
  Place(AX, AY, AFont, ADegrees, AUnderline, AStrikethrough);
  FString := ADocument.CreateUTF8String(AText, AFont.FontIndex);
end;

destructor TPDFUTF8Text.Destroy;
begin
  FString.Free;
  inherited Destroy;
end;

procedure TPDFUTF8Text.Write(const AStream: TStream);
begin
  WriteText(FString, FString.Value, AStream);
end;

constructor TPDFUTF16Text.Create(const ADocument: TPDFDocument; const AX, AY: TPDFFloat; const AText: UnicodeString;
  const AFont: TPDFEmbeddedFont; const ADegrees: Single; const AUnderline: Boolean; const AStrikethrough: Boolean);
begin
  inherited Create(ADocument);
  Place(AX, AY, AFont, ADegrees, AUnderline, AStrikethrough);
  FString := ADocument.CreateUTF16String(AText, AFont.FontIndex);
end;

destructor TPDFUTF16Text.Destroy;
begin
  FString.Free;
  inherited Destroy;
end;

procedure TPDFUTF16Text.Write(const AStream: TStream);
begin
  WriteText(FString, FString.Value, AStream);
end;

{ Paths }

constructor TPDFMoveTo.Create(const ADocument: TPDFDocument; const AX, AY: TPDFFloat);
begin
  Create(ADocument, PDFCoord(AX, AY));
end;

constructor TPDFMoveTo.Create(const ADocument: TPDFDocument; const APos: TPDFCoord);
begin
  inherited Create(ADocument);
  FPos := APos;
end;

class function TPDFMoveTo.Command(APos: TPDFCoord): string;
begin
  Result := Command(APos.X, APos.Y);
end;

class function TPDFMoveTo.Command(AX, AY: TPDFFloat): string;
begin
  Result := FloatStr(AX) + ' ' + FloatStr(AY) + ' m' + CRLF;
end;

procedure TPDFMoveTo.Write(const AStream: TStream);
begin
  WriteString(Command(FPos), AStream);
end;

class function TPDFResetPath.Command: string;
begin
  Result := 'n' + CRLF;
end;

procedure TPDFResetPath.Write(const AStream: TStream);
begin
  WriteString(Command, AStream);
end;

class function TPDFClosePath.Command: string;
begin
  Result := 'h' + CRLF;
end;

procedure TPDFClosePath.Write(const AStream: TStream);
begin
  WriteString(Command, AStream);
end;

class function TPDFStrokePath.Command: string;
begin
  Result := 'S' + CRLF;
end;

procedure TPDFStrokePath.Write(const AStream: TStream);
begin
  WriteString(Command, AStream);
end;

class function TPDFClipPath.Command: string;
begin
  Result := 'W n' + CRLF;
end;

procedure TPDFClipPath.Write(const AStream: TStream);
begin
  WriteString(Command, AStream);
end;

class function TPDFPushGraphicsStack.Command: string;
begin
  Result := 'q' + CRLF;
end;

procedure TPDFPushGraphicsStack.Write(const AStream: TStream);
begin
  WriteString(Command, AStream);
end;

class function TPDFPopGraphicsStack.Command: string;
begin
  Result := 'Q' + CRLF;
end;

procedure TPDFPopGraphicsStack.Write(const AStream: TStream);
begin
  WriteString(Command, AStream);
  { the ones that are back are not known }
  Document.CurrentWidth := '';
  Document.CurrentColor := '';
end;

constructor TPDFLineSegment.Create(const ADocument: TPDFDocument; const AWidth, X1, Y1, X2, Y2: TPDFFloat;
  const AStroke: Boolean);
begin
  inherited Create(ADocument);
  FWidth := AWidth;
  P1 := PDFCoord(X1, Y1);
  P2 := PDFCoord(X2, Y2);
  FStroke := AStroke;
end;

class function TPDFLineSegment.Command(APos: TPDFCoord): string;
begin
  Result := Command(APos.X, APos.Y);
end;

class function TPDFLineSegment.Command(x1, y1: TPDFFloat): string;
begin
  Result := FloatStr(x1) + ' ' + FloatStr(y1) + ' l' + CRLF;
end;

class function TPDFLineSegment.Command(APos1, APos2: TPDFCoord): string;
begin
  Result := TPDFMoveTo.Command(APos1) + Command(APos2);
end;

procedure TPDFLineSegment.Write(const AStream: TStream);
begin
  SetWidth(FWidth, AStream);
  if FStroke then
    WriteString(Command(P1, P2) + TPDFStrokePath.Command, AStream)
  else
    WriteString(Command(P2), AStream);
end;

{ Shapes }

constructor TPDFRectangle.Create(const ADocument: TPDFDocument; const APosX, APosY, AWidth, AHeight,
  ALineWidth: TPDFFloat; const AFill, AStroke: Boolean);
begin
  inherited Create(ADocument);
  FCorner := PDFCoord(APosX, APosY);
  FDimensions := PDFCoord(AWidth, AHeight);
  FWidth := ALineWidth;
  FFill := AFill;
  FStroke := AStroke;
end;

procedure TPDFRectangle.Write(const AStream: TStream);
begin
  if FStroke then
    SetWidth(FWidth, AStream);
  WriteString(FloatStr(FCorner.X) + ' ' + FloatStr(FCorner.Y) + ' ' + FloatStr(FDimensions.X) + ' ' +
    FloatStr(FDimensions.Y) + ' re' + CRLF, AStream);
  Paint(FFill, FStroke, AStream);
end;

constructor TPDFRoundedRectangle.Create(const ADocument: TPDFDocument; const APosX, APosY, AWidth, AHeight, ARadius,
  ALineWidth: TPDFFloat; const AFill, AStroke: Boolean);
begin
  inherited Create(ADocument);
  FCorner := PDFCoord(APosX, APosY);
  FDimensions := PDFCoord(AWidth, AHeight);
  FRadius := ARadius;
  FWidth := ALineWidth;
  FFill := AFill;
  FStroke := AStroke;
end;

{ from the lower side to the left, around it }
procedure TPDFRoundedRectangle.Write(const AStream: TStream);
var
  L, B, R, T, C, K: TPDFFloat;
begin
  if FStroke then
    SetWidth(FWidth, AStream);
  L := FCorner.X;
  B := FCorner.Y;
  R := L + FDimensions.X;
  T := B + FDimensions.Y;
  C := FRadius;
  K := C * Kappa;
  WriteString(TPDFMoveTo.Command(L + C, B) +
    TPDFLineSegment.Command(R - C, B) +
    TPDFCurveC.Command(R - C + K, B, R, B + C - K, R, B + C) +
    TPDFLineSegment.Command(R, T - C) +
    TPDFCurveC.Command(R, T - C + K, R - C + K, T, R - C, T) +
    TPDFLineSegment.Command(L + C, T) +
    TPDFCurveC.Command(L + C - K, T, L, T - C + K, L, T - C) +
    TPDFLineSegment.Command(L, B + C) +
    TPDFCurveC.Command(L, B + C - K, L + C - K, B, L + C, B) +
    TPDFClosePath.Command, AStream);
  Paint(FFill, FStroke, AStream);
end;

constructor TPDFEllipse.Create(const ADocument: TPDFDocument; const APosX, APosY, AWidth, AHeight,
  ALineWidth: TPDFFloat; const AFill: Boolean; AStroke: Boolean);
begin
  inherited Create(ADocument);
  FCorner := PDFCoord(APosX, APosY);
  FDimensions := PDFCoord(AWidth, AHeight);
  FLineWidth := ALineWidth;
  FFill := AFill;
  FStroke := AStroke;
end;

procedure TPDFEllipse.Write(const AStream: TStream);
var
  L, B, W, H, KW, KH: TPDFFloat;
begin
  if FStroke then
    SetWidth(FLineWidth, AStream);
  L := FCorner.X;
  B := FCorner.Y;
  W := FDimensions.X / 2;
  H := FDimensions.Y / 2;
  KW := W * Kappa;
  KH := H * Kappa;
  WriteString(TPDFMoveTo.Command(L, B + H) +
    TPDFCurveC.Command(L, B + H - KH, L + W - KW, B, L + W, B) +
    TPDFCurveC.Command(L + W + KW, B, L + W * 2, B + H - KH, L + W * 2, B + H) +
    TPDFCurveC.Command(L + W * 2, B + H + KH, L + W + KW, B + H * 2, L + W, B + H * 2) +
    TPDFCurveC.Command(L + W - KW, B + H * 2, L, B + H + KH, L, B + H), AStream);
  Paint(FFill, FStroke, AStream);
end;

constructor TPDFSurface.Create(const ADocument: TPDFDocument; const APoints: TPDFCoordArray; AClose: Boolean;
  AFill: Boolean);
begin
  inherited Create(ADocument);
  FPoints := APoints;
  FClose := AClose;
  FFill := AFill;
end;

procedure TPDFSurface.Write(const AStream: TStream);
var
  I: Integer;
begin
  if Length(FPoints) = 0 then
    Exit;
  WriteString(TPDFMoveTo.Command(FPoints[0]), AStream);
  for I := 1 to High(FPoints) do
    WriteString(TPDFLineSegment.Command(FPoints[I]), AStream);
  if FClose then
    WriteString(TPDFClosePath.Command, AStream);
  Paint(FFill, False, AStream);
end;

{ Curves }

constructor TPDFCurveC.Create(const ADocument: TPDFDocument; const xCtrl1, yCtrl1, xCtrl2, yCtrl2, xTo, yTo,
  AWidth: TPDFFloat; AStroke: Boolean);
begin
  Create(ADocument, PDFCoord(xCtrl1, yCtrl1), PDFCoord(xCtrl2, yCtrl2), PDFCoord(xTo, yTo), AWidth, AStroke);
end;

constructor TPDFCurveC.Create(const ADocument: TPDFDocument; const ACtrl1, ACtrl2, ATo3: TPDFCoord;
  AWidth: TPDFFloat; AStroke: Boolean);
begin
  inherited Create(ADocument);
  FCtrl1 := ACtrl1;
  FCtrl2 := ACtrl2;
  FTo := ATo3;
  FWidth := AWidth;
  FStroke := AStroke;
end;

class function TPDFCurveC.Command(const xCtrl1, yCtrl1, xCtrl2, yCtrl2, xTo, yTo: TPDFFloat): string;
begin
  Result := FloatStr(xCtrl1) + ' ' + FloatStr(yCtrl1) + ' ' + FloatStr(xCtrl2) + ' ' + FloatStr(yCtrl2) + ' ' +
    FloatStr(xTo) + ' ' + FloatStr(yTo) + ' c' + CRLF;
end;

class function TPDFCurveC.Command(const ACtrl1, ACtrl2, ATo3: TPDFCoord): string;
begin
  Result := Command(ACtrl1.X, ACtrl1.Y, ACtrl2.X, ACtrl2.Y, ATo3.X, ATo3.Y);
end;

procedure TPDFCurveC.Write(const AStream: TStream);
begin
  if FStroke then
    SetWidth(FWidth, AStream);
  WriteString(Command(FCtrl1, FCtrl2, FTo), AStream);
  Paint(False, FStroke, AStream);
end;

{ the other two: a control point and the end }
function ShortCurve(const P, ATo: TPDFCoord; const ACommand: string): string;
begin
  Result := TPDFObject.FloatStr(P.X) + ' ' + TPDFObject.FloatStr(P.Y) + ' ' + TPDFObject.FloatStr(ATo.X) + ' ' +
    TPDFObject.FloatStr(ATo.Y) + ' ' + ACommand + CRLF;
end;

constructor TPDFCurveV.Create(const ADocument: TPDFDocument; const X2, Y2, X3, Y3, AWidth: TPDFFloat;
  AStroke: Boolean);
begin
  Create(ADocument, PDFCoord(X2, Y2), PDFCoord(X3, Y3), AWidth, AStroke);
end;

constructor TPDFCurveV.Create(const ADocument: TPDFDocument; const AP2, AP3: TPDFCoord; AWidth: TPDFFloat;
  AStroke: Boolean);
begin
  inherited Create(ADocument);
  FP2 := AP2;
  FP3 := AP3;
  FWidth := AWidth;
  FStroke := AStroke;
end;

procedure TPDFCurveV.Write(const AStream: TStream);
begin
  if FStroke then
    SetWidth(FWidth, AStream);
  WriteString(ShortCurve(FP2, FP3, 'v'), AStream);
  Paint(False, FStroke, AStream);
end;

constructor TPDFCurveY.Create(const ADocument: TPDFDocument; const X1, Y1, X3, Y3, AWidth: TPDFFloat;
  AStroke: Boolean);
begin
  Create(ADocument, PDFCoord(X1, Y1), PDFCoord(X3, Y3), AWidth, AStroke);
end;

constructor TPDFCurveY.Create(const ADocument: TPDFDocument; const AP1, AP3: TPDFCoord; AWidth: TPDFFloat;
  AStroke: Boolean);
begin
  inherited Create(ADocument);
  FP1 := AP1;
  FP3 := AP3;
  FWidth := AWidth;
  FStroke := AStroke;
end;

procedure TPDFCurveY.Write(const AStream: TStream);
begin
  if FStroke then
    SetWidth(FWidth, AStream);
  WriteString(ShortCurve(FP1, FP3, 'y'), AStream);
  Paint(False, FStroke, AStream);
end;

{ TPDFImage, TPDFLineStyle, TPDFColor }

constructor TPDFImage.Create(const ADocument: TPDFDocument; const ALeft, ABottom, AWidth, AHeight: TPDFFloat;
  ANumber: Integer);
begin
  inherited Create(ADocument);
  FNumber := ANumber;
  FPos := PDFCoord(ALeft, ABottom);
  FSize := PDFCoord(AWidth, AHeight);
end;

procedure TPDFImage.Write(const AStream: TStream);
begin
  { a picture is 1 x 1 at 0, 0: this makes it its size and puts it at its place }
  WriteString(TPDFPushGraphicsStack.Command +
    FloatStr(FSize.X) + ' 0 0 ' + FloatStr(FSize.Y) + ' ' + FloatStr(FPos.X) + ' ' + FloatStr(FPos.Y) + ' cm' + CRLF +
    '/I' + IntToStr(FNumber) + ' Do' + CRLF +
    TPDFPopGraphicsStack.Command, AStream);
end;

constructor TPDFLineStyle.Create(const ADocument: TPDFDocument; AStyle: TPDFPenStyle; APhase: Integer;
  ALineWidth: TPDFFloat);
begin
  inherited Create(ADocument);
  FStyle := AStyle;
  FPhase := APhase;
  FLineWidth := ALineWidth;
end;

procedure TPDFLineStyle.Write(const AStream: TStream);
var
  Dash, Gap, Dot, S: string;
begin
  Dash := FloatStr(5 * FLineWidth);
  Gap := ' ' + FloatStr(3 * FLineWidth) + ' ';
  Dot := FloatStr(0.8 * FLineWidth);
  case FStyle of
    ppsDash: S := Dash + ' ' + Dash;
    ppsDot: S := Dot + ' ' + FloatStr(4 * FLineWidth);
    ppsDashDot: S := Dash + Gap + Dot + TrimRight(Gap);
    ppsDashDotDot: S := Dash + Gap + Dot + Gap + Dot + TrimRight(Gap);
  else
    S := '';
  end;
  WriteString('[' + S + '] ' + IntToStr(FPhase) + ' d' + CRLF, AStream);
end;

constructor TPDFColor.Create(const ADocument: TPDFDocument; const AStroke: Boolean; AColor: TARGBColor);
begin
  inherited Create(ADocument);
  FStroke := AStroke;
  FColor := AColor;
end;

class function TPDFColor.Command(const AStroke: Boolean; const AColor: TARGBColor): string;
begin
  Result := FloatStr((AColor shr 16 and $FF) / 256) + ' ' + FloatStr((AColor shr 8 and $FF) / 256) + ' ' +
    FloatStr((AColor and $FF) / 256);
  if AStroke then
    Result := Result + ' RG'
  else
    Result := Result + ' rg';
end;

procedure TPDFColor.Write(const AStream: TStream);
var
  S: string;
begin
  S := Command(FStroke, FColor);
  if S = Document.CurrentColor then
    Exit;
  WriteString(S + CRLF, AStream);
  Document.CurrentColor := S;
end;

{ TPDFDictionary }

constructor TPDFDictionaryItem.Create(const ADocument: TPDFDocument; const AKey: string; const AValue: TPDFObject);
begin
  inherited Create(ADocument);
  FKey := TPDFName.Create(ADocument, AKey);
  FObj := AValue;
end;

destructor TPDFDictionaryItem.Destroy;
begin
  FKey.Free;
  FObj.Free;
  inherited Destroy;
end;

procedure TPDFDictionaryItem.Write(const AStream: TStream);
begin
  FKey.Write(AStream);
  WriteString(' ', AStream);
  FObj.Write(AStream);
  WriteString(CRLF, AStream);
end;

constructor TPDFDictionary.Create(const ADocument: TPDFDocument);
begin
  inherited Create(ADocument);
  FElements := TFPObjectList.Create;
end;

destructor TPDFDictionary.Destroy;
begin
  FElements.Free;
  inherited Destroy;
end;

function TPDFDictionary.GetE(AIndex: Integer): TPDFDictionaryItem;
begin
  Result := TPDFDictionaryItem(FElements[AIndex]);
end;

function TPDFDictionary.GetEC: Integer;
begin
  Result := FElements.Count;
end;

function TPDFDictionary.GetV(AIndex: Integer): TPDFObject;
begin
  Result := GetE(AIndex).Value;
end;

procedure TPDFDictionary.AddElement(const AKey: string; const AValue: TPDFObject);
begin
  FElements.Add(TPDFDictionaryItem.Create(Document, AKey, AValue));
end;

{ in place of the one that is there }
procedure TPDFDictionary.Put(const AKey: string; const AValue: TPDFObject);
var
  I: Integer;
begin
  I := IndexOfKey(AKey);
  if I < 0 then
    AddElement(AKey, AValue)
  else
  begin
    GetE(I).FObj.Free;
    GetE(I).FObj := AValue;
  end;
end;

procedure TPDFDictionary.AddName(const AKey, AName: string; const AMustEscape: Boolean);
begin
  AddElement(AKey, Document.CreateName(AName, AMustEscape));
end;

procedure TPDFDictionary.AddInteger(const AKey: string; AInteger: Integer);
begin
  AddElement(AKey, Document.CreateInteger(AInteger));
end;

procedure TPDFDictionary.AddReference(const AKey: string; AReference: Integer);
begin
  AddElement(AKey, Document.CreateReference(AReference));
end;

procedure TPDFDictionary.AddString(const AKey, AString: string);
begin
  if IsDocText(AString) then
    AddElement(AKey, Document.CreateString(AString))
  else
    AddElement(AKey, Document.CreateUTF16String(AString, -1));
end;

function TPDFDictionary.IndexOfKey(const AValue: string): Integer;
begin
  for Result := 0 to ElementCount - 1 do
    if GetE(Result).FKey.Name = AValue then
      Exit;
  Result := -1;
end;

function TPDFDictionary.LastElement: TPDFDictionaryItem;
begin
  Result := nil;
  if ElementCount > 0 then
    Result := GetE(ElementCount - 1);
end;

function TPDFDictionary.LastValue: TPDFObject;
begin
  Result := nil;
  if ElementCount > 0 then
    Result := GetV(ElementCount - 1);
end;

function TPDFDictionary.FindElement(const AKey: string): TPDFDictionaryItem;
var
  I: Integer;
begin
  Result := nil;
  I := IndexOfKey(AKey);
  if I >= 0 then
    Result := GetE(I);
end;

function TPDFDictionary.FindValue(const AKey: string): TPDFObject;
var
  I: Integer;
begin
  Result := nil;
  I := IndexOfKey(AKey);
  if I >= 0 then
    Result := GetV(I);
end;

function TPDFDictionary.ElementByName(const AKey: string): TPDFDictionaryItem;
begin
  Result := FindElement(AKey);
  if Result = nil then
    raise EPDF.CreateFmt(SNoElement, [AKey]);
end;

function TPDFDictionary.ValueByName(const AKey: string): TPDFObject;
begin
  Result := ElementByName(AKey).Value;
end;

procedure TPDFDictionary.Write(const AStream: TStream);
var
  I: Integer;
begin
  WriteString('<<' + CRLF, AStream);
  for I := 0 to ElementCount - 1 do
    GetE(I).Write(AStream);
  WriteString('>>', AStream);
end;

{ the file's object AObject, whose dictionary this is: with its data; -1: only the dictionary }
procedure TPDFDictionary.WriteDictionary(const AObject: Integer; const AStream: TStream);
begin
  if AObject >= 0 then
    Document.WriteData(Document.GlobalXRefs[AObject], AStream)
  else
    Write(AStream);
end;

{ TPDFXRef }

constructor TPDFXRef.Create(const ADocument: TPDFDocument);
begin
  inherited Create(ADocument);
  FDict := ADocument.CreateDictionary;
end;

destructor TPDFXRef.Destroy;
begin
  FDict.Free;
  FStream.Free;
  inherited Destroy;
end;

procedure TPDFXRef.Write(const AStream: TStream);
begin
  WriteString(FormatPDFInt(FOffset, 10) + ' 00000 n' + CRLF, AStream);
end;
