{ hidden: 6000 }
program BigData;
{ A13: a list view that has none of its rows (OwnerData): they are asked for as they show (drawn: bigdatainput) }
uses SysUtils, Classes, Types, Graphics, Controls, StdCtrls, ComCtrls, ExtCtrls, Forms;
type
  TF = class(TForm)
    L: TListView; T: TTimer; Asked, Hi: Integer; Quiet: Boolean;
    constructor Create(AOwner: TComponent); override;
    procedure Data(Sender: TObject; Item: TListItem);
    procedure Find(Sender: TObject; AFind: TItemFind; const FindString: string; const FindPosition: TPoint;
      FindData: Pointer; StartIndex: Integer; Direction: TSearchDirection; Wrap: Boolean; var Index: Integer);
    procedure Hint1(Sender: TObject; StartIndex, EndIndex: Integer);
    procedure States(Sender: TObject; StartIndex, EndIndex: Integer; OldState, NewState: TItemStates);
    procedure Sel(Sender: TObject; Item: TListItem; Selected: Boolean);
    procedure Tick(Sender: TObject);
  end;
var F: TF;
constructor TF.Create(AOwner: TComponent);
begin
  inherited Create(AOwner); ClientWidth := 360; ClientHeight := 240;
  L := TListView.Create(Self); L.Parent := Self; L.Align := alClient; L.ViewStyle := vsReport;
  with L.Columns.Add do begin Caption := 'Row'; Width := 120; end;
  with L.Columns.Add do begin Caption := 'Square'; Width := 120; end;
  L.OwnerData := True; L.OnData := Data; L.OnDataFind := Find; L.OnDataHint := Hint1; L.OnDataStateChange := States; L.OnSelectItem := Sel;
  T := TTimer.Create(Self); T.Interval := 300; T.OnTimer := Tick;
end;
procedure TF.Data(Sender: TObject; Item: TListItem);
begin
  Inc(Asked);
  if Item.Index > Hi then Hi := Item.Index;
  Item.Caption := 'row ' + IntToStr(Item.Index); Item.SubItems.Add(IntToStr(Int64(Item.Index) * Item.Index)); Item.ImageIndex := Item.Index mod 3;
end;
procedure TF.Find(Sender: TObject; AFind: TItemFind; const FindString: string; const FindPosition: TPoint;
  FindData: Pointer; StartIndex: Integer; Direction: TSearchDirection; Wrap: Boolean; var Index: Integer);
begin
  WriteLn('find ', Ord(AFind), ' "', FindString, '" from ', StartIndex, ' ', Wrap);
  if Copy(FindString, 1, 4) = 'row ' then Index := StrToIntDef(Copy(FindString, 5, 20), -1);
end;
procedure TF.Hint1(Sender: TObject; StartIndex, EndIndex: Integer);
begin
  if EndIndex - StartIndex > 40 then WriteLn('a hint of too many rows');
end;
procedure TF.States(Sender: TObject; StartIndex, EndIndex: Integer; OldState, NewState: TItemStates);
begin WriteLn('rows ', StartIndex, '..', EndIndex, ' ', isSelected in OldState, ' -> ', isSelected in NewState); end;
procedure TF.Sel(Sender: TObject; Item: TListItem; Selected: Boolean);
begin WriteLn('row ', Item.Index, ' "', Item.Caption, '" ', Selected); end;
procedure TF.Tick(Sender: TObject);
var I: TListItem; N, K: Integer;
begin
  T.Enabled := False;
  WriteLn('owner data ', L.OwnerData, ' ', L.Items.Count);
  L.Items.Count := 2000000; L.Repaint; Application.ProcessMessages;
  WriteLn(L.Items.Count, ' rows; asked for none that do not show: ', Hi < 40);
  WriteLn(L.Items[1234567].Caption, ' ', L.Items[1234567].SubItems[0], ' ', L.Items[1234567].ImageIndex, ' ', L.Items[1234567].Index);
  I := L.Items[5]; WriteLn(I = L.Items[6], ' ', I.Index);
  Asked := 0;
  L.ItemIndex := 1999999; L.Repaint; Application.ProcessMessages;
  WriteLn('selected ', L.Selected.Caption, ' ', L.ItemIndex, ' ', L.SelCount, ' few asked: ', Asked < 100);
  I := L.FindCaption(10, 'row 777', False, True, False); WriteLn(I.Index, ' ', I.Caption);
  WriteLn(L.FindCaption(10, 'nothing', True, True, False) = nil, ' ', L.FindData(3, Pointer(8), False, True) = nil);
  L.ItemIndex := -1;
  L.MultiSelect := True;
  L.Items[3].Selected := True; L.Items[4].Selected := True; L.Items[9].Selected := True;
  WriteLn('chosen ', L.SelCount);
  L.Selected := nil;
  L.Items.Count := 20; L.SelectAll; L.Items[7].Selected := False; WriteLn('chosen ', L.SelCount);
  I := L.Selected; N := 0;
  while I <> nil do begin Inc(N, I.Index); I := L.GetNextItem(I, sdAll, [isSelected]); end;
  WriteLn('sum ', N);
  L.Checkboxes := True; L.Items[2].Checked := True; WriteLn(L.Items[2].Checked, ' ', L.Items[3].Checked);
  K := 0; for I in L.Items do Inc(K, Length(I.Caption)); WriteLn('letters ', K);
  L.UpdateItems(0, 3); L.AlphaSort; L.Items.Add; WriteLn(L.Items.Count); L.Items.Delete(0); WriteLn(L.Items.Count);
  L.Clear; WriteLn(L.Items.Count);
  L.OwnerData := False; with L.Items.Add do begin Caption := 'own'; SubItems.Add('x'); end;
  WriteLn(L.Items.Count, ' ', L.Items[0].Caption, ' ', L.Items[0].SubItems[0], ' ', L.OwnerData);
  L.OwnerData := True; L.Items.Count := 3; L.Repaint; Application.ProcessMessages; WriteLn(L.Items.Count, ' ', L.Items[2].Caption);
  Close;
end;
begin
  Application.Initialize; Application.CreateForm(TF, F); Application.Run;
end.
