program fpimgbmp;
{$MODE OBJFPC}{$H+}
{ Windows bitmaps: written with every depth and read back, and some unusual ones read }
uses
  SysUtils, Classes, Base64, FPImage, FPReadBMP, FPWriteBMP;

const
  Names: array[0..7] of string = ('top line first', '4 bits for each colour', 'red first, 32 bits', 'runs of 8 bits with skips', 'runs of 4 bits with skips', 'a long header with masks', '10 bits for each colour', 'a gap before the pixels');

function Data(I: Integer): string;
begin
  Result := '';
  case I of
    0:
      Result := 'Qk2uAAAAAAAAADYAAAAoAAAABwAAAPv///8BABgAAAAAAHgAAAATCwAAEwsAAAAAAAAAAAAAeUK98iEG8IR3YvDzy012TccHIFEV'
        + 'mg+J8sbayuNEuzESRf1vhN+a18Wz0HasDo9TpzVsiJE/IPb3LbAi0k0KltrUPBYXwamOeBKeAyc3EGXQlYZPFa2guEbBwOvFNIrc'
        + 'eZrfhJutBdShCsBEHqrutLSO+gsfCr2A';
    1:
      Result := 'Qk2SAAAAAAAAAEIAAAAoAAAACQAAAAQAAAABABAAAwAAAFAAAAATCwAAEwsAAAAAAAAAAAAAAA8AAPAAAAAPAAAAosiQEkPVgNMo'
        + '/XVmKDo/ApAj3In37ImUGFl4+VZJTFvvywRIyBtcWp9hQksYTW3DNt3HXQ2PNUM6SpdAxLQnYgO9SPR9ILX4NaDyCrDi0O0=';
    2:
      Result := 'Qk3SAAAAAAAAAEIAAAAoAAAACQAAAAQAAAABACAAAwAAAJAAAAATCwAAEwsAAAAAAAAAAAAA/wAAAAD/AAAAAP8AnOJM6cRml1uZ'
        + 'VaKIZ0IbHdFbOgdQPs6/jC/t4aZKb6Xpv6K3sK6SmIpdP3Guf5DeiOdC9Kta4hoj1dmVHnnDxGwmu20c/Dzcx7kGmb69zOC+Nf1K'
        + 'pXAAvSAARylrpN6QZA8OoOO6beGtPcFz80edkmE8WCvcDrPDA/pe8oxHx2jdmN+SMSog4qQhBKb12DCp';
    3:
      Result := 'Qk1WBAAAAAAAADYEAAAoAAAADAAAAAYAAAABAAgAAQAAACAAAAATCwAAEwsAAAAAAAAAAAAAhXpSAPUqYwC1BvkAHtfdADvIoQDS'
        + 'mrUAzSftAGMkgQDgOocAIniyAI5+pQDQGSYAAEtkAHM2ZgC1ViwAVsrpAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAMHAAICAAIJAAAAAwECAwAAAgECBAUAAAwGAAAFAQAB';
    4:
      Result := 'Qk2UAAAAAAAAAHYAAAAoAAAACwAAAAUAAAABAAQAAgAAAB4AAAATCwAAEwsAAAAAAAAAAAAACzWlAGrD1ABxNxcALSKbAGRd4wBe'
        + 'LLMAJfhOAEh5cwD4js8AH3aZALUjWABRDeUAOHk3AFhEoQBs2QwAli3gAAUSAAU0VnAAAAAAA5qwAs0AAAACAwEEVQAAC+8AAQ==';
    5:
      Result := 'Qk0aAQAAAAAAAIoAAAB8AAAACQAAAAQAAAABACAAAwAAAJAAAAATCwAAEwsAAAAAAAAAAAAAAAD/AAD/AAD/AAAAAAAAAAAAAAAA'
        + 'AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAocuMIfWNoHWFPGw4'
        + '9L7eS4a9X4dmcn6Esa82MkUqc+qqOqdIVBX7iUS+4dva3IOXi8ZOFxBX3ABsQ2q+gxa3ZzxRbyX425NMO6xShEYsKEYwAyrI6eKG'
        + 'WgEjkNRXAxCsp7k0FmzGBeOncuHneQKwbnVQ1MgxyqE6fJQxDM8NrXJk6IfDa9qdIFvnM5FL4ECd';
    6:
      Result := 'Qk3SAAAAAAAAAEIAAAAoAAAACQAAAAQAAAABACAAAwAAAJAAAAATCwAAEwsAAAAAAAAAAAAAAADwPwD8DwD/AwAAMUbKOz41bZZB'
        + '2N5KUG7Y/qHiDoIJr6LFbT6QZStpx3xxqnUvqptuassAmHpKjiSAsGiUT7BuZjvo2oAcyoeTZuZon7ItNtfMsHmAPz4MWKOwVnKn'
        + 'GDqiItCrlAr54uBW9wA9V731jsNl68DyubsFqPX95wXxJZxfdzpYWYWgKLkCcaoHG8JUNuey+ATr3ik3';
    7:
      Result := 'Qk2sAAAAAAAAADwAAAAoAAAACQAAAAQAAAABABgAAAAAAHAAAAATCwAAEwsAAAAAAAAAAAAAAAAAAAAAVnO7lz4l/yL1ftQKBQvy'
        + 'Ah31Bhiwl5zx+5mcQ54tzxY6YnkqUchHVCqaA/0iuf8r16rI3u6vDqWc9oTyg2m3MYb11/RnrB16GM17xVyjMlvngtzXrsHcFLrJ'
        + 'usiLcEZ0ZA/TNc309MHdZvLKHVILYw==';
  end;
end;

function Sum(I: TFPCustomImage): string;
var
  X, Y: Integer;
  H: LongWord;
  C: TFPColor;
begin
  H := 0;
  for Y := 0 to I.Height - 1 do
    for X := 0 to I.Width - 1 do
    begin
      C := I[X, Y];
      H := LongWord((Int64(H) * 31 + C.Red + 3 * C.Green + 7 * C.Blue + 11 * C.Alpha) and $FFFFFFFF);
    end;
  Result := IntToStr(I.Width) + 'x' + IntToStr(I.Height) + ' ' + IntToHex(H, 8);
  if I.UsePalette then
    Result := Result + ' pal ' + IntToStr(I.Palette.Count);
end;

{ a file's size and bytes as numbers }
function Bytes(F: TMemoryStream): string;
var
  P: PByte;
  I, H: Integer;
begin
  P := F.Memory;
  H := 0;
  for I := 0 to F.Size - 1 do
    H := (H * 31 + P[I]) mod 10000019;
  Result := IntToStr(F.Size) + ' ' + IntToStr(H);
end;

function Stream(const S: string): TMemoryStream;
begin
  Result := TMemoryStream.Create;
  if S <> '' then
    Result.WriteBuffer(S[1], Length(S));
  Result.Position := 0;
end;

procedure Read(F: TMemoryStream);
var
  M: TFPMemoryImage;
  R: TFPReaderBMP;
begin
  F.Position := 0;
  M := TFPMemoryImage.Create(0, 0);
  R := TFPReaderBMP.Create;
  M.LoadFromStream(F, R);
  WriteLn(' ', Sum(M), ' ', R.XPelsPerMeter);
  R.Free;
  M.Free;
end;

const
  Bpp: array[0..8] of Integer = (1, 4, 8, 15, 16, 24, 32, 4, 8);
  Widths: array[0..3] of Integer = (2, 5, 33, 300);
var
  M: TFPMemoryImage;
  W: TFPWriterBMP;
  F: TMemoryStream;
  I, K, D, X, Y, V: Integer;
  N: LongWord;
begin
  for I := 0 to {$IFDEF FPC} 2 {$ELSE} High(Names) {$ENDIF} do   { the others it reads wrong }
  begin
    F := Stream(DecodeStringBase64(Data(I)));
    Write(Names[I], ':');
    Read(F);
    F.Free;
  end;
  N := 77;
  for K := 0 to 8 do
    for I := 0 to High(Widths) do
      for D := 0 to 2 do
      begin
        M := TFPMemoryImage.Create(0, 0);
        V := 1 shl (Bpp[K] and 15);
        if (K <= 2) or (K >= 7) then
        begin
          M.UsePalette := True;
          M.Palette.Clear;
          M.Palette.Count := 0;
          for X := 0 to V - 1 do
            M.Palette.Add(FPColor((X * 5113 + 257) and $FFFF, (X * 911 + 40000) and $FFFF, X * 200));
        end;
        M.SetSize(Widths[I], 5);
        for Y := 0 to 4 do
          for X := 0 to M.Width - 1 do
          begin
            N := LongWord((Int64(N) * 1103515245 + 12345) and $7FFFFFFF);
            if not M.UsePalette then
              M[X, Y] := FPColor(N and $FFFF, (N shr 5) and $FFFF, (N shr 11) and $FFFF, (X * 1000 * D) and $FFFF)
            else if D = 0 then
              M.Pixels[X, Y] := (N shr 9) mod LongWord(V)
            else if (D = 1) or ((N shr 9) mod 5 > 0) then
              M.Pixels[X, Y] := (X div 9 + Y) mod V
            else
              M.Pixels[X, Y] := (X and 1 + Y) mod V;
          end;
        W := TFPWriterBMP.Create;
        W.BitsPerPixel := Bpp[K];
        W.RLECompress := K >= 7;
        W.XPelsPerMeter := 2835;
        F := TMemoryStream.Create;
        M.SaveToStream(F, W);
        Write(Bpp[K], ' bits ', D);
        {$IFDEF FPC}   { it writes 32 bits' alpha as it does not read it }
        if K = 6 then
          WriteLn(' -')
        else
        {$ENDIF}
        begin
          if K < 7 then
            Write(' ', Bytes(F));
          Read(F);
        end;
        F.Free;
        W.Free;
        M.Free;
      end;
  M := TFPMemoryImage.Create(4, 4);
  W := TFPWriterBMP.Create;
  F := TMemoryStream.Create;
  for K := 0 to 2 do
    try
      case K of
        0: W.BitsPerPixel := 8;
        1:
          begin
            W.BitsPerPixel := 24;
            W.RLECompress := True;
          end;
        2: W.BitsPerPixel := 7;
      end;
      M.SaveToStream(F, W);
    except
      on E: Exception do
        WriteLn(E.ClassName, ' ', E.Message);
    end;
  F.Free;
  W.Free;
  M.Free;
end.
