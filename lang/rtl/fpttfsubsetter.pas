{
  gxPascal: the fpTTFSubsetter unit (Free Pascal's names, our own code): a font file with only some of a TrueType font's
  glyphs, for a PDF.

  The new font has glyph 0, the wanted characters' glyphs in the old font's order, then the glyphs those are made of;
  each one once. It has the tables cmap, cvt, fpgm, glyf, head, hhea, hmtx, loca, maxp and prep, which is what a PDF
  asks for. The list of characters that Create was given gets the glyphs' new numbers, and character 0.
}
unit fpTTFSubsetter;

{$MODE OBJFPC}{$H+}

interface

uses
  Classes, SysUtils, contnrs, fpParseTTF, fpFontTextMapping;

type
  ETTFSubsetter = class(Exception);

  TArrayUInt32 = array of LongWord;

  TGIDList = class;
  TGIDListEnumerator = class;

  TFontSubsetter = class(TObject)
  private
    FPrefix: string;
    FFontInfo: TTFFileInfo;
    FGlyphIDList: TTextMappingList;
    FOwnList: Boolean;
    FStream: TFileStream;
    FGlyphIDs: TGIDList;
    FLocations: TArrayUInt32; { where each glyph is in glyf, and the end }
    procedure LoadLocations;
    function RawTable(const ATag: string): TMemoryStream;
    function RawGlyph(AGlyphID: Integer): TMemoryStream;
    procedure Parts(AGlyph: TMemoryStream; ARenumber: Boolean);
    procedure AddParts;
    function HeadTable: TMemoryStream;
    function HheaTable: TMemoryStream;
    function MaxpTable: TMemoryStream;
    function HmtxTable: TMemoryStream;
    function CmapTable: TMemoryStream;
    function GlyfTable(out ALoca: TMemoryStream): TMemoryStream;
  public
    { AFont: from a file. AGlyphIDList: the characters, their glyphs in AFont; it stays the caller's. }
    constructor Create(const AFont: TTFFileInfo; const AGlyphIDList: TTextMappingList);
    constructor Create(const AFont: TTFFileInfo);
    destructor Destroy; override;
    procedure SaveToFile(const AFileName: string);
    procedure SaveToStream(const AStream: TStream);
    { one more character, if the font has it }
    procedure Add(const ACodePoint: LongWord);
    property Prefix: string read FPrefix write FPrefix;
  end;

  TGIDItem = class(TObject)
  private
    FGID, FNewGID: Integer;
    FGlyphData: TMemoryStream;
    FIsCompoundGlyph: Boolean;
  public
    constructor Create;
    destructor Destroy; override;
    property IsCompoundGlyph: Boolean read FIsCompoundGlyph write FIsCompoundGlyph;
    property GID: Integer read FGID write FGID;
    property GlyphData: TMemoryStream read FGlyphData write FGlyphData; { the item's own }
    property NewGID: Integer read FNewGID write FNewGID;
  end;

  TGIDList = class(TObject)
  private
    FList: TFPObjectList;
    function GetCount: Integer;
    function GetItems(I: Integer): TGIDItem;
    procedure SetItems(I: Integer; const AValue: TGIDItem);
    function Find(AGID: Integer): TGIDItem;
  public
    constructor Create;
    destructor Destroy; override;
    function Add(const GID: Integer): Integer; overload;
    function Add(const AObject: TGIDItem): Integer; overload;
    procedure Clear;
    function Contains(const GID: Integer): Boolean;
    function GetEnumerator: TGIDListEnumerator;
    function GetNewGlyphID(const OriginalGID: Integer): Integer; { -1: not there }
    procedure Sort;
    property Count: Integer read GetCount;
    property Items[I: Integer]: TGIDItem read GetItems write SetItems; default;
  end;

  TGIDListEnumerator = class(TObject)
  private
    FIndex: Integer;
    FList: TGIDList;
  public
    constructor Create(AList: TGIDList);
    function GetCurrent: TGIDItem;
    function MoveNext: Boolean;
    property Current: TGIDItem read GetCurrent;
  end;

implementation

resourcestring
  SNoFontInfo = 'FontInfo was not assigned';
  SNoFontFile = 'Can''t find the actual TTF font file.';
  SNoTable = 'The font <%s> has no table "%s".';
  SShortFile = 'The font file <%s> is not complete.';

const
  { the new font's tables, in the order a font file has them }
  Tags: array[0..9] of string = ('cmap', 'cvt ', 'fpgm', 'glyf', 'head', 'hhea', 'hmtx', 'loca', 'maxp', 'prep');

procedure PutWord(S: TStream; V: LongInt);
begin
  S.WriteWord(NtoBE(Word(V and $FFFF)));
end;

procedure PutLong(S: TStream; V: LongWord);
begin
  S.WriteDWord(NtoBE(V));
end;

function GetWord(S: TStream): Word;
begin
  Result := BEtoN(S.ReadWord);
end;

{ zeros up to a multiple of four }
procedure Pad(S: TStream);
begin
  while S.Size mod 4 <> 0 do
    S.WriteByte(0);
end;

{ the sum of a stream's (padded) numbers of four bytes }
function Sum(S: TMemoryStream): LongWord;
var
  I: Integer;
begin
  Result := 0;
  S.Position := 0;
  for I := 1 to S.Size div 4 do
    Result := LongWord(Result + BEtoN(S.ReadDWord));
end;

{ the highest power of two up to N, as a power }
function Log2Of(N: Integer): Integer;
begin
  Result := 0;
  while N > 1 do
  begin
    N := N shr 1;
    Inc(Result);
  end;
end;

{ TFontSubsetter }

constructor TFontSubsetter.Create(const AFont: TTFFileInfo; const AGlyphIDList: TTextMappingList);
var
  I: Integer;
begin
  inherited Create;
  if AFont = nil then
    raise ETTFSubsetter.Create(SNoFontInfo);
  FFontInfo := AFont;
  FGlyphIDs := TGIDList.Create;
  FGlyphIDs.Add(0);
  FOwnList := AGlyphIDList = nil;
  if FOwnList then
    FGlyphIDList := TTextMappingList.Create
  else
    FGlyphIDList := AGlyphIDList;
  FGlyphIDList.Sort;
  for I := 0 to FGlyphIDList.Count - 1 do
    if not FGlyphIDs.Contains(FGlyphIDList[I].GlyphID) then
      FGlyphIDs.Add(FGlyphIDList[I].GlyphID);
  if FFontInfo.Filename = '' then
    raise ETTF.Create(SNoFontFile);
  FStream := TFileStream.Create(FFontInfo.Filename, fmOpenRead or fmShareDenyNone);
end;

constructor TFontSubsetter.Create(const AFont: TTFFileInfo);
begin
  Create(AFont, nil);
end;

destructor TFontSubsetter.Destroy;
begin
  FStream.Free;
  FGlyphIDs.Free;
  if FOwnList then
    FGlyphIDList.Free;
  inherited Destroy;
end;

procedure TFontSubsetter.Add(const ACodePoint: LongWord);
var
  G: Word;
begin
  if ACodePoint > $FFFF then
    Exit;
  G := FFontInfo.GetGlyphIndex(ACodePoint);
  if G = 0 then
    Exit;
  FGlyphIDList.Add(ACodePoint, G);
  if not FGlyphIDs.Contains(G) then
    FGlyphIDs.Add(G);
end;

{ a table as it is in the font; nil: the font has none }
function TFontSubsetter.RawTable(const ATag: string): TMemoryStream;
var
  E: TTableDirectoryEntry;
begin
  Result := nil;
  if not FFontInfo.GetTableDirEntry(ATag, E) then
    Exit;
  if E.offset + Int64(E.Length) > FStream.Size then
    raise ETTF.CreateFmt(SShortFile, [FFontInfo.Filename]);
  Result := TMemoryStream.Create;
  FStream.Position := E.offset;
  if E.Length > 0 then
    Result.CopyFrom(FStream, E.Length);
  Result.Position := 0;
end;

procedure TFontSubsetter.LoadLocations;
var
  T: TMemoryStream;
  I: Integer;
begin
  if FLocations <> nil then
    Exit;
  T := RawTable('loca');
  if T = nil then
    raise ETTF.CreateFmt(SNoTable, [FFontInfo.Filename, 'loca']);
  try
    if FFontInfo.Head.IndexToLocFormat = 0 then
    begin
      SetLength(FLocations, T.Size div 2);
      for I := 0 to High(FLocations) do
        FLocations[I] := GetWord(T) * 2;
    end
    else
    begin
      SetLength(FLocations, T.Size div 4);
      for I := 0 to High(FLocations) do
        FLocations[I] := BEtoN(T.ReadDWord);
    end;
  finally
    T.Free;
  end;
end;

{ a glyph's data: none for a blank one, or one the font does not have }
function TFontSubsetter.RawGlyph(AGlyphID: Integer): TMemoryStream;
var
  E: TTableDirectoryEntry;
  First, Last: LongWord;
begin
  Result := TMemoryStream.Create;
  if AGlyphID + 1 >= Length(FLocations) then
    Exit;
  First := FLocations[AGlyphID];
  Last := FLocations[AGlyphID + 1];
  if (Last <= First) or not FFontInfo.GetTableDirEntry('glyf', E) then
    Exit;
  if Last > E.Length then
  begin
    Result.Free;
    raise ETTF.CreateFmt(SShortFile, [FFontInfo.Filename]);
  end;
  FStream.Position := Int64(E.offset) + First;
  Result.CopyFrom(FStream, Last - First);
end;

{ A glyph made of others: put those on the list, if they are not there; or (ARenumber) write their new numbers. }
procedure TFontSubsetter.Parts(AGlyph: TMemoryStream; ARenumber: Boolean);
var
  Flags, G, More: Integer;
begin
  AGlyph.Position := SizeOf(TGlyphHeader);
  repeat
    Flags := GetWord(AGlyph);
    G := GetWord(AGlyph);
    if ARenumber then
    begin
      AGlyph.Position := AGlyph.Position - 2;
      PutWord(AGlyph, FGlyphIDs.GetNewGlyphID(G));
    end
    else if not FGlyphIDs.Contains(G) then
      FGlyphIDs.Add(G);
    { its place, one or two bytes each way; then its size: two by two, two or one }
    More := 2;
    if Flags and 1 <> 0 then
      More := 4;
    if Flags and $80 <> 0 then
      Inc(More, 8)
    else if Flags and $40 <> 0 then
      Inc(More, 4)
    else if Flags and 8 <> 0 then
      Inc(More, 2);
    AGlyph.Position := AGlyph.Position + More;
  until (Flags and $20 = 0) or (AGlyph.Position + 4 > AGlyph.Size);
end;

{ the glyphs' data; the list grows by the parts, which may have parts too }
procedure TFontSubsetter.AddParts;
var
  I: Integer;
begin
  LoadLocations;
  I := 0;
  while I < FGlyphIDs.Count do
  begin
    with FGlyphIDs[I] do
    begin
      NewGID := I;
      if GlyphData = nil then
      begin
        GlyphData := RawGlyph(GID);
        if GlyphData.Size > SizeOf(TGlyphHeader) + 4 then
        begin
          GlyphData.Position := 0;
          IsCompoundGlyph := SmallInt(GetWord(GlyphData)) < 0;
        end;
        if IsCompoundGlyph then
          Parts(GlyphData, False);
      end;
    end;
    Inc(I);
  end;
end;

function TFontSubsetter.HeadTable: TMemoryStream;
begin
  Result := RawTable('head');
  if Result = nil then
    raise ETTF.CreateFmt(SNoTable, [FFontInfo.Filename, 'head']);
  Result.Position := 8; { CheckSumAdjustment: SaveToStream's }
  PutLong(Result, 0);
  Result.Position := 50; { IndexToLocFormat: four bytes each }
  PutWord(Result, 1);
end;

function TFontSubsetter.HheaTable: TMemoryStream;
begin
  Result := RawTable('hhea');
  if Result = nil then
    raise ETTF.CreateFmt(SNoTable, [FFontInfo.Filename, 'hhea']);
  Result.Position := 34; { numberOfHMetrics }
  PutWord(Result, FGlyphIDs.Count);
end;

function TFontSubsetter.MaxpTable: TMemoryStream;
begin
  Result := RawTable('maxp');
  if Result = nil then
    raise ETTF.CreateFmt(SNoTable, [FFontInfo.Filename, 'maxp']);
  Result.Position := 4; { numGlyphs }
  PutWord(Result, FGlyphIDs.Count);
end;

function TFontSubsetter.HmtxTable: TMemoryStream;
var
  I, G: Integer;
  W: TLongHorMetricArray;
begin
  Result := TMemoryStream.Create;
  W := FFontInfo.Widths;
  for I := 0 to FGlyphIDs.Count - 1 do
  begin
    G := FGlyphIDs[I].GID;
    if G > High(W) then
      G := High(W);
    if G < 0 then
      PutLong(Result, 0)
    else
    begin
      PutWord(Result, W[G].AdvanceWidth);
      PutWord(Result, W[G].LSB);
    end;
  end;
end;

{ The characters' map: ranges of characters whose glyphs too follow each other, then the end's. }
function TFontSubsetter.CmapTable: TMemoryStream;
var
  First, Last, Delta: array of Integer;
  I, N, C, G, P: Integer;
begin
  N := 0;
  SetLength(First, FGlyphIDList.Count + 1);
  SetLength(Last, Length(First));
  SetLength(Delta, Length(First));
  for I := 0 to FGlyphIDList.Count - 1 do
  begin
    C := FGlyphIDList[I].CharID;
    G := FGlyphIDs.GetNewGlyphID(FGlyphIDList[I].GlyphID);
    if (G <= 0) or (C >= $FFFF) then
      Continue;
    if (N > 0) and (Last[N - 1] = C - 1) and (Delta[N - 1] = G - C) then
      Last[N - 1] := C
    else
    begin
      First[N] := C;
      Last[N] := C;
      Delta[N] := G - C;
      Inc(N);
    end;
  end;
  First[N] := $FFFF;
  Last[N] := $FFFF;
  Delta[N] := 1;
  Inc(N);

  Result := TMemoryStream.Create;
  PutWord(Result, 0);
  PutWord(Result, 1); { one map: Windows's Unicode one, at 12 }
  PutWord(Result, 3);
  PutWord(Result, 1);
  PutLong(Result, 12);
  PutWord(Result, 4); { its format }
  PutWord(Result, 16 + 8 * N);
  PutWord(Result, 0);
  PutWord(Result, 2 * N);
  P := Log2Of(N);
  PutWord(Result, 2 shl P);
  PutWord(Result, P);
  PutWord(Result, 2 * N - 2 shl P);
  for I := 0 to N - 1 do
    PutWord(Result, Last[I]);
  PutWord(Result, 0);
  for I := 0 to N - 1 do
    PutWord(Result, First[I]);
  for I := 0 to N - 1 do
    PutWord(Result, Delta[I]);
  for I := 0 to N - 1 do
    PutWord(Result, 0);
end;

function TFontSubsetter.GlyfTable(out ALoca: TMemoryStream): TMemoryStream;
var
  Item: TGIDItem;
begin
  Result := TMemoryStream.Create;
  ALoca := TMemoryStream.Create;
  for Item in FGlyphIDs do
  begin
    PutLong(ALoca, Result.Size);
    if Item.IsCompoundGlyph then
    begin
      Parts(Item.GlyphData, True);
      { (a second SaveToStream reads it anew) }
    end;
    Item.GlyphData.Position := 0;
    if Item.GlyphData.Size > 0 then
      Result.CopyFrom(Item.GlyphData, Item.GlyphData.Size);
    Pad(Result);
    Item.GlyphData.Free;
    Item.GlyphData := nil;
  end;
  PutLong(ALoca, Result.Size);
end;

procedure TFontSubsetter.SaveToFile(const AFileName: string);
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

procedure TFontSubsetter.SaveToStream(const AStream: TStream);
var
  Tables: array[0..High(Tags)] of TMemoryStream;
  Start: TMemoryStream; { the file's header and its list of tables }
  I, N, P: Integer;
  Size: LongWord;
  At: Int64;
  Whole, S: LongWord;
begin
  FGlyphIDs.Sort;
  AddParts;
  FGlyphIDList.Add(0, 0);
  FGlyphIDList.Sort;
  for I := 0 to High(Tables) do
    Tables[I] := nil;
  Start := TMemoryStream.Create;
  try
    { in Tags's order }
    Tables[0] := CmapTable;
    Tables[1] := RawTable('cvt ');
    Tables[2] := RawTable('fpgm');
    Tables[3] := GlyfTable(Tables[7]);
    Tables[4] := HeadTable;
    Tables[5] := HheaTable;
    Tables[6] := HmtxTable;
    Tables[8] := MaxpTable;
    Tables[9] := RawTable('prep');

    N := 0;
    for I := 0 to High(Tables) do
      if Tables[I] <> nil then
        Inc(N);
    P := Log2Of(N);
    PutLong(Start, $00010000);
    PutWord(Start, N);
    PutWord(Start, 16 shl P);
    PutWord(Start, P);
    PutWord(Start, 16 * N - 16 shl P);
    At := 12 + 16 * N;
    Whole := 0;
    for I := 0 to High(Tables) do
      if Tables[I] <> nil then
      begin
        Size := Tables[I].Size;
        Tables[I].Position := Size;
        Pad(Tables[I]);
        S := Sum(Tables[I]);
        Whole := LongWord(Whole + S);
        Start.WriteBuffer(Tags[I][1], 4);
        PutLong(Start, S);
        PutLong(Start, At);
        PutLong(Start, Size);
        Inc(At, Tables[I].Size);
      end;
    Whole := LongWord(Whole + Sum(Start));
    Tables[4].Position := 8;
    PutLong(Tables[4], LongWord($B1B0AFBA - Whole));

    AStream.CopyFrom(Start, 0);
    for I := 0 to High(Tables) do
      if (Tables[I] <> nil) and (Tables[I].Size > 0) then
        AStream.CopyFrom(Tables[I], 0);
  finally
    Start.Free;
    for I := 0 to High(Tables) do
      Tables[I].Free;
  end;
  for I := 0 to FGlyphIDList.Count - 1 do
    FGlyphIDList[I].NewGlyphID := FGlyphIDs.GetNewGlyphID(FGlyphIDList[I].GlyphID);
end;

{ TGIDItem }

constructor TGIDItem.Create;
begin
  inherited Create;
  FGID := -1;
  FNewGID := -1;
end;

destructor TGIDItem.Destroy;
begin
  FGlyphData.Free;
  inherited Destroy;
end;

{ TGIDList }

constructor TGIDList.Create;
begin
  inherited Create;
  FList := TFPObjectList.Create(True);
end;

destructor TGIDList.Destroy;
begin
  FList.Free;
  inherited Destroy;
end;

function TGIDList.GetCount: Integer;
begin
  Result := FList.Count;
end;

function TGIDList.GetItems(I: Integer): TGIDItem;
begin
  Result := TGIDItem(FList[I]);
end;

procedure TGIDList.SetItems(I: Integer; const AValue: TGIDItem);
begin
  FList[I] := AValue;
end;

function TGIDList.Find(AGID: Integer): TGIDItem;
var
  I: Integer;
begin
  for I := 0 to FList.Count - 1 do
  begin
    Result := TGIDItem(FList[I]);
    if Result.GID = AGID then
      Exit;
  end;
  Result := nil;
end;

function TGIDList.Add(const GID: Integer): Integer;
var
  Item: TGIDItem;
begin
  Item := TGIDItem.Create;
  Item.GID := GID;
  Result := Add(Item);
end;

function TGIDList.Add(const AObject: TGIDItem): Integer;
begin
  Result := FList.Add(AObject);
end;

procedure TGIDList.Clear;
begin
  FList.Clear;
end;

function TGIDList.Contains(const GID: Integer): Boolean;
begin
  Result := Find(GID) <> nil;
end;

function TGIDList.GetNewGlyphID(const OriginalGID: Integer): Integer;
var
  Item: TGIDItem;
begin
  Item := Find(OriginalGID);
  Result := -1;
  if Item <> nil then
    Result := Item.NewGID;
end;

function TGIDList.GetEnumerator: TGIDListEnumerator;
begin
  Result := TGIDListEnumerator.Create(Self);
end;

function ByGID(A, B: Pointer): Integer;
begin
  Result := TGIDItem(A).GID - TGIDItem(B).GID;
end;

procedure TGIDList.Sort;
begin
  FList.Sort(@ByGID);
end;

{ TGIDListEnumerator }

constructor TGIDListEnumerator.Create(AList: TGIDList);
begin
  inherited Create;
  FIndex := -1;
  FList := AList;
end;

function TGIDListEnumerator.GetCurrent: TGIDItem;
begin
  Result := FList[FIndex];
end;

function TGIDListEnumerator.MoveNext: Boolean;
begin
  Inc(FIndex);
  Result := FIndex < FList.Count;
end;

end.
