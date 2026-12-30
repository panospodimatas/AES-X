unit ListsForm;

interface

uses
  SysUtils, Classes, Controls, Forms, ComCtrls;

type
  TListed = class(TForm)
    tree: TTreeView;
    list: TListView;
    bar: TStatusBar;
    procedure FormCreate(Sender: TObject);
    procedure treeChange(Sender: TObject; Node: TTreeNode);
    procedure treeChanging(Sender: TObject; Node: TTreeNode; var AllowChange: Boolean);
    procedure treeExpanding(Sender: TObject; Node: TTreeNode; var AllowExpansion: Boolean);
    procedure treeExpanded(Sender: TObject; Node: TTreeNode);
    procedure treeCollapsed(Sender: TObject; Node: TTreeNode);
    procedure treeDeletion(Sender: TObject; Node: TTreeNode);
    procedure listSelectItem(Sender: TObject; Item: TListItem; Selected: Boolean);
    procedure listDeletion(Sender: TObject; Item: TListItem);
    procedure listColumnClick(Sender: TObject; Column: TListColumn);
    procedure listCompare(Sender: TObject; Item1, Item2: TListItem; Data: Integer; var Compare: Integer);
  private
    procedure Show(const What: string);
    procedure Rows(const What: string);
  end;

var
  Listed: TListed;

implementation

{$R *.xfm}

function Backwards(Node1, Node2: TTreeNode; Data: PtrInt): Integer; stdcall;
begin
  Result := Data * CompareText(Node2.Text, Node1.Text);
end;

function BySecond(Item1, Item2: TListItem; Data: PtrInt): Integer; stdcall;
begin
  Result := StrToInt(Item1.SubItems[0]) - StrToInt(Item2.SubItems[0]);
end;

function NameOf(N: TTreeNode): string;
begin
  if N = nil then
    Result := '-'
  else
    Result := N.Text;
end;

procedure TListed.Show(const What: string);
var
  N: TTreeNode;
begin
  Write(What, ':');
  for N in tree.Items do
    Write(' ', StringOfChar('.', N.Level), N.Text);
  WriteLn;
end;

procedure TListed.Rows(const What: string);
var
  I: TListItem;
  K: Integer;
begin
  Write(What, ':');
  for I in list.Items do
  begin
    Write(' ', I.Index, I.Caption);
    for K := 0 to I.SubItems.Count - 1 do
      Write('/', I.SubItems[K]);
  end;
  WriteLn;
end;

procedure TListed.treeChange(Sender: TObject; Node: TTreeNode);
begin
  WriteLn('  change ', NameOf(Node));
end;

procedure TListed.treeChanging(Sender: TObject; Node: TTreeNode; var AllowChange: Boolean);
begin
  AllowChange := NameOf(Node) <> 'Never';
  WriteLn('  changing ', NameOf(Node), ' ', AllowChange);
end;

procedure TListed.treeExpanding(Sender: TObject; Node: TTreeNode; var AllowExpansion: Boolean);
begin
  { a node that said it had children: they come now }
  if (Node.Text = 'Later') and (Node.Count = 0) then
  begin
    tree.Items.AddChild(Node, 'One');
    tree.Items.AddChild(Node, 'Two');
  end;
  AllowExpansion := Node.Text <> 'Shut';
  WriteLn('  expanding ', Node.Text, ' ', AllowExpansion);
end;

procedure TListed.treeExpanded(Sender: TObject; Node: TTreeNode);
begin
  WriteLn('  expanded ', Node.Text, ' ', Node.Count);
end;

procedure TListed.treeCollapsed(Sender: TObject; Node: TTreeNode);
begin
  WriteLn('  collapsed ', Node.Text);
end;

procedure TListed.treeDeletion(Sender: TObject; Node: TTreeNode);
begin
  if Node.Data <> nil then
  begin
    WriteLn('  gone ', Node.Text, ' ', TStringList(Node.Data).Count);
    TStringList(Node.Data).Free;
  end
  else
    WriteLn('  gone ', Node.Text);
end;

procedure TListed.listSelectItem(Sender: TObject; Item: TListItem; Selected: Boolean);
begin
  WriteLn('  select ', Item.Caption, ' ', Selected);
end;

procedure TListed.listDeletion(Sender: TObject; Item: TListItem);
begin
  WriteLn('  gone ', Item.Caption);
end;

procedure TListed.listColumnClick(Sender: TObject; Column: TListColumn);
begin
  WriteLn('  column ', Column.Index, ' ', Column.Caption);
end;

procedure TListed.listCompare(Sender: TObject; Item1, Item2: TListItem; Data: Integer; var Compare: Integer);
begin
  Compare := CompareText(Item2.Caption, Item1.Caption);
end;

procedure TListed.FormCreate(Sender: TObject);
var
  Fruit, Apple, N, Late: TTreeNode;
  I: TListItem;
  L: TStringList;
  C: TListColumn;
  P: TStatusPanel;
  K: Integer;
  M: TStringStream;
begin
  { ---- nodes: the form's, then the program's }
  Show('form');
  Fruit := tree.Items[0];
  Apple := Fruit[0];
  WriteLn(Fruit = tree.Items.GetFirstNode, ' ', Apple.Parent = Fruit, ' ', Apple.Text, ' ', Fruit.Count, ' ', tree.Items.Count, ' ',
    Apple.Level, ' ', Fruit[1].Index, ' ', tree.Items[3].AbsoluteIndex);
  N := tree.Items.Add(Fruit, 'Roots');
  tree.Items.AddChild(N, 'Carrot');
  tree.Items.AddChildFirst(N, 'Beet');
  tree.Items.Insert(N, 'Herbs');
  tree.Items.AddFirst(nil, 'All');
  tree.Items.Insert(Fruit[1], 'Banana');
  L := TStringList.Create;
  L.Add('a');
  L.Add('b');
  tree.Items.AddChildObject(Apple, 'Pippin', L);
  Show('added');
  WriteLn(Fruit.GetNextSibling.Text, ' ', Fruit.GetPrevSibling.Text, ' ', Fruit.GetFirstChild.Text, ' ', Fruit.GetLastChild.Text, ' ',
    NameOf(Fruit.GetLastChild.GetNextSibling), ' ', Fruit.GetLastChild.GetNext.Text, ' ', N.GetPrev.Text, ' ', Apple[0].HasAsParent(Fruit),
    ' ', Fruit.HasAsParent(Apple), ' ', Fruit.IndexOf(Apple), ' ', Fruit.IndexOf(N));
  { opened and closed }
  Fruit.Expand(False);
  WriteLn(Fruit.Expanded, ' ', Apple.IsVisible, ' ', Apple[0].IsVisible, ' ', Apple.GetNextVisible.Text);
  Late := tree.Items.Add(nil, 'Later');
  Late.HasChildren := True;
  WriteLn(Late.HasChildren, ' ', Late.Count);
  Late.Expanded := True;
  N := tree.Items.Add(nil, 'Shut');
  tree.Items.AddChild(N, 'Never');
  N.Expand(False);
  WriteLn(Late.Expanded, ' ', N.Expanded);
  { the selection }
  tree.Selected := Apple[0];
  WriteLn(tree.Selected.Text, ' ', Apple.Expanded, ' ', Apple[0].Selected);
  tree.Selected := N[0];
  WriteLn(tree.Selected.Text);
  Apple.Collapse(False);
  WriteLn(tree.Selected.Text);
  { moved, sorted }
  Apple.MoveTo(Late, naAddChildFirst);
  Late.MoveTo(Apple, naAddChild);
  Fruit.MoveTo(nil, naAdd);
  Show('moved');
  tree.AlphaSort;
  Show('sorted');
  tree.Items.CustomSort(Backwards, 1, False);
  Show('backwards');
  tree.CustomSort(@Backwards, -1);
  { deleted: its children with it, each told }
  tree.Selected := Late[0][0];
  Late.Delete;
  WriteLn(NameOf(tree.Selected), ' ', tree.Items.Count);
  N.DeleteChildren;
  N.Free;
  Show('deleted');
  M := TStringStream.Create('');
  try
    tree.SaveToStream(M);
    WriteLn(StringReplace(StringReplace(M.DataString, sLineBreak, '|', [rfReplaceAll]), #9, '>', [rfReplaceAll]));
    tree.OnDeletion := nil;
    M.Position := 0;
    tree.LoadFromStream(M);
  finally
    M.Free;
  end;
  Show('loaded');
  tree.SortType := stText;
  tree.Items.Add(nil, 'Grain');
  Show('kept sorted');
  tree.Items[0].Text := 'Zucchini';
  Show('renamed');
  try
    tree.Items[99].Text := 'x';
  except
    on E: EListError do
      WriteLn(E.Message);
  end;

  { ---- rows and columns }
  WriteLn(list.Columns.Count, ' ', list.Columns[0].Caption, ' ', list.Columns[1].Caption, ' ', list.Columns[1].Width, ' ',
    Ord(list.Columns[1].Alignment), ' ', list.ViewStyle = vsReport);
  for K := 1 to 5 do
  begin
    I := list.Items.Add;
    I.Caption := Chr(Ord('f') - K);
    I.SubItems.Add(IntToStr(K * 7 mod 10));
    I.SubItems.Add('s' + IntToStr(K));
    I.Data := Pointer(PtrInt(K));
  end;
  Rows('rows');
  I := list.Items[1];
  I.SubItems[0] := '42';
  I.SubItems.Delete(1);
  list.Items.Insert(0).Caption := 'z';
  Rows('changed');
  WriteLn(I.Index, ' ', list.Items.IndexOf(I), ' ', PtrInt(I.Data), ' ', list.Items[0].Data = nil);
  list.Items[0].Delete;
  I.Selected := True;
  list.Items[3].Selected := True;
  WriteLn(list.Selected.Caption, ' ', list.ItemIndex, ' ', list.SelCount, ' ', I.Selected);
  list.AlphaSort;
  Rows('sorted');
  WriteLn(list.Selected.Caption, ' ', list.ItemIndex);
  list.CustomSort(@BySecond, 0);
  Rows('by second');
  list.OnCompare := listCompare;
  list.AlphaSort;
  Rows('by OnCompare');
  list.MultiSelect := True;
  list.Items[0].Selected := True;
  list.Items[4].Selected := True;
  WriteLn(list.SelCount, ' ', list.GetNextItem(list.Selected, sdBelow, [isSelected]).Caption);
  list.Selected := nil;
  WriteLn(list.SelCount, ' ', list.Selected = nil);
  list.Checkboxes := True;
  list.Items[2].Checked := True;
  WriteLn(list.Items[2].Checked, ' ', list.Items[1].Checked, ' ', list.FindCaption(0, 'A', False, True, False).Index, ' ',
    list.FindCaption(0, 'q', False, True, True) = nil, ' ', list.FindData(0, Pointer(PtrInt(3)), True, False).Caption);
  C := list.Columns.Add;
  C.Caption := 'Third';
  C.Width := ColumnHeaderWidth;
  WriteLn(list.Columns.Count, ' ', C.Width > 20, ' ', C.Index);
  C.Index := 0;
  list.Columns[2].Free;
  WriteLn(list.Columns.Count, ' ', list.Columns[0].Caption, ' ', list.Columns[1].Caption, ' ', list.Columns[1].Width);
  list.Items.Delete(0);
  list.OnDeletion := nil;
  list.Items.Clear;
  WriteLn(list.Items.Count, ' ', list.Selected = nil);

  { ---- panels }
  WriteLn(bar.Panels.Count, ' ', bar.Panels[0].Text, ' ', bar.Panels[0].Width, ' ', bar.Panels[1].Text, ' ', Ord(bar.Panels[1].Alignment),
    ' ', bar.Panels[2].Text, ' ', bar.Panels[2].Bevel = pbNone, ' ', bar.Panels[0].Bevel = pbLowered);
  P := bar.Panels.Insert(1);
  P.Text := 'New';
  P.Width := 33;
  bar.Panels[0].Text := 'Ready';
  bar.Panels.Delete(3);
  for K := 0 to bar.Panels.Count - 1 do
    Write(bar.Panels[K].Text, ' ', bar.Panels[K].Width, '; ');
  WriteLn(bar.SimplePanel);
  bar.SimplePanel := True;
  bar.SimpleText := 'Busy';
  WriteLn(bar.SimplePanel, ' ', bar.SimpleText);

  { ---- made by the program, freed by it }
  with TTreeView.Create(Self) do
  begin
    Parent := Self;
    Items := tree.Items;
    WriteLn(Items.Count = tree.Items.Count, ' ', Items[1].Text);
    Free;
  end;
  tree.OnDeletion := treeDeletion;
end;

end.
