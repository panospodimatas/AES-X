program DBGridInput;
{ inject: wait:1000;clickw:60,50;wait:200;key:3C00;wait:200;type:ab;key:1C0D;wait:200;key:5000;wait:200;key:0F09;wait:200;clickw:100,12;wait:200;clickw:100,90;wait:200;clickw:100,90;wait:200;key:0E08;type:Q;wait:200;key:5000;wait:300;key:011B;wait:200;key:4700,4;wait:200;key:4F00,4;wait:200;key:5000;wait:200;key:5000;wait:200;type:7;wait:200;key:011B;wait:200;key:011B;wait:300;clickw:16,214;wait:300;clickw:75,214;wait:300;clickw:110,250;wait:200;type:zz;wait:200;clickw:200,250;wait:300;clickw:225,214;wait:300;close }
{ A13: a data grid, a navigator and data edits by keys and clicks }
uses SysUtils, Classes, Graphics, Controls, StdCtrls, Forms, DB, BufDataset, Grids, DBCtrls, DBGrids;
type
  TF = class(TForm)
    D: TBufDataset; S: TDataSource; G: TDBGrid; N: TDBNavigator; E: TDBEdit; C: TDBCheckBox;
    constructor Create(AOwner: TComponent); override;
    procedure Title(Column: TColumn);
    procedure Cell(Column: TColumn);
    procedure Enter1(Sender: TObject);
    procedure Leave1(Sender: TObject);
    procedure Nav(Sender: TObject; Button: TNavigateBtn);
    procedure State(Sender: TObject);
    procedure Draw(Sender: TObject; const Rect: TRect; DataCol: Integer; Column: TColumn; State: TGridDrawState);
  end;
var F: TF;
constructor TF.Create(AOwner: TComponent);
var J: Integer;
begin
  inherited Create(AOwner); DecimalSeparator := '.'; ClientWidth := 420; ClientHeight := 280;
  D := TBufDataset.Create(Self);
  D.FieldDefs.Add('Id', ftInteger); D.FieldDefs.Add('Name', ftString, 10); D.FieldDefs.Add('Paid', ftBoolean); D.FieldDefs.Add('Sum', ftCurrency); D.CreateDataset;
  for J := 1 to 12 do D.AppendRecord([J, 'name' + IntToStr(J), J mod 2 = 0, J * 1.5]);
  D.First;
  S := TDataSource.Create(Self); S.DataSet := D;
  G := TDBGrid.Create(Self); G.Parent := Self; G.SetBounds(0, 0, 400, 190); G.DataSource := S;
  G.Columns.RebuildColumns; G.Columns[0].Width := 40; G.Columns[1].Width := 120; G.Columns[1].Color := clInfoBk; G.Columns[0].Alignment := taCenter; G.Columns[3].Title.Alignment := taRightJustify;
  G.OnTitleClick := Title; G.OnCellClick := Cell; G.OnColEnter := Enter1; G.OnColExit := Leave1; G.OnDrawColumnCell := Draw;
  N := TDBNavigator.Create(Self); N.Parent := Self; N.SetBounds(0, 200, 300, 28); N.DataSource := S; N.OnClick := Nav;
  E := TDBEdit.Create(Self); E.Parent := Self; E.SetBounds(0, 240, 150, 24); E.DataSource := S; E.DataField := 'Name';
  C := TDBCheckBox.Create(Self); C.Parent := Self; C.SetBounds(190, 240, 100, 24); C.Caption := 'Paid'; C.DataSource := S; C.DataField := 'Paid';
  S.OnStateChange := State; ActiveControl := G;
end;
procedure TF.Title(Column: TColumn); begin WriteLn('title ', Column.FieldName); end;
procedure TF.Cell(Column: TColumn); begin WriteLn('cell ', Column.FieldName, ' ', D.RecNo); end;
procedure TF.Enter1(Sender: TObject); begin WriteLn('enter ', G.SelectedField.FieldName); end;
procedure TF.Leave1(Sender: TObject); begin WriteLn('leave ', G.SelectedField.FieldName); end;
procedure TF.Nav(Sender: TObject; Button: TNavigateBtn); begin WriteLn('nav ', Ord(Button), ' at ', D.RecNo, ' ', D.FieldByName('Name').AsString); end;
procedure TF.State(Sender: TObject); begin WriteLn('state ', Ord(D.State), ' at ', D.RecNo, ' ', D.FieldByName('Name').AsString); end;
procedure TF.Draw(Sender: TObject; const Rect: TRect; DataCol: Integer; Column: TColumn; State: TGridDrawState);
begin
  if (DataCol = 3) and (D.FieldByName('Sum').AsCurrency > 5) then
  begin
    if not (gdSelected in State) then G.Canvas.Font.Color := clRed;
    G.DefaultDrawColumnCell(Rect, DataCol, Column, State);
  end;
end;
begin
  Application.Initialize; Application.CreateForm(TF, F); Application.Run;
end.
