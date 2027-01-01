{ hidden: 5000 }
program delphinames;
{ the small units Delphi's programs name }
uses
  {$IFDEF WINDOWS}Winapi.ShellAPI,{$ENDIF}
  System.SysUtils, System.Classes, System.UITypes, System.ImageList, System.Actions, Vcl.ImgList, Vcl.ToolWin, Vcl.Imaging.pngimage, Vcl.Imaging.jpeg, Vcl.XPMan,
  Vcl.Graphics, Vcl.Controls, Vcl.Dialogs, Vcl.Forms, Vcl.StdCtrls, Vcl.ComCtrls, Vcl.ExtCtrls;
var
  C: TColorRec; A: TAlphaColorRec; B: TMsgDlgButtons; F: TFontStyles; P: TPngImage; I: TImageIndex; X: TColor; W: TWindowState;
begin
  C := TColors.Orange; WriteLn(IntToHex(Integer(C), 8), ' ', C.R, ' ', C.G, ' ', C.B, ' ', C.Color = clWebOrange);
  A := TAlphaColors.Orange; WriteLn(IntToHex(A.Color, 8), ' ', A.A, ' ', A.R, ' ', A.G, ' ', A.B); A.A := 128; WriteLn(IntToHex(TAlphaColor(A), 8));
  B := [TMsgDlgBtn.mbYes, mbNo]; WriteLn(mbYes in B, ' ', mbOK in B, ' ', B = mbYesNo);
  F := [TFontStyle.fsBold, fsItalic]; WriteLn(fsBold in F, ' ', System.UITypes.TFontStyle.fsUnderline in F);
  X := TColorRec.Red; WriteLn(X = clRed, ' ', IsPositiveResult(mrYes), ' ', vkF5, ' ', vkReturn, ' ', VK_RETURN, ' ', crHourGlass);
  P := TPngImage.Create; WriteLn(P.ClassName, ' ', P is TGraphic); P.Free;
  I := -1; W := TWindowState.wsMaximized; WriteLn(I, ' ', Ord(W), ' ', Ord(TCloseAction.caFree), ' ', Ord(bsSizeToolWin), ' ', Ord(ebBottom), ' ', Ord(ssBoth));
  {$IFDEF WINDOWS}WriteLn(SEE_MASK_NOCLOSEPROCESS, ' ', ShellExecute(0, 'open', 'Z:\no such file.xyz', nil, nil, 0) <= 32);{$ELSE}WriteLn('64 TRUE');{$ENDIF}
end.
