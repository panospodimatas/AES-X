{
  gxPascal: the BMPComn unit (Free Pascal's names, our own code): the headers of a Windows bitmap file, which
  FPReadBMP and FPWriteBMP share. In the file every number has its low byte first.
}
unit BMPComn;

{$MODE OBJFPC}{$H+}

interface

const
  BMmagic = 19778;   { 'BM' }

  { Compression }
  BI_RGB = 0;
  BI_RLE8 = 1;
  BI_RLE4 = 2;
  BI_BITFIELDS = 3;
  BI_JPEG = 4;
  BI_PNG = 5;

type
  TBitMapFileHeader = packed record
    bfType: Word;
    bfSize: LongInt;
    bfReserved: LongInt;
    bfOffset: LongInt;          { where the pixels are }
  end;
  PBitMapFileHeader = ^TBitMapFileHeader;

  TBitMapInfoHeader = packed record
    Size: LongInt;              { this header's: 40 }
    Width: LongInt;
    Height: LongInt;            { below 0: the top line comes first }
    Planes: Word;
    BitCount: Word;
    Compression: LongInt;
    SizeImage: LongInt;
    XPelsPerMeter: LongInt;
    YPelsPerMeter: LongInt;
    ClrUsed: LongInt;
    ClrImportant: LongInt;
  end;
  PBitMapInfoHeader = ^TBitMapInfoHeader;

  TColorRGB = packed record
    B, G, R: Byte;
  end;
  PColorRGB = ^TColorRGB;

  TColorRGBA = packed record
    case Boolean of
      False: (B, G, R, A: Byte);
      True: (RGB: TColorRGB);
  end;
  PColorRGBA = ^TColorRGBA;

  TColorMap = TColorRGBA;

{ every number with its bytes the other way round }
procedure SwapBMPFileHeader(var BFH: TBitMapFileHeader);
procedure SwapBMPInfoHeader(var BFI: TBitMapInfoHeader);
{ the file's order and this processor's }
procedure FileOrder(var BFH: TBitMapFileHeader); overload;
procedure FileOrder(var BFI: TBitMapInfoHeader); overload;

implementation

uses
  FPImgCmn;

procedure SwapBMPFileHeader(var BFH: TBitMapFileHeader);
begin
  BFH.bfType := FPImgCmn.Swap(BFH.bfType);
  BFH.bfSize := FPImgCmn.Swap(BFH.bfSize);
  BFH.bfReserved := FPImgCmn.Swap(BFH.bfReserved);
  BFH.bfOffset := FPImgCmn.Swap(BFH.bfOffset);
end;

procedure SwapBMPInfoHeader(var BFI: TBitMapInfoHeader);
begin
  BFI.Size := FPImgCmn.Swap(BFI.Size);
  BFI.Width := FPImgCmn.Swap(BFI.Width);
  BFI.Height := FPImgCmn.Swap(BFI.Height);
  BFI.Planes := FPImgCmn.Swap(BFI.Planes);
  BFI.BitCount := FPImgCmn.Swap(BFI.BitCount);
  BFI.Compression := FPImgCmn.Swap(BFI.Compression);
  BFI.SizeImage := FPImgCmn.Swap(BFI.SizeImage);
  BFI.XPelsPerMeter := FPImgCmn.Swap(BFI.XPelsPerMeter);
  BFI.YPelsPerMeter := FPImgCmn.Swap(BFI.YPelsPerMeter);
  BFI.ClrUsed := FPImgCmn.Swap(BFI.ClrUsed);
  BFI.ClrImportant := FPImgCmn.Swap(BFI.ClrImportant);
end;

function LowByteFirst: Boolean;
var
  W: Word;
begin
  W := 1;
  Result := PByte(@W)^ = 1;
end;

procedure FileOrder(var BFH: TBitMapFileHeader);
begin
  if not LowByteFirst then
    SwapBMPFileHeader(BFH);
end;

procedure FileOrder(var BFI: TBitMapInfoHeader);
begin
  if not LowByteFirst then
    SwapBMPInfoHeader(BFI);
end;

end.
