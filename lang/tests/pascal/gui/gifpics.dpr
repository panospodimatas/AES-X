{ hidden: 3000 }
program GifPics;
{ GIF pictures: written, read again, frame by frame }
uses SysUtils, Classes, Types, Graphics, GIFImg, Controls, Forms, ExtCtrls;
type
  TForm1 = class(TForm)
  public
    Image: TImage;
    Shown: Integer;
    procedure Next(Sender: TObject);
    procedure Round(Sender: TObject);
  end;

var
  Form1: TForm1;
  G, H: TGIFImage;
  B: TBitmap;
  M: TMemoryStream;
  P: TPicture;
  F: TGIFFrame;
  X, Y, I, Worst, D: Integer;

  function Pix(Bmp: TBitmap; AX, AY: Integer): string;
  begin
    Result := IntToHex(Bmp.Canvas.Pixels[AX, AY], 6);
  end;

procedure TForm1.Next(Sender: TObject);
begin
  Inc(Shown);
  with TGIFImage(Image.Picture.Graphic) do
    WriteLn('frame ', AnimationRenderer.FrameIndex, ': ', Pix(Image.Picture.Bitmap, 6, 7));
end;

procedure TForm1.Round(Sender: TObject);
begin
  WriteLn('the last one');
  if Shown >= 8 then
    Close;
end;

begin
  Application.Initialize;
  { three frames, the second a part, the third one that shows through }
  G := TGIFImage.Create;
  WriteLn(G.Empty, ' ', G.Images.Count, ' ', G.Width);
  B := TBitmap.Create;
  B.SetSize(40, 30);
  B.Canvas.Brush.Color := clRed;
  B.Canvas.FillRect(Rect(0, 0, 40, 30));
  F := G.Add(B);
  TGIFAppExtNSLoop.Create(F).Loops := 2;
  TGIFGraphicControlExtension.Create(F).Delay := 25;
  B.SetSize(10, 10);
  B.Canvas.Brush.Color := clLime;
  B.Canvas.FillRect(Rect(0, 0, 10, 10));
  F := G.Add(B);
  F.Left := 5;
  F.Top := 6;
  with TGIFGraphicControlExtension.Create(F) do
  begin
    Delay := 50;
    Disposal := dmPrevious;
  end;
  B.Canvas.Pixels[1, 1] := clBlue;
  F := G.Add(B);
  F.Left := 20;
  F.Interlaced := True;
  with TGIFGraphicControlExtension.Create(F) do
  begin
    Transparent := True;
    TransparentColorIndex := F.ColorMap.IndexOf(clLime);
    Disposal := dmBackground;
  end;
  M := TMemoryStream.Create;
  G.SaveToStream(M);
  M.Position := 0;
  WriteLn('a GIF: ', TGIFImage.CanLoadFromStream(M), ' ', M.Size);
  H := TGIFImage.Create;
  H.LoadFromStream(M);
  WriteLn(H.Width, ' x ', H.Height, ', ', H.Images.Count, ' frames, loops ', H.IsTransparent, ' ', H.Version = gv89a);
  for I := 0 to H.Images.Count - 1 do
    with H.Images[I] do
      WriteLn(I, ': ', Left, ' ', Top, ' ', Width, ' ', Height, ' ', Transparent, ' ', Interlaced, ' ', ColorMap.Count, ' ',
        GraphicControlExtension.Delay, ' ', Ord(GraphicControlExtension.Disposal));
  for I := 0 to 3 do
  begin
    WriteLn(H.AnimationRenderer.FrameIndex, ' ', H.AnimationRenderer.FrameDelay, ' ms: ', Pix(H.AnimationRenderer.Bitmap, 0, 0), ' ',
      Pix(H.AnimationRenderer.Bitmap, 6, 7), ' ', Pix(H.AnimationRenderer.Bitmap, 21, 1), ' ', Pix(H.AnimationRenderer.Bitmap, 22, 2));
    H.AnimationRenderer.NextFrame;
  end;
  WriteLn(Pix(H.Images[1].Bitmap, 0, 0), ' ', H.Images[1].Bitmap.Width, ' ', Pix(H, 0, 0));
  { many colours }
  B.SetSize(300, 200);
  for Y := 0 to 199 do
    for X := 0 to 299 do
      B.Canvas.Pixels[X, Y] := RGB(X * 255 div 299, Y * 255 div 199, (X + Y) * 255 div 498);
  H.Assign(B);
  M.Clear;
  H.SaveToStream(M);
  M.Position := 0;
  P := TPicture.Create;
  P.LoadFromStream(M);
  WriteLn(P.Graphic.ClassName, ' ', P.Width, ' ', P.Height, ' ', M.Size < 60000);
  Worst := 0;
  for Y := 0 to 199 do
    for X := 0 to 299 do
    begin
      D := Abs(GetRValue(P.Bitmap.Canvas.Pixels[X, Y]) - X * 255 div 299);
      if D > Worst then Worst := D;
      D := Abs(GetGValue(P.Bitmap.Canvas.Pixels[X, Y]) - Y * 255 div 199);
      if D > Worst then Worst := D;
    end;
  WriteLn('the colours are near: ', Worst < 40, ', ', (P.Graphic as TGIFImage).Images[0].ColorMap.Count);
  M.Size := M.Size div 2;
  M.Position := 0;
  P.LoadFromStream(M);
  WriteLn('half the file: ', P.Width);
  P.Bitmap.Canvas.Pixels[0, 0] := clRed;
  WriteLn('drawn on: ', P.Graphic.ClassName);
  P.Assign(H);
  WriteLn('assigned: ', P.Graphic.ClassName);
  P.SaveToFile('gif1.gif');
  P.Graphic := nil;
  WriteLn(P.Graphic = nil, ' ', P.Width);
  P.LoadFromFile('gif1.gif');
  WriteLn(P.Graphic.ClassName, ' ', P.Width);
  DeleteFile('gif1.gif');
  M.Size := 8;
  M.Position := 0;
  try
    P.LoadFromStream(M);
  except
    on E: EInvalidGraphic do
      WriteLn(E.ClassName, ': ', E.Message);
  end;
  P.Free;
  M.Free;
  B.Free;
  H.Free;

  Application.CreateForm(TForm1, Form1);
  Form1.Image := TImage.Create(Form1);
  Form1.Image.Parent := Form1;
  Form1.Image.Picture.Assign(G);
  G.Free;
  G := Form1.Image.Picture.Graphic as TGIFImage;
  G.OnAnimate := Form1.Next;
  G.OnLoop := Form1.Round;
  G.AnimationSpeed := 1000;
  G.Animate := True;
  Application.Run;
  WriteLn('it moves: ', G.Animate);
end.
