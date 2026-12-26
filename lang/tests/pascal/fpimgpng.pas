program fpimgpng;
{$MODE OBJFPC}{$H+}
{ PNG images: files of every kind read (made by another program), and written with every setting }
uses
  SysUtils, Classes, Base64, FPImage, FPReadPNG, FPWritePNG;

const
  Names: array[0..7] of string = ('rgba8, interlaced', 'palette 2, interlaced, tRNS', 'palette 4, interlaced, tRNS', 'gray 4, interlaced', 'gray 16, tRNS', 'rgb8, interlaced, tRNS', 'gAMA, tEXt', 'a bad CRC');

function Data(I: Integer): string;
begin
  Result := '';
  case I of
    0:
      Result := 'iVBORw0KGgoAAAANSUhEUgAAAAUAAAAICAYAAAFG9gWtAAAAuklEQVR4nAGvAFD/A8vf1QAD5sxYWAAABAhngtCAGAH3ZmZmBG8E'
        + 'CHkDAAJ+LGa7KxSxcJu9AwAFzRkzC7pMZM72CAMaOTOyLH2AQAAz+zf/qpudEAOfsE3UlwOsdAMgI1f+N08XRQAAqkcDzjQ1KWYI'
        + 'aFOZmo8fzKrOzwSbWb9pZb410DPyAeMA6RBdlSVXDgEHBQoPLBYzMzOmSR9s3ZJH10y+ZwEAW7vsM6xanTNmXyUzn4EAfIfVM+UV'
        + 'QPnSS0FHAAAAAElFTkSuQmCC';
    1:
      Result := 'iVBORw0KGgoAAAANSUhEUgAAABUAAAAaAgMAAAFSKM9GAAAADFBMVEXkFz7f8uDQGhYsnIXGsMF4AAAAA3RSTlM4uXZcb7EOAAAA'
        + 'S0lEQVR4nAHVACr/ABACCAMoAdgE2AIEBAAE/AAFsASA0ASIgwQUbAE2SgEGegEeYgAWwAIgQALSQASssDwAAFWsA8DOHgAAlqwC'
        + 'CsA8AgPL4XgsAAAAS0lEQVQwwAOhwpcDvV8ZAQFdQgMBK+MCDPoAAA3GIAR0kEACkDhAAhzJAATWMgADAC4BAgD4oANBB+cCCsV1'
        + 'WqqAAAhB1ViqwAACwVWbswDh8EbVAAAASklEQVQAwIFVViqAAlBPAASAwANQT7cIZmsD1JQt/wwpAyXsqMMm6wEAAVAJUNYBLH2c'
        + 'ElPWAQBAFkD09gAACdVqrsACAPiA9PzArdpCnaJtc/wAAAAASUVORK5CYII=';
    2:
      Result := 'iVBORw0KGgoAAAANSUhEUgAAACAAAAAdBAMAAAFOt0MiAAAAMFBMVEUFbD46hARaWw57HpDp/+Oy32hi1c0iO6FLuRRmnKLD3RCg'
        + 'JZTDba9f+oDLbQSYjN0JyIHvAAAACXRSTlMtM26pONC0bSh+tnxXAAAAhUlEQVR4nAEIAvf9ARRnAu8AA+LLAiChA/UhA5tFAvsA'
        + 'Ag8AA1ENX5IBAcS0RAGRpKTlAAkleV0AAteKxgTwBLBEAALmuj8DCX5y2gEBRRnvBAkAGq4DvcRK8wOhceroA0nuKkJODY+EBEfJ'
        + 'Afv9UBj5AADyO1zomrbfAUDUNQ0iIkL8AZCCIs91wM5aOgAAAIVJREFUMBQiA7gJMSsRxnPxBAAA6miCd8ACAOEkJW4gSrx7AiT/'
        + 'cOtYUPljBPz/YN0A+woAAwRQmRQHk08SAAEl0Ld5gbyeAOEjRWRo2rLuAQEqHh53vAJCAwENFAnZDxwUARGCtCARIhctAqCQXv8A'
        + 'AAsAAaGCIh0cDKKsAQEiKxk69sUiAAEjRe3dd2UAAACFSURBVCy4mrbaARESIiIXTPIjAvAmSPAKynASAQAFzVFhwWHBEN7TghER'
        + 'rWoBL9IRGAqxQYDRIQIQEUHmyAI9+QD5AGQwwQrv9gEBywtEBHRX7CgAwwo0DBEJ//gOtUwAeQESY+EFVmdziPmqsMbd7gLXAAUg'
        + 'U0AIgAT50lBM/3xQAAgBMjNkVWJdY+53AAAAhElEQVRnd2iWqru8veAD/MGbAPFBGssZ2So57nIVOgAACRIjNEgmYHtImaplzH3i'
        + 'AQACoIHmPBEREBTkNDhfoxEDAQCWMrAr0REQAsQ6kYJLZQHRMBASMfERERETG8T+C2oRAQJ/gfFBErJvCpeRERUNEewCjoAg4AC3'
        + 'LgAGegAA/ABfIsSluHGdw8G2AAAAAElFTkSuQmCC';
    3:
      Result := 'iVBORw0KGgoAAAANSUhEUgAAAB0AAAAQBAAAAAF9kfaaAAAAjUlEQVR4nAEOAfH+AQQAAwKIAit+ACagAKJJjc4Dlq4kYQTDpDSF'
        + 'ABFXmCABGeactQT6WERwAwEsTzV4Vnh6ACEgHmeJ623gAAEmQmmJqSLgAQEi0nEjIkLzAgEj1WaJq80EcJJxHABQ0gARv0VniavN'
        + 'A1mWFQ8NEwEDYXvw+HH1BgABI0XnKcvNAQsYJOBfBUL/DRzAAAAAjElEQVQD/BEQNIHp4QQAERERoYIQEZHdwRAWsRMCgAAAENC/'
        + 'AACAjgX69GBQArAMAO2gYIAAEG3/CQxisAEAcbZs69cREaMdcw8TEQMEv577nw51UWFuOqhRAA/0AmG0AC8MpGAQ/mNFUADvAAAA'
        + '5iLsRPVmaoSZquvH3eADAJ45lA1HvBOaQwPpEegSuDtg3/wgTHcAAAAASUVORK5CYII=';
    4:
      Result := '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';
    5:
      Result := 'iVBORw0KGgoAAAANSUhEUgAAABUAAAARCAIAAAHK40BBAAAABnRSTlMAAAARAHAjR7/qAAACK0lEQVR4nCWRfTSUaRyGf555jHe3'
        + 'h/FK7UvD5CPtGTpRalOTQ7EZ2T42lnY3zLCOVfImu2so09eUEseo46NlhY3YkhymKR8xy4SKirObidnThghbRipls0f73/3XdZ/r'
        + 'vpEZqMsqo4FmkYFWR9Wx2uvBSDFbFUiVN1GLjIBmlYfsJJI8BAAwoAXqIezyClcWXTU8scCwkXKdSHVzPOK6/oRbvJvnx6UcGLUc'
        + 'nuDv81jzhu+tO2B+9WAhApqd8hsplMlIRUXJrI7DWF7TZEc69duEXLNxX8tHcDNdLV48FkVtaqKcVmYA45jl1x8ONFuh0uiGDBjw'
        + '4yuWZjnzs9bhr0vCatEswox1pOuKu0+tAiQR3wHNPjhjCzSr0Wt1n+kNL1/h7bgSMuPh9IgAtG8rQ2WhC0ykNRU2A54rK+Y0bACJ'
        + 'fKSwggL8eoOHv4RnfKJ4VF3681eSG5q6d7rulKOj2TihhYJVPsyyPiihCvnvZP2eUfxZqx3SMizbl0zFFVFGpKuYCeKtY9Is8q3k'
        + '3XC77+zgwtvhCfVJDSv3MBtRs35v3/hNCp0akC892MLvmDlvrhgfKFPuUkyvLcBzy0Jqvahsc8v96djwCctSF/nbJ6qCLQyPubOd'
        + 'AaBZR6GrKNQv6JvnQLOKYmXgrfKpek1nz+6hMQOe00DzYAgnulSfihwuHdWKOW+brbKZqv23Ys5/OCtgChDnj9g2u3wGfqjJRodB'
        + 'jlekZ3kg8Qe4qwhotkBGu6BOAAACKklEQVTyIlamUAzfLyivBZrtFA1NzrxHER+pAc1VXOMfBtQLJ+5lIqxqlAJVN9ndwHnEO0lM'
        + '7YTCftO2qsLG1RuDStpNNz+jeHtP16YXPULLL6UDzTKLtI7LnFzdhKL1TkCzQcbPJNK29p1xiUkD8uNSZZZuzp9mVc9H/g9nn/TF'
        + 'eRebcV5yRi6ng0kXMTbhhmm5iYSrPi48V19d2VPjnJPja59xtLVZayI2DlPrV+vzvcYEL958XkpEKfkBucNNEUI5xQFsTbgF/7yz'
        + 'tPhriqu+wi28wT301M05z9x3VcLe+//Gzj/S8VocIRlcbL9E4Me9ocywS7rAp3508Tq2JfVBgh8ClAYIM3viAb0QD++AmGZ1iy0s'
        + '/L42LcktYt4BhBU8B0C4+5f2BtTqf5Kqav90jWfu7+buur5LgIgRBI6R5TvJJ4Oye6Rw2uGLv6fekN60JrGE20lURj61zj1kmZjM'
        + 'phCriybVJJKniYkk35I2It1GVNb2ibg7Suh7Vw4n884QAdlmCB4oT8D6oK15m/gerb+Rrl6S/NPr8B4rfzSiGg+7MBUDXzqAIdjH'
        + 'rNIFYcO2XLR9B36ZpQSE69CC2cacaDQJkBkWgq8bthZN4OkMfKqDTrYHEySAKkw3lP6KxKzFe0AjPXfSzKqijUBli90lM0sn2HVx'
        + 'TZNxxPgO6Qt45ROuuVyxZPeiQEKOEfInaVmwL9Dvouk5gd7o8Vr3kEzdw1Tivd/6qfF/5YS548ukaI4AAAAASUVORK5CYII=';
    6:
      Result := 'iVBORw0KGgoAAAANSUhEUgAAAAkAAAAJCAIAAABv85FHAAAABGdBTUEAAAAB/CJQ2wAAAAN0RVh0YQBi3EmiOwAAAQdJREFUeJwB'
        + '/AAD/wMAvQAcvmm+KgTvOR7T+s4PextkZCfncY/Ef38CAEQCADS15pECAAEnBU5AAAH/mwg9QsnHzwECAwASTG/t66GJDw+1CwwL'
        + 'MysPD0oMby4rYycPHAIASbmPLPUAQgIA+jo6ZhEANZInAaMAARwAAQIC8KkCENYMmf7SAAERy2V1AM1i0AG+AJU5ggETAQAF1XQc'
        + 'URY9HMv8HRzlHBxTLB0dDRwcUxwc5QMABGbip63pstoNyyoOTA8OkssPTi5l4HRjJg8AAAcOHFkqOJ9GW7pjcSBljZSbqo8hUxDU'
        + '4k7wAQAISHwc5LwcPh0d+3oeZlQa5a609fVhwxxAikPqVViZ6VESAAAAAElFTkSuQmCC';
    7:
      Result := 'iVBORw0KGgoAAAANSUhEUgAAACEAAAAMCAIAAABjtEPQAAABiUlEQVR4nB2RaVCTVxhH73v9Pu+LWlREqCCIWATNCFFHTVla2YRC'
        + 'EUXjEuJCyyIW1ExG1EEpJVClqCCWFiMDFrBIVDS2gikOJhiGpVQQBANKQ1QQKwrWhVq2Dv33zPlz5sxDbw/uKvyaVU2fnmJtrbMX'
        + 'Lzy+sNHVNWTlwSVplv7+/kkhIcNisbRRGRn5tjEuTt4zmJiYqFAo3DIysrNrlErlmsKlKpVKbVJrXDUdOp24rq65Mu2WwWBY0m2X'
        + 'M83/wcDQ0BD1mqmMktM8cM4Bug2ekI/lXmdoEpyfAWMWQJuAVkM56dATkDnBT4ratGQ4Ww7hUqAEvhsBKgV5Vz0ld+liKzob3ORA'
        + 'c7xD9D5WWD+rwdSlmk0JUPoBDBNreh26ctS9BN5tTTzlFEtHYB/RuI0CJW+pHtYStwBy6qBGeu7Io+JkqAyCUqLLICDl4OkY0DXn'
        + 'D+iAth+grcVRF6off9VOvbUv+/r1RD4hIEP7Jg3SY+lZ/Ilb/Ojl7drQM4ZW/jUv0PMDHPe3Pc+/2aj2Ge9LAAABiUlEQVR52X29'
        + 'oN6pQmfsaSu+/E+YkM97GGHbEO8n+Oxf7q4ZP2+KR0rw+HNZkTp0RbCXMMLy4XPeceTSDIs/OOLDqXjOYtmkVZNKL1b9ouX5F/y5'
        + 'F8pCrqQi9rDArr69O1ym6ogp7XbnLE3ll5Stgg473iaOe9fbP/+jx+i0ieeOxnOSx2P8p63PeQ/OXeEmWW8udOyzM5vMc2bLOOLL'
        + 'XeU5Kc+dPETIgSnnp1lMt5yTPHe+/QKXfoHQdbntSo+CIJ8AY1Bo0vLNYkmbNMInMnbPsGxAfvBIYnJaasKJjPfCkB/zlAXFNiUN'
        + 'qisadbleU3Vbt+l3dU1Ts7bTUD3W3fNXRP+rgTfvh0buc+GZ9AsGCDQKaD7QBUclOdseZUNR01kWtr5/boU9XgjUQ7Dfoc0yn/1M'
        + 'vJpAy/isKSQ3xp81kOjVj4qelAGSOhOJciCydGuWLJpJo1t6O3Ox4LRDL3zu5/kzEGbOCkPWxVdrERmT4uluPPIgUrT7opcCP1yM'
        + 'NxBt97E/u3BnJG7dw9ZRut7NAAABh0lEQVSq3DFqJ2YlhbuBcot56Y2i5tr47ZnMt+Ohc27Cb2U14nz/KrlNmHs0tktUzRiVi3iF'
        + 'm7g++uZVxBlGenxRxuGExQSx+O4VZlAQLCVIRekp1yPmOZ7ZRQLH18KOGPBMgEpStmGy7SsSFNZwTUKkSBhpB1VVKEcg/nbmNvym'
        + 'GTtrtCl+gdHeUkB4b2Zh7s3wDiIiM74xZNmKLiBi51a2onyCiQBN5kyAzg/wGZ5lzLwHZYJBfpUDMzDEVzg4Dx082Le5mC4fxY6L'
        + 'jO19hkud0YimLam/VmRMzUYDx4CyksMBLid1QMmi2UKkiHS/0b120Ybd2mv5cS3njqFv5A/LswKIxDHO9BRd6Cjk8y2phFGiYWQd'
        + 'JfObyMtPCLROBYwpo3n36P1MTwJ3elOFyYDHYC/4iKz6Otk9xDlt+KXzrjbbEiPiW3SymTpSc/ld8A4XAfY9YWwiSY4s7/8RG6gu'
        + 'qdvOGN4Ue22sbEVkIob3ERORfc8Qx+Mxy883fbiRyT1f4z27/wDDX8hnaPv/3wAAAABJRU5ErkJggg==';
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

{ the chunks but for the pixels' size, which is the compression's }
procedure Chunks(F: TMemoryStream);
var
  P: PByte;
  N, L, I, H: Integer;
  T: string;
begin
  P := F.Memory;
  N := 8;
  while N < F.Size do
  begin
    L := P[N + 1] * 65536 + P[N + 2] * 256 + P[N + 3];
    T := Chr(P[N + 4]) + Chr(P[N + 5]) + Chr(P[N + 6]) + Chr(P[N + 7]);
    H := 0;
    for I := 0 to L + 3 do
      H := (H * 31 + P[N + 8 + I]) mod 1000003;
    Write(' ', T);
    if T <> 'IDAT' then
      Write(' ', L, ' ', H);
    N := N + 12 + L;
  end;
end;

type
  { every filter in turn }
  TFiltering = class(TFPWriterPNG)
  private
    FCount: Integer;
  protected
    function DetermineFilter(Current, Previous: PByteArray; LineLength: LongWord): Byte; override;
  end;

function TFiltering.DetermineFilter(Current, Previous: PByteArray; LineLength: LongWord): Byte;
begin
  Result := FCount mod 5;
  Inc(FCount);
end;

procedure Reading;
var
  I, K: Integer;
  M: TFPMemoryImage;
  R: TFPReaderPNG;
  F: TMemoryStream;
begin
  for I := 0 to High(Names) do
    for K := 0 to 1 do
    begin
      Write(Names[I], ': ');
      F := Stream(DecodeStringBase64(Data(I)));
      M := TFPMemoryImage.Create(0, 0);
      M.UsePalette := K = 1;
      R := TFPReaderPNG.Create;
      try
        Write(R.ImageSize(F).X, ' ');
        M.LoadFromStream(F, R);
        Write(Sum(M), ' ', R.GrayScale, ' ', R.WordSized, ' ', R.Indexed, ' ', R.UseAlpha, ' ', R.BitDepth, ' ', R.ColorType, ' ', R.Interlace);
      except
        on E: Exception do
          Write(E.ClassName, ' ', E.Message);
      end;
      WriteLn;
      R.Free;
      M.Free;
      F.Free;
    end;
end;

procedure Writing;
var
  M, B: TFPMemoryImage;
  W: TFPWriterPNG;
  R: TFPReaderPNG;
  F: TMemoryStream;
  K, S, X, Y: Integer;
  C: TFPColor;
begin
  for K := 0 to 6 do
  begin
    M := TFPMemoryImage.Create(9 + K, 6);
    if K >= 5 then
      M.UsePalette := True;
    for Y := 0 to 5 do
      for X := 0 to 8 + K do
      begin
        C := FPColor((X * 5003) and $FFFF, (Y * 9001) and $FFFF, (X * Y * 777) and $FFFF);
        case K of
          1: if (X + Y) mod 3 = 0 then C := FPColor(1000, 2000, 3000, 0);
          2: if (X + Y) mod 3 = 0 then C.Alpha := 0;
          3: C.Alpha := (X * 3001) and $FFFF;
          4: if X = 3 then C := FPColor(300, 300, 300, 200);
          5: C := FPColor((X mod 3) * 30000, 0, (Y mod 2) * 65535);
          6: C := FPColor(X * 1000, 0, 0, (X mod 4) * 21845);
        end;
        M[X, Y] := C;
      end;
    for S := 0 to 16 do
    begin
      if S = 16 then
      begin
        {$IFDEF FPC} Continue; {$ENDIF}   { its writer spoils the lines it filters }
        W := TFiltering.Create;
      end
      else
        W := TFPWriterPNG.Create;
      W.WordSized := S and 1 = 0;
      W.GrayScale := S and 2 = 2;
      W.UseAlpha := S and 4 = 4;
      W.Indexed := S and 8 = 8;
      F := TMemoryStream.Create;
      M.SaveToStream(F, W);
      Write(K, '.', S);
      Chunks(F);
      F.Position := 0;
      R := TFPReaderPNG.Create;
      B := TFPMemoryImage.Create(0, 0);
      B.LoadFromStream(F, R);
      {$IFDEF FPC}   { it writes gray with alpha as black }
      if R.ColorType = 4 then
        WriteLn(' -')
      else
      {$ENDIF}
        WriteLn(' ', Sum(B));
      R.Free;
      B.Free;
      F.Free;
      W.Free;
    end;
    M.Free;
  end;
  { too many colours for a palette }
  M := TFPMemoryImage.Create(20, 20);
  for Y := 0 to 19 do
    for X := 0 to 19 do
      M[X, Y] := FPColor(X, Y, 0);
  W := TFPWriterPNG.Create;
  W.Indexed := True;
  F := TMemoryStream.Create;
  try
    M.SaveToStream(F, W);
  except
    on E: Exception do
      WriteLn(E.ClassName, ' ', E.Message);
  end;
  F.Free;
  W.Free;
  M.Free;
end;

begin
  WriteLn(ImageHandlers.TypeNames[0], ' ', ImageHandlers.Extensions['portable network graphics']);
  Reading;
  Writing;
end.
