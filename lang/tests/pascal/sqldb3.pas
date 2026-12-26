program sqldb3;
// not: tos (SQLite isn't built for the Atari)
{ TSQLConnector, TSQLScript, TSQLStatement, a query's own statements, refreshing, options, sequences }
{$MODE DELPHI}{$H+}
uses SysUtils, Classes, DB, BufDataset, SQLDB, SQLite3Conn;
type THelp = class procedure Dir(Sender: TObject; Directive, Argument: AnsiString; var Stop: Boolean); procedure Err(Sender: TObject; DataSet: TCustomBufDataset; E: EUpdateError; UpdateKind: TUpdateKind; var Response: TResolverResponse); end;
var K: TSQLConnector; C: TSQLConnection; T: TSQLTransaction; Q: TSQLQuery; X: TSQLScript; H: THelp; L: TStringList; S: TSQLStatement;
procedure THelp.Dir(Sender: TObject; Directive, Argument: AnsiString; var Stop: Boolean); begin WriteLn('dir ', Directive, ' ', Argument); end;
procedure THelp.Err(Sender: TObject; DataSet: TCustomBufDataset; E: EUpdateError; UpdateKind: TUpdateKind; var Response: TResolverResponse);
begin WriteLn('err ', Ord(UpdateKind), ' ', E.ErrorCode, ' ', E.OriginalException.ClassName); Response := rrSkip; end;
procedure Show;
var I: Integer;
begin Q.First; while not Q.EOF do begin for I := 0 to Q.FieldCount - 1 do Write(Q.Fields[I].AsString, '|'); Write(' '); Q.Next; end; WriteLn; end;
procedure Again(const S: string); begin Q.Close; Q.SQL.Text := S; Q.Open; Show; end;
begin
  L := TStringList.Create; GetConnectionList(L); WriteLn(L.CommaText); H := THelp.Create;
  WriteLn(GetConnectionDef('sqlite3').Description);
  K := TSQLConnector.Create(nil); C := K; T := TSQLTransaction.Create(nil); Q := TSQLQuery.Create(nil);
  try K.ConnectorType := 'Other'; except on E: Exception do WriteLn(E.ClassName, ' ', E.Message); end;
  K.ConnectorType := 'SQLite3'; C.DatabaseName := ':memory:'; C.Transaction := T; Q.Database := C; C.Open; WriteLn(C.Connected, ' ', T.Database = C, ' ', Q.Transaction = T);
  X := TSQLScript.Create(nil); X.Database := C; X.Transaction := T; X.OnDirective := H.Dir; X.Directives.Add('SAY');
  X.Script.Text := 'create table t (id integer primary key, a varchar(10), b int default 5, c varchar(20));'#10'-- comment; here'#10'insert into t (a) values (''x;y'');'#10'SAY hello;'#10'commit;'#10'insert into t (a, b) values ('':p'', 2);';
  X.Execute; T.Commit; X.Free; Again('select * from t');
  Q.Close; Q.Database := nil; Q.Transaction := nil; T.Free; C.Free; C := TSQLite3Connection.Create(nil); T := TSQLTransaction.Create(nil); C.DatabaseName := ':memory:'; C.Transaction := T; Q.Database := C;
  C.ExecuteDirect('create table t (id integer primary key, a varchar(10), b int default 5, c varchar(20))'); C.ExecuteDirect('insert into t (a) values (''x''), (''y'')'); Again('select * from t');
  { defaults read back }
  Q.FieldByName('b').ProviderFlags := Q.FieldByName('b').ProviderFlags + [pfRefreshOnInsert]; Q.Append; Q['a'] := 'def'; Q.Post; Q.ApplyUpdates; WriteLn(Q.FieldByName('id').AsString, ' ', Q.FieldByName('b').AsString);
  { statements of our own }
  Q.Close; Q.InsertSQL.Text := 'insert into t (a, c) values (:a, ''own'')'; Q.UpdateSQL.Text := 'update t set a = :a, c = :OLD_a where id = :OLD_id'; Q.DeleteSQL.Text := 'update t set c = ''gone'' where id = :id'; Q.RefreshSQL.Text := 'select c from t where id = :id';
  Q.SQL.Text := 'select t.id, t.a, t.c from t, (select 1 as one) o'; Q.Open; WriteLn(Q.CanModify);
  Q.Locate('id', 1, []); Q.Edit; Q['a'] := 'new'; Q.Post; Q.ApplyUpdates; WriteLn(Q.FieldByName('c').AsString); Q.Last; Q.Delete; Q.ApplyUpdates;
  Q.Close; Q.InsertSQL.Clear; Q.UpdateSQL.Clear; Q.DeleteSQL.Clear; Q.RefreshSQL.Clear; Again('select id, a, b, c from t');
  { ways to find the record }
  Q.UpdateMode := upWhereAll; Q.Edit; Q.First; Q.Edit; Q['b'] := 100; Q.Post; Q.ApplyUpdates; Again('select * from t');
  Q.UpdateMode := upWhereChanged; Q.First; Q.Edit; Q['b'] := 101; Q.Post; C.ExecuteDirect('update t set b = 7 where id = 1'); C.Options := [scoApplyUpdatesChecksRowsAffected]; Q.OnUpdateError := H.Err; Q.ApplyUpdates; WriteLn(Q.ChangeCount); Q.CancelUpdates; C.Options := []; Q.UpdateMode := upWhereKeyOnly;
  { apply and commit by themselves; stay open }
  Q.Close; Q.Options := [sqoKeepOpenOnCommit, sqoAutoApplyUpdates, sqoAutoCommit]; Again('select * from t'); Q.Append; Q['a'] := 'auto'; Q.Post; WriteLn(Q.Active, ' ', T.Active, ' ', Q.ChangeCount, ' ', Q.FieldByName('id').AsString); Q.Delete; Show; Q.Close; Again('select count(*) from t'); Q.Close; Q.Options := [];
  { sequences }
  C.ExecuteDirect('create table g (id integer primary key autoincrement, n varchar(5))'); C.ExecuteDirect('insert into g (n) values (''one'')');
  Q.Sequence.FieldName := 'id'; Q.Sequence.SequenceName := 'g'; Q.Sequence.ApplyEvent := saeOnNewRecord; Q.SQL.Text := 'select * from g'; Q.Open; Q.Append; WriteLn(Q.Fields[0].AsString); Q['n'] := 'two'; Q.Post; Q.ApplyUpdates; Q.Sequence.SequenceName := ''; Again('select * from g'); Q.Close;
  S := TSQLStatement.Create(nil); S.Database := C; S.Transaction := T; S.SQL.Text := 'update g set n = :n where id > :i'; S.ParamByName('n').AsString := 'all'; S.ParamByName('i').AsInteger := 0; S.Prepare; WriteLn(S.Prepared); S.Execute; WriteLn(S.RowsAffected); S.ParamByName('i').AsInteger := 1; S.Execute; WriteLn(S.RowsAffected); S.Unprepare; WriteLn(S.Prepared); S.Free;
  Q.PacketRecords := 1; Again('select * from g'); Q.Refresh; Show; Q.Close; Q.UniDirectional := True; Q.Open; while not Q.EOF do begin Write(Q.Fields[1].AsString, ' '); Q.Next; end; WriteLn; Q.Close;
  Q.Free; T.Free; C.Free; L.Free; H.Free;
end.
