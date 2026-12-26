{
  gxPascal: the FPWriteJPEG unit (Free Pascal's names, our own code): TFPWriterJPEG writes JPEG files, in colour or
  grey, sequential or progressive. The encoder is in GxJpeg.
}
unit FPWriteJPEG;

{$MODE OBJFPC}{$H+}

interface

uses
  SysUtils, Classes, FPImage, GxJpeg;

type
  TFPJPEGCompressionQuality = 1..100;   { 75 is good, below 25 it shows }

  TFPWriterJPEG = class(TFPCustomImageWriter)
  private
    FGrayscale, FProgressiveEncoding: Boolean;
    FQuality: TFPJPEGCompressionQuality;
  protected
    procedure InternalWrite(Str: TStream; Img: TFPCustomImage); override;
  public
    constructor Create; override;
    property CompressionQuality: TFPJPEGCompressionQuality read FQuality write FQuality;
    property ProgressiveEncoding: Boolean read FProgressiveEncoding write FProgressiveEncoding;
    property GrayScale: Boolean read FGrayscale write FGrayscale;
  end;

implementation

constructor TFPWriterJPEG.Create;
begin
  inherited Create;
  FQuality := 75;
end;

procedure TFPWriterJPEG.InternalWrite(Str: TStream; Img: TFPCustomImage);
var
  E: TGxJpegEncoder;
  Line, P: PByte;
  X, Y, N: Integer;
  C: TFPColor;
  Go: Boolean;
begin
  Go := True;
  Progress(psStarting, 0, False, Rect(0, 0, 0, 0), '', Go);
  if not Go then
    Exit;
  N := 3;
  if FGrayscale then
    N := 1;
  Line := nil;
  E := TGxJpegEncoder.Create(Str, Img.Width, Img.Height, N, FQuality, FProgressiveEncoding);
  try
    Line := GetMem(Img.Width * N);
    for Y := 0 to Img.Height - 1 do
    begin
      P := Line;
      for X := 0 to Img.Width - 1 do
      begin
        C := Img.Colors[X, Y];
        if FGrayscale then
          P[0] := CalculateGray(C) shr 8
        else
        begin
          P[0] := C.Red shr 8;
          P[1] := C.Green shr 8;
          P[2] := C.Blue shr 8;
        end;
        P := P + N;
      end;
      E.PutLine(Line);
    end;
    E.Finish;
  finally
    FreeMem(Line);
    E.Free;
  end;
  Progress(psEnding, 100, False, Rect(0, 0, 0, 0), '', Go);
end;

initialization
  ImageHandlers.RegisterImageWriter('JPEG graphics', 'jpg;jpeg', TFPWriterJPEG);
end.
