program DataCtls;
{ A13: the data controls (DBCtrls, DBGrids), moved and changed by the program }
uses SysUtils, Classes, Variants, Graphics, Controls, StdCtrls, ExtCtrls, Forms, DB, BufDataset, DBCtrls, DBGrids;
type
  TF = class(TForm)
    D, L: TBufDataset;
    S, LS: TDataSource;
    G: TDBGrid;
    E: TDBEdit; T: TDBText; M: TDBMemo; C: TDBCheckBox; R: TDBRadioGroup; B: TDBListBox; O: TDBComboBox;
    K: TDBLookupComboBox; KL: TDBLookupListBox; I: TDBImage; N: TDBNavigator;
    constructor Create(AOwner: TComponent); override;
    procedure Place(A: TControl; X, Y, W, H: Integer);
    procedure Rows(const What: string);
    procedure Show(const What: string);
    procedure Nav(Sender: TObject; Button: TNavigateBtn);
    procedure Changed(Sender: TObject; Field: TField);
  end;
var F: TF;
procedure TF.Place(A: TControl; X, Y, W, H: Integer);
begin
  A.Parent := Self;
  A.SetBounds(X, Y, W, H);
end;
procedure TF.Rows(const What: string);
var X, Y: Integer;
begin
  WriteLn(What, ': col ', G.Col, ' row ', G.Row, ' of ', G.RowCount);
  for Y := 0 to G.RowCount - 1 do
  begin
    Write(' ');
    for X := 0 to G.ColCount - 1 do Write(' [', G.Cells[X, Y], ']');
    WriteLn; Flush(Output);
  end;
end;
procedure TF.Show(const What: string);
begin
  Write(What, ': E=', E.Text, ' T=', T.Caption, ' M=', M.Lines.Count, ' C=', Ord(C.State), ' R=', R.ItemIndex, ' B=', B.ItemIndex, ' O=', O.Text,
    ' K=', K.ItemIndex, ' KL=', KL.ItemIndex, ' I=', I.Picture.Width);
  if D <> nil then WriteLn(' state ', Ord(D.State)); Flush(Output);
end;
procedure TF.Nav(Sender: TObject; Button: TNavigateBtn);
begin
  WriteLn('nav ', Ord(Button), ' at ', D.FieldByName('Name').AsString);
end;
procedure TF.Changed(Sender: TObject; Field: TField);
begin
  if Field <> nil then WriteLn('  field ', Field.FieldName);
end;
constructor TF.Create(AOwner: TComponent);
var J: Integer; P: TBitmap; Q: TMemoryStream;
begin
  inherited Create(AOwner); DecimalSeparator := '.';
  ClientWidth := 640; ClientHeight := 420;
  L := TBufDataset.Create(Self);
  L.FieldDefs.Add('Id', ftInteger); L.FieldDefs.Add('City', ftString, 12); L.CreateDataset;
  L.AppendRecord([10, 'Athens']); L.AppendRecord([20, 'Rome']); L.AppendRecord([30, 'Oslo']);
  D := TBufDataset.Create(Self);
  D.FieldDefs.Add('Id', ftInteger); D.FieldDefs.Add('Name', ftString, 10); D.FieldDefs.Add('Paid', ftBoolean);
  D.FieldDefs.Add('Sort', ftString, 5); D.FieldDefs.Add('Town', ftInteger); D.FieldDefs.Add('Note', ftMemo);
  D.FieldDefs.Add('Pic', ftBlob); D.FieldDefs.Add('Sum', ftCurrency);
  D.CreateDataset;
  for J := 1 to 12 do
    D.AppendRecord([J, 'name' + IntToStr(J), J mod 2 = 0, Chr(64 + (J - 1) mod 3 + 1), (J mod 3 + 1) * 10, 'one'#10'two', Null, J * 1.5]);
  D.First;
  P := TBitmap.Create; P.SetSize(7, 5); Q := TMemoryStream.Create; P.SaveToStream(Q); Q.Position := 0;
  D.Edit; TBlobField(D.FieldByName('Pic')).LoadFromStream(Q); D.Post; P.Free; Q.Free;
  S := TDataSource.Create(Self); LS := TDataSource.Create(Self); LS.DataSet := L;
  G := TDBGrid.Create(Self); Place(G, 0, 0, 400, 146); G.DataSource := S;
  E := TDBEdit.Create(Self); Place(E, 0, 160, 100, 24); E.DataSource := S; E.DataField := 'Name';
  T := TDBText.Create(Self); Place(T, 110, 160, 100, 24); T.DataField := 'Sum'; T.DataSource := S;
  M := TDBMemo.Create(Self); Place(M, 220, 160, 100, 50); M.DataSource := S; M.DataField := 'Note';
  C := TDBCheckBox.Create(Self); Place(C, 330, 160, 100, 24); C.Caption := 'Paid'; C.DataSource := S; C.DataField := 'Paid';
  R := TDBRadioGroup.Create(Self); Place(R, 440, 160, 100, 90); R.Items.CommaText := 'First,Second,Third'; R.Values.CommaText := 'A,B,C'; R.DataSource := S; R.DataField := 'Sort';
  B := TDBListBox.Create(Self); Place(B, 0, 260, 100, 60); B.Items.CommaText := 'A,B,C'; B.DataSource := S; B.DataField := 'Sort';
  O := TDBComboBox.Create(Self); Place(O, 110, 260, 100, 24); O.Items.CommaText := 'A,B,C'; O.DataSource := S; O.DataField := 'Sort';
  K := TDBLookupComboBox.Create(Self); Place(K, 220, 260, 100, 24); K.ListSource := LS; K.KeyField := 'Id'; K.ListField := 'City'; K.DataSource := S; K.DataField := 'Town';
  KL := TDBLookupListBox.Create(Self); Place(KL, 330, 260, 100, 60); KL.DataSource := S; KL.DataField := 'Town'; KL.KeyField := 'Id'; KL.ListField := 'City'; KL.ListSource := LS;
  I := TDBImage.Create(Self); Place(I, 440, 260, 100, 60); I.DataSource := S; I.DataField := 'Pic';
  N := TDBNavigator.Create(Self); Place(N, 0, 340, 300, 28); N.DataSource := S; N.OnClick := Nav; N.ConfirmDelete := False;
  Show('no dataset'); Rows('empty');
end;
var J: Integer;
begin
  Application.Initialize; Application.CreateForm(TF, F);
  with F do
  begin
    S.DataSet := D; Show('open'); Rows('open');
    WriteLn(G.Columns.Count, ' columns ', G.Columns.State = csDefault, ' ', G.Columns[1].Title.Caption, ' ', G.Fields[1].FieldName, ' ', G.SelectedField.FieldName);
    D.Next; Show('next'); D.Last; Show('last'); Rows('last');
    D.First; G.Row := G.Row + 1; Show('row'); G.Col := 3; WriteLn(G.SelectedIndex, ' ', G.SelectedField.FieldName); G.SelectedIndex := 1; WriteLn(G.Col);
    S.OnDataChange := Changed;
    E.SelText := 'X'; Show('typed'); WriteLn(D.FieldByName('Name').AsString, ' ', E.Modified);
    D.Post; Show('posted'); WriteLn(D.FieldByName('Name').AsString, ' ', G.Cells[2, 2]);
    C.Checked := not C.Checked; Show('ticked'); R.ItemIndex := 2; R.Click; Show('radio'); D.Post; WriteLn(D.FieldByName('Sort').AsString, ' ', D.FieldByName('Paid').AsBoolean);
    K.ItemIndex := 1; K.Click; Show('lookup'); WriteLn(D.FieldByName('Town').AsInteger, ' ', K.KeyValue); D.Cancel; Show('cancel');
    KL.KeyValue := 30; WriteLn(D.FieldByName('Town').AsInteger); D.Post;
    O.ItemIndex := 0; O.Change; B.ItemIndex := 1; B.Click; D.Post; WriteLn(D.FieldByName('Sort').AsString);
    M.Lines.Add('three'); M.SelText := 'z'; D.Post; WriteLn(Length(D.FieldByName('Note').AsString) > 8);
    I.Picture.Bitmap.SetSize(9, 9); I.PictureChanged; D.Post; D.Next; D.Prior; WriteLn(I.Picture.Width, ' ', D.FieldByName('Pic').IsNull);
    E.ReadOnly := True; E.SelText := 'no'; Show('read only'); E.ReadOnly := False;
    S.AutoEdit := False; E.SelText := 'no'; Show('no auto edit'); S.AutoEdit := True;
    N.BtnClick(nbLast); N.BtnClick(nbInsert); Show('insert'); D.FieldByName('Id').AsInteger := 99; Rows('insert'); N.BtnClick(nbCancel); N.BtnClick(nbDelete); Rows('deleted');
    N.VisibleButtons := [nbFirst, nbLast];
    G.Options := G.Options - [dgIndicator, dgTitles]; Rows('bare'); G.Options := G.Options + [dgTitles];
    G.Columns.RebuildColumns; G.Columns[0].Title.Caption := 'Number'; G.Columns[2].Visible := False; G.Columns[1].FieldName := 'Sum'; G.Columns[3].Free;
    D.First; Rows('own columns'); G.SelectedIndex := 3; WriteLn(G.SelectedField.FieldName, ' ', G.Columns[1].Alignment = taRightJustify);
    D.FieldByName('Name').FocusControl;
    with G.Columns.Add do begin FieldName := 'Name'; Width := 50; ReadOnly := True; end; Rows('added'); WriteLn(G.ColWidths[G.ColCount - 1]);
    D.FieldByName('Name').DisplayLabel := 'Who'; WriteLn(G.Cells[G.ColCount - 1, 0]);
    G.Height := 86; Rows('lower');
    D.DisableControls; for J := 1 to 5 do D.Delete; D.EnableControls; Rows('fewer');
    D.Close; Show('closed'); Rows('closed'); D.Free; Rows('gone');
    S.Free; WriteLn(G.DataSource = nil, ' ', E.DataSource = nil);
    try E.DataField := 'Nothing'; WriteLn('ok') except on X: Exception do WriteLn(X.ClassName) end;
  end;
end.
