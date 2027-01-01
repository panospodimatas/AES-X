{ hidden: 5000 }
program viewitems;
{ a row's caption, a node's text edited by the program's call; where they are; drawn by the program }
uses
  Types, SysUtils, Classes, Graphics, Controls, Forms, StdCtrls, ExtCtrls, ComCtrls;

type
  TMain = class(TForm)
    List: TListView;
    Tree: TTreeView;
    Clock: TTimer;
    Drawn, Cells, Nodes: Integer;
    procedure Tick(Sender: TObject);
    procedure MayItem(Sender: TObject; Item: TListItem; var AllowEdit: Boolean);
    procedure ItemDone(Sender: TObject; Item: TListItem; var S: string);
    procedure ItemNot(Sender: TObject; Item: TListItem);
    procedure NodeDone(Sender: TObject; Node: TTreeNode; var S: string);
    procedure Row(Sender: TCustomListView; Item: TListItem; State: TCustomDrawState; var DefaultDraw: Boolean);
    procedure Cell(Sender: TCustomListView; Item: TListItem; SubItem: Integer; State: TCustomDrawState;
      var DefaultDraw: Boolean);
    procedure Node(Sender: TCustomTreeView; Node: TTreeNode; State: TCustomDrawState; var DefaultDraw: Boolean);
  end;

procedure TMain.MayItem(Sender: TObject; Item: TListItem; var AllowEdit: Boolean);
begin
  AllowEdit := Item.Index <> 1;
  WriteLn('editing ', Item.Caption, ' ', AllowEdit);
end;

procedure TMain.ItemDone(Sender: TObject; Item: TListItem; var S: string);
begin
  WriteLn('edited ', Item.Caption, ' to ', S);
  S := S + '!';
end;

procedure TMain.ItemNot(Sender: TObject; Item: TListItem);
begin
  WriteLn('not edited ', Item.Caption);
end;

procedure TMain.NodeDone(Sender: TObject; Node: TTreeNode; var S: string);
begin
  WriteLn('edited node ', Node.Text, ' to ', S);
  S := 'Trunk';
end;

procedure TMain.Row(Sender: TCustomListView; Item: TListItem; State: TCustomDrawState; var DefaultDraw: Boolean);
begin
  Inc(Drawn);
  Sender.Canvas.Font.Style := [fsBold];
  Sender.Canvas.Brush.Color := clYellow;
end;

procedure TMain.Cell(Sender: TCustomListView; Item: TListItem; SubItem: Integer; State: TCustomDrawState;
  var DefaultDraw: Boolean);
begin
  Inc(Cells);
  Sender.Canvas.FillRect(Rect(0, 0, 10, 10));
  DefaultDraw := False;
end;

procedure TMain.Node(Sender: TCustomTreeView; Node: TTreeNode; State: TCustomDrawState; var DefaultDraw: Boolean);
begin
  Inc(Nodes);
  Sender.Canvas.Font.Color := clRed;
end;

procedure TMain.Tick(Sender: TObject);
var
  A, B: TRect;
  N: TTreeNode;
begin
  Clock.Enabled := False;
  WriteLn(List.Items[1].EditCaption, ' ', List.IsEditing);
  WriteLn(List.Items[0].EditCaption, ' ', List.IsEditing);
  List.Items[0].CancelEdit;
  WriteLn(List.IsEditing);
  WriteLn(List.Items[0].EditCaption);
  N := Tree.Items[0];
  { (another begun: the first is kept) }
  WriteLn(N.EditText, ' ', List.IsEditing, ' ', Tree.IsEditing);
  N.EndEdit(False);
  WriteLn(Tree.IsEditing, ' ', List.Items[0].Caption, ' ', N.Text);
  { a row gone while it is edited }
  WriteLn(List.Items[2].EditCaption);
  List.Items[2].Delete;
  List.ReadOnly := True;
  A := List.Items[0].DisplayRect(drBounds);
  B := List.Items[1].DisplayRect(drBounds);
  WriteLn(A.Bottom <= B.Top, ' ', B.Bottom - B.Top > 8, ' ', List.Items[0].DisplayRect(drLabel).Right < A.Right);
  A := N.DisplayRect(False);
  B := N.DisplayRect(True);
  WriteLn(A.Left < B.Left, ' ', B.Right < A.Right, ' ', B.Right > B.Left);
  A := N[0].DisplayRect(True);
  WriteLn('closed: ', A.Right - A.Left);
  Close;
end;

var
  M: TMain;
  I: Integer;
  N: TTreeNode;
begin
  Application.Initialize;
  M := TMain.CreateNew(nil);
  M.SetBounds(20, 20, 460, 320);
  M.List := TListView.Create(M);
  M.List.Parent := M;
  M.List.SetBounds(10, 10, 200, 130);
  M.List.ViewStyle := vsReport;
  for I := 0 to 1 do
    with M.List.Columns.Add do
    begin
      Caption := 'C' + IntToStr(I);
      Width := 80;
    end;
  for I := 0 to 2 do
    with M.List.Items.Add do
    begin
      Caption := 'Row' + IntToStr(I);
      SubItems.Add('s');
    end;
  M.List.OnEditing := M.MayItem;
  M.List.OnEdited := M.ItemDone;
  M.List.OnCancelEdit := M.ItemNot;
  M.List.OnCustomDrawItem := M.Row;
  M.List.OnCustomDrawSubItem := M.Cell;
  M.Tree := TTreeView.Create(M);
  M.Tree.Parent := M;
  M.Tree.SetBounds(230, 10, 180, 130);
  N := M.Tree.Items.Add(nil, 'Root');
  M.Tree.Items.AddChild(N, 'Leaf');
  M.Tree.OnEdited := M.NodeDone;
  M.Tree.OnCustomDrawItem := M.Node;
  M.Clock := TTimer.Create(M);
  M.Clock.Interval := 300;
  M.Clock.OnTimer := M.Tick;
  M.Show;
  Application.Run;
  M.Free;
end.
