{
  gxPascal: the FPReadBMP unit (Free Pascal's names, our own code): TFPReaderBMP reads Windows bitmaps of 1, 4, 8, 16,
  24 and 32 bits a pixel, also run-length encoded, with colour masks, and with the top line first. One with a palette
  gives an image with UsePalette. As in Free Pascal, 32 bits have transparency in the fourth byte: 0 is opaque.
}
unit FPReadBMP;

{$MODE OBJFPC}{$H+}

interface

uses
  SysUtils, Classes, FPImage, BMPComn;

type
  TFPReaderBMP = class(TFPCustomImageReader)
  private
    FTopDown, FGo, FEnd: Boolean;
    FLines: Integer;             { lines a run-length encoded file skips }
    FColumn: Integer;            { and where it goes on after them; -1: it does not skip }
    FStart, FOffset: Int64;      { where the file is in the stream, and its pixels in the file }
    procedure Runs(Stream: TStream; Wide: Integer);
    procedure FreeBufs;
  protected
    ReadSize: Integer;           { a line's bytes }
    BFI: TBitMapInfoHeader;
    FPalette: PFPColor;
    LineBuf: PByte;
    RedMask, GreenMask, BlueMask: LongWord;
    RedShift, GreenShift, BlueShift: ShortInt;
    procedure SetupRead(nPalette, nRowBits: Integer; Stream: TStream); virtual;
    function CountBits(Value: Byte): ShortInt;
    function ShiftCount(Mask: LongWord): ShortInt;
    function ExpandColor(Value: LongWord): TFPColor;
    procedure ExpandRLE8ScanLine(Row: Integer; Stream: TStream);
    procedure ExpandRLE4ScanLine(Row: Integer; Stream: TStream);
    procedure ReadScanLine(Row: Integer; Stream: TStream); virtual;
    procedure WriteScanLine(Row: Integer; Img: TFPCustomImage); virtual;
    procedure InternalRead(Stream: TStream; Img: TFPCustomImage); override;
    function InternalCheck(Stream: TStream): Boolean; override;
    class function InternalSize(Stream: TStream): TPoint; override;
  public
    constructor Create; override;
    destructor Destroy; override;
    property XPelsPerMeter: Integer read BFI.XPelsPerMeter;
    property YPelsPerMeter: Integer read BFI.YPelsPerMeter;
  end;

implementation

function Color8(R, G, B: Byte; A: Word): TFPColor; inline;
begin
  Result.Red := R * $101;
  Result.Green := G * $101;
  Result.Blue := B * $101;
  Result.Alpha := A;
end;

function Long(P: PByte): LongWord; inline;
begin
  Result := P[0] or (LongWord(P[1]) shl 8) or (LongWord(P[2]) shl 16) or (LongWord(P[3]) shl 24);
end;

constructor TFPReaderBMP.Create;
begin
  inherited Create;
end;

destructor TFPReaderBMP.Destroy;
begin
  FreeBufs;
  inherited Destroy;
end;

procedure TFPReaderBMP.FreeBufs;
begin
  FreeMem(LineBuf);
  LineBuf := nil;
  FreeMem(FPalette);
  FPalette := nil;
end;

function TFPReaderBMP.CountBits(Value: Byte): ShortInt;
begin
  Result := 0;
  while Value <> 0 do
  begin
    Result := Result + (Value and 1);
    Value := Value shr 1;
  end;
end;

{ how far right a masked value goes to be a byte with its bits at the top; below 0: left }
function TFPReaderBMP.ShiftCount(Mask: LongWord): ShortInt;
begin
  Result := 0;
  if Mask = 0 then
    Exit;
  while Mask and 1 = 0 do
  begin
    Inc(Result);
    Mask := Mask shr 1;
  end;
  if Mask > $FF then
    { more than 8 bits: the top ones }
    while Mask > $FF do
    begin
      Inc(Result);
      Mask := Mask shr 1;
    end
  else
    Result := Result - (8 - CountBits(Mask));
end;

function TFPReaderBMP.ExpandColor(Value: LongWord): TFPColor;

  function Part(Mask: LongWord; Shift: Integer): Byte;
  begin
    if Shift < 0 then
      Result := ((Value and Mask) shl (-Shift)) and $FF
    else
      Result := ((Value and Mask) shr Shift) and $FF;
  end;

begin
  Result := Color8(Part(RedMask, RedShift), Part(GreenMask, GreenShift), Part(BlueMask, BlueShift), alphaOpaque);
end;

procedure TFPReaderBMP.SetupRead(nPalette, nRowBits: Integer; Stream: TStream);
var
  Four: array[0..3] of Byte;
  I, N: Integer;
begin
  if (BFI.Compression = BI_RGB) and (BFI.BitCount = 16) then
  begin
    { 5 bits each }
    RedMask := $7C00;
    GreenMask := $03E0;
    BlueMask := $001F;
    RedShift := 7;
    GreenShift := 2;
    BlueShift := -3;
  end
  else if BFI.Compression = BI_BITFIELDS then
  begin
    Stream.ReadBuffer(Four, 4);
    RedMask := Long(@Four);
    Stream.ReadBuffer(Four, 4);
    GreenMask := Long(@Four);
    Stream.ReadBuffer(Four, 4);
    BlueMask := Long(@Four);
    RedShift := ShiftCount(RedMask);
    GreenShift := ShiftCount(GreenMask);
    BlueShift := ShiftCount(BlueMask);
  end
  else if nPalette > 0 then
  begin
    N := nPalette;
    if BFI.ClrUsed > 0 then
      N := BFI.ClrUsed;
    FPalette := AllocMem(nPalette * SizeOf(TFPColor));
    for I := 0 to N - 1 do
    begin
      Stream.ReadBuffer(Four, 4);
      if I < nPalette then
        FPalette[I] := Color8(Four[2], Four[1], Four[0], (255 - Four[3]) * $101);
    end;
  end
  else if BFI.ClrUsed > 0 then
    Stream.Position := Stream.Position + Int64(BFI.ClrUsed) * 4;
  ReadSize := (nRowBits + 31) div 32 * 4;
  LineBuf := AllocMem(ReadSize + 4);
end;

procedure TFPReaderBMP.InternalRead(Stream: TStream; Img: TFPCustomImage);
var
  Row, I, Colors, Done, Step: Integer;
  Header: Int64;
begin
  FGo := True;
  Progress(psStarting, 0, False, Rect(0, 0, 0, 0), '', FGo);
  if not FGo then
    Exit;
  Header := Stream.Position;
  Stream.ReadBuffer(BFI, SizeOf(BFI));
  FileOrder(BFI);
  if BFI.Size < SizeOf(BFI) then
    raise FPImageException.Create('This kind of BMP header is not supported');
  { a newer, longer header has the same beginning; then come the masks, which are after a short one }
  if (BFI.Compression <> BI_BITFIELDS) or (BFI.Size < SizeOf(BFI) + 12) then
    Stream.Position := Header + BFI.Size;
  case BFI.Compression of
    BI_RGB: FGo := True;
    BI_RLE8: FGo := BFI.BitCount = 8;
    BI_RLE4: FGo := BFI.BitCount = 4;
    BI_BITFIELDS: FGo := BFI.BitCount in [16, 32];
  else
    FGo := False;
  end;
  if not FGo then
    raise FPImageException.Create('Bad BMP compression mode');
  if not (BFI.BitCount in [1, 4, 8, 16, 24, 32]) then
    raise FPImageException.Create('Bad BMP color depth');
  FTopDown := BFI.Height < 0;
  BFI.Height := Abs(BFI.Height);
  if FTopDown and (BFI.Compression in [BI_RLE8, BI_RLE4]) then
    raise FPImageException.Create('Top-down bitmaps cannot be compressed');
  if (BFI.Width <= 0) or (BFI.Height < 0) or (BFI.Width > MaxInt div 32) or (BFI.ClrUsed < 0) then
    raise FPImageException.Create('Bad BMP size');
  Img.SetSize(0, 0);
  Img.UsePalette := BFI.BitCount <= 8;
  Colors := 0;
  if BFI.BitCount <= 8 then
    Colors := 1 shl BFI.BitCount;
  try
    SetupRead(Colors, BFI.Width * BFI.BitCount, Stream);
    if Colors > 0 then
    begin
      if (BFI.ClrUsed > 0) and (BFI.ClrUsed < Colors) then
        Colors := BFI.ClrUsed;
      Img.Palette.Clear;
      Img.Palette.Count := Colors;
      for I := 0 to Colors - 1 do
        Img.Palette.Color[I] := FPalette[I];
    end;
    if Stream.Position < Header + BFI.Size then
      Stream.Position := Header + BFI.Size;
    if Stream.Position < FStart + FOffset then
      Stream.Position := FStart + FOffset;
    Img.SetSize(BFI.Width, BFI.Height);
    FEnd := False;
    FColumn := -1;
    FLines := 0;
    Step := BFI.Height div 25;
    if Step = 0 then
      Step := MaxInt;
    Done := 0;
    for I := 0 to BFI.Height - 1 do
    begin
      if FTopDown then
        Row := I
      else
        Row := BFI.Height - 1 - I;
      ReadScanLine(Row, Stream);
      WriteScanLine(Row, Img);
      Inc(Done);
      if Done mod Step = 0 then
        Progress(psRunning, Int64(Done) * 100 div BFI.Height, False, Rect(0, 0, 0, 0), '', FGo);
      if not FGo then
        Exit;
    end;
    Progress(psEnding, 100, False, Rect(0, 0, 0, 0), '', FGo);
  finally
    FreeBufs;
  end;
end;

{ a line of runs; Wide: how many pixels there are in a byte }
procedure TFPReaderBMP.Runs(Stream: TStream; Wide: Integer);
var
  Two: array[0..1] of Byte;
  X, I, Room: Integer;

  procedure Store(V: Byte);
  begin
    if Wide = 1 then
      LineBuf[X] := V
    else if X and 1 = 0 then
      LineBuf[X div 2] := V shl 4
    else
      LineBuf[X div 2] := LineBuf[X div 2] or V;
    Inc(X);
  end;

  { the I-th of the pixels in V }
  function Pick(V, I: Integer): Integer;
  begin
    if Wide = 1 then
      Result := V
    else if I and 1 = 0 then
      Result := V shr 4
    else
      Result := V and 15;
  end;

  procedure Check(N: Integer);
  begin
    if X + N > Room then
      raise FPImageException.CreateFmt('Bad BMP RLE chunk at column %d, file offset $%x', [X, Stream.Position]);
  end;

begin
  FillChar(LineBuf^, ReadSize, 0);
  Room := ReadSize * Wide;
  X := 0;
  if FEnd then
    Exit;
  if FLines > 0 then
  begin
    Dec(FLines);
    if FLines > 0 then
      Exit;
  end;
  if FColumn >= 0 then
  begin
    X := FColumn;
    FColumn := -1;
  end;
  repeat
    if Stream.Read(Two, 2) <> 2 then
    begin
      FEnd := True;
      Exit;
    end;
    if Two[0] > 0 then
    begin
      Check(Two[0]);
      for I := 0 to Two[0] - 1 do
        Store(Pick(Two[1], I));
    end
    else
      case Two[1] of
        0: Exit;
        1:
          begin
            FEnd := True;
            Exit;
          end;
        2:
          begin
            { so many to the right and so many lines on; what lies between stays 0 }
            Stream.ReadBuffer(Two, 2);
            X := X + Two[0];
            Check(0);
            if Two[1] > 0 then
            begin
              FColumn := X;
              FLines := Two[1];
              Exit;
            end;
          end;
      else
        { pixels as they are, up to an even number of bytes }
        Check(Two[1]);
        Room := Two[1];
        for I := 0 to Room - 1 do
        begin
          if (Wide = 1) or (I and 1 = 0) then
            Stream.ReadBuffer(Two[1], 1);
          Store(Pick(Two[1], I));
        end;
        if ((Room + Wide - 1) div Wide) and 1 = 1 then
          Stream.ReadBuffer(Two[1], 1);
        Room := ReadSize * Wide;
      end;
  until False;
end;

procedure TFPReaderBMP.ExpandRLE8ScanLine(Row: Integer; Stream: TStream);
begin
  Runs(Stream, 1);
end;

procedure TFPReaderBMP.ExpandRLE4ScanLine(Row: Integer; Stream: TStream);
begin
  Runs(Stream, 2);
end;

procedure TFPReaderBMP.ReadScanLine(Row: Integer; Stream: TStream);
var
  N: Integer;
begin
  if BFI.Compression = BI_RLE8 then
    ExpandRLE8ScanLine(Row, Stream)
  else if BFI.Compression = BI_RLE4 then
    ExpandRLE4ScanLine(Row, Stream)
  else
  begin
    N := Stream.Read(LineBuf^, ReadSize);
    if N < ReadSize then
      FillChar((LineBuf + N)^, ReadSize - N, 0);
  end;
end;

procedure TFPReaderBMP.WriteScanLine(Row: Integer; Img: TFPCustomImage);
var
  X: Integer;
  P: PByte;
begin
  P := LineBuf;
  for X := 0 to Img.Width - 1 do
    case BFI.BitCount of
      1: Img.Pixels[X, Row] := (P[X div 8] shr (7 - X and 7)) and 1;
      4: Img.Pixels[X, Row] := (P[X div 2] shr ((X and 1 xor 1) * 4)) and 15;
      8: Img.Pixels[X, Row] := P[X];
      16: Img.Colors[X, Row] := ExpandColor(P[X * 2] or (LongWord(P[X * 2 + 1]) shl 8));
      24: Img.Colors[X, Row] := Color8(P[X * 3 + 2], P[X * 3 + 1], P[X * 3], alphaOpaque);
    else
      if BFI.Compression = BI_BITFIELDS then
        Img.Colors[X, Row] := ExpandColor(Long(P + X * 4))
      else
        Img.Colors[X, Row] := Color8(P[X * 4 + 2], P[X * 4 + 1], P[X * 4], (255 - P[X * 4 + 3]) * $101);
    end;
end;

function TFPReaderBMP.InternalCheck(Stream: TStream): Boolean;
var
  BFH: TBitMapFileHeader;
begin
  Result := False;
  if Stream = nil then
    Exit;
  FStart := Stream.Position;
  FOffset := 0;
  if Stream.Read(BFH, SizeOf(BFH)) = SizeOf(BFH) then
  begin
    FileOrder(BFH);
    Result := BFH.bfType = BMmagic;
    FOffset := BFH.bfOffset;
  end;
end;

{ (Free Pascal's reader does not know the size) }
class function TFPReaderBMP.InternalSize(Stream: TStream): TPoint;
var
  BFH: TBitMapFileHeader;
  BFI: TBitMapInfoHeader;
begin
  Result := Point(0, 0);
  if (Stream.Read(BFH, SizeOf(BFH)) <> SizeOf(BFH)) or (Stream.Read(BFI, SizeOf(BFI)) <> SizeOf(BFI)) then
    Exit;
  FileOrder(BFH);
  FileOrder(BFI);
  if BFH.bfType = BMmagic then
    Result := Point(BFI.Width, Abs(BFI.Height));
end;

initialization
  ImageHandlers.RegisterImageReader('BMP Format', 'bmp', TFPReaderBMP);
end.
