program natviews;
{ inject: wait:900;nclickw:60,20;wait:200;nkey:27,0,4D00;wait:200;nkey:28,0,5000;wait:200;nclickw:60,85;wait:200;ntype:n;wait:200;nclickw:240,60;wait:200;nkey:28,0,5000;wait:150;nkey:20,0,3920;wait:200;nclickw:219,82;wait:200;nclickw:230,20;wait:200;nclickw:60,190;wait:200;nkey:23,0,4F00;wait:300;nkey:26,0,4800;wait:200;nclickw:260,200;wait:100;nkey:27,0,4D00;wait:200;wshot:natviews.png;close }
{ Windows's own tree views and list views (elsewhere AESXCL's) }

uses
  SysUtils, Classes, Graphics, Controls, StdCtrls, ExtCtrls, ComCtrls, Forms;

type
  TMain = class(TForm)
    procedure TreeChange(Sender: TObject; Node: TTreeNode);
    procedure Expanded(Sender: TObject; Node: TTreeNode);
    procedure Collapsed(Sender: TObject; Node: TTreeNode);
    procedure Select(Sender: TObject; Item: TListItem; Selected: Boolean);
    procedure Checked(Sender: TObject; Item: TListItem);
    procedure Column(Sender: TObject; AColumn: TListColumn);
    procedure Data(Sender: TObject; Item: TListItem);
  end;

var
  Main: TMain;
  Tree: TTreeView;
  List, Big, Icons: TListView;
  Pictures: TImageList;
  Picture: TBitmap;
  Root, Sub: TTreeNode;
  I: Integer;

procedure TMain.TreeChange(Sender: TObject; Node: TTreeNode);
begin
  if Node <> nil then
    WriteLn('tree ', Node.Text);
end;

procedure TMain.Expanded(Sender: TObject; Node: TTreeNode);
begin
  WriteLn('expanded ', Node.Text);
end;

procedure TMain.Collapsed(Sender: TObject; Node: TTreeNode);
begin
  WriteLn('collapsed ', Node.Text);
end;

procedure TMain.Select(Sender: TObject; Item: TListItem; Selected: Boolean);
begin
  if Selected then
    WriteLn('select ', (Sender as TComponent).Name, ' ', Item.Index, ' ', Item.Caption);
end;

procedure TMain.Checked(Sender: TObject; Item: TListItem);
begin
  WriteLn('check ', Item.Index, ' ', Item.Checked);
end;

procedure TMain.Column(Sender: TObject; AColumn: TListColumn);
begin
  WriteLn('column ', AColumn.Caption);
end;

procedure TMain.Data(Sender: TObject; Item: TListItem);
begin
  Item.Caption := 'row ' + IntToStr(Item.Index);
  Item.SubItems.Add(IntToStr(Item.Index * 2));
end;

function View(const AName: string; X, Y, W, H: Integer): TListView;
begin
  Result := TListView.Create(Main);
  Result.Parent := Main;
  Result.Name := AName;
  Result.SetBounds(X, Y, W, H);
  Result.OnSelectItem := Main.Select;
end;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Main.Caption := 'Views';
  Main.ClientWidth := 480;
  Main.ClientHeight := 330;
  Pictures := TImageList.Create(Main);
  for I := 0 to 2 do
  begin
    Picture := TBitmap.Create;
    Picture.SetSize(16, 16);
    case I of
      0: Picture.Canvas.Brush.Color := clRed;
      1: Picture.Canvas.Brush.Color := clGreen;
      2: Picture.Canvas.Brush.Color := clBlue;
    end;
    Picture.Canvas.FillRect(Rect(0, 0, 16, 16));
    Pictures.Add(Picture, nil);
    Picture.Free;
  end;
  Tree := TTreeView.Create(Main);
  Tree.Parent := Main;
  Tree.SetBounds(10, 10, 180, 130);
  Tree.Images := Pictures;
  Root := Tree.Items.Add(nil, 'first');
  Root.ImageIndex := 0;
  Tree.Items.AddChild(Root, 'one').ImageIndex := 1;
  Sub := Tree.Items.AddChild(Root, 'two');
  Sub.ImageIndex := 2;
  Tree.Items.AddChild(Sub, 'deep');
  Tree.Items.Add(nil, 'second');
  Tree.Items.Add(nil, 'Ελληνικά é & co');
  for I := 1 to 10 do
    Tree.Items.Add(nil, 'node ' + IntToStr(I));
  Tree.OnChange := Main.TreeChange;
  Tree.OnExpanded := Main.Expanded;
  Tree.OnCollapsed := Main.Collapsed;
  List := View('List', 210, 10, 260, 130);
  List.ViewStyle := vsReport;
  List.CheckBoxes := True;
  List.SmallImages := Pictures;
  List.Columns.Add.Caption := 'Name';
  List.Columns.Add.Caption := 'Size';
  List.Columns[0].Width := 130;
  List.Columns[1].Width := 80;
  List.Columns[1].Alignment := taRightJustify;
  for I := 1 to 4 do
    with List.Items.Add do
    begin
      Caption := 'item ' + IntToStr(I);
      SubItems.Add(IntToStr(I * 100));
      ImageIndex := I - 1;
    end;
  List.OnItemChecked := Main.Checked;
  List.OnColumnClick := Main.Column;
  Big := View('Big', 10, 150, 180, 120);
  Big.ViewStyle := vsReport;
  Big.Columns.Add.Caption := 'Big';
  Big.Columns.Add.Caption := 'Twice';
  Big.Columns[0].Width := 90;
  Big.Columns[1].Width := 60;
  Big.GridLines := True;
  Big.OwnerData := True;
  Big.OnData := Main.Data;
  Big.Items.Count := 100000;
  Icons := View('Icons', 210, 150, 260, 120);
  Icons.ViewStyle := vsSmallIcon;
  Icons.SmallImages := Pictures;
  for I := 1 to 9 do
    with Icons.Items.Add do
    begin
      Caption := 'icon ' + IntToStr(I);
      ImageIndex := I mod 3;
    end;
  Main.ActiveControl := Tree;
  Application.Run;
  WriteLn(Tree.Selected.Text, ' ', List.ItemIndex, ' ', Big.ItemIndex, ' ', Big.TopItem.Index, ' ', Icons.ItemIndex);
end.
