program viewdraw;
{ inject: wait:900;clickw:80,46;wait:400;clickw:70,173;wait:400;close }
{ drawn too: rows, cells and nodes drawn by the program: in its colours and style, over them, or wholly }
uses
  Types, SysUtils, Classes, Graphics, Controls, Forms, StdCtrls, ComCtrls;

type
  TMain = class(TForm)
    List, Own: TListView;
    Tree: TTreeView;
    Said: TStringList;
    procedure Say(const S: string);
    procedure View(Sender: TCustomListView; const ARect: TRect; var DefaultDraw: Boolean);
    procedure Row(Sender: TCustomListView; Item: TListItem; State: TCustomDrawState; var DefaultDraw: Boolean);
    procedure Cell(Sender: TCustomListView; Item: TListItem; SubItem: Integer; State: TCustomDrawState;
      var DefaultDraw: Boolean);
    procedure Drawn(Sender: TCustomListView; Item: TListItem; Rect: TRect; State: TOwnerDrawState);
    procedure Node(Sender: TCustomTreeView; Node: TTreeNode; State: TCustomDrawState; var DefaultDraw: Boolean);
    procedure After(Sender: TCustomTreeView; Node: TTreeNode; State: TCustomDrawState; Stage: TCustomDrawStage;
      var PaintImages, DefaultDraw: Boolean);
  end;

{ each thing once: how often a window is painted is the system's }
procedure TMain.Say(const S: string);
begin
  if Said.IndexOf(S) < 0 then
    Said.Add(S);
end;

procedure TMain.View(Sender: TCustomListView; const ARect: TRect; var DefaultDraw: Boolean);
begin
  Say('view ' + BoolToStr((ARect.Right > 150) and (ARect.Bottom > 80), True));
  Sender.Canvas.Brush.Color := $00E0FFE0;
  Sender.Canvas.FillRect(Rect(ARect.Right - 40, ARect.Bottom - 30, ARect.Right, ARect.Bottom));
end;

procedure TMain.Row(Sender: TCustomListView; Item: TListItem; State: TCustomDrawState; var DefaultDraw: Boolean);
begin
  Say('row ' + Item.Caption + ' ' + BoolToStr(cdsSelected in State, True) + ' ' + BoolToStr(cdsFocused in State, True));
  if Item.Index = 1 then
  begin
    Sender.Canvas.Font.Color := clRed;
    Sender.Canvas.Font.Style := [fsBold];
  end
  else if Item.Index = 2 then
    Sender.Canvas.Brush.Color := clYellow;
end;

procedure TMain.Cell(Sender: TCustomListView; Item: TListItem; SubItem: Integer; State: TCustomDrawState;
  var DefaultDraw: Boolean);
var
  R: TRect;
begin
  Say('cell ' + IntToStr(Item.Index) + ' ' + IntToStr(SubItem));
  if SubItem = 1 then
    Sender.Canvas.Font.Color := clBlue
  else if Item.Index = 0 then
  begin
    { a bar of its own in place of the text }
    R := Item.DisplayRect(drBounds);
    DefaultDraw := False;
    Sender.Canvas.Brush.Color := clGreen;
    Sender.Canvas.FillRect(Rect(R.Left + 134, R.Top + 4, R.Left + 164, R.Bottom - 4));
  end;
end;

procedure TMain.Drawn(Sender: TCustomListView; Item: TListItem; Rect: TRect; State: TOwnerDrawState);
begin
  Say('own ' + Item.Caption + ' ' + BoolToStr(odSelected in State, True));
  Sender.Canvas.Brush.Color := $00FFE0C0;
  Sender.Canvas.FillRect(Rect);
  Sender.Canvas.TextOut(Rect.Left + 20, Rect.Top + 1, '<' + Item.Caption + '>');
end;

procedure TMain.Node(Sender: TCustomTreeView; Node: TTreeNode; State: TCustomDrawState; var DefaultDraw: Boolean);
begin
  Say('node ' + Node.Text + ' ' + BoolToStr(cdsSelected in State, True));
  if Node.Level = 1 then
  begin
    Sender.Canvas.Font.Color := clGreen;
    Sender.Canvas.Font.Style := [fsItalic, fsUnderline];
  end;
end;

procedure TMain.After(Sender: TCustomTreeView; Node: TTreeNode; State: TCustomDrawState; Stage: TCustomDrawStage;
  var PaintImages, DefaultDraw: Boolean);
var
  R: TRect;
begin
  if Stage <> cdPostPaint then
    Exit;
  Say('after ' + Node.Text);
  R := Node.DisplayRect(True);
  Sender.Canvas.Brush.Color := clRed;
  Sender.Canvas.FillRect(Rect(R.Right + 4, R.Top + 4, R.Right + 12, R.Bottom - 4));
end;

var
  M: TMain;
  N: TTreeNode;
  I: Integer;

procedure Column(L: TListView; const S: string; W: Integer);
var
  C: TListColumn;
begin
  C := L.Columns.Add;
  C.Caption := S;
  C.Width := W;
end;

begin
  Application.Initialize;
  M := TMain.CreateNew(nil);
  M.SetBounds(20, 20, 460, 340);
  M.Said := TStringList.Create;
  M.List := TListView.Create(M);
  M.List.Parent := M;
  M.List.SetBounds(10, 10, 200, 130);
  M.List.ViewStyle := vsReport;
  Column(M.List, 'Name', 80);
  Column(M.List, 'Size', 50);
  Column(M.List, 'Bar', 50);
  for I := 0 to 3 do
    with M.List.Items.Add do
    begin
      Caption := 'Row' + IntToStr(I);
      SubItems.Add(IntToStr(I * 10));
      SubItems.Add('x');
    end;
  M.List.OnCustomDraw := M.View;
  M.List.OnCustomDrawItem := M.Row;
  M.List.OnCustomDrawSubItem := M.Cell;
  M.Own := TListView.Create(M);
  M.Own.Parent := M;
  M.Own.SetBounds(230, 10, 200, 130);
  M.Own.ViewStyle := vsReport;
  Column(M.Own, 'Own', 150);
  M.Own.Items.Add.Caption := 'One';
  M.Own.Items.Add.Caption := 'Two';
  M.Own.OnDrawItem := M.Drawn;
  M.Own.OwnerDraw := True;
  M.Tree := TTreeView.Create(M);
  M.Tree.Parent := M;
  M.Tree.SetBounds(10, 160, 200, 120);
  N := M.Tree.Items.Add(nil, 'Root');
  M.Tree.Items.AddChild(N, 'Leaf');
  M.Tree.Items.AddChild(N, 'Twig');
  M.Tree.FullExpand;
  M.Tree.OnCustomDrawItem := M.Node;
  M.Tree.OnAdvancedCustomDrawItem := M.After;
  M.Show;
  Application.Run;
  M.Said.Sort;
  for I := 0 to M.Said.Count - 1 do
    WriteLn(M.Said[I]);
  M.Said.Free;
  M.Free;
end.
