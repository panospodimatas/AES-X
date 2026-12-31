{ hidden: 6000 }
program DBGridMore;
{ A13: a data grid's chosen records (SelectedRows), its columns moved, a string grid's too }
uses SysUtils, Classes, Types, Graphics, Controls, StdCtrls, Forms, ExtCtrls, DB, BufDataset, Grids, DBGrids;
type
  TSG = class(TStringGrid) end;
  TF = class(TForm)
    D: TBufDataset; S: TDataSource; G: TDBGrid; SG: TStringGrid; T: TTimer;
    constructor Create(AOwner: TComponent); override;
    procedure Show1(const What: string);
    procedure Moved(Sender: TObject; FromIndex, ToIndex: Longint);
    procedure Tick(Sender: TObject);
  end;
var F: TF;
constructor TF.Create(AOwner: TComponent);
var J: Integer;
begin
  inherited Create(AOwner); ClientWidth := 420; ClientHeight := 380;
  D := TBufDataset.Create(Self);
  D.FieldDefs.Add('Id', ftInteger); D.FieldDefs.Add('Name', ftString, 10); D.FieldDefs.Add('City', ftString, 10); D.CreateDataset;
  for J := 1 to 30 do D.AppendRecord([J, 'name' + IntToStr(J), 'city' + IntToStr(J mod 4)]);
  D.First;
  S := TDataSource.Create(Self); S.DataSet := D;
  G := TDBGrid.Create(Self); G.Parent := Self; G.SetBounds(0, 0, 400, 190); G.DataSource := S;
  G.Options := G.Options + [dgMultiSelect]; G.OnColumnMoved := Moved;
  SG := TStringGrid.Create(Self); SG.Parent := Self; SG.SetBounds(0, 200, 400, 150); SG.OnColumnMoved := Moved;
  T := TTimer.Create(Self); T.Interval := 300; T.OnTimer := Tick;
end;
procedure TF.Show1(const What: string);
var I: Integer; B: TBookmark; L: string;
begin
  L := ''; B := D.Bookmark;
  for I := 0 to G.SelectedRows.Count - 1 do begin D.Bookmark := G.SelectedRows[I]; L := L + ' ' + D.FieldByName('Id').AsString; end;
  D.Bookmark := B; WriteLn(What, ':', L, ' (', G.SelectedRows.Count, ') at ', D.FieldByName('Id').AsInteger);
end;
procedure TF.Moved(Sender: TObject; FromIndex, ToIndex: Longint);
begin WriteLn(Sender.ClassName, ' column ', FromIndex, ' to ', ToIndex); end;
procedure TF.Tick(Sender: TObject);
var I, K: Integer; B, C: TBookmark;
begin
  T.Enabled := False;
  Show1('none');
  D.RecNo := 5; G.SelectedRows.CurrentRowSelected := True; D.RecNo := 2; G.SelectedRows.CurrentRowSelected := True;
  D.RecNo := 28; G.SelectedRows.CurrentRowSelected := True; Show1('three');
  WriteLn(G.SelectedRows.CurrentRowSelected); D.RecNo := 3; WriteLn(G.SelectedRows.CurrentRowSelected);
  B := D.Bookmark; WriteLn(G.SelectedRows.IndexOf(B), ' ', G.SelectedRows.Find(B, K), ' ', K);
  D.RecNo := 5; B := D.Bookmark; WriteLn(G.SelectedRows.IndexOf(B));
  D.Delete; Show1('one deleted'); WriteLn(D.BookmarkValid(B), ' ', D.RecordCount);
  D.RecNo := 9; G.SelectedRows.CurrentRowSelected := True; G.SelectedRows.Delete;
  Show1('those deleted'); WriteLn(D.RecordCount);
  D.First; while not D.EOF do begin if D.RecNo mod 5 = 0 then G.SelectedRows.CurrentRowSelected := True; D.Next; end; Show1('fifths');
  G.Options := G.Options - [dgMultiSelect]; Show1('off');
  G.SelectedField := D.FieldByName('Name'); G.Columns[1].Width := 77;
  WriteLn(G.SelectedIndex, ' ', G.Columns[1].FieldName);
  G.Columns.RebuildColumns; G.Columns[2].PickList.CommaText := 'one,two'; G.Columns[2].DropDownRows := 3; G.Columns[2].ButtonStyle := cbsAuto;
  G.Columns[2].Index := 0; for I := 0 to 2 do Write(G.Columns[I].FieldName, ' '); WriteLn(G.Columns[0].PickList.Count);
  D.Close; D.Open; Show1('open');
  with SG do
  begin
    for I := 0 to 4 do begin Cells[I, 0] := 'c' + IntToStr(I); Cells[I, 2] := IntToStr(I * I); ColWidths[I] := 40 + I; Objects[I, 2] := TObject(PtrInt(I * 10)); end;
    Col := 2; Options := Options + [goColMoving];
  end;
  TSG(SG).MoveColumn(1, 3);
  for I := 0 to 4 do Write(SG.Cells[I, 0], ' ', SG.Cells[I, 2], ' ', SG.ColWidths[I], ' ', PtrInt(SG.Objects[I, 2]), '; '); WriteLn(SG.Col);
  TSG(SG).MoveColumn(4, 1);
  for I := 0 to 4 do Write(SG.Cells[I, 0], ' ', SG.Cells[I, 2], ' ', SG.ColWidths[I], ' ', PtrInt(SG.Objects[I, 2]), '; '); WriteLn(SG.Col);
  Close;
end;
begin
  Application.Initialize; Application.CreateForm(TF, F); Application.Run;
end.
