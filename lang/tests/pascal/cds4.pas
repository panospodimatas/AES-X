program cds4;
// not: tos (SQLite isn't built for the Atari)
{ TClientDataSet and TDataSetProvider with SQLDB: changes, conflicts, transactions, events }
uses SysUtils, Classes, Variants, Data.DB, Datasnap.DBClient, Datasnap.Provider, SQLDB, SQLite3Conn;
type TH = class
    procedure Err(DataSet: TCustomClientDataSet; E: EReconcileError; UpdateKind: TUpdateKind; var Action: TReconcileAction);
    procedure Before(Sender: TObject; SourceDS: TDataSet; DeltaDS: TCustomClientDataSet; UpdateKind: TUpdateKind; var Applied: Boolean);
    procedure After(Sender: TObject; SourceDS: TDataSet; DeltaDS: TCustomClientDataSet; UpdateKind: TUpdateKind);
    procedure Log(Sender: TSQLConnection; EventType: TDBEventType; const Msg: string);
    procedure UErr(Sender: TObject; DataSet: TCustomClientDataSet; E: EUpdateError; UpdateKind: TUpdateKind; var Response: TResolverResponse);
  end;
var C: TSQLite3Connection; T: TSQLTransaction; Q: TSQLQuery; P: TDataSetProvider; D, M: TClientDataSet; H: TH; Act: TReconcileAction; Res: TResolverResponse; I: Integer;
procedure W(const S: string); begin WriteLn(S); Flush(Output) end;
procedure TH.Err; begin W('  error ' + IntToStr(Ord(UpdateKind)) + ' ' + DataSet.Fields[0].AsString + ': ' + E.Message); Action := Act end;
procedure TH.UErr; begin W('  uerr ' + E.Message); Response := Res end;
procedure TH.Before; begin if (UpdateKind = ukInsert) and VarIsNull(DeltaDS.FieldByName('Id').NewValue) then DeltaDS.FieldByName('Id').NewValue := 77 end;
procedure TH.After; begin W('  after ' + IntToStr(Ord(UpdateKind)) + ' ' + VarToStr(DeltaDS.Fields[0].NewValue)) end;
procedure TH.Log; begin if (EventType in [detExecute, detCommit, detRollBack]) then W('  sql ' + Trim(Msg)) end;
function Ids(X: TDataSet): string;
var B: TBookmark;
begin
  Result := IntToStr(X.RecordCount) + ':'; B := X.Bookmark; X.First; while not X.EOF do begin Result := Result + ' ' + X.Fields[0].AsString + X.Fields[1].AsString + '=' + X.Fields[2].AsString + '/' + X.Fields[3].AsString; X.Next end; X.Bookmark := B;
end;
procedure Table; begin Q.SQL.Text := 'select * from t order by id'; Q.Open; W('table ' + Ids(Q)); Q.Close; T.Commit; Q.SQL.Text := 'select * from t where id > :low order by id' end;
procedure Try_(const S: string; Proc: TProc); begin try Proc(); W(S + ' fine') except on E: Exception do W(S + ': ' + E.ClassName + ' ' + E.Message) end end;
begin
  H := TH.Create; C := TSQLite3Connection.Create(nil); T := TSQLTransaction.Create(nil); Q := TSQLQuery.Create(nil); C.DatabaseName := ':memory:'; C.Transaction := T; Q.Database := C;
  P := TDataSetProvider.Create(nil); D := TClientDataSet.Create(nil); M := TClientDataSet.Create(nil); P.DataSet := Q;
  C.ExecuteDirect('create table t (id integer primary key, name varchar(10) not null, price double, note text, dt datetime)');
  for I := 1 to 5 do C.ExecuteDirect(Format('insert into t values (%d, ''n%d'', %d.5, ''note %d'', ''2027-01-0%d 10:20:30'')', [I, I, I, I, I])); T.Commit;
  Q.SQL.Text := 'select * from t where id > :low order by id';
  D.SetProvider(P); D.FetchParams; W(IntToStr(D.Params.Count) + D.Params[0].Name); D.Params[0].AsInteger := 0; D.Open; W(Ids(D) + ' ' + BoolToStr(Q.Active, True) + BoolToStr(T.Active, True) + ' ' + D.Fields[4].AsString);
  for I := 0 to D.FieldCount - 1 do Write(D.Fields[I].FieldName, ' ', D.Fields[I].ClassName, ' ', pfInKey in D.Fields[I].ProviderFlags, '; '); W('');
  C.OnLog := H.Log; C.LogEvents := LogAllEvents;
  D.Edit; D.Fields[1].AsString := 'one'; D.Fields[3].AsString := 'new note'; D.Post; D.Next; D.Delete; D.AppendRecord([6, 'six', 6.5]); 
  W('errors ' + IntToStr(D.ApplyUpdates(0)) + ' ch ' + IntToStr(D.ChangeCount)); Table;
  { conflicts }
  P.UpdateMode := upWhereChanged; C.ExecuteDirect('update t set name = ''other'' where id = 3'); T.Commit; D.OnReconcileError := H.Err; Act := raSkip;
  D.Locate('id', 3, []); D.Edit; D.Fields[1].AsString := 'mine'; D.Post; D.Locate('id', 4, []); D.Edit; D.Fields[2].AsFloat := 44; D.Post; D.AppendRecord([1, 'dup']);
  W('errors ' + IntToStr(D.ApplyUpdates(0)) + ' ch ' + IntToStr(D.ChangeCount)); Table;
  W('errors ' + IntToStr(D.ApplyUpdates(-1)) + ' ch ' + IntToStr(D.ChangeCount)); Table; Act := raCancel; 
  W('errors ' + IntToStr(D.ApplyUpdates(-1)) + ' ch ' + IntToStr(D.ChangeCount)); W(Ids(D));
  { events }
  P.BeforeUpdateRecord := H.Before; P.AfterUpdateRecord := H.After; P.Options := [poPropogateChanges]; D.Append; D.Fields[1].AsString := 'auto'; D.Post; W(IntToStr(D.ApplyUpdates(0))); W(Ids(D)); P.BeforeUpdateRecord := nil; P.AfterUpdateRecord := nil;
  P.OnUpdateError := H.UErr; D.AppendRecord([1, 'd1']); D.AppendRecord([3, 'd2']); Res := rrAbort; W('abort ' + IntToStr(D.ApplyUpdates(-1)) + ' ' + IntToStr(D.ChangeCount)); Res := rrIgnore; W('ignore ' + IntToStr(D.ApplyUpdates(-1)) + ' ' + IntToStr(D.ChangeCount)); P.OnUpdateError := nil;
  Table; D.Refresh; W('refreshed ' + Ids(D));
  { in the user's transaction }
  T.StartTransaction; D.Edit; D.Fields[1].AsString := 'temp'; D.Post; W('own ' + IntToStr(D.ApplyUpdates(0)) + BoolToStr(T.Active, True)); T.Rollback; Table;
  { limits }
  P.Options := [poReadOnly]; D.Edit; D.Fields[1].AsString := 'ro'; D.Post; Try_('readonly', procedure begin D.ApplyUpdates(0) end); P.Options := [poDisableEdits]; Act := raCancel; W(IntToStr(D.ApplyUpdates(0))); P.Options := [];
  Try_('command', procedure begin D.Close; D.Params.Clear; D.CommandText := 'select count(*) as n from t'; D.Open end); P.Options := [poAllowCommandText]; D.Open; W(D.Fields[0].AsString); D.Close; D.CommandText := 'delete from t where id = 77'; D.Execute; D.CommandText := ''; Table;
  { in parts }
  D.PacketRecords := 2; D.FetchParams; D.Params[0].AsInteger := 1; D.Open; W(BoolToStr(Q.Active, True)); D.Last; W(Ids(D) + BoolToStr(Q.Active, True)); D.Close; D.PacketRecords := -1;
  { own statements }
  Q.UpdateSQL.Text := 'update t set name = :name || ''!'' where id = :old_id'; D.Open; D.Edit; D.Fields[1].AsString := 'by sql'; D.Post; W(IntToStr(D.ApplyUpdates(0))); Table; Q.UpdateSQL.Clear;
  { through the dataset }
  P.ResolveToDataSet := True; Q.Params[0].AsInteger := 0; D.Params[0].AsInteger := 0; D.Close; D.Open; D.Last; D.Edit; D.Fields[1].AsString := 'via ds'; D.Post; D.First; D.Delete; D.AppendRecord([9, 'nine', 9]); W('ds ' + IntToStr(D.ApplyUpdates(0))); Table; 
  { a provider of a client dataset, and Data of one }
  Q.Params[0].AsInteger := 4; M.Data := P.Data; W(Ids(M)); P.DataSet := M; P.ResolveToDataSet := False; D.Close; D.Params.Clear; D.Open; D.Edit; D.Fields[1].AsString := 'mm'; D.Post; D.Next; D.Delete; W(IntToStr(D.ApplyUpdates(0))); W(Ids(M) + ' ' + IntToStr(M.ChangeCount)); D.AppendRecord([100, 'x']); M.Edit; M.Fields[1].AsString := 'zz'; M.Post; D.First; D.Edit; D.Fields[1].AsString := 'yy'; D.Post; Act := raSkip; W(IntToStr(D.ApplyUpdates(0)) + ' ' + Ids(M));
  D.Free; M.Free; P.Free; Q.Free; C.Free; T.Free; H.Free; W('end');
end.
