{
  gxPascal: the FPReadPNG unit (Free Pascal's names, our own code): TFPReaderPNG reads PNG files, every colour type and
  depth, interlaced or not. Written from the PNG specification (W3C) and what Free Pascal's reader gives.

  8 bits become 16 by repeating them ($80: $8080). An image with UsePalette gets a paletted file's palette and indexes;
  any other gets colours. Colour profiles, gamma and texts are skipped.
}
unit FPReadPNG;

{$MODE OBJFPC}{$H+}

interface

uses
  SysUtils, Classes, FPImage, FPImgCmn, PNGComn, ZStream;

type
  { CD: a pixel as the file has it, its first sample in the lowest bits }
  TSetPixelProc = procedure(X, Y: Integer; CD: TColorData) of object;
  TConvertColorProc = function(CD: TColorData): TFPColor of object;

  TFPReaderPNG = class(TFPCustomImageReader)
  private
    FHeader: THeaderChunk;
    ZData: TMemoryStream;
    Decompress: TDecompressionStream;
    FPltte: Boolean;
    FCountScanlines, FScanLineLength: EightLong;
    FCurrentPass: Byte;
    ByteWidth: Byte;
    FSwitchLine, FCurrentLine, FPreviousLine: PByte;
    FPalette: TFPPalette;
    FSetPixel: TSetPixelProc;
    FConvertColor: TConvertColorProc;
    function GetGrayScale: Boolean;
    function GetHeaderByte(AIndex: Integer): Byte;
    function GetIndexed: Boolean;
    function GetUseAlpha: Boolean;
    function GetWordSized: Boolean;
    procedure ReadChunk;
    procedure HandleData;
    procedure HandleUnknown;
    function ColorOf(CD: TColorData): TFPColor;
  protected
    Chunk: TChunk;
    UseTransparent, EndOfFile: Boolean;
    TransparentDataValue: TColorData;
    UsingBitGroup: Byte;     { the pixel within its byte, for less than 8 bits }
    DataIndex: LongWord;
    DataBytes: TColorData;
    function CurrentLine(X: LongWord): Byte;
    function PrevSample(X: LongWord): Byte;
    function PreviousLine(X: LongWord): Byte;
    function PrevLinePrevSample(X: LongWord): Byte;
    procedure HandleChunk; virtual;
    procedure HandlePalette; virtual;
    procedure HandleAlpha; virtual;
    function CalcX(RelX: Integer): Integer;
    function CalcY(RelY: Integer): Integer;
    function CalcColor: TColorData;
    procedure HandleScanLine(const Y: Integer; const ScanLine: PByteArray); virtual;
    procedure DoDecompress; virtual;
    function DoFilter(LineFilter: Byte; Index: LongWord; B: Byte): Byte; virtual;
    procedure SetPalettePixel(X, Y: Integer; CD: TColorData);
    procedure SetPalColPixel(X, Y: Integer; CD: TColorData);
    procedure SetColorPixel(X, Y: Integer; CD: TColorData);
    procedure SetColorTrPixel(X, Y: Integer; CD: TColorData);
    function DecideSetPixel: TSetPixelProc; virtual;
    procedure InternalRead(Str: TStream; Img: TFPCustomImage); override;
    function InternalCheck(Str: TStream): Boolean; override;
    class function InternalSize(Str: TStream): TPoint; override;
    property ConvertColor: TConvertColorProc read FConvertColor;
    property CurrentPass: Byte read FCurrentPass;
    property Pltte: Boolean read FPltte;
    property ThePalette: TFPPalette read FPalette;
    property Header: THeaderChunk read FHeader;
    property CountScanlines: EightLong read FCountScanlines;
    property ScanLineLength: EightLong read FScanLineLength;
  public
    constructor Create; override;
    destructor Destroy; override;
    { as TFPWriterPNG's }
    property GrayScale: Boolean read GetGrayScale;
    property WordSized: Boolean read GetWordSized;
    property Indexed: Boolean read GetIndexed;
    property UseAlpha: Boolean read GetUseAlpha;
    { the header's own values }
    property BitDepth: Byte index 0 read GetHeaderByte;
    property ColorType: Byte index 1 read GetHeaderByte;
    property Compression: Byte index 2 read GetHeaderByte;
    property Filter: Byte index 3 read GetHeaderByte;
    property Interlace: Byte index 4 read GetHeaderByte;
  end;

implementation

constructor TFPReaderPNG.Create;
begin
  inherited Create;
end;

destructor TFPReaderPNG.Destroy;
begin
  FreeMem(Chunk.Data);
  inherited Destroy;
end;

function TFPReaderPNG.GetHeaderByte(AIndex: Integer): Byte;
begin
  case AIndex of
    0: Result := FHeader.BitDepth;
    1: Result := FHeader.ColorType;
    2: Result := FHeader.Compression;
    3: Result := FHeader.Filter;
    4: Result := FHeader.Interlace;
  else
    Result := 0;
  end;
end;

function TFPReaderPNG.GetIndexed: Boolean;
begin
  Result := FHeader.ColorType = 3;
end;

function TFPReaderPNG.GetUseAlpha: Boolean;
begin
  Result := FHeader.ColorType in [4, 6];
end;

function TFPReaderPNG.GetWordSized: Boolean;
begin
  Result := FHeader.BitDepth = 16;
end;

function TFPReaderPNG.GetGrayScale: Boolean;
begin
  Result := FHeader.ColorType in [0, 4];
end;

{ chunks: length, type, data, CRC of type and data }

procedure TFPReaderPNG.ReadChunk;
const
  Piece = 1 shl 20;
var
  Head: array[0..7] of Byte;
  Stored: array[0..3] of Byte;
  Got, Want: LongWord;
  CRC: LongWord;
begin
  if TheStream.Read(Head, 8) <> 8 then
    raise PNGImageException.Create('Chunk length exceeds stream length');
  Chunk.ALength := PNGLong(@Head[0]);
  Move(Head[4], Chunk.ReadType, 4);
  Chunk.AType := FindChunkType(Chunk.ReadType);
  if Chunk.ALength > MaxChunkLength then
    raise PNGImageException.Create('Invalid chunklength');
  { (a piece at a time: a damaged length does not ask for 2 GB) }
  Got := 0;
  while Got < Chunk.ALength do
  begin
    Want := Chunk.ALength - Got;
    if Want > Piece then
      Want := Piece;
    if Got + Want > Chunk.ACapacity then
    begin
      Chunk.ACapacity := Got + Want;
      if (Chunk.ACapacity < Chunk.ALength) and (Got > 0) then
        Chunk.ACapacity := Chunk.ACapacity + Got;
      ReallocMem(Chunk.Data, Chunk.ACapacity);
    end;
    if TheStream.Read(PByte(Chunk.Data)[Got], Want) <> Integer(Want) then
      raise PNGImageException.Create('Chunk length exceeds stream length');
    Got := Got + Want;
  end;
  if TheStream.Read(Stored, 4) <> 4 then
    raise PNGImageException.Create('CRC check failed');
  CRC := CalculateCRC(All1Bits, Head[4], 4);
  if Chunk.ALength > 0 then
    CRC := CalculateCRC(CRC, Chunk.Data^, Chunk.ALength);
  if not CRC <> PNGLong(@Stored[0]) then
    raise PNGImageException.Create('CRC check failed');
end;

procedure TFPReaderPNG.HandleChunk;
begin
  case Chunk.AType of
    ctIHDR: raise PNGImageException.Create('Second IHDR chunk found');
    ctPLTE: HandlePalette;
    ctIDAT: HandleData;
    ctIEND: EndOfFile := True;
    cttRNS: HandleAlpha;
  else
    HandleUnknown;
  end;
end;

{ one whose name begins with a capital must be understood }
procedure TFPReaderPNG.HandleUnknown;
begin
  if Chunk.ReadType[0] in ['A'..'Z'] then
    raise PNGImageException.Create('Critical chunk ' + Chunk.ReadType[0] + Chunk.ReadType[1] + Chunk.ReadType[2]
      + Chunk.ReadType[3] + ' not recognized');
end;

procedure TFPReaderPNG.HandleData;
begin
  if Chunk.ALength > 0 then
    ZData.Write(Chunk.Data^, Chunk.ALength);
end;

procedure TFPReaderPNG.HandlePalette;
var
  I: Integer;
begin
  if FHeader.ColorType <> 3 then
    Exit;   { (a suggestion for screens with few colours) }
  if Chunk.ALength mod 3 <> 0 then
    raise PNGImageException.Create('Impossible length for PLTE-chunk');
  if TheImage.UsePalette then
    FPalette := TheImage.Palette
  else if FPalette = nil then
    FPalette := TFPPalette.Create(0);
  FPalette.Clear;
  for I := 0 to Integer(Chunk.ALength div 3) - 1 do
    FPalette.Add(FPColor(PByte(Chunk.Data)[I * 3] * $101, PByte(Chunk.Data)[I * 3 + 1] * $101, PByte(Chunk.Data)[I * 3 + 2] * $101));
end;

procedure TFPReaderPNG.HandleAlpha;

  function Sample(I: Integer): TColorData;
  begin
    if Chunk.ALength < LongWord(I + 1) * 2 then
      raise PNGImageException.Create('Impossible length for tRNS-chunk');
    Result := (TColorData(PByte(Chunk.Data)[I * 2]) shl 8) or PByte(Chunk.Data)[I * 2 + 1];
  end;

var
  I: Integer;
  C: TFPColor;
begin
  case FHeader.ColorType of
    3:
      begin
        if (FPalette = nil) or (Chunk.ALength > LongWord(FPalette.Count)) then
          raise PNGImageException.Create('To much alpha values for palette');
        for I := 0 to Integer(Chunk.ALength) - 1 do
        begin
          C := FPalette[I];
          C.Alpha := PByte(Chunk.Data)[I] * $101;
          FPalette[I] := C;
        end;
      end;
    0:
      begin
        TransparentDataValue := Sample(0);
        UseTransparent := True;
      end;
    2:
      begin
        TransparentDataValue := Sample(0) or (Sample(1) shl FHeader.BitDepth) or (Sample(2) shl (2 * FHeader.BitDepth));
        UseTransparent := True;
      end;
  end;
end;

{ pixels }

function TFPReaderPNG.ColorOf(CD: TColorData): TFPColor;
var
  S: array[0..3] of Word;
  I, N, Bits: Integer;
  V: Word;
begin
  Bits := FHeader.BitDepth;
  case FHeader.ColorType of
    0: N := 1;
    4: N := 2;
    2: N := 3;
  else
    N := 4;
  end;
  for I := 0 to N - 1 do
  begin
    case Bits of
      1: V := (CD and 1) * $FFFF;
      2: V := (CD and 3) * $5555;
      4: V := (CD and 15) * $1111;
      8: V := (CD and $FF) * $101;
    else
      V := CD and $FFFF;
    end;
    S[I] := V;
    CD := CD shr Bits;
  end;
  case N of
    1: Result := FPColor(S[0], S[0], S[0]);
    2: Result := FPColor(S[0], S[0], S[0], S[1]);
    3: Result := FPColor(S[0], S[1], S[2]);
  else
    Result := FPColor(S[0], S[1], S[2], S[3]);
  end;
end;

procedure TFPReaderPNG.SetPalettePixel(X, Y: Integer; CD: TColorData);
begin
  TheImage.Pixels[X, Y] := CD;
end;

procedure TFPReaderPNG.SetPalColPixel(X, Y: Integer; CD: TColorData);
begin
  TheImage.Colors[X, Y] := FPalette[CD];
end;

procedure TFPReaderPNG.SetColorPixel(X, Y: Integer; CD: TColorData);
begin
  TheImage.Colors[X, Y] := FConvertColor(CD);
end;

procedure TFPReaderPNG.SetColorTrPixel(X, Y: Integer; CD: TColorData);
var
  C: TFPColor;
begin
  C := FConvertColor(CD);
  if CD = TransparentDataValue then
    C.Alpha := alphaTransparent;
  TheImage.Colors[X, Y] := C;
end;

function TFPReaderPNG.DecideSetPixel: TSetPixelProc;
begin
  if FPltte and TheImage.UsePalette then
    Result := @SetPalettePixel
  else if FPltte then
    Result := @SetPalColPixel
  else if UseTransparent then
    Result := @SetColorTrPixel
  else
    Result := @SetColorPixel;
end;

{ the next pixel of the line }
function TFPReaderPNG.CalcColor: TColorData;
var
  I, Bits: Integer;
begin
  Bits := FHeader.BitDepth;
  if Bits < 8 then
  begin
    { the first pixel is in the byte's highest bits }
    Result := (FCurrentLine[DataIndex] shr (8 - Bits - UsingBitGroup * Bits)) and ((1 shl Bits) - 1);
    Inc(UsingBitGroup);
    if UsingBitGroup * Bits = 8 then
    begin
      UsingBitGroup := 0;
      Inc(DataIndex);
    end;
    Exit;
  end;
  Result := 0;
  if Bits = 8 then
    for I := ByteWidth - 1 downto 0 do
      Result := (Result shl 8) or FCurrentLine[DataIndex + LongWord(I)]
  else
    for I := ByteWidth div 2 - 1 downto 0 do
      Result := (Result shl 16) or (LongWord(FCurrentLine[DataIndex + LongWord(I * 2)]) shl 8)
        or FCurrentLine[DataIndex + LongWord(I * 2 + 1)];
  DataBytes := Result;
  DataIndex := DataIndex + ByteWidth;
end;

function TFPReaderPNG.CalcX(RelX: Integer): Integer;
begin
  Result := StartCol[FCurrentPass] + RelX * ColInc[FCurrentPass];
end;

function TFPReaderPNG.CalcY(RelY: Integer): Integer;
begin
  Result := StartRow[FCurrentPass] + RelY * RowInc[FCurrentPass];
end;

procedure TFPReaderPNG.HandleScanLine(const Y: Integer; const ScanLine: PByteArray);
var
  X: Integer;
begin
  UsingBitGroup := 0;
  DataIndex := 0;
  for X := 0 to Integer(FScanLineLength[FCurrentPass]) - 1 do
    FSetPixel(CalcX(X), Y, CalcColor);
end;

{ lines: a filter's number, then the bytes less what the filter expects }

function TFPReaderPNG.CurrentLine(X: LongWord): Byte;
begin
  Result := FCurrentLine[X];
end;

function TFPReaderPNG.PreviousLine(X: LongWord): Byte;
begin
  Result := FPreviousLine[X];
end;

function TFPReaderPNG.PrevSample(X: LongWord): Byte;
begin
  if X < ByteWidth then
    Result := 0
  else
    Result := FCurrentLine[X - ByteWidth];
end;

function TFPReaderPNG.PrevLinePrevSample(X: LongWord): Byte;
begin
  if X < ByteWidth then
    Result := 0
  else
    Result := FPreviousLine[X - ByteWidth];
end;

function TFPReaderPNG.DoFilter(LineFilter: Byte; Index: LongWord; B: Byte): Byte;
var
  Expected: Integer;
begin
  case LineFilter of
    1: Expected := PrevSample(Index);
    2: Expected := FPreviousLine[Index];
    3: Expected := (PrevSample(Index) + FPreviousLine[Index]) div 2;
    4: Expected := PaethPredictor(PrevSample(Index), FPreviousLine[Index], PrevLinePrevSample(Index));
  else
    Expected := 0;
  end;
  Result := (B + Expected) and $FF;
end;

procedure TFPReaderPNG.DoDecompress;
var
  Pass, First, Last, Line, Size, Samples, I: Integer;
  LineFilter: Byte;

  { how many of N pixels a pass has that begins at Start and goes on by Step }
  function Share(N, Start, Step: Integer): Integer;
  begin
    if N <= Start then
      Result := 0
    else
      Result := (N - Start + Step - 1) div Step;
  end;

begin
  FPltte := FHeader.ColorType = 3;
  if FPltte and (FPalette = nil) then
    raise PNGImageException.Create('No palette before the image data');
  FConvertColor := @ColorOf;
  FSetPixel := DecideSetPixel;
  case FHeader.ColorType of
    2: Samples := 3;
    4: Samples := 2;
    6: Samples := 4;
  else
    Samples := 1;
  end;
  ByteWidth := (Samples * FHeader.BitDepth + 7) div 8;
  First := 0;
  Last := 0;
  if FHeader.Interlace = 1 then
  begin
    First := 1;
    Last := 7;
  end;
  for Pass := First to Last do
  begin
    FCurrentPass := Pass;
    FScanLineLength[Pass] := Share(FHeader.Width, StartCol[Pass], ColInc[Pass]);
    FCountScanlines[Pass] := Share(FHeader.Height, StartRow[Pass], RowInc[Pass]);
    Size := (Int64(FScanLineLength[Pass]) * Samples * FHeader.BitDepth + 7) div 8;
    if Size = 0 then
      Continue;
    FPreviousLine := AllocMem(Size);
    FCurrentLine := AllocMem(Size);
    try
      for Line := 0 to Integer(FCountScanlines[Pass]) - 1 do
      begin
        FSwitchLine := FCurrentLine;
        FCurrentLine := FPreviousLine;
        FPreviousLine := FSwitchLine;
        LineFilter := 0;
        Decompress.Read(LineFilter, 1);
        Decompress.Read(FCurrentLine^, Size);
        if LineFilter <> 0 then
          for I := 0 to Size - 1 do
            FCurrentLine[I] := DoFilter(LineFilter, I, FCurrentLine[I]);
        HandleScanLine(CalcY(Line), PByteArray(FCurrentLine));
      end;
    finally
      FreeMem(FPreviousLine);
      FreeMem(FCurrentLine);
      FPreviousLine := nil;
      FCurrentLine := nil;
    end;
  end;
end;

{ InternalCheck has read the signature and the header }
procedure TFPReaderPNG.InternalRead(Str: TStream; Img: TFPCustomImage);
begin
  Img.SetSize(FHeader.Width, FHeader.Height);
  UseTransparent := False;
  EndOfFile := False;
  FPalette := nil;
  ZData := TMemoryStream.Create;
  try
    while not EndOfFile do
    begin
      ReadChunk;
      HandleChunk;
    end;
    ZData.Position := 0;
    Decompress := TDecompressionStream.Create(ZData);
    try
      DoDecompress;
    finally
      FreeAndNil(Decompress);
    end;
  finally
    FreeAndNil(ZData);
    if FPalette <> Img.Palette then
      FPalette.Free;
    FPalette := nil;
  end;
end;

function IsSignature(Str: TStream): Boolean;
var
  Head: array[0..7] of Byte;
begin
  Result := (Str.Read(Head, 8) = 8) and CompareMem(@Head, @Signature, 8);
end;

class function TFPReaderPNG.InternalSize(Str: TStream): TPoint;
var
  Head: array[0..15] of Byte;
begin
  Result.X := 0;
  Result.Y := 0;
  if IsSignature(Str) and (Str.Read(Head, 16) = 16) then
  begin
    Result.X := PNGLong(@Head[8]);
    Result.Y := PNGLong(@Head[12]);
  end;
end;

function TFPReaderPNG.InternalCheck(Str: TStream): Boolean;
begin
  Result := False;
  if (Str = nil) or not IsSignature(Str) then
    Exit;
  ReadChunk;
  if (Chunk.AType <> ctIHDR) or (Chunk.ALength < 13) then
    Exit;
  FHeader.Width := PNGLong(@PByte(Chunk.Data)[0]);
  FHeader.Height := PNGLong(@PByte(Chunk.Data)[4]);
  FHeader.BitDepth := PByte(Chunk.Data)[8];
  FHeader.ColorType := PByte(Chunk.Data)[9];
  FHeader.Compression := PByte(Chunk.Data)[10];
  FHeader.Filter := PByte(Chunk.Data)[11];
  FHeader.Interlace := PByte(Chunk.Data)[12];
  case FHeader.ColorType of
    0: Result := FHeader.BitDepth in [1, 2, 4, 8, 16];
    3: Result := FHeader.BitDepth in [1, 2, 4, 8];
    2, 4, 6: Result := FHeader.BitDepth in [8, 16];
  end;
  Result := Result and (FHeader.Width > 0) and (FHeader.Height > 0) and (FHeader.Width <= MaxInt)
    and (FHeader.Height <= MaxInt) and (FHeader.Compression = 0) and (FHeader.Filter = 0) and (FHeader.Interlace <= 1);
end;

initialization
  ImageHandlers.RegisterImageReader('Portable Network Graphics', 'png', TFPReaderPNG);
end.
