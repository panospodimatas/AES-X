program cds1;
{ TClientDataSet: indexes, keys, ranges, undo, save points, status filter, aggregates, clones }
uses SysUtils, Classes, Variants, Data.DB, Datasnap.DBClient;
type
  TH = class
    procedure Calc(DataSet: TDataSet);
    procedure Agg(A: TAggregate);
    procedure Flt(DataSet: TDataSet; var Accept: Boolean);
  end;
var C, D: TClientDataSet; H: TH; A: TAggregate; AF: TAggregateField; I: Integer; L: TStringList;
procedure TH.Calc(DataSet: TDataSet);
begin DataSet.FieldByName('Total').AsFloat := DataSet.FieldByName('Price').AsFloat * DataSet.FieldByName('Num').AsInteger end;
procedure TH.Agg(A: TAggregate);
begin WriteLn('agg ', A.AggregateName, ' ', VarToStr(A.Value)) end;
procedure TH.Flt(DataSet: TDataSet; var Accept: Boolean);
begin Accept := DataSet.FieldByName('Num').AsInteger > 2 end;
procedure Show(const T: string; S: TClientDataSet);
var B: TBookmark;
begin
  Write(T, ' [', S.RecNo, '/', S.RecordCount, ']:');
  S.DisableControls; B := S.Bookmark; S.First;
  while not S.EOF do begin Write(' ', S.Fields[0].AsString, S.Fields[1].AsString, '(', S.RecNo, ')'); S.Next end;
  S.Bookmark := B; S.EnableControls; WriteLn(' ch=', S.ChangeCount, ' sp=', S.SavePoint);
end;
procedure Try_(const T: string; P: TProc);
begin try P(); WriteLn(T, ' fine') except on E: Exception do WriteLn(T, ': ', E.ClassName, ' ', E.Message) end end;
begin
  H := TH.Create; C := TClientDataSet.Create(nil); D := TClientDataSet.Create(nil);
  Try_('open', procedure begin C.Open end);
  with C.FieldDefs do begin Add('Id', ftInteger, 0, True); Add('Name', ftString, 10); Add('Kind', ftString, 5); Add('Price', ftCurrency); Add('Num', ftInteger) end;
  C.IndexDefs.Add('ByKind', 'Kind;Name', []); C.IndexDefs.Add('ByIdDown', 'Id', [ixDescending]); C.IndexDefs.Add('Pk', 'Id', [ixPrimary]);
  C.CreateDataSet;
  for I := 1 to 8 do C.AppendRecord([I, Chr(Ord('h') - (I * 3) mod 8), 'k' + IntToStr(I mod 3), I * 1.5, I]);
  C.MergeChangeLog;
  Show('all', C); WriteLn('idx <', C.IndexName, '> <', C.IndexFieldNames, '>');
  C.IndexName := 'ByKind'; Show('ByKind', C); WriteLn(C.IndexFieldCount, C.IndexFields[1].FieldName);
  C.IndexName := 'ByIdDown'; Show('down', C);
  C.IndexFieldNames := 'Name'; Show('name', C); WriteLn('idx <', C.IndexName, '> <', C.IndexFieldNames, '>');
  WriteLn(C.FindKey(['c']), C.Fields[0].AsString, C.FindKey(['zz']), C.Fields[0].AsString); C.FindNearest(['cc']); WriteLn(C.Fields[1].AsString); C.FindNearest(['zz']); WriteLn(C.Fields[1].AsString);
  C.SetKey; C.FieldByName('Name').AsString := 'f'; WriteLn(C.GotoKey, C.Fields[1].AsString, Ord(C.State));
  C.SetKey; C.FieldByName('Name').AsString := 'f'; C.KeyExclusive := True; C.GotoNearest; WriteLn(C.Fields[1].AsString);
  C.SetRange(['c'], ['f']); Show('range', C); C.Last; WriteLn(C.Fields[1].AsString, C.RecNo); C.RecNo := 2; WriteLn(C.Fields[1].AsString);
  C.SetRangeStart; C.FieldByName('Name').AsString := 'd'; C.KeyExclusive := True; C.SetRangeEnd; C.FieldByName('Name').AsString := 'g'; C.KeyExclusive := True; C.ApplyRange; Show('excl', C);
  C.Edit; C.FieldByName('Name').AsString := 'a'; C.Post; Show('moved out', C); C.CancelRange; Show('no range', C);
  C.UndoLastChange(True); Show('undone', C); WriteLn(C.Fields[1].AsString);
  C.IndexName := 'ByKind'; C.SetRange(['k1'], ['k1']); Show('k1', C);
  C.SetRange(['k1', 'b'], ['k2', 'c']); Show('k1b-k2c', C); C.CancelRange;
  Try_('dup', procedure begin C.AppendRecord([3, 'x', 'k0']) end); C.Cancel;
  Try_('null', procedure begin C.AppendRecord([Null, 'x', 'k0']) end); C.Cancel;
  C.IndexName := ''; 
  { undo and save points }
  I := C.SavePoint; C.First; C.Delete; C.AppendRecord([20, 'new', 'k9', 1, 1]); C.Edit; C.FieldByName('Name').AsString := 'new2'; C.Post; C.RecNo := 2; C.Edit; C.Fields[1].AsString := 'mod'; C.Post; C.Edit; C.Fields[1].AsString := 'mod2'; C.Post; C.Delete;
  Show('changes', C);
  C.StatusFilter := [usDeleted]; Show('deleted', C); C.StatusFilter := [usInserted]; Show('inserted', C); C.StatusFilter := [usUnmodified]; Show('unmod', C);
  C.StatusFilter := [usDeleted]; C.First; C.RevertRecord; Show('one back', C); C.StatusFilter := []; Show('then', C);
  C.UndoLastChange(True); Show('u1', C); C.UndoLastChange(True); Show('u2', C); C.UndoLastChange(True); Show('u3', C);
  C.SavePoint := I; Show('sp', C); C.CancelUpdates; Show('cancel', C);
  C.LogChanges := False; C.AppendRecord([30, 'nolog', 'k1']); C.Edit; C.Fields[1].AsString := 'nl'; C.Post; Show('nolog', C); C.Delete; Show('nolog2', C); C.LogChanges := True;
  { filter and counting }
  C.Filter := 'Kind = ''k1'''; C.Filtered := True; Show('filter', C); C.Filtered := False; C.Filter := '';
  C.OnFilterRecord := H.Flt; C.Filtered := True; Show('onfilter', C); C.Filtered := False; C.OnFilterRecord := nil;
  { aggregates }
  C.IndexName := 'ByKind'; A := C.Aggregates.Add; A.AggregateName := 'All'; A.Expression := 'SUM(Price * Num) / COUNT(*)'; A.Active := True; A.OnUpdate := H.Agg;
  A := C.Aggregates.Add; A.AggregateName := 'Group'; A.Expression := 'Max(Num)-min(Num) + 1'; A.GroupingLevel := 1; A.IndexName := 'ByKind'; A.Active := True;
  WriteLn(VarIsNull(A.Value)); C.AggregatesActive := True; C.First;
  while not C.EOF do begin Write(C.FieldByName('Kind').AsString, ':', VarToStr(A.Value), ' ', gbFirst in C.GetGroupState(1), gbLast in C.GetGroupState(1), '; '); C.Next end; WriteLn;
  C.Edit; C.FieldByName('Num').AsInteger := 100; C.Post;
  Try_('bad agg', procedure begin A.Expression := 'SUM(Name)'; A.Active := True; WriteLn(VarToStr(A.Value)) end);
  Try_('bad agg2', procedure begin A.Expression := 'Foo(Num)'; A.Active := True; WriteLn(VarToStr(A.Value)) end);
  A.Expression := 'COUNT(Name)'; A.GroupingLevel := 0; WriteLn(VarToStr(A.Value)); C.UndoLastChange(False);
  { clones }
  D.CloneCursor(C, False); Show('clone', D); WriteLn(D.IndexName, D.Aggregates.Count); D.IndexFieldNames := 'Id'; D.FindKey([5]); D.Edit; D.Fields[1].AsString := 'ZZ'; D.Post; Show('orig', C); Show('clone', D);
  C.IndexName := ''; C.Locate('Id', 5, []); WriteLn(C.Fields[1].AsString); C.Delete; Show('clone', D); WriteLn(D.Fields[0].AsString);
  C.AppendRecord([40, 'forty', 'k4']); Show('clone', D);
  { for column titles: any number of indexes }
  for I := 1 to 15 do C.AddIndex('X' + IntToStr(I), C.Fields[I mod 5].FieldName + ';Id', [ixDescending]); C.IndexName := 'X14'; Show('X14', C); C.DeleteIndex('X14'); C.DeleteIndex('X1'); Show('no X14', C);
  L := TStringList.Create; C.GetIndexNames(L); WriteLn(L.CommaText);
  C.Close; Show('clone alone', D); D.Close; 
  C.Open; WriteLn(C.RecordCount, C.FieldCount); C.EmptyDataSet; C.AppendRecord([1, 'a']); C.EmptyDataSet; WriteLn(C.RecordCount, C.ChangeCount);
  L.Free; C.Free; D.Free; H.Free;
end.
