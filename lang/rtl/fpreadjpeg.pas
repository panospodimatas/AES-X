{
  gxPascal: the FPReadJPEG unit (Free Pascal's names, our own code): TFPReaderJPEG reads JPEG files, sequential and
  progressive, grey, colour and CMYK. The decoder is in GxJpeg.

  Performance: jpBestSpeed (the default) takes the quicker transform, jpBestQuality the exact one. Scale makes the
  picture smaller while it is read; MinWidth and MinHeight choose the scale. Smoothing is there for Free Pascal's
  programs and does nothing. A CMYK picture becomes RGB by its inks (Free Pascal's reader only approximates that).
}
unit FPReadJPEG;

{$MODE OBJFPC}{$H+}

interface

uses
  SysUtils, Classes, FPImage, GxJpeg;

type
  TJPEGScale = (jsFullSize, jsHalf, jsQuarter, jsEighth);
  TJPEGReadPerformance = (jpBestQuality, jpBestSpeed);

  TFPReaderJPEG = class(TFPCustomImageReader)
  private
    FSmoothing, FGrayscale, FProgressiveEncoding: Boolean;
    FMinHeight, FMinWidth: Integer;
    FScale: TJPEGScale;
    FPerformance: TJPEGReadPerformance;
  protected
    procedure InternalRead(Str: TStream; Img: TFPCustomImage); override;
    function InternalCheck(Str: TStream): Boolean; override;
    class function InternalSize(Str: TStream): TPoint; override;
  public
    constructor Create; override;
    property GrayScale: Boolean read FGrayscale;
    { it has more than one scan }
    property ProgressiveEncoding: Boolean read FProgressiveEncoding;
    property Smoothing: Boolean read FSmoothing write FSmoothing;
    property Performance: TJPEGReadPerformance read FPerformance write FPerformance;
    property Scale: TJPEGScale read FScale write FScale;
    property MinWidth: Integer read FMinWidth write FMinWidth;
    property MinHeight: Integer read FMinHeight write FMinHeight;
  end;

implementation

constructor TFPReaderJPEG.Create;
begin
  inherited Create;
  FPerformance := jpBestSpeed;
end;

{ what is left of Str }
function TheRest(Str: TStream): TMemoryStream;
var
  Buffer: array[0..8191] of Byte;
  N: Integer;
begin
  Result := TMemoryStream.Create;
  try
    repeat
      N := Str.Read(Buffer, SizeOf(Buffer));
      if N > 0 then
        Result.WriteBuffer(Buffer, N);
    until N <= 0;
  except
    Result.Free;
    raise;
  end;
end;

procedure TFPReaderJPEG.InternalRead(Str: TStream; Img: TFPCustomImage);
var
  Data: TMemoryStream;
  D: TGxJpegDecoder;
  Line, P: PByte;
  X, Y, N, M, K: Integer;
  C: TFPColor;
  Go: Boolean;
begin
  D := nil;
  Line := nil;
  Data := TheRest(Str);
  try
    if Data.Size = 0 then
      Exit;
    D := TGxJpegDecoder.Create(Data.Memory, Data.Size);
    D.ReadHeader;
    FGrayscale := D.Colors = gjGray;
    FProgressiveEncoding := D.MultipleScans;
    if (FMinWidth > 0) and (FMinHeight > 0) and ((D.Width > FMinWidth) or (D.Height > FMinHeight)) then
    begin
      N := Round(D.Width / FMinWidth - 0.5);
      M := Round(D.Height / FMinHeight - 0.5);
      if M < N then
        N := M;
      if N > 7 then
        FScale := jsEighth
      else if N > 3 then
        FScale := jsQuarter
      else if N > 1 then
        FScale := jsHalf
      else
        FScale := jsFullSize;
    end;
    Go := True;
    Progress(psStarting, 0, False, Rect(0, 0, 0, 0), '', Go);
    if not Go then
      Exit;
    D.Decode(1 shl Ord(FScale), FPerformance = jpBestSpeed);
    Img.SetSize(D.OutWidth, D.OutHeight);
    Line := GetMem(D.OutWidth * D.Count);
    C.Alpha := alphaOpaque;
    for Y := 0 to D.OutHeight - 1 do
    begin
      D.Line(Y, Line);
      P := Line;
      for X := 0 to D.OutWidth - 1 do
      begin
        case D.Count of
          1:
            begin
              C.Red := P[0] shl 8;
              C.Green := C.Red;
              C.Blue := C.Red;
            end;
          3:
            begin
              C.Red := P[0] shl 8;
              C.Green := P[1] shl 8;
              C.Blue := P[2] shl 8;
            end;
        else
          { what the inks leave of the white }
          K := P[3];
          C.Red := ((P[0] * K + 127) div 255) shl 8;
          C.Green := ((P[1] * K + 127) div 255) shl 8;
          C.Blue := ((P[2] * K + 127) div 255) shl 8;
        end;
        P := P + D.Count;
        Img.Colors[X, Y] := C;
      end;
    end;
    Progress(psEnding, 100, False, Rect(0, 0, 0, 0), '', Go);
  finally
    FreeMem(Line);
    D.Free;
    Data.Free;
  end;
end;

class function TFPReaderJPEG.InternalSize(Str: TStream): TPoint;
var
  Data: TMemoryStream;
  D: TGxJpegDecoder;
begin
  Result := Point(0, 0);
  D := nil;
  Data := TheRest(Str);
  try
    if Data.Size = 0 then
      Exit;
    D := TGxJpegDecoder.Create(Data.Memory, Data.Size);
    D.ReadHeader;
    Result := Point(D.Width, D.Height);
  finally
    D.Free;
    Data.Free;
  end;
end;

function TFPReaderJPEG.InternalCheck(Str: TStream): Boolean;
var
  Head: array[0..1] of Byte;
  P: Int64;
begin
  Result := False;
  if Str = nil then
    Exit;
  P := Str.Position;
  Result := (Str.Read(Head, 2) = 2) and (Head[0] = $FF) and (Head[1] = $D8);
  Str.Position := P;
end;

initialization
  ImageHandlers.RegisterImageReader('JPEG Graphics', 'jpg;jpeg', TFPReaderJPEG);
end.
