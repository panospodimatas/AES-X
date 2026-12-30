program StringGrid;
{ inject: wait:1000;clickw:50,70;wait:200;key:3C00;wait:100;type:ab;key:1C0D;wait:200;clickw:200,12;wait:200;key:5000;wait:200;clickw:300,70;wait:200;close }
{ A13: a string grid as Delphi has it }
uses SysUtils, Classes, Types, Graphics, Controls, Forms, Grids;
type
  TF = class(TForm)
    G: TStringGrid;
    constructor Create(AOwner: TComponent); override;
    procedure Sel(Sender: TObject; ACol, ARow: Longint; var Can: Boolean);
    procedure SetText(Sender: TObject; ACol, ARow: Longint; const Value: string);
    procedure GetText(Sender: TObject; ACol, ARow: Longint; var Value: string);
    procedure Fixed(Sender: TObject; ACol, ARow: Longint);
    procedure Draw(Sender: TObject; ACol, ARow: Longint; Rect: TRect; State: TGridDrawState);
    procedure Click1(Sender: TObject);
  end;
var F: TF; Drawn: Integer;
constructor TF.Create(AOwner: TComponent);
var I: Integer; L: TStringList; R: TRect; C, W: Longint; O: TGridOption;
begin
  inherited Create(AOwner); ClientWidth := 420; ClientHeight := 240;
  G := TStringGrid.Create(Self); G.Parent := Self; G.SetBounds(0, 0, 400, 200);
  G.ColCount := 4; G.RowCount := 12; G.DefaultRowHeight := 20;
  for O := Low(TGridOption) to High(TGridOption) do if O in G.Options then Write(Ord(O), ' '); WriteLn;
  G.Options := G.Options + [goEditing, goColSizing, goTabs];
  WriteLn(goEditing in G.Options, ' ', goRowSelect in G.Options);
  G.ColWidths[0] := 30; G.ColWidths[2] := 120;
  WriteLn(G.ColWidths[0], ' ', G.ColWidths[1], ' ', G.ColWidths[2], ' ', G.RowHeights[3]);
  L := TStringList.Create; L.Add('x'); L.AddObject('Name', L); L.Add('City'); G.Rows[0] := L;
  WriteLn(G.Rows[0].CommaText, ' ', G.Objects[1, 0] = L, ' ', G.Objects[2, 0] = nil);
  G.Rows[0].Objects[1] := nil; WriteLn(G.Objects[1, 0] = nil);
  L.Free;
  for I := 1 to 11 do begin G.Cells[0, I] := IntToStr(I); G[1, I] := 'n' + IntToStr(I); end;
  WriteLn(G.Cols[1].Count, ' ', G.Cols[1][3], ' ', G.Cols[2].Add('Rome'), ' ', G.Cells[2, 1]);
  G.Cols[2].Clear; WriteLn('[', G.Cells[2, 0], ']'); G.Cells[2, 0] := 'City';
  try G.Rows[1].Delete(0) except on E: Exception do WriteLn(E.Message) end;
  R := G.CellRect(1, 2); WriteLn(R.Left, ' ', R.Top, ' ', R.Right, ' ', R.Bottom);
  G.MouseToCell(40, 45, C, W); WriteLn(C, ' ', W); G.MouseToCell(2000, 45, C, W); WriteLn(C, ' ', W);
  WriteLn(G.TopRow, ' ', G.LeftCol, ' ', G.VisibleRowCount, ' ', G.VisibleColCount);
  G.TopRow := 3; WriteLn(G.TopRow, ' ', G.CellRect(1, 1).Bottom); G.TopRow := 99; WriteLn(G.TopRow); G.TopRow := 1;
  G.OnSelectCell := Sel; G.OnSetEditText := SetText; G.OnGetEditText := GetText; G.OnFixedCellClick := Fixed; G.OnDrawCell := Draw; G.OnClick := Click1;
  G.Row := 2; WriteLn(G.Col, ' ', G.Row); G.Col := 3; WriteLn(G.Col, ' ', G.Row, ' ', G.Selection.Left, ' ', G.Selection.Bottom);
  G.Col := 1; WriteLn(G.EditorMode); 
end;
procedure TF.Sel(Sender: TObject; ACol, ARow: Longint; var Can: Boolean); begin Can := ACol <> 3; WriteLn('select ', ACol, ' ', ARow, ' ', Can); end;
procedure TF.SetText(Sender: TObject; ACol, ARow: Longint; const Value: string); begin WriteLn('set ', ACol, ' ', ARow, ' ', Value); end;
procedure TF.GetText(Sender: TObject; ACol, ARow: Longint; var Value: string); begin WriteLn('get ', ACol, ' ', ARow, ' ', Value); Value := Value + '!'; end;
procedure TF.Fixed(Sender: TObject; ACol, ARow: Longint); begin WriteLn('fixed ', ACol, ' ', ARow); end;
procedure TF.Click1(Sender: TObject); begin WriteLn('click ', G.Col, ' ', G.Row); end;
procedure TF.Draw(Sender: TObject; ACol, ARow: Longint; Rect: TRect; State: TGridDrawState);
begin
  Inc(Drawn);
  if (ACol = 2) and (ARow = 3) then begin G.Canvas.Brush.Color := clYellow; G.Canvas.FillRect(Rect); G.Canvas.TextOut(Rect.Left + 4, Rect.Top + 2, 'drawn'); end;
end;
begin
  Application.Initialize; Application.CreateForm(TF, F); Application.Run; WriteLn('drawn ', Drawn > 0);
end.
