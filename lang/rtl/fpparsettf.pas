{
  gxPascal: the fpParseTTF unit (Free Pascal's names, our own code): reads a TrueType (or OpenType) font file's tables:
  its names, its measures, its characters' glyphs and their widths.

  Of a font's tables the ones TTTFTableType names up to ttpost are read, a table that is shorter than its newest form
  (or cut off) with zeros for the rest. Characters come from the font's Windows Unicode map, or, where it has none,
  from its other Unicode map or its symbol map; a map's characters over $FFFF are not read.
}
unit fpParseTTF;

{$MODE OBJFPC}{$H+}

interface

uses
  Classes, SysUtils, fpTTFEncodings;

type
  ETTF = class(Exception);

  TTTFTableType = (ttUnknown, ttHead, tthhea, ttmaxp, tthmtx, ttcmap, ttname, ttOS2, ttpost,
    ttglyf, ttloca, ttcvt, ttprep, ttfpgm); { these last ones: a subset's }

  TSmallintArray = packed array of SmallInt;
  TWordArray = packed array of Word;

  TF16Dot16 = type LongInt; { 16 bits before the point, 16 after }

  { a version: Major.Minor, Minor in ten-thousandths }
  TFixedVersionRec = packed record
    case Integer of
      {$IFDEF ENDIAN_BIG}
      0: (Major, Minor: Word);
      {$ELSE}
      0: (Minor, Major: Word);
      {$ENDIF}
      1: (Version: LongWord);
  end;

  { The file's own tables, as they are in it but for the bytes' order. }
  TTableDirectory = packed record
    FontVersion: TFixedVersionRec;
    Numtables: Word;
    SearchRange: Word;
    EntrySelector: Word;
    RangeShift: Word;
  end;

  TTableDirectoryEntry = packed record
    Tag: array[1..4] of AnsiChar;
    checkSum: LongWord;
    offset: LongWord;
    Length: LongWord;
  end;
  TTableDirectoryEntries = array of TTableDirectoryEntry;

  TLongHorMetric = packed record
    AdvanceWidth: Word;
    LSB: SmallInt; { left side bearing }
  end;
  TLongHorMetricArray = packed array of TLongHorMetric;

  TPostScript = packed record
    Format: TFixedVersionRec;
    ItalicAngle: TF16Dot16;
    UnderlinePosition: SmallInt;
    underlineThickness: SmallInt;
    isFixedPitch: LongWord;
    minMemType42: LongWord;
    maxMemType42: LongWord;
    minMemType1: LongWord;
    maxMemType1: LongWord;
  end;

  TMaxP = packed record
    VersionNumber: TFixedVersionRec;
    numGlyphs: Word;
    maxPoints: Word;
    maxContours: Word;
    maxCompositePoints: Word;
    maxCompositeContours: Word;
    maxZones: Word;
    maxTwilightPoints: Word;
    maxStorage: Word;
    maxFunctionDefs: Word;
    maxInstructionDefs: Word;
    maxStackElements: Word;
    maxSizeOfInstructions: Word;
    maxComponentElements: Word;
    maxComponentDepth: Word;
  end;

  TOS2Data = packed record
    version: Word;
    xAvgCharWidth: SmallInt;
    usWeightClass: Word;
    usWidthClass: Word;
    fsType: SmallInt;
    ySubscriptXSize: SmallInt;
    ySubscriptYSize: SmallInt;
    ySubscriptXOffset: SmallInt;
    ySubscriptYOffset: SmallInt;
    ySuperscriptXSize: SmallInt;
    ySuperscriptYSize: SmallInt;
    ySuperscriptXOffset: SmallInt;
    ySuperscriptYOffset: SmallInt;
    yStrikeoutSize: SmallInt;
    yStrikeoutPosition: SmallInt;
    sFamilyClass: SmallInt;
    panose: array[0..9] of Byte;
    ulUnicodeRange1: LongWord;
    ulUnicodeRange2: LongWord;
    ulUnicodeRange3: LongWord;
    ulUnicodeRange4: LongWord;
    achVendID: array[0..3] of AnsiChar;
    fsSelection: Word;
    usFirstCharIndex: Word;
    usLastCharIndex: Word;
    sTypoAscender: SmallInt;
    sTypoDescender: SmallInt;
    sTypoLineGap: SmallInt;
    usWinAscent: Word;
    usWinDescent: Word;
    ulCodePageRange1: LongWord; { from version 1 }
    ulCodePageRange2: LongWord;
    sxHeight: SmallInt;         { from version 2 }
    sCapHeight: SmallInt;
    usDefaultChar: Word;
    usBreakChar: Word;
    usMaxContext: Word;
  end;

  THead = packed record
    FileVersion: TFixedVersionRec;
    FontRevision: TFixedVersionRec;
    CheckSumAdjustment: LongWord;
    MagicNumber: LongWord;
    Flags: Word;
    UnitsPerEm: Word;
    Created: Int64; { seconds since 1904 }
    Modified: Int64;
    BBox: packed array[0..3] of SmallInt;
    MacStyle: Word;
    LowestRecPPEM: Word;
    FontDirectionHint: SmallInt;
    IndexToLocFormat: SmallInt;
    glyphDataFormat: SmallInt;
  end;

  THHead = packed record
    TableVersion: TFixedVersionRec;
    Ascender: SmallInt;
    Descender: SmallInt;
    LineGap: SmallInt;
    AdvanceWidthMax: Word;
    MinLeftSideBearing: SmallInt;
    MinRightSideBearing: SmallInt;
    XMaxExtent: SmallInt;
    CaretSlopeRise: SmallInt;
    CaretSlopeRun: SmallInt;
    caretOffset: SmallInt;
    Reserved: array[0..3] of SmallInt;
    metricDataFormat: SmallInt;
    numberOfHMetrics: Word;
  end;

  TCmapHeader = packed record
    Version: Word;
    SubTableCount: Word;
  end;

  TCmapSubTableEntry = packed record
    PlatformID: Word;
    EncodingID: Word;
    Offset: LongWord;
  end;
  TCmapSubTables = array of TCmapSubTableEntry;

  TCmapFmt4 = packed record
    Format: Word;
    Length: Word;
    LanguageID: Word;
    SegmentCount2: Word;
    SearchRange: Word;
    EntrySelector: Word;
    RangeShift: Word;
  end;

  TUnicodeMapSegment = packed record
    StartCode: Word;
    EndCode: Word;
    IDDelta: SmallInt;
    IDRangeOffset: Word;
  end;
  TUnicodeMapSegmentArray = array of TUnicodeMapSegment;

  TNameRecord = packed record
    PlatformID: Word;
    EncodingID: Word;
    LanguageID: Word;
    NameID: Word;
    StringLength: Word;
    StringOffset: Word;
  end;

  TNameEntry = record
    Info: TNameRecord;
    Value: string;
  end;
  TNameEntries = array of TNameEntry;

  TGlyphHeader = packed record
    numberOfContours: SmallInt; { -1: made of other glyphs }
    xMin: Word;
    yMin: Word;
    xMax: Word;
    yMax: Word;
  end;

  TTFFileInfo = class(TObject)
  private
    FFilename: string;
    FTableDir: TTableDirectory;
    FTables: TTableDirectoryEntries;
    FTableEnd: Int64; { where the table being read ends; 0: not known }
    FMaxp: TMaxP;
    FCmapH: TCmapHeader;
    FSubtables: TCmapSubTables;
    FUnicodeMap: TCmapFmt4;
    FUnicodeMapSegments: TUnicodeMapSegmentArray;
    FHead: THead;
    FHHead: THHead;
    FOS2Data: TOS2Data;
    FPostScript: TPostScript;
    FWidths: TLongHorMetricArray;
    FOriginalSize: Cardinal;
    FMissingWidth: Integer;
    FNameEntries: TNameEntries;
    procedure ReadRecord(AStream: TStream; out Rec; Size: Integer; const Fields: string);
    procedure ReadVersion(var V: TFixedVersionRec);
    function FindUnicodeMap: Integer;
    function CharGlyph(ACode: Integer): Word;
    function GetMissingWidth: Integer;
  protected
    { a number of the file's, whose bytes come the highest first }
    function ReadInt16(AStream: TStream): SmallInt;
    function ReadUInt32(AStream: TStream): LongWord;
    function ReadUInt16(AStream: TStream): Word;
    { each reads its table, at the stream's position }
    procedure ParseHead(AStream: TStream); virtual;
    procedure ParseHhea(AStream: TStream); virtual;
    procedure ParseMaxp(AStream: TStream); virtual;
    procedure ParseHmtx(AStream: TStream); virtual;
    procedure ParseCmap(AStream: TStream); virtual;
    procedure ParseName(AStream: TStream); virtual;
    procedure ParseOS2(AStream: TStream); virtual;
    procedure ParsePost(AStream: TStream); virtual;
    procedure PrepareEncoding(const AEncoding: string);
    { a PDF font's Differences: the names CharNames has other than CharBase }
    function MakeDifferences: string; virtual;
    { font units in thousandths of the font's size }
    function ToNatural(AUnit: SmallInt): SmallInt;
  public
    Chars: TWordArray; { each character's glyph, 0 none }
    CharWidth: array[0..255] of SmallInt; { these four: after PrepareFontDefinition }
    CharNames: PTTFEncodingNames;
    CharCodes: PTTFEncodingValues;
    CharBase: PTTFEncodingNames;
    PostScriptName: string;
    FamilyName: string;
    HumanFriendlyName: string;
    destructor Destroy; override;
    function GetGlyphIndex(AValue: Word): Word;
    function GetTableDirEntry(const ATableName: string; var AEntry: TTableDirectoryEntry): Boolean;
    procedure LoadFromFile(const AFileName: string);
    procedure LoadFromStream(AStream: TStream); virtual;
    { a code page's 256 characters: their names and widths; Embed: ETTF if the font's maker does not allow it }
    procedure PrepareFontDefinition(const Encoding: string; Embed: Boolean);

    { a PDF font's flags }
    function Flags: Integer;
    function Bold: Boolean;
    function StemV: SmallInt;
    function Embeddable: Boolean;
    function Ascender: SmallInt;
    function Descender: SmallInt;
    function Leading: SmallInt;
    function CapHeight: SmallInt;
    { a glyph's width, in font units }
    function GetAdvanceWidth(AIndex: Word): Word;
    function ItalicAngle: Single;
    { the box around all glyphs, 'left bottom right top' in thousandths }
    function BBox: string;
    property MissingWidth: Integer read GetMissingWidth; { the space's }
    property OriginalSize: Cardinal read FOriginalSize;
    property Filename: string read FFilename;
    property Directory: TTableDirectory read FTableDir;
    property Tables: TTableDirectoryEntries read FTables;
    property Head: THead read FHead;
    property HHead: THHead read FHHead;
    property CmapH: TCmapHeader read FCmapH;
    property CmapSubtables: TCmapSubTables read FSubtables;
    property CmapUnicodeMap: TCmapFmt4 read FUnicodeMap;
    property CmapUnicodeMapSegments: TUnicodeMapSegmentArray read FUnicodeMapSegments;
    property Widths: TLongHorMetricArray read FWidths;
    property MaxP: TMaxP read FMaxp;
    property OS2Data: TOS2Data read FOS2Data;
    property PostScript: TPostScript read FPostScript;
    property NameEntries: TNameEntries read FNameEntries;
  end;

  TConvertResult = (trNoError, trNullSrc, trNullDest, trDestExhausted, trInvalidChar, trUnfinishedChar);
  TConvertOption = (toInvalidCharError, toInvalidCharToSymbol, toUnfinishedCharError, toUnfinishedCharToSymbol);
  TConvertOptions = set of TConvertOption;

{ the table of that name, any case }
function GetTableType(const AName: string): TTTFTableType;
{ AValue's UTF-16 units in hexadecimal, four digits each }
function StrToUTF16Hex(const AValue: UnicodeString; AIncludeBOM: Boolean = True): AnsiString;
procedure FillMem(Dest: Pointer; Size: LongInt; Data: Byte);

const
  TTFTableNames: array[TTTFTableType] of string = ('', 'head', 'hhea', 'maxp', 'hmtx', 'cmap', 'name', 'OS/2', 'post',
    'glyf', 'loca', 'cvt ', 'prep', 'fpgm');

  { a name's PlatformID }
  NamePlatFormIDAppleUnicode = 0;
  NamePlatFormIDMacIntosh = 1;
  NamePlatFormIDISO = 2;
  NamePlatFormIDMicrosoft = 3;

  { and its NameID }
  NameIDCopyRight = 0;
  NameIDFontFamily = 1;
  NameIDFontSubFamily = 2;
  NameIDFontIdentifier = 3;
  NameIDFullFontName = 4;
  NamdIDVersionString = 5;
  NameIDPostScriptName = 6;
  NameIDTradeMark = 7;

  NameMSEncodingUndefined = 0;
  NameMSEncodingUGL = 1;

implementation

uses
  Math;

resourcestring
  SNoEmbedding = 'Font licence does not allow embedding';
  SMapFormat = 'Unexpected unicode subtable format, expected 4, got %d';
  SNotAFont = 'Not a TrueType font file';

const
  USEnglish = 1033;

function GetTableType(const AName: string): TTTFTableType;
begin
  for Result := High(TTTFTableType) downto ttHead do
    if CompareText(AName, TTFTableNames[Result]) = 0 then
      Exit;
  Result := ttUnknown;
end;

function StrToUTF16Hex(const AValue: UnicodeString; AIncludeBOM: Boolean): AnsiString;
var
  B: TBytes;
  I: Integer;
begin
  Result := '';
  if AIncludeBOM then
    Result := 'FEFF';
  B := TEncoding.BigEndianUnicode.GetBytes(AValue);
  for I := 0 to High(B) do
    Result := Result + IntToHex(B[I], 2);
end;

procedure FillMem(Dest: Pointer; Size: LongInt; Data: Byte);
begin
  FillChar(Dest^, Size, Data);
end;

{ TTFFileInfo }

destructor TTFFileInfo.Destroy;
begin
  FNameEntries := nil;
  inherited Destroy;
end;

{ Reads Rec, zeros where the table has ended, and puts its numbers' bytes in the machine's order. Fields has a digit for
  each field, its size; '1': one byte, no order. }
procedure TTFFileInfo.ReadRecord(AStream: TStream; out Rec; Size: Integer; const Fields: string);
var
  P: PByte;
  Left: Int64;
  {$IFNDEF ENDIAN_BIG}
  I, N, K: Integer;
  B: Byte;
  {$ENDIF}
begin
  P := @Rec;
  FillChar(P^, Size, 0);
  Left := Size;
  if (FTableEnd > 0) and (FTableEnd - AStream.Position < Left) then
    Left := FTableEnd - AStream.Position;
  if Left > 0 then
    AStream.Read(P^, Left);
  {$IFNDEF ENDIAN_BIG}
  for I := 1 to Length(Fields) do
  begin
    N := Ord(Fields[I]) - Ord('0');
    for K := 0 to N div 2 - 1 do
    begin
      B := P[K];
      P[K] := P[N - 1 - K];
      P[N - 1 - K] := B;
    end;
    Inc(P, N);
  end;
  {$ENDIF}
end;

{ the part after the point, a fraction of 65536 in the file }
procedure TTFFileInfo.ReadVersion(var V: TFixedVersionRec);
begin
  V.Minor := Round(V.Minor / 65536 * 10000);
end;

function TTFFileInfo.ReadUInt16(AStream: TStream): Word;
begin
  AStream.ReadBuffer(Result, SizeOf(Result));
  Result := BEtoN(Result);
end;

function TTFFileInfo.ReadInt16(AStream: TStream): SmallInt;
begin
  Result := SmallInt(ReadUInt16(AStream));
end;

function TTFFileInfo.ReadUInt32(AStream: TStream): LongWord;
begin
  AStream.ReadBuffer(Result, SizeOf(Result));
  Result := BEtoN(Result);
end;

procedure TTFFileInfo.ParseHead(AStream: TStream);
begin
  ReadRecord(AStream, FHead, SizeOf(FHead), '44442288222222222');
  ReadVersion(FHead.FileVersion);
  ReadVersion(FHead.FontRevision);
end;

procedure TTFFileInfo.ParseHhea(AStream: TStream);
begin
  ReadRecord(AStream, FHHead, SizeOf(FHHead), '4' + StringOfChar('2', 16));
  ReadVersion(FHHead.TableVersion);
end;

procedure TTFFileInfo.ParseMaxp(AStream: TStream);
begin
  ReadRecord(AStream, FMaxp, SizeOf(FMaxp), '4' + StringOfChar('2', 14));
  ReadVersion(FMaxp.VersionNumber);
end;

procedure TTFFileInfo.ParseHmtx(AStream: TStream);
var
  N: Integer;
begin
  N := FHHead.numberOfHMetrics;
  SetLength(FWidths, N);
  if N > 0 then
    ReadRecord(AStream, FWidths[0], N * SizeOf(TLongHorMetric), StringOfChar('2', 2 * N));
end;

{ The map to take characters from; -1: none. }
function TTFFileInfo.FindUnicodeMap: Integer;
const
  { Windows's; Unicode's, up to $FFFF; Windows's symbols }
  Wanted: array[0..4, 0..1] of Word = ((3, 1), (0, 3), (0, 1), (0, 0), (3, 0));
var
  I: Integer;
begin
  for I := 0 to High(Wanted) do
    for Result := High(FSubtables) downto 0 do
      if (FSubtables[Result].PlatformID = Wanted[I, 0]) and (FSubtables[Result].EncodingID = Wanted[I, 1]) then
        Exit;
  Result := -1;
end;

procedure TTFFileInfo.ParseCmap(AStream: TStream);
var
  Start: Int64;
  I, C, G, At, Last, Segments: Integer;
  All: array of Word; { the map after its first two words }
begin
  Start := AStream.Position;
  FCmapH.Version := ReadUInt16(AStream);
  FCmapH.SubTableCount := ReadUInt16(AStream);
  SetLength(FSubtables, FCmapH.SubTableCount);
  for I := 0 to High(FSubtables) do
    ReadRecord(AStream, FSubtables[I], SizeOf(TCmapSubTableEntry), '224');
  I := FindUnicodeMap;
  if I < 0 then
    Exit;
  AStream.Position := Start + FSubtables[I].Offset;
  ReadRecord(AStream, FUnicodeMap, SizeOf(FUnicodeMap), '2222222');
  if FUnicodeMap.Format <> 4 then
    raise ETTF.CreateFmt(SMapFormat, [FUnicodeMap.Format]);
  Segments := FUnicodeMap.SegmentCount2 div 2;
  { some fonts' maps are longer than their Length, which has 16 bits: read what the table has }
  C := FUnicodeMap.Length;
  if FTableEnd > 0 then
    C := Min(FTableEnd - Start - FSubtables[I].Offset, 131072);
  C := Max((C - SizeOf(FUnicodeMap)) div 2, 4 * Segments + 1);
  SetLength(All, C);
  ReadRecord(AStream, All[0], C * 2, StringOfChar('2', C));

  { the segments' ends, a zero, their starts, deltas and offsets, then the glyph numbers the offsets lead to }
  SetLength(FUnicodeMapSegments, Segments);
  Last := -1;
  for I := 0 to Segments - 1 do
  begin
    FUnicodeMapSegments[I].EndCode := All[I];
    FUnicodeMapSegments[I].StartCode := All[Segments + 1 + I];
    FUnicodeMapSegments[I].IDDelta := SmallInt(All[2 * Segments + 1 + I]);
    FUnicodeMapSegments[I].IDRangeOffset := All[3 * Segments + 1 + I];
    Last := Max(Last, All[I]);
  end;
  Chars := nil;
  SetLength(Chars, Last + 1);
  for I := 0 to Segments - 1 do
    with FUnicodeMapSegments[I] do
      for C := StartCode to EndCode do
      begin
        if C = $FFFF then
          Break;
        G := C;
        if IDRangeOffset <> 0 then
        begin
          { counted from the offset's own place }
          At := 3 * Segments + 1 + I + IDRangeOffset div 2 + C - StartCode;
          G := 0;
          if (IDRangeOffset <> $FFFF) and (At < Length(All)) then
            G := All[At];
          if G = 0 then
            Continue;
        end;
        Chars[C] := (G + IDDelta) and $FFFF;
      end;
  { a symbol font's characters are at $F000 to $F0FF: also at 0 to $FF }
  if (Last >= $F0FF) and (FSubtables[FindUnicodeMap].PlatformID = 3) and (FSubtables[FindUnicodeMap].EncodingID = 0) then
    for I := 0 to $FF do
      if Chars[I] = 0 then
        Chars[I] := Chars[$F000 + I];
end;

procedure TTFFileInfo.ParseName(AStream: TStream);
var
  Start, Strings: Int64;
  I, Pass: Integer;
  B: TBytes;

  { the font's name number AID, if it has none yet: the first one, in English in the first pass }
  procedure Take(AID: Word; var AName: string; AnyLanguage: Boolean);
  begin
    with FNameEntries[I] do
      if (AName = '') and (Info.NameID = AID) then
        if (Pass = 1) or (Info.EncodingID = NameMSEncodingUGL) and (AnyLanguage or (Info.LanguageID = USEnglish)) then
          AName := Value;
  end;

begin
  Start := AStream.Position;
  ReadUInt16(AStream); { the table's format }
  FNameEntries := nil;
  SetLength(FNameEntries, ReadUInt16(AStream));
  Strings := Start + ReadUInt16(AStream);
  for I := 0 to High(FNameEntries) do
    ReadRecord(AStream, FNameEntries[I].Info, SizeOf(TNameRecord), '222222');
  for I := 0 to High(FNameEntries) do
    with FNameEntries[I] do
    begin
      AStream.Position := Strings + Info.StringOffset;
      B := nil;
      SetLength(B, Info.StringLength);
      if Length(B) > 0 then
        SetLength(B, AStream.Read(B[0], Length(B)));
      if Length(B) = 0 then
        Continue;
      if Info.PlatformID in [NamePlatFormIDAppleUnicode, NamePlatFormIDMicrosoft] then
        Value := TEncoding.BigEndianUnicode.GetString(B)
      else
        SetString(Value, PAnsiChar(@B[0]), Length(B));
    end;
  for Pass := 0 to 1 do
    for I := 0 to High(FNameEntries) do
    begin
      Take(NameIDPostScriptName, PostScriptName, True);
      Take(NameIDFontFamily, FamilyName, False);
      Take(NameIDFullFontName, HumanFriendlyName, False);
    end;
end;

procedure TTFFileInfo.ParseOS2(AStream: TStream);
begin
  ReadRecord(AStream, FOS2Data, SizeOf(FOS2Data), StringOfChar('2', 16) + '1111111111' + '4444' + '1111' + '22222222'
    + '44' + '22222');
  with FOS2Data do
  begin
    if version < 1 then
    begin
      ulCodePageRange1 := 0;
      ulCodePageRange2 := 0;
    end;
    if version < 2 then
    begin
      sxHeight := 0;
      sCapHeight := 0;
      usDefaultChar := 0;
      usBreakChar := 0;
      usMaxContext := 0;
    end;
  end;
end;

procedure TTFFileInfo.ParsePost(AStream: TStream);
begin
  ReadRecord(AStream, FPostScript, SizeOf(FPostScript), '442244444');
  ReadVersion(FPostScript.Format);
end;

procedure TTFFileInfo.LoadFromFile(const AFileName: string);
var
  F: TFileStream;
begin
  FFilename := AFileName;
  F := TFileStream.Create(AFileName, fmOpenRead or fmShareDenyNone);
  try
    LoadFromStream(F);
  finally
    F.Free;
  end;
end;

procedure TTFFileInfo.LoadFromStream(AStream: TStream);
var
  I: Integer;
  T: TTTFTableType;
begin
  FOriginalSize := AStream.Size;
  FTableEnd := 0;
  ReadRecord(AStream, FTableDir, SizeOf(FTableDir), '42222');
  { 1.0, 'OTTO' and Apple's 'true' }
  if (FTableDir.FontVersion.Version <> $00010000) and (FTableDir.FontVersion.Version <> $4F54544F)
    and (FTableDir.FontVersion.Version <> $74727565) then
    raise ETTF.Create(SNotAFont);
  ReadVersion(FTableDir.FontVersion);
  SetLength(FTables, FTableDir.Numtables);
  for I := 0 to High(FTables) do
    ReadRecord(AStream, FTables[I], SizeOf(TTableDirectoryEntry), '1111444');
  { in the types' order: hmtx needs what hhea says }
  try
    for T := ttHead to ttpost do
      for I := 0 to High(FTables) do
        if GetTableType(FTables[I].Tag) = T then
        begin
          AStream.Position := FTables[I].offset;
          FTableEnd := Int64(FTables[I].offset) + FTables[I].Length;
          case T of
            ttHead: ParseHead(AStream);
            tthhea: ParseHhea(AStream);
            ttmaxp: ParseMaxp(AStream);
            tthmtx: ParseHmtx(AStream);
            ttcmap: ParseCmap(AStream);
            ttname: ParseName(AStream);
            ttOS2: ParseOS2(AStream);
            ttpost: ParsePost(AStream);
          end;
        end;
  finally
    FTableEnd := 0;
  end;
end;

{ a character's glyph; 0 for one the map does not go to, or no character (-1) }
function TTFFileInfo.CharGlyph(ACode: Integer): Word;
begin
  Result := 0;
  if (ACode >= 0) and (ACode < Length(Chars)) then
    Result := Chars[ACode];
end;

function TTFFileInfo.GetGlyphIndex(AValue: Word): Word;
begin
  Result := CharGlyph(AValue);
end;

function TTFFileInfo.GetTableDirEntry(const ATableName: string; var AEntry: TTableDirectoryEntry): Boolean;
var
  I: Integer;
begin
  FillChar(AEntry, SizeOf(AEntry), 0);
  for I := 0 to High(FTables) do
    if FTables[I].Tag = ATableName then
    begin
      AEntry := FTables[I];
      Exit(True);
    end;
  Result := False;
end;

procedure TTFFileInfo.PrepareEncoding(const AEncoding: string);
var
  E: TTTFEncoding;
  Codes: PTTFEncodingValues;
begin
  E := GetEncoding(AEncoding);
  if E <> teUnknown then
    GetEncodingTables(E, CharNames, CharCodes);
  GetEncodingTables(E, CharBase, Codes);
end;

procedure TTFFileInfo.PrepareFontDefinition(const Encoding: string; Embed: Boolean);
var
  I: Integer;
  W: Word;
begin
  if Embed and not Embeddable then
    raise ETTF.Create(SNoEmbedding);
  PrepareEncoding(Encoding);
  if CharCodes = nil then
    Exit;
  FMissingWidth := GetAdvanceWidth(CharGlyph(CharCodes^[32]));
  for I := 0 to 255 do
  begin
    CharWidth[I] := FMissingWidth;
    if (CharCodes^[I] >= 0) and (CharCodes^[I] <= High(Chars)) and (CharNames^[I] <> '.notdef') then
    begin
      W := GetAdvanceWidth(CharGlyph(CharCodes^[I]));
      if W > 0 then
        CharWidth[I] := ToNatural(W);
    end;
  end;
end;

function TTFFileInfo.MakeDifferences: string;
var
  I, Last: Integer;
begin
  Result := '';
  if (CharNames = nil) or (CharBase = nil) or (CharNames = CharBase) then
    Exit;
  Last := 0;
  for I := 32 to 255 do
    if CharNames^[I] <> CharBase^[I] then
    begin
      if I <> Last + 1 then
        Result := Result + IntToStr(I) + ' ';
      Last := I;
      Result := Result + '/' + CharNames^[I] + ' ';
    end;
end;

function TTFFileInfo.ToNatural(AUnit: SmallInt): SmallInt;
begin
  Result := 0;
  if FHead.UnitsPerEm <> 0 then
    Result := Round(AUnit * 1000 / FHead.UnitsPerEm);
end;

function TTFFileInfo.GetMissingWidth: Integer;
begin
  if FMissingWidth = 0 then
    FMissingWidth := GetAdvanceWidth(CharGlyph(32));
  Result := FMissingWidth;
end;

function TTFFileInfo.Flags: Integer;
begin
  Result := 32; { not symbolic }
  if FPostScript.isFixedPitch <> 0 then
    Result := Result or 1;
  if FPostScript.ItalicAngle <> 0 then
    Result := Result or 64;
end;

function TTFFileInfo.Bold: Boolean;
begin
  Result := FOS2Data.fsSelection and 32 <> 0;
end;

function TTFFileInfo.StemV: SmallInt;
begin
  Result := 70;
  if Bold then
    Result := 120;
end;

{ not: a restricted licence, nor one for bitmaps only }
function TTFFileInfo.Embeddable: Boolean;
begin
  Result := (FOS2Data.fsType <> 2) and (FOS2Data.fsType and $200 = 0);
end;

function TTFFileInfo.Ascender: SmallInt;
begin
  Result := FOS2Data.sTypoAscender;
end;

function TTFFileInfo.Descender: SmallInt;
begin
  Result := FOS2Data.sTypoDescender;
end;

function TTFFileInfo.Leading: SmallInt;
begin
  Result := FOS2Data.sTypoLineGap;
end;

function TTFFileInfo.CapHeight: SmallInt;
begin
  Result := FOS2Data.sCapHeight;
  if FOS2Data.version < 2 then
    Result := Ascender;
end;

function TTFFileInfo.GetAdvanceWidth(AIndex: Word): Word;
begin
  Result := 0;
  if AIndex < Length(FWidths) then
    Result := FWidths[AIndex].AdvanceWidth
  else if FWidths <> nil then
    Result := FWidths[High(FWidths)].AdvanceWidth; { the rest are as wide as the last }
end;

function TTFFileInfo.ItalicAngle: Single;
begin
  Result := FPostScript.ItalicAngle / 65536;
end;

function TTFFileInfo.BBox: string;
var
  I: Integer;
begin
  Result := IntToStr(ToNatural(FHead.BBox[0]));
  for I := 1 to 3 do
    Result := Result + ' ' + IntToStr(ToNatural(FHead.BBox[I]));
end;

end.
