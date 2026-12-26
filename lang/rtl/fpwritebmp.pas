{
  gxPascal: the FPWriteBMP unit (Free Pascal's names, our own code): TFPWriterBMP writes Windows bitmaps of 1, 4, 8, 15,
  16, 24 (the default) and 32 bits a pixel. 1, 4 and 8 need an image with a palette that fits; 4 and 8 can be run-length
  encoded (RLECompress).
}
unit FPWriteBMP;

{$MODE OBJFPC}{$H+}

interface

uses
  SysUtils, Classes, FPImage, BMPComn;

type
  TFPWriterBMP = class(TFPCustomImageWriter)
  private
    FStart: Int64;
    FBpp: Byte;
    FRLECompress: Boolean;
    BFH: TBitMapFileHeader;
    BFI: TBitMapInfoHeader;
    FColors: array of TColorRGBA;    { the palette, or the masks }
    FXPelsPerMeter, FYPelsPerMeter: Integer;
    procedure SetBpp(const ABpp: Byte);
    procedure Runs(Stream: TStream; Line: PByte; Width: Integer; Last: Boolean);
  protected
    function SaveHeader(Stream: TStream; Img: TFPCustomImage): Boolean; virtual;
    procedure InternalWrite(Stream: TStream; Img: TFPCustomImage); override;
  public
    constructor Create; override;
    property BitsPerPixel: Byte read FBpp write SetBpp;
    property XPelsPerMeter: Integer read FXPelsPerMeter write FXPelsPerMeter;
    property YPelsPerMeter: Integer read FYPelsPerMeter write FYPelsPerMeter;
    property RLECompress: Boolean read FRLECompress write FRLECompress;
  end;

implementation

constructor TFPWriterBMP.Create;
begin
  inherited Create;
  FXPelsPerMeter := 100;
  FYPelsPerMeter := 100;
  FBpp := 24;
end;

procedure TFPWriterBMP.SetBpp(const ABpp: Byte);
begin
  if not (ABpp in [1, 4, 8, 15, 16, 24, 32]) then
    raise FPImageException.Create('Invalid color depth');
  FBpp := ABpp;
end;

function TFPWriterBMP.SaveHeader(Stream: TStream; Img: TFPCustomImage): Boolean;
var
  H: TBitMapFileHeader;
  I: TBitMapInfoHeader;
begin
  BFI.Size := SizeOf(BFI);
  BFI.Width := Img.Width;
  BFI.Height := Img.Height;
  BFI.Planes := 1;
  BFI.BitCount := FBpp;
  if FBpp = 15 then
    BFI.BitCount := 16;
  BFI.XPelsPerMeter := FXPelsPerMeter;
  BFI.YPelsPerMeter := FYPelsPerMeter;
  BFI.ClrImportant := 0;
  BFH.bfType := BMmagic;
  BFH.bfReserved := 0;
  BFH.bfOffset := SizeOf(BFH) + SizeOf(BFI) + Length(FColors) * 4;
  BFH.bfSize := BFH.bfOffset + BFI.SizeImage;
  H := BFH;
  I := BFI;
  FileOrder(H);
  FileOrder(I);
  FStart := Stream.Position;
  Stream.WriteBuffer(H, SizeOf(H));
  Stream.WriteBuffer(I, SizeOf(I));
  Result := True;
end;

{ Line, a byte for each pixel, as runs of one value (two in turn with 4 bits) and pieces as they are }
procedure TFPWriterBMP.Runs(Stream: TStream; Line: PByte; Width: Integer; Last: Boolean);
var
  Two: Integer;     { a run repeats what was so many pixels before }

  procedure Put(B: Integer);
  var
    V: Byte;
  begin
    V := B;
    Stream.WriteBuffer(V, 1);
  end;

  function RunAt(X: Integer): Integer;
  begin
    Result := Two;
    if X + Two > Width then
      Exit(Width - X);
    while (X + Result < Width) and (Result < 255) and (Line[X + Result] = Line[X + Result - Two]) do
      Inc(Result);
  end;

  { the byte with pixel X, in 4 bits the one after it too }
  function Pair(X, Stop: Integer): Integer;
  begin
    Result := Line[X];
    if Two = 2 then
    begin
      Result := Result shl 4;
      if X + 1 < Stop then
        Result := Result or Line[X + 1];
    end;
  end;

var
  X, N, From, Worth: Integer;
begin
  Two := 1;
  if FBpp = 4 then
    Two := 2;
  Worth := Two * 2 + 1;
  X := 0;
  while X < Width do
  begin
    N := RunAt(X);
    if N < Worth then
    begin
      { up to the next run that is worth it }
      From := X;
      while (X < Width) and (X - From < 254) and (RunAt(X) < Worth) do
        Inc(X);
      if X - From >= 3 then
      begin
        Put(0);
        Put(X - From);
        N := From;
        while N < X do
        begin
          Put(Pair(N, X));
          N := N + Two;
        end;
        if ((X - From + Two - 1) div Two) and 1 = 1 then
          Put(0);
        Continue;
      end;
      { one or two: too few for a piece }
      X := From;
      if N > 2 then
        N := 2;
    end;
    Put(N);
    Put(Pair(X, Width));
    X := X + N;
  end;
  Put(0);
  Put(Ord(Last));
end;

procedure TFPWriterBMP.InternalWrite(Stream: TStream; Img: TFPCustomImage);
var
  Line: PByte;
  X, Y, Size, V, Done, Step: Integer;
  C: TFPColor;
  After: Int64;
  Go: Boolean;

  procedure Mask(I: Integer; G, B: Byte);
  begin
    FColors[I].R := 0;
    FColors[I].A := 0;
    FColors[I].G := G;
    FColors[I].B := B;
  end;

begin
  Go := True;
  Progress(psStarting, 0, False, Rect(0, 0, 0, 0), '', Go);
  if not Go then
    Exit;
  if FRLECompress and not (FBpp in [4, 8]) then
    raise FPImageException.Create('Can''t use RLE compression with ' + IntToStr(FBpp) + ' bits per pixel');
  BFI.Compression := BI_RGB;
  if FRLECompress then
    if FBpp = 4 then
      BFI.Compression := BI_RLE4
    else
      BFI.Compression := BI_RLE8;
  BFI.ClrUsed := 0;
  SetLength(FColors, 0);
  if FBpp <= 8 then
  begin
    if not Img.UsePalette or (Img.Palette.Count > 1 shl FBpp) then
      raise FPImageException.Create('Image palette is too big or absent');
    SetLength(FColors, Img.Palette.Count);
    BFI.ClrUsed := Img.Palette.Count;
    for X := 0 to High(FColors) do
    begin
      C := Img.Palette[X];
      FColors[X].R := C.Red shr 8;
      FColors[X].G := C.Green shr 8;
      FColors[X].B := C.Blue shr 8;
      FColors[X].A := 0;
    end;
  end;
  if FBpp = 16 then
  begin
    { 5, 6 and 5 bits; without masks 16 bits mean 5 each }
    BFI.Compression := BI_BITFIELDS;
    SetLength(FColors, 3);
    Mask(0, $F8, 0);
    Mask(1, $07, $E0);
    Mask(2, 0, $1F);
  end;
  V := FBpp;
  if V = 15 then
    V := 16;
  if Int64(Img.Width) * V > MaxInt - 31 then
    raise FPImageException.Create('The image is too wide for a bitmap');
  Size := (Img.Width * V + 31) div 32 * 4;
  if Int64(Size) * Img.Height > MaxInt - 2000 then
    raise FPImageException.Create('The image is too large for a bitmap');
  BFI.SizeImage := Size * Img.Height;
  SaveHeader(Stream, Img);
  if Length(FColors) > 0 then
    Stream.WriteBuffer(FColors[0], Length(FColors) * 4);
  Step := Img.Height div 25;
  if Step = 0 then
    Step := MaxInt;
  Done := 0;
  Line := AllocMem(Size + Img.Width + 4);
  try
    for Y := Img.Height - 1 downto 0 do
    begin
      if FRLECompress then
      begin
        for X := 0 to Img.Width - 1 do
          Line[X] := Img.Pixels[X, Y];
        Runs(Stream, Line, Img.Width, Y = 0);
      end
      else
      begin
        FillChar(Line^, Size, 0);
        for X := 0 to Img.Width - 1 do
          case FBpp of
            1:
              if Img.Pixels[X, Y] <> 0 then
                Line[X div 8] := Line[X div 8] or ($80 shr (X and 7));
            4: Line[X div 2] := Line[X div 2] or ((Img.Pixels[X, Y] and 15) shl ((X and 1 xor 1) * 4));
            8: Line[X] := Img.Pixels[X, Y];
          else
            C := Img.Colors[X, Y];
            case FBpp of
              15, 16:
                begin
                  if FBpp = 15 then
                    V := (C.Blue shr 11) or ((C.Green shr 11) shl 5) or ((C.Red shr 11) shl 10)
                  else
                    V := (C.Blue shr 11) or ((C.Green shr 10) shl 5) or ((C.Red shr 11) shl 11);
                  Line[X * 2] := V and $FF;
                  Line[X * 2 + 1] := V shr 8;
                end;
              24:
                begin
                  Line[X * 3] := C.Blue shr 8;
                  Line[X * 3 + 1] := C.Green shr 8;
                  Line[X * 3 + 2] := C.Red shr 8;
                end;
            else
              Line[X * 4] := C.Blue shr 8;
              Line[X * 4 + 1] := C.Green shr 8;
              Line[X * 4 + 2] := C.Red shr 8;
              { as TFPReaderBMP reads it }
              Line[X * 4 + 3] := 255 - C.Alpha shr 8;
            end;
          end;
        Stream.WriteBuffer(Line^, Size);
      end;
      Inc(Done);
      if Done mod Step = 0 then
        Progress(psRunning, Int64(Done) * 100 div Img.Height, False, Rect(0, 0, 0, 0), '', Go);
      if not Go then
        Exit;
    end;
    if FRLECompress then
    begin
      { now the size is known }
      After := Stream.Position;
      BFI.SizeImage := After - FStart - BFH.bfOffset;
      Stream.Position := FStart;
      SaveHeader(Stream, Img);
      Stream.Position := After;
    end;
    Progress(psEnding, 100, False, Rect(0, 0, 0, 0), '', Go);
  finally
    FreeMem(Line);
    SetLength(FColors, 0);
  end;
end;

initialization
  ImageHandlers.RegisterImageWriter('BMP Format', 'bmp', TFPWriterBMP);
end.
