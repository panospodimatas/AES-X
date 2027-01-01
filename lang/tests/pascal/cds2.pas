program cds2;
{ TClientDataSet: master and detail, aggregate fields, Data, Delta, XMLData and files }
uses SysUtils, Classes, Variants, Data.DB, Datasnap.DBClient;
var M, D, X: TClientDataSet; S: TDataSource; I, J: Integer; AF: TAggregateField; V: OleVariant; F: TField; St: TStringList;
procedure P(const T: string); begin WriteLn(T); Flush(Output) end;
function Ids(C: TClientDataSet): string;
var B: TBookmark;
begin
  Result := ''; B := C.Bookmark; C.First; while not C.EOF do begin Result := Result + ' ' + C.Fields[0].AsString + C.Fields[1].AsString + '=' + C.Fields[2].AsString; C.Next end;
  if C.RecordCount > 0 then C.Bookmark := B; Result := IntToStr(C.RecordCount) + ':' + Result;
end;
begin
  M := TClientDataSet.Create(nil); D := TClientDataSet.Create(nil); X := TClientDataSet.Create(nil); S := TDataSource.Create(nil);
  M.FieldDefs.Add('Id', ftInteger); M.FieldDefs.Add('Name', ftString, 10); M.CreateDataSet; for I := 1 to 3 do M.AppendRecord([I, 'm' + IntToStr(I)]);
  F := TIntegerField.Create(D); F.FieldName := 'Id'; F.DataSet := D; F := TIntegerField.Create(D); F.FieldName := 'Master'; F.DataSet := D; F := TStringField.Create(D); F.FieldName := 'Text'; F.Size := 12; F.DataSet := D;
  F := TFloatField.Create(D); F.FieldName := 'Price'; F.DataSet := D; F := TMemoField.Create(D); F.FieldName := 'Memo'; F.DataSet := D;
  AF := TAggregateField.Create(D); AF.FieldName := 'Total'; AF.Expression := 'Sum(Price)'; AF.Active := True; AF.DisplayFormat := '0.00'; AF.DataSet := D;
  P(IntToStr(D.Fields.Count) + ' ' + IntToStr(D.AggFields.Count));
  D.CreateDataSet; D.AggregatesActive := True;
  for I := 1 to 9 do D.AppendRecord([I, I mod 3 + 1, 't' + IntToStr(I), I / 4, 'memo ' + IntToStr(I)]);
  D.MergeChangeLog; P(Ids(D)); P(D.FieldByName('Total').DisplayText);
  S.DataSet := M; D.IndexFieldNames := 'Master;Id'; D.MasterSource := S; D.MasterFields := 'Id';
  M.First; while not M.EOF do begin P(M.Fields[1].AsString + ' ' + Ids(D) + ' ' + AF.DisplayText); M.Next end;
  D.Append; D.Fields[0].AsInteger := 10; D.Fields[2].AsString := 'new'; D.Post; P(Ids(D) + ' ch ' + IntToStr(D.ChangeCount));
  D.Filter := 'Id > 5'; D.Filtered := True; P(Ids(D) + ' ' + AF.DisplayText); D.Filtered := False;
  M.Close; P(Ids(D)); M.CreateDataSet; M.AppendRecord([1, 'again']); P(Ids(D)); D.MasterSource := nil; P(Ids(D));
  { Data, Delta and XMLData }
  D.RecNo := 2; D.Edit; D.Fields[2].AsString := 'changed'; D.Fields[4].AsString := 'memo with <x>'; D.Post; D.Next; D.Delete;
  V := D.Data; X.Data := V; P(Ids(X) + ' ch ' + IntToStr(X.ChangeCount) + ' ' + X.Fields[4].AsString); X.CancelUpdates; P(Ids(X) + ' ch ' + IntToStr(X.ChangeCount));
  X.Data := D.Delta; P(Ids(X)); X.First; while not X.EOF do begin Write(Ord(X.UpdateStatus), X.Fields[0].AsString, '[', X.Fields[2].AsString, '] '); X.Next end; P('');
  P(D.Delta); X.XMLData := D.XMLData; P(Ids(X) + ' ch ' + IntToStr(X.ChangeCount));
  X.Close; P(VarToStr(VarIsNull(X.Data))); X.Data := D.Data; X.MergeChangeLog; P(VarToStr(VarIsNull(X.Delta)) + IntToStr(X.ChangeCount)); I := X.RecordCount; X.AppendData(D.Data, True); P(IntToStr(I) + ' ' + IntToStr(X.RecordCount) + ' ' + IntToStr(X.ChangeCount));
  { files }
  D.SaveToFile('cd2.xml'); D.SaveToFile('cd2.cds'); St := TStringList.Create; St.LoadFromFile('cd2.xml'); P(Copy(St[0], 1, 60)); St.Free;
  X.Close; X.LoadFromFile('cd2.xml'); P(Ids(X)); X.Close; X.FileName := 'cd2.cds'; X.Open; P(Ids(X) + ' ch ' + IntToStr(X.ChangeCount)); X.First; X.Edit; X.Fields[2].AsString := 'file'; X.Post; X.Close; X.Open; P(Ids(X));
  X.Close; X.FileName := 'none.xml'; X.FieldDefs.Clear; X.Fields.Clear; X.FieldDefs.Add('A', ftInteger); X.Open; X.AppendRecord([5]); X.Close; X.FieldDefs.Clear; X.Open; P(IntToStr(X.RecordCount) + X.Fields[0].AsString); X.Close; DeleteFile('none.xml'); DeleteFile('cd2.xml'); DeleteFile('cd2.cds');
  D.SetOptionalParam('Who', 'me', True); X.FileName := ''; X.Data := D.Data; P(VarToStr(X.GetOptionalParam('Who')) + '|' + VarToStr(X.GetOptionalParam('no'))); X.XMLData := D.XMLData; P(VarToStr(X.GetOptionalParam('Who')));
  X.Free; D.Free; M.Free; S.Free; P('end');
end.
