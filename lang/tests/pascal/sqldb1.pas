program sqldb1;
// not: tos (SQLite isn't built for the Atari)
{ SQLDB with SQLite: every type of field and of parameter, records added, changed and deleted }
{$MODE DELPHI}{$H+}
uses SysUtils, Classes, DB, BufDataset, SQLDB, SQLite3Conn, FmtBCD, Variants;
var C: TSQLite3Connection; T: TSQLTransaction; Q: TSQLQuery;
procedure Defs(const S: string);
var I: Integer; F: TFieldDef;
begin
  Q.Close; Q.SQL.Text := S; Q.Open;
  for I := 0 to Q.FieldDefs.Count - 1 do begin F := Q.FieldDefs[I]; WriteLn(F.Name, ' ', FieldTypeNames[F.DataType], ' ', F.Size, ' ', F.Precision, ' ', Q.Fields[I].ClassName); end;
end;
procedure Values;
var I: Integer; S: string;
begin
  while not Q.EOF do
  begin
    for I := 0 to Q.FieldCount - 1 do
    begin
      if Q.Fields[I].IsNull then S := '<null>'
      else case Q.Fields[I].DataType of
        ftFloat, ftCurrency: Str(Q.Fields[I].AsFloat:0:4, S);
        ftDate, ftTime, ftDateTime: S := FormatDateTime('yyyy"-"mm"-"dd hh":"nn":"ss"."zzz', Q.Fields[I].AsDateTime);
        ftBCD: Str(Q.Fields[I].AsFloat:0:4, S);
        ftFMTBcd: S := BCDToStr(Q.Fields[I].AsBCD);
        ftBlob, ftBytes, ftVarBytes: S := IntToStr(Length(Q.Fields[I].AsString));
      else S := Q.Fields[I].AsString; end;
      Write(S, '|');
    end;
    WriteLn;
    Q.Next;
  end;
end;
procedure AllTypes;
begin
  C.ExecuteDirect('create table a (i int, li largeint, bi bigint, si smallint, ti tinyint, w word, b boolean, r real, f float, d double precision, ts timestamp, dt datetime, da date, tm time, cu currency, mo money)');
  C.ExecuteDirect('create table s (v varchar(5), v2 varchar, ch char(3), n numeric(10,2), n2 numeric, n3 decimal(30,10), n4 decimal(9), n5 numeric(18,4), t text, cl clob, bl blob, nc nchar(4), nv nvarchar(6), ncl nclob, vb varbinary(8), bn binary(4), odd geometry, none)');
  Defs('select * from a'); Defs('select * from s');
  C.ExecuteDirect('insert into a values (1, 2, 9000000000, 4, 5, 6, 1, 1.5, 2.5, 3.5, ''2026-12-31 23:59:58.250'', ''2026-01-02T03:04'', ''2026-02-03'', ''12:34:56'', 12.3456, 99.99)');
  C.ExecuteDirect('insert into a values (null, null, null, null, null, null, 0, null, null, null, 2461406.25, 2461406.5, 2461406.5, 0.5, null, ''17'')');
  C.ExecuteDirect('insert into s values (''toolong'', ''vv'', ''abcdef'', 12.34, 17, 1234567890.0987654321, 123, 5.4321, ''a memo'', ''clob'', x''00010203'', ''wide'', ''wider'', ''nclob'', x''0102'', x''01020304'', ''geo'', 7)');
  C.ExecuteDirect('insert into s (v) values (null)');
  Q.Close; Q.SQL.Text := 'select * from a'; Q.Open; Values;
  Q.Close; Q.SQL.Text := 'select * from s'; Q.Open; Values;
  Defs('select count(*) as n, avg(i) as av, max(v) as mv, ''text'' as tx, null as nu from a, s'); Values;
  Q.Close; C.AlwaysUseBigint := True; Defs('select i, si, w, ti, b from a'); C.AlwaysUseBigint := False; WriteLn(C.Params.Count);
end;
procedure Params;
var M: TMemoryStream; B: array[0..3] of Byte; I: Integer;
begin
  Q.Close; C.ExecuteDirect('create table p (id integer primary key autoincrement, k varchar(20), v)');
  Q.SQL.Text := 'insert into p (k, v) values (:k, :v)';
  WriteLn(Q.Params.Count, ' ', Q.Params[0].Name, ' ', Q.Params[1].Name);
  with Q.ParamByName('v') do begin
    AsInteger := 42; Q.Params[0].AsString := 'int'; Q.ExecSQL;
    AsLargeInt := 1 shl 40 + 0; Q.Params[0].AsString := 'large'; Q.ExecSQL;
    AsFloat := 2.25; Q.Params[0].AsString := 'float'; Q.ExecSQL;
    AsCurrency := 3.5; Q.Params[0].AsString := 'currency'; Q.ExecSQL;
    AsBoolean := True; Q.Params[0].AsString := 'bool'; Q.ExecSQL;
    AsString := 'it''s'; Q.Params[0].AsString := 'string'; Q.ExecSQL;
    AsMemo := 'memo'; Q.Params[0].AsString := 'memo'; Q.ExecSQL;
    AsDate := EncodeDate(2026, 12, 26); Q.Params[0].AsString := 'date'; Q.ExecSQL;
    AsDateTime := EncodeDate(2026, 12, 26) + 0.75; Q.Params[0].AsString := 'datetime'; Q.ExecSQL;
    AsTime := 0.25; Q.Params[0].AsString := 'time'; Q.ExecSQL;
    AsFMTBCD := StrToBCD('123456.789'); Q.Params[0].AsString := 'bcd'; Q.ExecSQL;
    Clear; Q.Params[0].AsString := 'null'; Q.ExecSQL;
    M := TMemoryStream.Create; for I := 0 to 3 do B[I] := I; M.Write(B, 4); M.Position := 0; LoadFromStream(M, ftBlob); M.Free;
    Q.Params[0].AsString := 'blob'; Q.ExecSQL;
    Value := 'variant'; Q.Params[0].AsString := 'var'; Q.ExecSQL;
  end;
  Q.SQL.Text := 'select id, k, typeof(v) as ty, cast(v as text) as va, length(v) as l from p order by id'; Q.Open; Values; Q.Close;
  Q.SQL.Text := 'select k from p where (v = :a or v = :b) and :a is not null -- :c'#10' and k <> '':d'' order by id'; WriteLn(Q.Params.Count);
  Q.ParamByName('A').AsInteger := 42; Q.ParamByName('b').AsString := 'memo'; Q.Open; Values; Q.Close;
end;
procedure Edits;
var St: TStream; S: string;
begin
  C.ExecuteDirect('create table e (id integer primary key, name varchar(10), amount numeric(10,2), big decimal(30,12), born date, at datetime, ok boolean, note text, data blob, w nvarchar(10), c currency)');
  Q.SQL.Text := 'select * from e'; Q.Open;
  Q.Append; Q['name'] := 'first'; Q.FieldByName('amount').AsCurrency := 12.5; Q.FieldByName('big').AsString := '12345678901234.5678'; Q.FieldByName('born').AsDateTime := EncodeDate(1999, 9, 9);
  Q.FieldByName('at').AsDateTime := EncodeDate(2000, 1, 2) + 0.5; Q.FieldByName('ok').AsBoolean := True; Q.FieldByName('note').AsString := 'some note'; Q.FieldByName('w').AsString := 'wide'; Q.FieldByName('c').AsCurrency := 1.2345;
  St := Q.CreateBlobStream(Q.FieldByName('data'), bmWrite); S := 'blobdata'; St.Write(S[1], 8); St.Free; Q.Post;
  Q.AppendRecord([10, 'second']); Q.AppendRecord([nil, 'third', 3]);
  WriteLn(Q.ChangeCount, ' ', Q.UpdateStatus = usInserted); Q.ApplyUpdates; WriteLn(Q.ChangeCount, ' ', Q.RowsAffected);
  Q.First; WriteLn(Q.FieldByName('id').AsInteger); Q.Last; WriteLn(Q.FieldByName('id').AsInteger);
  T.CommitRetaining; Q.Close; Q.Open; Values;
  Q.Locate('name', 'second', []); Q.Edit; Q['note'] := 'changed'; Q['ok'] := False; Q.Post; Q.First; Q.Edit; Q['note'] := Null; Q['name'] := 'renamed'; Q.Post; Q.Last; Q.Delete;
  Q.ApplyUpdates; Q.Close; Q.Open; Values; Q.Close;
end;
begin
  DefaultFormatSettings.DecimalSeparator := '.'; DefaultFormatSettings.ThousandSeparator := ','; DefaultFormatSettings.DateSeparator := '-'; DefaultFormatSettings.ShortDateFormat := 'yyyy-mm-dd';
  C := TSQLite3Connection.Create(nil); T := TSQLTransaction.Create(nil); Q := TSQLQuery.Create(nil);
  C.DatabaseName := ':memory:'; C.Transaction := T; Q.Database := C;
  AllTypes; Params; Edits;
  Q.Free; T.Free; C.Free;
end.
