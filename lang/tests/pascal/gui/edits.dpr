program Edits;
{ A13: TEdit's selection, a radio group's items, a bitmap through a stream }
uses SysUtils, Classes, Graphics, Controls, StdCtrls, ExtCtrls, Forms;
type TF = class(TForm) procedure Ch(Sender: TObject); end;
var F: TF; E: TEdit; M: TMemo; R: TRadioGroup; B, C: TBitmap; S: TMemoryStream; N: Integer;
procedure TF.Ch(Sender: TObject); begin Inc(N); end;
begin
  Application.Initialize; Application.CreateForm(TF, F);
  E := TEdit.Create(F); E.Parent := F; E.OnChange := F.Ch; E.Text := 'hello there';
  E.SelStart := 6; E.SelLength := 5; WriteLn(E.SelStart, ' ', E.SelLength, ' [', E.SelText, '] ', E.Modified, ' ', N);
  E.SelText := 'you'; WriteLn(E.Text, ' ', E.Modified, ' ', N); E.MaxLength := 5; WriteLn(E.MaxLength); E.SelectAll; WriteLn(E.SelLength); E.Clear; WriteLn('[', E.Text, '] ', E.Modified);
  M := TMemo.Create(F); M.Parent := F; M.Lines.Add('one'); M.Lines.Add('two'); M.SelStart := 0; M.SelLength := 3; WriteLn(M.SelText, ' ', M.Modified, ' ', M.Lines.Count);
  R := TRadioGroup.Create(F); R.Parent := F; R.Items.Add('Red'); R.Items.Add('Green'); R.ItemIndex := 1; R.Items.Add('Blue'); WriteLn(R.Items.Count, ' ', R.ItemIndex, ' ', R.Items[2]);
  B := TBitmap.Create; B.SetSize(5, 3); B.Canvas.Pixels[4, 2] := clRed; B.Canvas.Pixels[0, 0] := clBlue; S := TMemoryStream.Create; B.SaveToStream(S); WriteLn(S.Size); S.Position := 0;
  C := TBitmap.Create; C.LoadFromStream(S); WriteLn(C.Width, ' ', C.Height, ' ', C.Canvas.Pixels[4, 2] = clRed, ' ', C.Canvas.Pixels[0, 0] = clBlue, ' ', S.Position);
  try C.LoadFromStream(S) except on X: Exception do WriteLn(X.ClassName, ' ', X.Message) end;
  B.Free; C.Free; S.Free;
end.
