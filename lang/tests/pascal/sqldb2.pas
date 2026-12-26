program sqldb2;
// not: tos (SQLite isn't built for the Atari)
{ SQLDB with SQLite: transactions, filters, macros, master and detail, what the database says, errors, the log }
{$MODE DELPHI}{$H+}
uses SysUtils, Classes, DB, BufDataset, SQLDB, SQLTypes, SQLite3Conn;
type
  THelp = class
    procedure Log(Sender: TSQLConnection; EventType: TDBEventType; const Msg: string);
  end;
const Ev: array[TDBEventType] of string = ('custom', 'prepare', 'execute', 'fetch', 'commit', 'rollback', 'param', 'actual');
var C: TSQLite3Connection; T: TSQLTransaction; Q, D: TSQLQuery; H: THelp; S: TDataSource; L: TStringList; Say: Boolean = True;
procedure THelp.Log(Sender: TSQLConnection; EventType: TDBEventType; const Msg: string);
begin if Say then WriteLn('  [', Ev[EventType], '] ', StringReplace(StringReplace(Msg, #13, '', [rfReplaceAll]), #10, '/', [rfReplaceAll])); end;
function Names(DS: TDataSet): string;
begin
  Result := ''; DS.First;
  while not DS.EOF do begin Result := Result + DS.Fields[1].AsString + ' '; DS.Next; end;
end;
procedure Fail(const What, Msg: string; E: Exception);
begin
  Write(What, ': ', E.ClassName, ' ', Msg); if E is ESQLDatabaseError then Write(' ', ESQLDatabaseError(E).ErrorCode, ' [', ESQLDatabaseError(E).SQLState, ']'); WriteLn;
end;
procedure Make;
begin
  C.ExecuteDirect('create table cust (id integer primary key autoincrement, name varchar(20) not null, city varchar(20))');
  C.ExecuteDirect('create table ord (no int, cid int, what varchar(10), primary key (no, cid))');
  C.ExecuteDirect('create unique index ord_what on ord (what, cid)'); C.ExecuteDirect('create index cust_city on cust(city)');
  C.ExecuteDirect('insert into cust (name, city) values (''Ann'', ''Oslo''), (''Bob'', ''Rome''), (''Cid'', ''Oslo''), (''Dora'', ''Bonn'')');
  C.ExecuteDirect('insert into ord values (1, 1, ''pen''), (2, 1, ''ink''), (1, 2, ''cup'')');
  T.Commit;
end;
procedure Trans;
begin
  WriteLn('active ', T.Active); T.StartTransaction; WriteLn('active ', T.Active);
  C.ExecuteDirect('delete from cust'); T.RollbackRetaining; WriteLn('active ', T.Active);
  Q.SQL.Text := 'select * from cust order by id'; Q.Open; WriteLn(Names(Q));
  C.ExecuteDirect('update cust set city = ''Kyiv'' where id = 4'); T.Commit; WriteLn(Q.Active, ' ', T.Active);
  try T.StartTransaction; T.StartTransaction; except on E: Exception do Fail('twice', E.Message, E); end; T.Rollback;
  Q.Open; WriteLn(Q.Locate('id', 4, []), ' ', Q.FieldByName('city').AsString); T.Action := caCommit; Q.Delete; Q.ApplyUpdates; T.EndTransaction; WriteLn(Q.Active);
  T.Action := caRollback; Q.Open; WriteLn(Names(Q)); Q.Close;
end;
procedure Filters;
begin
  Q.SQL.Text := 'select * from cust where id > 0 or id < 0 order by name desc'; Q.ServerFilter := 'city=''Oslo'''; Q.ServerFiltered := True; Q.Open; WriteLn(Names(Q));
  Q.ServerFilter := 'city=''Rome'''; WriteLn(Names(Q)); Q.ServerFiltered := False; WriteLn(Names(Q)); Q.Close;
  Q.SQL.Text := 'select * from cust order by name desc'; Q.ServerFiltered := True; Q.Open; WriteLn(Names(Q)); Q.Close;
  Q.SQL.Text := 'select * from cust'; Q.Open; WriteLn(Names(Q)); Q.Close; Q.ServerFiltered := False;
  Q.Filter := 'name = ''Cid'''; Q.Filtered := True; Q.Open; WriteLn(Names(Q)); Q.Filtered := False; Q.Close;
  Q.ParseSQL := False; try Q.ServerFiltered := True; except on E: Exception do Fail('parse', E.Message, E); end; Q.ParseSQL := True;
end;
procedure Macros;
begin
  Q.SQL.Text := 'select * from %tab where %cond order by %ord'; Q.MacroCheck := True; WriteLn(Q.Macros.Count);
  Q.MacroByName('tab').AsString := 'cust'; Q.MacroByName('cond').AsString := 'id < 3'; Q.MacroByName('ord').AsString := 'id'; Q.Open; WriteLn(Names(Q)); Q.Close; Q.MacroCheck := False;
end;
procedure Master;
begin
  Q.SQL.Text := 'select * from cust order by id'; S.DataSet := Q; D.DataSource := S; D.SQL.Text := 'select * from ord where cid = :id order by no'; Q.Open; D.Open;
  while not Q.EOF do begin Write(Q.Fields[1].AsString, ':'); D.First; while not D.EOF do begin Write(' ', D.FieldByName('what').AsString); D.Next; end; WriteLn; Q.Next; end;
  D.Close; Q.Close; D.DataSource := nil;
end;
procedure Schema;
var I: Integer; O: TSqlObjectIdentifierList; Q: TSQLQuery;
begin
  Q := TSQLQuery.Create(nil); Q.Database := C;
  C.GetTableNames(L); WriteLn(L.CommaText); C.GetTableNames(L, True); WriteLn(L.CommaText); C.GetFieldNames('cust', L); WriteLn(L.CommaText); C.GetSequenceNames(L); WriteLn(L.CommaText);
  WriteLn(C.GetNextValue('cust', 1));
  for I := 0 to 1 do begin
    if I = 0 then Q.SQL.Text := 'select * from ord' else Q.SQL.Text := 'select * from cust';
    Q.Open; WriteLn(Q.ServerIndexDefs.Count);
    while Q.ServerIndexDefs.Count > 0 do with Q.ServerIndexDefs[0] do begin WriteLn('  ', Name, ' ', Fields, ' ', ixPrimary in Options, ' ', ixUnique in Options); Free; end;
    Q.Close;
  end;
  O := TSqlObjectIdentifierList.Create(TSqlObjectIdenfier); WriteLn(C.GetObjectNames(stTables, O), ' ', O[0].FullName); O.Free;
  Q.Free;
  try C.GetProcedureNames(L); except on E: Exception do Fail('procs', E.Message, E); end;
end;
procedure Errors;
var X: TSQLQuery;
begin
  try C.ExecuteDirect('selec 1'); except on E: Exception do Fail('syntax', E.Message, E); end;
  try C.ExecuteDirect('insert into cust (id, name) values (1, ''x'')'); except on E: Exception do Fail('key', E.Message, E); end;
  try Q.SQL.Text := 'select * from nothere'; Q.Open; except on E: Exception do Fail('table', E.Message, E); end;
  try Q.SQL.Text := ''; Q.Open; except on E: Exception do Fail('empty', E.Message, E); end;
  try Q.SQL.Text := 'delete from cust where id = 99'; Q.Open; except on E: Exception do Fail('noselect', E.Message, E); end;
  X := TSQLQuery.Create(nil); X.SQL.Text := 'select 1'; try X.Open; except on E: Exception do Fail('nodb', E.Message, E); end; X.Free;
  Q.SQL.Text := 'select * from cust'; Q.Open; Q.Append; Q['city'] := 'X'; try Q.Post; except on E: Exception do Fail('required', E.Message, E); end; Q.Cancel;
  Q.AppendRecord([1, 'dup', 'X']); try Q.ApplyUpdates(0); except on E: Exception do Fail('apply', E.Message, E); end; WriteLn(Q.ChangeCount); Q.CancelUpdates; Q.Close;
end;
procedure Logged;
begin
  C.OnLog := H.Log; C.Name := 'conn'; T.Name := 'trans'; Q.SQL.Text := 'select * from cust where id <= :top'; Q.Params[0].AsInteger := 2; Q.Open; Names(Q); Q.Edit; Q['city'] := 'Lima'; Q.Post; Q.ApplyUpdates;
  Q.Name := 'query'; Q.Close; Q.SQL.Text := 'insert into cust (name, city) values (:n, :c)'; Q.Params[0].AsString := 'Eve'; Q.ExecSQL; T.CommitRetaining; T.Rollback; C.LogEvents := [detExecute]; Q.Params[0].AsString := 'Fay'; Q.ExecSQL; T.Commit; C.OnLog := nil;
end;
begin
  C := TSQLite3Connection.Create(nil); T := TSQLTransaction.Create(nil); Q := TSQLQuery.Create(nil); D := TSQLQuery.Create(nil); H := THelp.Create; S := TDataSource.Create(nil); L := TStringList.Create;
  C.DatabaseName := ':memory:'; C.Transaction := T; Q.Database := C; D.Database := C;
  Make; Trans; Filters; Macros; Master; Schema; Errors; Logged;
  D.Free; Q.Free; T.Free; C.Free; H.Free; S.Free; L.Free;
end.
