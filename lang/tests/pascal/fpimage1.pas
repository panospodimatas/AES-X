program fpimage1;
{$IFDEF FPC}{$MODE OBJFPC}{$H+}{$ENDIF}
{ FPImage: colours, palettes, images in memory, compact ones, and what reads and writes them }
uses SysUtils, Classes, FPImage;
type
  TMyReader = class(TFPCustomImageReader)
  protected
    procedure InternalRead(Str: TStream; Img: TFPCustomImage); override;
    function InternalCheck(Str: TStream): Boolean; override;
  end;
  TMyWriter = class(TFPCustomImageWriter)
  protected
    procedure InternalWrite(Str: TStream; Img: TFPCustomImage); override;
  end;
  TWatch = class
    procedure Tell(Sender: TObject; Stage: TFPImgProgressStage; PercentDone: Byte; RedrawNow: Boolean;
      const R: TRect; const Msg: AnsiString; var Continue: Boolean);
  end;

procedure TWatch.Tell(Sender: TObject; Stage: TFPImgProgressStage; PercentDone: Byte; RedrawNow: Boolean;
  const R: TRect; const Msg: AnsiString; var Continue: Boolean);
begin
  WriteLn('  ', Sender.ClassName, ' ', Ord(Stage), ' ', PercentDone, ' ', RedrawNow, ' ', R.Right, ' ', Msg);
  Continue := False;
end;

function TMyReader.InternalCheck(Str: TStream): Boolean;
var B: Byte;
begin
  Result := (Str.Read(B, 1) = 1) and (B = 77);
end;
procedure TMyReader.InternalRead(Str: TStream; Img: TFPCustomImage);
var B: Byte; C: Boolean; X, Y: Integer; P: TFPColor;
begin
  Str.Read(B, 1);
  if B = 0 then raise Exception.Create('no size');
  Img.SetSize(B, B);
  C := True;
  Progress(psStarting, 5, True, Rect(1, 2, 3, 4), 'go', C);
  WriteLn('  continue ', C, ' ', TheStream = Str, ' ', TheImage = Img);
  for Y := 0 to B - 1 do for X := 0 to B - 1 do begin Str.Read(P, SizeOf(P)); Img[X, Y] := P; end;
end;
procedure TMyWriter.InternalWrite(Str: TStream; Img: TFPCustomImage);
var B: Byte; X, Y: Integer; P: TFPColor;
begin
  B := 77; Str.Write(B, 1);
  B := Img.Width; Str.Write(B, 1);
  for Y := 0 to B - 1 do for X := 0 to B - 1 do begin P := Img[X, Y]; Str.Write(P, SizeOf(P)); end;
end;

function T(const C: TFPColor): string;
begin
  Result := IntToHex(C.Red, 4) + '.' + IntToHex(C.Green, 4) + '.' + IntToHex(C.Blue, 4) + '.' + IntToHex(C.Alpha, 4);
end;
procedure Try_(const S: string; N: Integer; I: TFPCustomImage);
var C: TFPColor;
begin
  try
    case N of
      0: C := I[-1, 0];
      1: C := I[0, I.Height];
      2: I.Pixels[0, 0] := 99;
      3: I.LoadFromFile('nothere.my');
      4: I.LoadFromFile('nothere.zzz');
      5: ImageHandlers.RegisterImageReader('MY', 'x', TMyReader);
      6: ImageHandlers.RegisterImageHandlers('my', 'x', nil, nil);
      7: HtmlToFPColor('nocolour');
      8: C := I.Palette[1000];
      9: I.ExtraValue[2] := 'x';
      10: ImageHandlers.RegisterImageWriter('My', 'x', TMyWriter);
      11: I.LoadFromStream(nil, TFPCustomImageReader(nil));
    end;
    WriteLn(S, ' no error');
  except
    on E: Exception do WriteLn(S, ' ', E.ClassName, ': ', E.Message);
  end;
end;
procedure Pal(P: TFPPalette; const S: string);
var I: Integer; H: LongWord;
begin
  H := 0;
  for I := 0 to P.Count - 1 do
    H := LongWord((Int64(H) * 31 + P[I].Red + 3 * P[I].Green + 7 * P[I].Blue + P[I].Alpha) and $FFFFFFFF);
  WriteLn(S, ' ', P.Count, ' ', P.Capacity, ' ', H);
end;
procedure Dump(I: TFPCustomImage; const S: string);
var X, Y: Integer; H: LongWord; C: TFPColor;
begin
  H := 0;
  for Y := 0 to I.Height - 1 do for X := 0 to I.Width - 1 do
  begin
    C := I[X, Y];
    H := LongWord((Int64(H) * 31 + C.Red + 3 * C.Green + 7 * C.Blue + 11 * C.Alpha) and $FFFFFFFF);
  end;
  WriteLn(S, ' ', I.ClassName, ' ', I.Width, 'x', I.Height, ' ', I.UsePalette, ' ', H);
end;

var
  M, N, K: TFPCustomImage;
  P: TFPPalette;
  X, Y, I, J: Integer;
  C, D: TFPColor;
  Q: TFPCompactImgDesc;
  F: TMemoryStream;
  R: TMyReader;
  V: TWatch;
begin
  C := FPColor($1234, $5678, $9ABC, $DEF0);
  D := FPColor($0F0F, $F0F0, $00FF);
  WriteLn(T(C), ' ', T(D), ' ', C = D, ' ', C <> D, ' ', T(C or D), ' ', T(C and D), ' ', T(C xor D));
  WriteLn(CompareColors(C, D), ' ', CompareColors(D, D), ' ', CalculateGray(C), ' ', CalculateGray(D), ' ', CalculateGray(colWhite));
  for I := 0 to 7 do
    for J := 0 to 7 do
      Write(T(AlphaBlend(FPColor(I * 9000, 65535 - I * 9000, J * 777, I * 9362), FPColor(J * 5000, I * 111, 65535, J * 9361))), ' ');
  WriteLn;
  J := 0;
  for I := 0 to 4000 do J := (Int64(J) * 7 + CalculateGray(FPColor((I * 16) and $FFFF, (I * 7) and $FFFF, (I * 13) and $FFFF))) mod 1000003;
  WriteLn(J);
  J := 0;
  for I := 0 to 3999 do
  begin
    C := AlphaBlend(FPColor((I * 7919) and $FFFF, (I * 104729) and $FFFF, (I * 31) and $FFFF, (I * 263) and $FFFF),
      FPColor((I * 1299709) and $FFFF, (I * 15485863) and $FFFF, (I * 613) and $FFFF, (I * 769) and $FFFF));
    J := (((Int64(J) * 7 + C.Red) * 3 + C.Green) * 5 + C.Blue + 11 * C.Alpha) mod 1000003;
  end;
  WriteLn(J);
  C := FPColor($1234, $5678, $9ABC, $DEF0);
  GrayConvMatrix := GCM_Photoshop;
  WriteLn(CalculateGray(C));
  GrayConvMatrix := GCM_Mathematical;
  WriteLn(CalculateGray(C));
  GrayConvMatrix := GCM_NTSC;
  for X := 0 to 5 do
  begin
    case X of 0: C := HtmlToFPColor('#abc'); 1: C := HtmlToFPColor('#12aBcD'); 2: C := HtmlToFPColor('Fuchsia');
      3: C := HtmlToFPColor('silver'); 4: C := HtmlToFPColorDef('nope', D, colNavy); 5: WriteLn(TryHtmlToFPColor('#12345', C), ' ', TryHtmlToFPColor('', D), ' ', TryHtmlToFPColor('#xyz', D)); end;
    WriteLn(T(C));
  end;
  P := CreateBlackAndWhitePalette; Pal(P, 'bw'); P.Free;
  P := CreateGrayScalePalette; Pal(P, 'gray'); P.Free;
  P := CreateVGAPalette; Pal(P, 'vga');
  WriteLn(P.IndexOf(colRed), ' ', P.IndexOf(colNavy), ' ', P.IndexOf(colLtGray), ' ', P.IndexOf(C));
  Pal(P, 'grown');
  P.Count := 40; Pal(P, 'forty'); P.Capacity := 10; Pal(P, 'cap'); P.Clear; Pal(P, 'clear');
  for I := 0 to 300 do P.Add(FPColor(I, 0, 0));
  Pal(P, '301');
  P[301] := colRed; P[5] := colBlue; Pal(P, 'set');
  P.Free;
  M := TFPMemoryImage.Create(16, 9);
  for Y := 0 to 8 do for X := 0 to 15 do M[X, Y] := FPColor(X * 4369, Y * 7000, (X + Y) mod 3 * 20000);
  Dump(M, 'memory');
  M.UsePalette := True; Dump(M, 'palette'); Pal(M.Palette, 'its');
  WriteLn(M.Pixels[3, 3], ' ', M.Pixels[15, 8]);
  M.Pixels[0, 0] := 7;
  N := TFPMemoryImage.Create(0, 0);
  M.Extra['Title'] := 'a=b'; M.Extra['x'] := 'y';
  N.Assign(M); Dump(N, 'copy'); Pal(N.Palette, 'its');
  WriteLn(N.ExtraCount, ' ', N.ExtraKey[0], ' ', N.ExtraValue[0], ' ', N.Extra['x'], ' ', N.Extra['none'], '.');
  N.ExtraValue[1] := 'z'; N.ExtraKey[0] := 'Name'; N.RemoveExtra('none'); WriteLn(N.Extra['Name'], ' ', N.Extra['x']); N.RemoveExtra('x'); WriteLn(N.ExtraCount);
  M.Free;
  M := TFPMemoryImage.Create(16, 9);
  for Y := 0 to 8 do for X := 0 to 15 do M[X, Y] := FPColor(X * 4369, Y * 7000, (X + Y) mod 3 * 20000, X * Y * 500);
  for I := 0 to 7 do
  begin
    K := CreateFPCompactImg(GetFPCompactImgDesc(I and 1 = 1, 8 + (I and 2) * 4, I and 4 = 4), 16, 9);
    K.Assign(M); Dump(K, 'compact ' + IntToStr(I));
    Q := GetMinimumPTDesc(K);
    WriteLn(Q.Gray, ' ', Q.Depth, ' ', Q.HasAlpha, ' ', K.Pixels[1, 1]);
    N.Free;
    N := CreateCompatibleFPCompactImg(K, 3, 4); Write(N.ClassName, ' ', N.Width, ' ');
    N.Free;
    N := CreateCompatibleFPCompactImgWithAlpha(K, 3, 4); WriteLn(N.ClassName);
    K := GetMinimumFPCompactImg(K, True); Dump(K, 'least');
    K.Free;
  end;
  for I := 0 to 3 do
  begin
    for Y := 0 to 8 do for X := 0 to 15 do
      case I of 0: M[X, Y] := FPColor(X * 257, X * 257, X * 257); 1: M[X, Y] := FPColor(X * 256, X * 256, X * 256, $FF00);
        2: M[X, Y] := FPColor(X * 100, X * 100, X * 100); 3: M[X, Y] := FPColor(X * 256, 0, 0, X * 256); end;
    Q := GetMinimumPTDesc(M); Write(Q.Gray, ' ', Q.Depth, ' ', Q.HasAlpha, ' ');
    Q := GetMinimumPTDesc(M, 0); Write(Q.Gray, ' ', Q.Depth, ' ', Q.HasAlpha, ' ');
    Q := GetMinimumPTDesc(M, 8); WriteLn(Q.Gray, ' ', Q.Depth, ' ', Q.HasAlpha);
  end;
  WriteLn(ImageHandlers.Count);
  ImageHandlers.RegisterImageReader('My', 'MY;mine', TMyReader);
  ImageHandlers.RegisterImageWriter('My', 'other', TMyWriter);
  ImageHandlers.RegisterImageWriter('Out', 'OUT', TMyWriter);
  WriteLn(ImageHandlers.Count, ' ', ImageHandlers.TypeNames[0], ' ', ImageHandlers.Extensions['my'], ' ', ImageHandlers.DefaultExtension['MY'], ' ', ImageHandlers.Extensions['no'], '.');
  WriteLn(ImageHandlers.ImageReader['My'].ClassName, ' ', ImageHandlers.ImageWriter['My'].ClassName, ' ', ImageHandlers.ImageReader['Out'] = nil);
  WriteLn(TFPCustomImage.FindReaderFromFileName('a.b.mine').ClassName, ' ', TFPCustomImage.FindWriterFromExtension('.OUT').ClassName, ' ', TFPCustomImage.FindWriterFromExtension('nix') = nil, ' ', TFPCustomImage.FindHandlerFromExtension('my').TypeName);
  M.Free;
  M := TFPMemoryImage.Create(5, 5);
  for Y := 0 to 4 do for X := 0 to 4 do M[X, Y] := FPColor(X * 1000, Y * 1000, X * Y);
  WriteLn(M.SaveToFile('fpimage1.my'), ' ', M.SaveToFile('fpimage1.nix'));
  V := TWatch.Create;
  N.Free;
  N := TFPMemoryImage.Create(1, 1);
  N.OnProgress := @V.Tell;
  WriteLn(N.LoadFromFile('fpimage1.my')); Dump(N, 'read');
  F := TMemoryStream.Create;
  F.LoadFromFile('fpimage1.my');
  WriteLn(F.Size);
  N.LoadFromStream(F); Dump(N, 'stream'); WriteLn(F.Position);
  WriteLn(TFPCustomImage.FindReaderFromStream(F).ClassName, ' ', F.Position);
  R := TMyReader.Create;
  R.OnProgress := @V.Tell;
  WriteLn(R.ImageSize(F).X, ' ', R.CheckContents(F), ' ', F.Position);
  F.Position := 0;
  K := R.ImageRead(F, nil); Dump(K, 'new'); K.Free;
  F.Position := 0; F.Size := 2; F.WriteByte(77); F.WriteByte(0);
  F.Position := 0;
  try N.LoadFromStream(F); except on E: Exception do WriteLn(E.ClassName, ' ', E.Message); end;
  F.Position := 1;
  try N.LoadFromStream(F); except on E: Exception do WriteLn(E.ClassName, ' ', E.Message); end;
  try R.ImageRead(F, N); except on E: Exception do WriteLn(E.ClassName, ' ', E.Message); end;
  R.Free; F.Free;
  ImageHandlers.UnregisterImageHandlers('MY', True, False);
  WriteLn(ImageHandlers.Count, ' ', ImageHandlers.ImageReader['my'] = nil);
  ImageHandlers.UnregisterImageHandlers('MY');
  WriteLn(ImageHandlers.Count);
  ImageHandlers.RegisterImageHandlers('My', 'my', TMyReader, TMyWriter);
  M.UsePalette := True;
  for I := 0 to 10 do if not (I in [4, 9]) then Try_(IntToStr(I), I, M);
  M.UsePalette := False;
  Try_('no palette', 2, M);
  DeleteFile('fpimage1.my');
  M.Free; N.Free; V.Free;
end.
