{
  gxPascal: the FPWritePNG unit (Free Pascal's names, our own code): TFPWriterPNG writes PNG files.

  WordSized (the default): 16 bits a sample, else 8. GrayScale: grey by CalculateGray. Indexed: a palette, the image's
  own or one made of its colours, 256 at most. UseAlpha: a transparent colour of its own (tRNS) if that is enough, else
  an alpha channel.
}
unit FPWritePNG;

{$MODE OBJFPC}{$H+}

interface

uses
  SysUtils, Classes, FPImage, FPImgCmn, PNGComn, ZStream;

type
  TGetPixelFunc = function(X, Y: LongWord): TColorData of object;
  TColorFormatFunction = function(Color: TFPColor): TColorData of object;

  TFPWriterPNG = class(TFPCustomImageWriter)
  private
    FUsetRNS, FCompressedText, FWordSized, FIndexed, FUseAlpha, FGrayScale: Boolean;
    FByteWidth: Byte;
    FChunk: TChunk;
    CFmt: TColorFormat;
    FFmtColor: TColorFormatFunction;
    FTransparentColor: TFPColor;
    FTransparentColorOk: Boolean;
    FSwitchLine, FCurrentLine, FPreviousLine: PByte;
    FPalette: TFPPalette;
    OwnsPalette: Boolean;
    FHeader: THeaderChunk;
    FGetPixel: TGetPixelFunc;
    FDatalineLength: LongWord;
    ZData: TMemoryStream;
    Compressor: TCompressionStream;
    FCompressionLevel: TCompressionLevel;
    procedure WriteChunk;
    function GetColorPixel(X, Y: LongWord): TColorData;
    function GetPalettePixel(X, Y: LongWord): TColorData;
    function GetColPalPixel(X, Y: LongWord): TColorData;
    procedure MakePalette;
    function SamePixel(const C1, C2: TFPColor): Boolean;
    function AlphaNeeded: Integer;
    procedure GatherData;
  protected
    property Header: THeaderChunk read FHeader;
    procedure InternalWrite(Str: TStream; Img: TFPCustomImage); override;
    procedure WriteIHDR; virtual;
    procedure WritePLTE; virtual;
    procedure WritetRNS; virtual;
    procedure WriteIDAT; virtual;
    procedure WriteTexts; virtual;
    procedure WriteIEND; virtual;
    function CurrentLine(X: LongWord): Byte;
    function PrevSample(X: LongWord): Byte;
    function PreviousLine(X: LongWord): Byte;
    function PrevLinePrevSample(X: LongWord): Byte;
    function DoFilter(LineFilter: Byte; Index: LongWord; B: Byte): Byte; virtual;
    procedure SetChunkLength(AValue: LongWord);
    procedure SetChunkType(CT: TChunkTypes); overload;
    procedure SetChunkType(CT: TChunkCode); overload;
    function DecideGetPixel: TGetPixelFunc; virtual;
    procedure DetermineHeader(var AHeader: THeaderChunk); virtual;
    { which filter (0 to 4) a line gets: 0, none, unless a descendant knows better }
    function DetermineFilter(Current, Previous: PByteArray; LineLength: LongWord): Byte; virtual;
    procedure FillScanLine(Y: Integer; ScanLine: PByteArray); virtual;
    { a colour as its pixel's samples, the first one in the lowest bits }
    function ColorDataGrayB(Color: TFPColor): TColorData;
    function ColorDataColorB(Color: TFPColor): TColorData;
    function ColorDataGrayW(Color: TFPColor): TColorData;
    function ColorDataColorW(Color: TFPColor): TColorData;
    function ColorDataGrayAB(Color: TFPColor): TColorData;
    function ColorDataColorAB(Color: TFPColor): TColorData;
    function ColorDataGrayAW(Color: TFPColor): TColorData;
    function ColorDataColorAW(Color: TFPColor): TColorData;
    property ChunkDataBuffer: PByteArray read FChunk.Data;
    property UsetRNS: Boolean read FUsetRNS;
    property SingleTransparentColor: TFPColor read FTransparentColor;
    property SingleTransparentColorOk: Boolean read FTransparentColorOk;
    property ThePalette: TFPPalette read FPalette;
    property ColorFormat: TColorFormat read CFmt;
    property ColorFormatFunc: TColorFormatFunction read FFmtColor;
    property ByteWidth: Byte read FByteWidth;
    property DatalineLength: LongWord read FDatalineLength;
  public
    constructor Create; override;
    destructor Destroy; override;
    property GrayScale: Boolean read FGrayScale write FGrayScale;
    property Indexed: Boolean read FIndexed write FIndexed;
    property CompressedText: Boolean read FCompressedText write FCompressedText;
    property WordSized: Boolean read FWordSized write FWordSized;
    property UseAlpha: Boolean read FUseAlpha write FUseAlpha;
    property CompressionLevel: TCompressionLevel read FCompressionLevel write FCompressionLevel;
  end;

implementation

constructor TFPWriterPNG.Create;
begin
  inherited Create;
  FCompressedText := True;
  FWordSized := True;
  FCompressionLevel := clDefault;
end;

destructor TFPWriterPNG.Destroy;
begin
  if OwnsPalette then
    FPalette.Free;
  FreeMem(FChunk.Data);
  inherited Destroy;
end;

{ chunks }

procedure TFPWriterPNG.SetChunkLength(AValue: LongWord);
begin
  if AValue > FChunk.ACapacity then
  begin
    FreeMem(FChunk.Data);
    FChunk.Data := AllocMem(AValue);
    FChunk.ACapacity := AValue;
  end;
  FChunk.ALength := AValue;
end;

procedure TFPWriterPNG.SetChunkType(CT: TChunkTypes);
begin
  FChunk.AType := CT;
  FChunk.ReadType := ChunkTypes[CT];
end;

procedure TFPWriterPNG.SetChunkType(CT: TChunkCode);
begin
  FChunk.ReadType := CT;
  FChunk.AType := FindChunkType(CT);
end;

procedure TFPWriterPNG.WriteChunk;
var
  Head: array[0..7] of Byte;
  Tail: array[0..3] of Byte;
  CRC: LongWord;
begin
  SetPNGLong(@Head[0], FChunk.ALength);
  Move(FChunk.ReadType, Head[4], 4);
  CRC := CalculateCRC(All1Bits, Head[4], 4);
  TheStream.WriteBuffer(Head, 8);
  if FChunk.ALength > 0 then
  begin
    CRC := CalculateCRC(CRC, FChunk.Data^, FChunk.ALength);
    TheStream.WriteBuffer(FChunk.Data^, FChunk.ALength);
  end;
  SetPNGLong(@Tail[0], not CRC);
  TheStream.WriteBuffer(Tail, 4);
end;

{ what the file will be }

{ do they come out as one? (but for alpha) }
function TFPWriterPNG.SamePixel(const C1, C2: TFPColor): Boolean;
var
  Lost: Integer;
begin
  if FWordSized then
    Lost := 0
  else
    Lost := 8;
  if FGrayScale then
    Result := CalculateGray(C1) shr Lost = CalculateGray(C2) shr Lost
  else
    Result := (C1.Red shr Lost = C2.Red shr Lost) and (C1.Green shr Lost = C2.Green shr Lost)
      and (C1.Blue shr Lost = C2.Blue shr Lost);
end;

{ 1: every pixel is opaque. 2: one colour is transparent, and only that one. 3: alpha for each pixel }
function TFPWriterPNG.AlphaNeeded: Integer;
var
  Clear: Word;
  Count, I: Integer;

  function Item(I: Integer): TFPColor;
  begin
    if TheImage.UsePalette then
      Result := TheImage.Palette[I]
    else
      Result := TheImage.Colors[I mod TheImage.Width, I div TheImage.Width];
  end;

var
  C: TFPColor;
  Found: Boolean;
begin
  { up to where alpha comes out as 0 }
  if FWordSized then
    Clear := 0
  else
    Clear := $FF;
  if TheImage.UsePalette then
    Count := TheImage.Palette.Count
  else
    Count := TheImage.Width * TheImage.Height;
  FTransparentColorOk := False;
  FTransparentColor := FPColor(0, 0, 0, alphaOpaque);
  Found := False;
  for I := Count - 1 downto 0 do
  begin
    C := Item(I);
    if (C.Alpha > Clear) and (C.Alpha <> alphaOpaque) then
      Exit(3);
    if (C.Alpha <= Clear) and (not Found or (C.Alpha < FTransparentColor.Alpha)) then
    begin
      Found := True;
      FTransparentColor := C;
    end;
  end;
  if not Found then
    Exit(1);
  for I := 0 to Count - 1 do
  begin
    C := Item(I);
    if SamePixel(C, FTransparentColor) <> (C.Alpha <= Clear) then
      Exit(3);
  end;
  FTransparentColorOk := True;
  Result := 2;
end;

{ the image's own, or one of its colours }
procedure TFPWriterPNG.MakePalette;
var
  X, Y: Integer;
begin
  if OwnsPalette then
    FPalette.Free;
  FPalette := nil;
  OwnsPalette := not TheImage.UsePalette;
  if not OwnsPalette then
    FPalette := TheImage.Palette
  else
  begin
    FPalette := TFPPalette.Create(16);
    for X := 0 to TheImage.Width - 1 do
      for Y := 0 to TheImage.Height - 1 do
        if FPalette.Count <= 256 then
          FPalette.IndexOf(TheImage.Colors[X, Y]);
  end;
  if FPalette.Count > 256 then
    raise PNGImageException.Create('Too many colors to use indexed PNG color type');
end;

procedure TFPWriterPNG.DetermineHeader(var AHeader: THeaderChunk);
var
  Alpha: Integer;
begin
  AHeader.Width := TheImage.Width;
  AHeader.Height := TheImage.Height;
  AHeader.Compression := 0;
  AHeader.Filter := 0;
  AHeader.Interlace := 0;
  Alpha := 0;
  if FUseAlpha then
    Alpha := AlphaNeeded;
  if FIndexed then
  begin
    MakePalette;
    AHeader.ColorType := 3;
    AHeader.BitDepth := 8;
    FUsetRNS := Alpha > 1;
    FByteWidth := 1;
    Exit;
  end;
  FUsetRNS := Alpha = 2;
  AHeader.ColorType := Ord(not FGrayScale) * 2 + Ord(Alpha = 3) * 4;
  AHeader.BitDepth := 8 + Ord(FWordSized) * 8;
  case AHeader.ColorType + Ord(FWordSized) of
    0: begin FFmtColor := @ColorDataGrayB; FByteWidth := 1; CFmt := cfGray8; end;
    1: begin FFmtColor := @ColorDataGrayW; FByteWidth := 2; CFmt := cfGray16; end;
    2: begin FFmtColor := @ColorDataColorB; FByteWidth := 3; CFmt := cfBGR24; end;
    3: begin FFmtColor := @ColorDataColorW; FByteWidth := 6; CFmt := cfBGR48; end;
    4: begin FFmtColor := @ColorDataGrayAB; FByteWidth := 2; CFmt := cfGrayA16; end;
    5: begin FFmtColor := @ColorDataGrayAW; FByteWidth := 4; CFmt := cfGrayA32; end;
    6: begin FFmtColor := @ColorDataColorAB; FByteWidth := 4; CFmt := cfABGR32; end;
    7: begin FFmtColor := @ColorDataColorAW; FByteWidth := 8; CFmt := cfABGR64; end;
  end;
end;

procedure TFPWriterPNG.WriteIHDR;
var
  P: PByte;
begin
  TheStream.WriteBuffer(Signature, 8);
  FillChar(FHeader, SizeOf(FHeader), 0);
  DetermineHeader(FHeader);
  SetChunkLength(13);
  SetChunkType(ctIHDR);
  P := PByte(FChunk.Data);
  SetPNGLong(P, FHeader.Width);
  SetPNGLong(P + 4, FHeader.Height);
  P[8] := FHeader.BitDepth;
  P[9] := FHeader.ColorType;
  P[10] := FHeader.Compression;
  P[11] := FHeader.Filter;
  P[12] := FHeader.Interlace;
  WriteChunk;
end;

procedure TFPWriterPNG.WritePLTE;
var
  I: Integer;
  P: PByte;
begin
  SetChunkLength(FPalette.Count * 3);
  SetChunkType(ctPLTE);
  P := PByte(FChunk.Data);
  for I := 0 to FPalette.Count - 1 do
  begin
    P[I * 3] := FPalette[I].Red shr 8;
    P[I * 3 + 1] := FPalette[I].Green shr 8;
    P[I * 3 + 2] := FPalette[I].Blue shr 8;
  end;
  WriteChunk;
end;

procedure TFPWriterPNG.WritetRNS;
var
  P: PByte;
  I, N: Integer;

  procedure Sample(V: Word);
  begin
    if not FWordSized then
      V := V shr 8;
    P[N] := V shr 8;
    P[N + 1] := V and $FF;
    N := N + 2;
  end;

begin
  SetChunkType(cttRNS);
  N := 0;
  case FHeader.ColorType of
    0:
      begin
        SetChunkLength(2);
        P := PByte(FChunk.Data);
        Sample(CalculateGray(FTransparentColor));
      end;
    2:
      begin
        SetChunkLength(6);
        P := PByte(FChunk.Data);
        Sample(FTransparentColor.Red);
        Sample(FTransparentColor.Green);
        Sample(FTransparentColor.Blue);
      end;
    3:
      begin
        { up to the last one that is not opaque }
        N := FPalette.Count;
        while (N > 0) and (FPalette[N - 1].Alpha = alphaOpaque) do
          Dec(N);
        if N = 0 then
          Exit;
        SetChunkLength(N);
        P := PByte(FChunk.Data);
        for I := 0 to N - 1 do
          P[I] := FPalette[I].Alpha shr 8;
      end;
  else
    raise PNGImageException.Create('tRNS chunk forbidden for full alpha channels');
  end;
  WriteChunk;
end;

{ pixels }

function TFPWriterPNG.ColorDataGrayB(Color: TFPColor): TColorData;
begin
  Result := CalculateGray(Color) shr 8;
end;

function TFPWriterPNG.ColorDataGrayW(Color: TFPColor): TColorData;
begin
  Result := CalculateGray(Color);
end;

function TFPWriterPNG.ColorDataGrayAB(Color: TFPColor): TColorData;
begin
  Result := ColorDataGrayB(Color) or (Color.Alpha and $FF00);
end;

function TFPWriterPNG.ColorDataGrayAW(Color: TFPColor): TColorData;
begin
  Result := ColorDataGrayW(Color) or (TColorData(Color.Alpha) shl 16);
end;

function TFPWriterPNG.ColorDataColorB(Color: TFPColor): TColorData;
begin
  Result := (Color.Red shr 8) or (Color.Green and $FF00) or (TColorData(Color.Blue shr 8) shl 16);
end;

function TFPWriterPNG.ColorDataColorAB(Color: TFPColor): TColorData;
begin
  Result := ColorDataColorB(Color) or (TColorData(Color.Alpha shr 8) shl 24);
end;

function TFPWriterPNG.ColorDataColorW(Color: TFPColor): TColorData;
begin
  Result := Color.Red or (TColorData(Color.Green) shl 16) or (TColorData(Color.Blue) shl 32);
end;

function TFPWriterPNG.ColorDataColorAW(Color: TFPColor): TColorData;
begin
  Result := ColorDataColorW(Color) or (TColorData(Color.Alpha) shl 48);
end;

function TFPWriterPNG.GetColorPixel(X, Y: LongWord): TColorData;
begin
  Result := FFmtColor(TheImage.Colors[X, Y]);
end;

function TFPWriterPNG.GetPalettePixel(X, Y: LongWord): TColorData;
begin
  Result := TheImage.Pixels[X, Y];
end;

function TFPWriterPNG.GetColPalPixel(X, Y: LongWord): TColorData;
begin
  Result := FPalette.IndexOf(TheImage.Colors[X, Y]);
end;

function TFPWriterPNG.DecideGetPixel: TGetPixelFunc;
begin
  if FHeader.ColorType <> 3 then
    Result := @GetColorPixel
  else if TheImage.UsePalette then
    Result := @GetPalettePixel
  else
    Result := @GetColPalPixel;
end;

procedure TFPWriterPNG.FillScanLine(Y: Integer; ScanLine: PByteArray);
var
  X, I: Integer;
  CD: TColorData;
  P: PByte;
begin
  P := PByte(ScanLine);
  for X := 0 to TheImage.Width - 1 do
  begin
    CD := FGetPixel(X, Y);
    if FHeader.BitDepth = 16 then
      for I := 0 to FByteWidth div 2 - 1 do
      begin
        P[I * 2] := (CD shr 8) and $FF;
        P[I * 2 + 1] := CD and $FF;
        CD := CD shr 16;
      end
    else
      for I := 0 to FByteWidth - 1 do
      begin
        P[I] := CD and $FF;
        CD := CD shr 8;
      end;
    P := P + FByteWidth;
  end;
end;

{ lines }

function TFPWriterPNG.CurrentLine(X: LongWord): Byte;
begin
  Result := FCurrentLine[X];
end;

function TFPWriterPNG.PreviousLine(X: LongWord): Byte;
begin
  Result := FPreviousLine[X];
end;

function TFPWriterPNG.PrevSample(X: LongWord): Byte;
begin
  if X < FByteWidth then
    Result := 0
  else
    Result := FCurrentLine[X - FByteWidth];
end;

function TFPWriterPNG.PrevLinePrevSample(X: LongWord): Byte;
begin
  if X < FByteWidth then
    Result := 0
  else
    Result := FPreviousLine[X - FByteWidth];
end;

function TFPWriterPNG.DetermineFilter(Current, Previous: PByteArray; LineLength: LongWord): Byte;
begin
  Result := 0;
end;

function TFPWriterPNG.DoFilter(LineFilter: Byte; Index: LongWord; B: Byte): Byte;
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
  Result := (B - Expected) and $FF;
end;

procedure TFPWriterPNG.GatherData;
var
  Y, I: Integer;
  LineFilter: Byte;
  Filtered: PByte;
begin
  Filtered := AllocMem(FDatalineLength + 1);
  try
    for Y := 0 to TheImage.Height - 1 do
    begin
      FSwitchLine := FCurrentLine;
      FCurrentLine := FPreviousLine;
      FPreviousLine := FSwitchLine;
      FillScanLine(Y, PByteArray(FCurrentLine));
      LineFilter := DetermineFilter(PByteArray(FCurrentLine), PByteArray(FPreviousLine), FDatalineLength);
      Compressor.WriteBuffer(LineFilter, 1);
      if LineFilter = 0 then
        Compressor.WriteBuffer(FCurrentLine^, FDatalineLength)
      else
      begin
        { (not in place: the filters look at the bytes as they were) }
        for I := 0 to Integer(FDatalineLength) - 1 do
          Filtered[I] := DoFilter(LineFilter, I, FCurrentLine[I]);
        Compressor.WriteBuffer(Filtered^, FDatalineLength);
      end;
    end;
  finally
    FreeMem(Filtered);
  end;
end;

procedure TFPWriterPNG.WriteIDAT;
begin
  FDatalineLength := TheImage.Width * FByteWidth;
  FPreviousLine := nil;
  FCurrentLine := nil;
  Compressor := nil;
  ZData := TMemoryStream.Create;
  try
    FPreviousLine := AllocMem(FDatalineLength + 1);
    FCurrentLine := AllocMem(FDatalineLength + 1);
    Compressor := TCompressionStream.Create(FCompressionLevel, ZData);
    FGetPixel := DecideGetPixel;
    GatherData;
    FreeAndNil(Compressor);   { (writes the rest) }
    SetChunkLength(ZData.Size);
    SetChunkType(ctIDAT);
    Move(ZData.Memory^, FChunk.Data^, ZData.Size);
    WriteChunk;
  finally
    FreeAndNil(Compressor);
    FreeAndNil(ZData);
    FreeMem(FPreviousLine);
    FreeMem(FCurrentLine);
    FPreviousLine := nil;
    FCurrentLine := nil;
  end;
end;

procedure TFPWriterPNG.WriteTexts;
begin
end;

procedure TFPWriterPNG.WriteIEND;
begin
  SetChunkLength(0);
  SetChunkType(ctIEND);
  WriteChunk;
end;

procedure TFPWriterPNG.InternalWrite(Str: TStream; Img: TFPCustomImage);
begin
  WriteIHDR;
  if FHeader.ColorType = 3 then
    WritePLTE;
  if FUsetRNS then
    WritetRNS;
  WriteIDAT;
  WriteTexts;
  WriteIEND;
end;

initialization
  ImageHandlers.RegisterImageWriter('Portable Network Graphics', 'png', TFPWriterPNG);
end.
