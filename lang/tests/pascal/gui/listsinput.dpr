program ListsInput;
{ inject: wait:1200;clickw:11,13;wait:200;clickw:11,79;wait:200;clickw:60,101;wait:200;clickw:60,123;wait:200;clickw:60,35;wait:200;clickw:11,13;wait:200;key:4D00;wait:200;clickw:240,60;wait:200;clickw:219,82;wait:200;key:3920;wait:200;clickw:240,12;wait:300;wshot:t-lists.png;close }
{ A13: a tree view, a list view and a status bar in the user's hands }
uses SysUtils, Classes, Controls, ExtCtrls, Forms, ComCtrls;
type
  TF = class(TForm)
    T: TTreeView;
    L: TListView;
    B: TStatusBar;
    constructor Create(AOwner: TComponent); override;
    procedure TChange(Sender: TObject; Node: TTreeNode);
    procedure TChanging(Sender: TObject; Node: TTreeNode; var Allow: Boolean);
    procedure TExpanding(Sender: TObject; Node: TTreeNode; var Allow: Boolean);
    procedure TExpanded(Sender: TObject; Node: TTreeNode);
    procedure TCollapsed(Sender: TObject; Node: TTreeNode);
    procedure LSelect(Sender: TObject; Item: TListItem; Sel: Boolean);
    procedure LCheck(Sender: TObject; Item: TListItem);
    procedure LColumn(Sender: TObject; Col: TListColumn);
    procedure TKey(Sender: TObject; var Key: Word; Shift: TShiftState);
  end;
var F: TF;
constructor TF.Create(AOwner: TComponent);
var N: TTreeNode; I: TListItem; K: Integer;
begin
  inherited Create(AOwner);
  ClientWidth := 420; ClientHeight := 260;
  T := TTreeView.Create(Self); T.Parent := Self; T.SetBounds(0, 0, 200, 200);
  N := T.Items.Add(nil, 'Lazy'); N.HasChildren := True;
  N := T.Items.Add(nil, 'Shut'); T.Items.AddChild(N, 'x');
  N := T.Items.Add(nil, 'No');
  N := T.Items.Add(nil, 'Yes');
  T.OnChange := TChange; T.OnChanging := TChanging; T.OnExpanding := TExpanding; T.OnExpanded := TExpanded; T.OnCollapsed := TCollapsed;
  T.OnKeyDown := TKey;
  L := TListView.Create(Self); L.Parent := Self; L.SetBounds(210, 0, 200, 200); L.ViewStyle := vsReport; L.Checkboxes := True;
  with L.Columns.Add do begin Caption := 'Name'; Width := 90; end;
  with L.Columns.Add do begin Caption := 'Size'; Width := 60; Alignment := taRightJustify; end;
  for K := 1 to 4 do begin I := L.Items.Add; I.Caption := 'row' + IntToStr(K); I.SubItems.Add(IntToStr(K * 11)); end;
  L.OnSelectItem := LSelect; L.OnItemChecked := LCheck; L.OnColumnClick := LColumn;
  B := TStatusBar.Create(Self); B.Parent := Self;
  with B.Panels.Add do begin Text := 'left'; Width := 120; end;
  with B.Panels.Add do begin Text := 'mid'; Width := 80; Alignment := taCenter; end;
  with B.Panels.Add do begin Text := 'flat right'; Bevel := pbNone; Alignment := taRightJustify; end;
end;
procedure TF.TChange(Sender: TObject; Node: TTreeNode); begin if Node = nil then WriteLn('change -') else WriteLn('change ', Node.Text); end;
procedure TF.TChanging(Sender: TObject; Node: TTreeNode; var Allow: Boolean); begin Allow := (Node = nil) or (Node.Text <> 'No'); WriteLn('changing ', Node.Text, ' ', Allow); end;
procedure TF.TExpanding(Sender: TObject; Node: TTreeNode; var Allow: Boolean);
begin
  if (Node.Text = 'Lazy') and (Node.Count = 0) then begin T.Items.AddChild(Node, 'kid1'); T.Items.AddChild(Node, 'kid2'); end;
  Allow := Node.Text <> 'Shut'; WriteLn('expanding ', Node.Text, ' ', Allow);
end;
procedure TF.TExpanded(Sender: TObject; Node: TTreeNode); begin WriteLn('expanded ', Node.Text); end;
procedure TF.TCollapsed(Sender: TObject; Node: TTreeNode); begin WriteLn('collapsed ', Node.Text); end;
procedure TF.LSelect(Sender: TObject; Item: TListItem; Sel: Boolean); begin WriteLn('select ', Item.Caption, ' ', Sel); end;
procedure TF.LCheck(Sender: TObject; Item: TListItem); begin WriteLn('check ', Item.Caption, ' ', Item.Checked); end;
procedure TF.LColumn(Sender: TObject; Col: TListColumn); begin WriteLn('column ', Col.Caption); end;
procedure TF.TKey(Sender: TObject; var Key: Word; Shift: TShiftState); begin if Key = 27 then Close; end;
begin
  Application.Initialize;
  Application.CreateForm(TF, F);
  Application.Run;
end.
