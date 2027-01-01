program BigDataInput;
{ inject: wait:1000;clickw:60,40;wait:200;key:5000;wait:200;key:4F00;wait:300;key:4838,1;wait:200;key:4838,1;wait:200;key:4700;wait:300;type:z;wait:300;key:5100;wait:300;close }
{ A13: rows of an OwnerData list asked for as they are drawn, by keys and clicks; a status panel the program draws }
uses SysUtils, Classes, Types, Graphics, Controls, StdCtrls, ComCtrls, Forms;
type
  TF = class(TForm)
    L: TListView; B: TStatusBar; Drew: Integer;
    constructor Create(AOwner: TComponent); override;
    procedure Data(Sender: TObject; Item: TListItem);
    procedure Find(Sender: TObject; AFind: TItemFind; const FindString: string; const FindPosition: TPoint;
      FindData: Pointer; StartIndex: Integer; Direction: TSearchDirection; Wrap: Boolean; var Index: Integer);
    procedure Hint1(Sender: TObject; StartIndex, EndIndex: Integer);
    procedure States(Sender: TObject; StartIndex, EndIndex: Integer; OldState, NewState: TItemStates);
    procedure Sel(Sender: TObject; Item: TListItem; Selected: Boolean);
    procedure Panel(StatusBar: TStatusBar; APanel: TStatusPanel; const Rect: TRect);
  end;
var F: TF; First, Last, HintLast: Integer; Wrong: Boolean;
constructor TF.Create(AOwner: TComponent);
begin
  inherited Create(AOwner); ClientWidth := 360; ClientHeight := 240;
  L := TListView.Create(Self); L.Parent := Self; L.Align := alClient; L.ViewStyle := vsReport; L.MultiSelect := True;
  with L.Columns.Add do begin Caption := 'Row'; Width := 120; end;
  with L.Columns.Add do begin Caption := 'Square'; Width := 120; end;
  L.OwnerData := True; L.OnData := Data; L.OnDataFind := Find; L.OnDataHint := Hint1; L.OnDataStateChange := States; L.OnSelectItem := Sel;
  L.Items.Count := 1000000; ActiveControl := L;
  B := TStatusBar.Create(Self); B.Parent := Self;
  B.Panels.Add.Width := 100; B.Panels[0].Text := 'text';
  with B.Panels.Add do begin Width := 80; Style := psOwnerDraw; Text := 'drawn'; end;
  B.Panels.Add.Text := 'last'; B.OnDrawPanel := Panel;
  First := -1;
end;
procedure TF.Data(Sender: TObject; Item: TListItem);
begin
  Item.Caption := 'row ' + IntToStr(Item.Index); Item.SubItems.Add(IntToStr(Int64(Item.Index) * Item.Index));
  if First < 0 then begin First := Item.Index; WriteLn('asked from ', First); end;
  Last := Item.Index;
end;
procedure TF.Find(Sender: TObject; AFind: TItemFind; const FindString: string; const FindPosition: TPoint;
  FindData: Pointer; StartIndex: Integer; Direction: TSearchDirection; Wrap: Boolean; var Index: Integer);
begin WriteLn('find "', FindString, '" from ', StartIndex); Index := 5000; end;
procedure TF.Hint1(Sender: TObject; StartIndex, EndIndex: Integer);
begin if (EndIndex - StartIndex > 40) or (EndIndex < StartIndex) then Wrong := True; HintLast := EndIndex; end;
procedure TF.States(Sender: TObject; StartIndex, EndIndex: Integer; OldState, NewState: TItemStates);
begin WriteLn('rows ', StartIndex, '..', EndIndex, ' ', isSelected in OldState, ' -> ', isSelected in NewState); end;
procedure TF.Sel(Sender: TObject; Item: TListItem; Selected: Boolean);
begin
  if (Item.Index > 5000) and (Item.Index < 5020) then   { (how many rows a page has is the system's) }
    WriteLn('a page on ', (Item.Index > 5005) and (Item.Index < 5010), ' ', Selected)
  else
    WriteLn('row ', Item.Index, ' "', Item.Caption, '" ', Selected);
end;
procedure TF.Panel(StatusBar: TStatusBar; APanel: TStatusPanel; const Rect: TRect);
begin
  Inc(Drew);
  if Drew = 1 then WriteLn('panel ', APanel.Index, ' ', APanel.Text, ' ', Rect.Left, ' ', Rect.Top, ' ', Rect.Right - Rect.Left, ' ', Rect.Bottom - Rect.Top > 8);
  StatusBar.Canvas.Brush.Color := clLime; StatusBar.Canvas.FillRect(Rect); StatusBar.Canvas.TextOut(Rect.Left + 2, Rect.Top, APanel.Text);
end;
begin
  Application.Initialize; Application.CreateForm(TF, F); Application.Run;
  WriteLn('hints right: ', not Wrong and (HintLast > 5000) and (HintLast < 5100));
end.
