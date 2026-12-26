program sqldb4;
// not: tos web (SQLite isn't built for the Atari; the web's test runner gives the program Windows's paths, D:\..., which
// SQLite's Unix files don't take as whole)
{ SQLDB with SQLite: a database in a file, 1000 rows, a second connection }
{$MODE DELPHI}{$H+}
uses SysUtils, Classes, DB, SQLDB, SQLite3Conn;
const FileName = 'sqldb4.db';
var C, C2: TSQLite3Connection; T, T2: TSQLTransaction; Q: TSQLQuery; I: Integer; Total: Int64; L: TStringList;
procedure Open(var C: TSQLite3Connection; var T: TSQLTransaction);
begin C := TSQLite3Connection.Create(nil); T := TSQLTransaction.Create(nil); C.DatabaseName := FileName; C.Transaction := T; end;
begin
  if FileExists(FileName) then DeleteFile(FileName);
  Open(C, T); C.OpenFlags := [sofReadWrite]; try C.Open; except on E: ESQLDatabaseError do WriteLn(E.ErrorCode, ' ', E.Message); end; WriteLn(C.Connected);
  C.OpenFlags := DefaultOpenFlags; C.CreateDB; WriteLn(FileExists(FileName)); C.Params.Values['foreign_keys'] := 'ON';
  C.ExecuteDirect('create table a (id integer primary key, n int, s varchar(30))'); C.ExecuteDirect('create table b (aid int references a(id))');
  Q := TSQLQuery.Create(nil); Q.Database := C; Q.SQL.Text := 'insert into a (n, s) values (:n, :s)'; Q.Prepare;
  for I := 1 to 1000 do begin Q.Params[0].AsInteger := I; Q.Params[1].AsString := 'row ' + IntToStr(I); Q.ExecSQL; end; WriteLn(Q.Prepared); Q.UnPrepare; T.Commit;
  try C.ExecuteDirect('insert into b values (5000)'); except on E: ESQLDatabaseError do WriteLn(E.ErrorCode, ' ', E.Message); end; T.Rollback;
  Q.SQL.Text := 'select * from a order by id'; Q.Open; WriteLn(Q.RecordCount); Q.Last; WriteLn(Q.RecordCount, ' ', Q.FieldByName('s').AsString);
  Total := 0; Q.First; while not Q.EOF do begin Total := Total + Q.FieldByName('n').AsInteger; Q.Next; end; WriteLn(Total);
  WriteLn(Q.Locate('s', 'ROW 777', [loCaseInsensitive]), ' ', Q.Fields[0].AsInteger, ' ', Q.Lookup('n', 500, 's')); Q.IndexFieldNames := 's DESC'; Q.First; WriteLn(Q.Fields[2].AsString); Q.Close; T.Commit;
  { a second connection sees what is committed }
  Open(C2, T2); C2.OpenFlags := [sofReadOnly]; L := TStringList.Create; C2.GetTableNames(L); WriteLn(L.CommaText); L.Free;
  Q.Database := C2; Q.Transaction := T2; Q.IndexFieldNames := ''; Q.SQL.Text := 'select count(*), sum(n) from a'; Q.Open; WriteLn(Q.Fields[0].AsInteger, ' ', Q.Fields[1].AsInteger); Q.Close;
  try C2.ExecuteDirect('delete from a'); except on E: ESQLDatabaseError do WriteLn(E.ErrorCode, ' ', E.Message); end;
  Q.Free; T2.Free; C2.Free; C.Close; C.DropDB; WriteLn(FileExists(FileName)); T.Free; C.Free;
end.
