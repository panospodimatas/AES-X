program viewedit;
{ inject: wait:900;clickw:80,46;wait:800;clickw:80,46;wait:900;ntype:Pear;nkey:0D,0,1C0D;wait:300;clickw:80,65;wait:800;clickw:80,65;wait:900;clickw:60,173;wait:800;clickw:60,173;wait:900;ntype:no;nkey:1B,0,011B;wait:300;clickw:60,173;wait:900;ntype:Main;wait:100;clickw:500,20;wait:400;clickw:80,46;wait:800;dclickw:80,46;wait:900;clickw:500,20;wait:300;close }
{ drawn too: rows and nodes edited in their place: a click on the one already selected; Return and another control keep it, Escape does not }
uses
  Types, SysUtils, Classes, Graphics, Controls, Forms, StdCtrls, ComCtrls;

type
  TMain = class(TForm)
    List: TListView;
    Tree: TTreeView;
    Box: TEdit;
    Done: TButton;
    procedure MayItem(Sender: TObject; Item: TListItem; var AllowEdit: Boolean);
    procedure ItemDone(Sender: TObject; Item: TListItem; var S: string);
    procedure ItemNot(Sender: TObject; Item: TListItem);
    procedure MayNode(Sender: TObject; Node: TTreeNode; var AllowEdit: Boolean);
    procedure NodeDone(Sender: TObject; Node: TTreeNode; var S: string);
    procedure NodeNot(Sender: TObject; Node: TTreeNode);
    procedure Left(Sender: TObject);
    procedure Came(Sender: TObject);
    procedure DoneClick(Sender: TObject);
  end;

procedure TMain.MayItem(Sender: TObject; Item: TListItem; var AllowEdit: Boolean);
begin
  AllowEdit := Item.Caption <> 'Fixed';
  WriteLn('editing ', Item.Caption, ' ', AllowEdit);
end;

procedure TMain.ItemDone(Sender: TObject; Item: TListItem; var S: string);
begin
  WriteLn('edited ', Item.Index, ' ', Item.Caption, ' to ', S);
  S := UpperCase(S);
end;

procedure TMain.ItemNot(Sender: TObject; Item: TListItem);
begin
  WriteLn('not edited ', Item.Caption);
end;

procedure TMain.MayNode(Sender: TObject; Node: TTreeNode; var AllowEdit: Boolean);
begin
  WriteLn('editing node ', Node.Text);
end;

procedure TMain.NodeDone(Sender: TObject; Node: TTreeNode; var S: string);
begin
  WriteLn('edited node ', Node.Text, ' to ', S);
end;

procedure TMain.NodeNot(Sender: TObject; Node: TTreeNode);
begin
  WriteLn('not edited node ', Node.Text);
end;

procedure TMain.Left(Sender: TObject);
begin
  WriteLn('left ', TControl(Sender).Name);
end;

procedure TMain.Came(Sender: TObject);
begin
  WriteLn('came to ', TControl(Sender).Name);
end;

procedure TMain.DoneClick(Sender: TObject);
begin
  WriteLn('button: ', List.Items[0].Caption, ', ', Tree.Items[0].Text, ', editing ', List.IsEditing, ' ', Tree.IsEditing);
end;

var
  M: TMain;
  N: TTreeNode;
  I: TListItem;
  R: TRect;
begin
  Application.Initialize;
  M := TMain.CreateNew(nil);
  M.SetBounds(20, 20, 620, 360);
  M.List := TListView.Create(M);
  M.List.Parent := M;
  M.List.Name := 'List';
  M.List.SetBounds(10, 10, 200, 130);
  M.List.ViewStyle := vsReport;
  M.List.ShowColumnHeaders := True;
  with M.List.Columns.Add do
  begin
    Caption := 'Name';
    Width := 110;
  end;
  with M.List.Columns.Add do
  begin
    Caption := 'Size';
    Width := 60;
  end;
  I := M.List.Items.Add;
  I.Caption := 'Apple';
  I.SubItems.Add('3');
  I := M.List.Items.Add;
  I.Caption := 'Fixed';
  M.List.OnEditing := M.MayItem;
  M.List.OnEdited := M.ItemDone;
  M.List.OnCancelEdit := M.ItemNot;
  M.List.OnEnter := M.Came;
  M.List.OnExit := M.Left;
  M.Tree := TTreeView.Create(M);
  M.Tree.Parent := M;
  M.Tree.Name := 'Tree';
  M.Tree.SetBounds(10, 160, 200, 120);
  N := M.Tree.Items.Add(nil, 'Root');
  M.Tree.Items.AddChild(N, 'Leaf');
  M.Tree.OnEditing := M.MayNode;
  M.Tree.OnEdited := M.NodeDone;
  M.Tree.OnCancelEdit := M.NodeNot;
  M.Tree.OnEnter := M.Came;
  M.Tree.OnExit := M.Left;
  M.Box := TEdit.Create(M);
  M.Box.Parent := M;
  M.Box.SetBounds(240, 24, 120, 24);
  M.Done := TButton.Create(M);
  M.Done.Parent := M;
  M.Done.SetBounds(440, 10, 100, 28);
  M.Done.Caption := 'Done';
  M.Done.OnClick := M.DoneClick;
  R := N.DisplayRect(False);
  WriteLn('node ', R.Top < 10, ' ', R.Right > R.Left);
  M.Show;
  Application.Run;
  WriteLn('end: ', M.List.Items[0].Caption, ', ', M.List.Items[1].Caption, ', ', M.Tree.Items[0].Text);
  M.Free;
end.
