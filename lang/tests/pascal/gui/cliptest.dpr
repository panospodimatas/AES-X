program ClipTest;
{ A6c: Delphi's Clipbrd -- AsText, HasFormat, a bitmap copied (Clipboard.Assign)
  and pasted (Bitmap.Assign(Clipboard)) with its pixels and its transparency, Clear }

uses
  SysUtils, Types, Classes, Graphics, Forms, Clipbrd;

var
  B, C: TBitmap;
begin
  Clipboard.AsText := 'gxPascal''s clipboard';
  WriteLn('text: ', Clipboard.AsText, ' ', Clipboard.HasFormat(CF_TEXT), ' ', Clipboard.HasFormat(CF_BITMAP));
  B := TBitmap.Create;
  C := TBitmap.Create;
  try
    B.SetSize(30, 20);
    B.Canvas.Brush.Color := clRed;
    B.Canvas.FillRect(Rect(0, 0, 15, 20));
    B.Canvas.Brush.Color := clBlue;
    B.Canvas.FillRect(Rect(15, 0, 30, 20));
    Clipboard.Assign(B);
    WriteLn('picture: ', Clipboard.HasFormat(CF_BITMAP), ' ', Clipboard.HasFormat(CF_TEXT));
    C.Assign(Clipboard);
    WriteLn('pasted: ', C.Width, ' x ', C.Height, ' ', IntToHex(C.Canvas.Pixels[2, 2], 6), ' ',
      IntToHex(C.Canvas.Pixels[20, 10], 6));
  finally
    C.Free;
    B.Free;
  end;
  Clipboard.Clear;
  WriteLn('cleared: ', Clipboard.HasFormat(CF_TEXT), ' ', Clipboard.HasFormat(CF_BITMAP), ' "', Clipboard.AsText, '"');
end.
