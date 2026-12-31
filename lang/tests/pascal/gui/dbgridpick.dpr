program DBGridPick;
{ inject: wait:1000;clickw:60,50;wait:120;keys:4;clickw:60,90;wait:120;clickw:60,130;wait:120;clickw:60,90;wait:120;keys:0;clickw:60,70;wait:120;keys:1;clickw:60,130;wait:120;keys:0;key:4838,1;wait:120;key:4838,1;wait:120;key:5000;wait:120;key:5032,1;wait:120;key:5032,1;wait:120;key:4838,1;wait:120;key:4838,1;wait:120;key:4838,1;wait:300;key:4700,4;wait:120;downw:60,10;wait:120;movew:120,10;wait:120;movew:250,10;wait:120;upw:250,10;wait:300;close }
{ A13: a data grid's records chosen with Shift and Ctrl, a column dragged by its title }
uses SysUtils, Classes, Types, Graphics, Controls, StdCtrls, Forms, DB, BufDataset, Grids, DBGrids;
type
  TF = class(TForm)
    D, L: TBufDataset; S: TDataSource; G: TDBGrid; Was: string;
    constructor Create(AOwner: TComponent); override;
    procedure Idle(Sender: TObject; var Done: Boolean);
    procedure Moved(Sender: TObject; FromIndex, ToIndex: Longint);
    procedure Button(Sender: TObject);
    procedure Changed(Sender: TField);
  end;
var F: TF;
function FieldOf(D: TDataSet; const N: string; T: TFieldClass): TField;
begin Result := T.Create(D); Result.FieldName := N; end;
constructor TF.Create(AOwner: TComponent);
var J: Integer; X: TField;
begin
  inherited Create(AOwner); ClientWidth := 460; ClientHeight := 260;
  L := TBufDataset.Create(Self); L.FieldDefs.Add('Code', ftInteger); L.FieldDefs.Add('Town', ftString, 20); L.CreateDataset;
  L.AppendRecord([10, 'Athens']); L.AppendRecord([20, 'Patras']); L.AppendRecord([30, 'Volos']); L.First;
  D := TBufDataset.Create(Self);
  FieldOf(D, 'Id', TIntegerField).DataSet := D;
  X := FieldOf(D, 'Name', TStringField); X.Size := 12; X.DataSet := D;
  X := FieldOf(D, 'Code', TIntegerField); X.Visible := False; X.DataSet := D;
  X := FieldOf(D, 'Note', TStringField); X.Size := 12; X.DataSet := D;
  X := FieldOf(D, 'Kind', TStringField); X.Size := 12; X.DataSet := D;
  X := FieldOf(D, 'Town', TStringField); X.Size := 20; X.FieldKind := fkLookup; X.KeyFields := 'Code'; X.LookupDataSet := L;
  X.LookupKeyFields := 'Code'; X.LookupResultField := 'Town'; X.DataSet := D;
  D.CreateDataset;
  for J := 1 to 12 do begin D.Append; D.Fields[0].AsInteger := J; D.Fields[1].AsString := 'n' + IntToStr(J); D.FieldByName('Code').AsInteger := 10 * (J mod 3 + 1); D.Post; end;
  D.First;
  for J := 0 to D.FieldCount - 1 do D.Fields[J].OnChange := Changed;
  S := TDataSource.Create(Self); S.DataSet := D;
  G := TDBGrid.Create(Self); G.Parent := Self; G.SetBounds(0, 0, 460, 250); G.DataSource := S; G.OnColumnMoved := Moved; G.OnEditButtonClick := Button;
  G.Options := G.Options + [dgMultiSelect]; G.Columns.RebuildColumns;
  G.Columns[0].Width := 60; G.Columns[1].Width := 90; G.Columns[2].Width := 80; G.Columns[3].Width := 80; G.Columns[4].Width := 90;
  G.Columns[2].ButtonStyle := cbsEllipsis; G.Columns[3].PickList.CommaText := 'red,green,blue';
  ActiveControl := G; Application.OnIdle := Idle;
end;
procedure TF.Idle(Sender: TObject; var Done: Boolean);
var T: string;
begin
  T := 'at ' + D.FieldByName('Id').AsString + ' chosen ' + IntToStr(G.SelectedRows.Count) + ' this ' + BoolToStr(G.SelectedRows.CurrentRowSelected, 'yes', 'no');
  if (T <> Was) and not G.EditorMode then begin WriteLn(T); Was := T; end;
end;
procedure TF.Moved(Sender: TObject; FromIndex, ToIndex: Longint);
var I: Integer;
begin
  Write('moved ', FromIndex, ' to ', ToIndex, ':');
  for I := 0 to G.Columns.Count - 1 do Write(' ', G.Columns[I].FieldName, ' ', G.Columns[I].Width); WriteLn('; on ', G.SelectedField.FieldName);
end;
procedure TF.Button(Sender: TObject);
begin WriteLn('button in ', G.SelectedField.FieldName); D.Edit; D.FieldByName('Note').AsString := 'noted'; end;
procedure TF.Changed(Sender: TField);
begin WriteLn('  ', Sender.FieldName, ' = ', Sender.AsString, ', town ', D.FieldByName('Town').AsString); end;
begin
  Application.Initialize; Application.CreateForm(TF, F); Application.Run;
  WriteLn(F.D.FieldByName('Kind').AsString, ' ', F.D.FieldByName('Town').AsString, ' ', F.D.FieldByName('Note').AsString);
end.
