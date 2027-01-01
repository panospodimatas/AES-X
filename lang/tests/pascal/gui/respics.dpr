{ hidden: 5000 }
program respics;
{ pictures in the program's resources: a BITMAP by its name and its number, an ICON (the group and its pictures), a
  picture's file as RCDATA; a button's picture and an Image's from them }
{$R respics.rc}
uses
  SysUtils, Classes, Types, Graphics, Controls, Forms, ExtCtrls, Buttons;

procedure Show(const What: string; B: TBitmap);
var
  X, Y: Integer;
begin
  Write(What, ' ', B.Width, 'x', B.Height, ':');
  for Y := 0 to 1 do
    for X := 0 to 2 do
      Write(' ', IntToHex(ColorToRGB(B.Canvas.Pixels[X, Y]), 6));
  WriteLn;
end;

var
  B: TBitmap;
  I: TIcon;
  P: TPicture;
  R: TResourceStream;
  M: TForm;
  Im: TImage;
  Bt: TBitBtn;
begin
  B := TBitmap.Create;
  B.LoadFromResourceName(HInstance, 'PIC');
  Show('name', B);
  B.LoadFromResourceID(HInstance, 7);
  Show('number', B);
  B.LoadFromResourceName(HInstance, 'PICFILE');
  Show('file', B);
  R := TResourceStream.Create(HInstance, 'PICFILE', RT_RCDATA);
  B.LoadFromStream(R);
  Show('stream', B);
  R.Free;
  try
    B.LoadFromResourceName(HInstance, 'NOPIC');
  except
    on E: EResNotFound do WriteLn(E.Message);
  end;
  I := TIcon.Create;
  I.LoadFromResourceName(HInstance, 'MAINICON');
  WriteLn('icon ', I.Width, 'x', I.Height, ' ', I.Empty);
  WriteLn(FindResource(HInstance, 'MAINICON', RT_GROUP_ICON) <> 0, ' ', FindResource(HInstance, PChar(1), RT_ICON) <> 0);
  P := TPicture.Create;
  P.LoadFromResourceName(HInstance, 'PIC');
  WriteLn('picture ', P.Width, 'x', P.Height);
  M := TForm.CreateNew(nil);
  Im := TImage.Create(M);
  Im.Parent := M;
  Im.Picture.Bitmap.LoadFromResourceName(HInstance, 'PIC');
  Bt := TBitBtn.Create(M);
  Bt.Parent := M;
  Bt.Glyph.LoadFromResourceName(HInstance, 'PIC');
  M.Show;
  WriteLn('image ', Im.Picture.Width, 'x', Im.Picture.Height, ' button ', Bt.Glyph.Width, 'x', Bt.Glyph.Height);
  M.Free;
  P.Free;
  I.Free;
  B.Free;
end.
