{ hidden: 5000 }
program panels;
{ A flow panel and a grid panel: where they put what is in them }

uses
  SysUtils, Classes, Types, Controls, Forms, StdCtrls, ExtCtrls;

type
  TMain = class(TForm)
  end;

var
  M: TMain;
  F: TFlowPanel;
  G: TGridPanel;
  B: array[0..6] of TPanel;
  I: Integer;
  S: TFlowStyle;
  T: TPanel;
  R: TRect;

function At(C: TControl): string;
begin
  Result := Format('%d,%d %dx%d', [C.Left, C.Top, C.Width, C.Height]);
end;

function Box(AParent: TWinControl; W, H: Integer): TPanel;
begin
  Result := TPanel.Create(M);
  Result.SetBounds(0, 0, W, H);
  Result.Parent := AParent;
end;

procedure Show(const What: string; First, Last: Integer);
var
  K: Integer;
begin
  Write(What, ':');
  for K := First to Last do
    Write(' [', At(B[K]), ']');
  WriteLn;
end;

procedure Cells;
var
  K: Integer;
begin
  for K := 0 to G.ControlCollection.Count - 1 do
    with G.ControlCollection[K] do
      Write(' ', Control.Tag, '@', Column, ',', Row, '+', ColumnSpan, 'x', RowSpan);
  WriteLn;
end;

begin
  Application.Initialize;
  M := TMain.CreateNew(nil);
  M.SetBounds(0, 0, 500, 400);
  F := TFlowPanel.Create(M);
  F.BevelOuter := bvNone;
  F.SetBounds(0, 0, 200, 150);
  F.Parent := M;
  for I := 0 to 3 do
    B[I] := Box(F, 60 + I * 10, 20 + I * 5);
  for S := Low(TFlowStyle) to High(TFlowStyle) do
  begin
    F.FlowStyle := S;
    Show('flow ' + IntToStr(Ord(S)), 0, 3);
  end;
  F.FlowStyle := fsLeftRightTopBottom;
  F.AutoWrap := False;
  Show('no wrap', 0, 3);
  F.AutoWrap := True;
  F.SetControlIndex(B[3], 0);
  WriteLn('index ', F.GetControlIndex(B[3]), ' ', F.GetControlIndex(B[0]), ' ', F.GetControlIndex(G));
  Show('the last first', 0, 3);
  F.SetControlIndex(B[3], 2);
  Show('and third', 0, 3);
  F.SetControlIndex(B[3], 3);
  B[1].Visible := False;
  Show('one hidden', 0, 3);
  B[1].Visible := True;
  B[1].Margins.SetBounds(5, 6, 7, 8);
  B[1].AlignWithMargins := True;
  Show('margins', 0, 3);
  F.Width := 400;
  Show('wider', 0, 3);

  G := TGridPanel.Create(M);
  G.BevelOuter := bvNone;
  G.SetBounds(0, 0, 200, 100);
  G.Parent := M;
  WriteLn('grid ', G.ColumnCollection.Count, 'x', G.RowCollection.Count, ' cells ', G.CellCount);
  for I := 0 to 3 do
  begin
    B[I] := Box(G, 40, 20);
    B[I].Tag := I;
  end;
  Show('each in its cell', 0, 3);
  B[1].Anchors := [];
  B[2].Align := alClient;
  B[3].Anchors := [akRight, akBottom];
  Show('placed', 0, 3);
  B[3].Anchors := [akLeft, akRight];
  B[0].Align := alBottom;
  Show('placed again', 0, 3);
  Cells;
  B[4] := Box(G, 30, 25);
  B[4].Tag := 4;
  WriteLn('a fifth: ', G.RowCollection.Count, ' rows, ', Ord(G.RowCollection[2].SizeStyle));
  Show('now', 0, 4);
  with G.ColumnCollection do
  begin
    Items[0].SizeStyle := ssAbsolute;
    Items[0].Value := 50;
    with Add do
    begin
      SizeStyle := ssPercent;
      Value := 25;
    end;
  end;
  for I := 0 to G.ColumnCollection.Count - 1 do
    Write(' ', G.ColumnCollection[I].Size);
  for I := 0 to G.RowCollection.Count - 1 do
    Write(' ', G.RowCollection[I].Size);
  WriteLn;
  G.ControlCollection[2].SetLocation(1, 0);
  G.ControlCollection[2].ColumnSpan := 2;
  G.ControlCollection[2].RowSpan := 2;
  Cells;
  Show('spans', 0, 4);
  R := G.CellRect[2, 1];
  WriteLn('cell ', R.Left, ',', R.Top, ',', R.Right, ',', R.Bottom, ' ', G.CellSize[0, 2].X, 'x', G.CellSize[0, 2].Y);
  WriteLn('at 2,1: ', G.ControlCollection.Controls[2, 1].Tag, ', at 0,0: ', G.ControlCollection.Controls[0, 0].Tag,
    ', empty: ', G.IsRowEmpty(2), ' ', G.IsColumnEmpty(1));
  B[2].Free;
  Cells;
  G.ControlCollection.RemoveControl(B[1]);
  B[3].Parent := F;
  Cells;
  T := TPanel.Create(M);
  T.Tag := 9;
  G.ControlCollection.AddControl(T, 2);
  T.Parent := G;
  Cells;
  G.ExpandStyle := emFixedSize;
  for I := 5 to 6 do
  begin
    B[I] := Box(G, 10, 10);
    B[I].Tag := I;
  end;
  Cells;
  try
    G.ControlCollection.AddControl(G);
  except
    on E: Exception do
      WriteLn(E.ClassName);
  end;
  G.ExpandStyle := emAddColumns;
  while G.ControlCollection.Count < G.CellCount do
    Box(G, 12, 12);
  Box(G, 35, 15);
  WriteLn('columns ', G.ColumnCollection.Count, ', the last ', G.ColumnCollection[G.ColumnCollection.Count - 1].Size);
  G.Free;
  M.Free;
  WriteLn('done');
end.
