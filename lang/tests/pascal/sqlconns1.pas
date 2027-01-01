program sqlconns1;
// not: tos (SQLite, which it has too, is not built for the Atari)
{ SQLDB's connections to database servers, as far as they go without one: what kinds there are, a client
  library that isn't there, and the texts that servers' values come as }
{$MODE DELPHI}
uses
  SysUtils, Classes, DB, SQLDB, SQLite3Conn, MySQLConn, MySQL41Conn, MySQL50Conn, MySQL51Conn, MySQL55Conn,
  MySQL56Conn, MySQL57Conn, MySQL80Conn, MariaDBConn, PQConnection, IBConnection, MSSQLConn, OracleConnection,
  SQLValues;

procedure Missing(const What: string; Load: TLibraryLoadFunction);
begin
  try
    Load('no-such-library');
    WriteLn(What, ' loaded?');
  except
    on E: Exception do
      WriteLn(E.ClassName, ': ', E.Message);
  end;
end;

procedure Show(V: TDateTime);
begin
  WriteLn(DateTimeToText(V), ' | ', TimeToText(V));
end;

var
  L: TStringList;
  X: TSQLConnector;
  C: TSQLConnection;
  I: Integer;
  F: TIBConnection;
  P: TParams;
  Mark, S: string;
  Binding: TParamBinding;
begin
  L := TStringList.Create;
  GetConnectionList(L);
  L.Sort;
  for I := 0 to L.Count - 1 do
    WriteLn(L[I], ': ', GetConnectionDef(L[I]).ConnectionClass.ClassName);
  for I := 0 to L.Count - 1 do
  begin
    C := GetConnectionDef(L[I]).ConnectionClass.Create(nil);
    Write(C.FieldNameQuoteChars[0], C.FieldNameQuoteChars[1], Ord(C.Connected), ' ');
    C.Free;
  end;
  WriteLn;
  L.Free;

  Missing('MySQL', InitialiseMySQL);
  Missing('PostgreSQL', InitialisePostgres3);
  Missing('Firebird', InitialiseIBase60);
  Missing('SQL Server', InitialiseDBLib);
  Missing('Oracle', InitialiseOCI);

  X := TSQLConnector.Create(nil);
  X.ConnectorType := 'PostgreSQL';
  X.DatabaseName := 'x';
  WriteLn(X.ConnectorType, ' ', X.Connected);
  X.Free;
  F := TIBConnection.Create(nil);
  WriteLn(F.Dialect);
  F.Dialect := 1;
  WriteLn(F.Dialect);
  F.Free;

  Show(TextToDateTime('2026-12-31 23:59:58.125'));
  Show(TextToDateTime('2026-12-31T23:59:58+02:00'));
  Show(TextToDateTime('1850-02-03 04:05:06'));
  Show(TextToDate('2024-02-29'));
  Show(TextToDate('0000-00-00'));
  WriteLn(TimeToText(TextToTime('-25:30:00.5')), ' ', TimeToText(TextToTime('100:00:00')));
  WriteLn(FloatToText(0.1), ' ', FloatToText(1 / 3), ' ', FloatToText(-2.5E100), ' ', FloatToText(1234567));
  WriteLn(BytesToHex('AZ'#0#255));

  P := TParams.Create(nil);
  S := P.ParseSQL('select :a, '':no'', :b, :a', True, False, True, psSimulated, Binding, Mark);
  WriteLn(WithValues(S, Mark, ['1', 'N''two''']));
  P[0].AsFloat := 1.5;
  P[1].AsDateTime := EncodeDate(1899, 12, 1) - EncodeTime(6, 0, 0, 500);
  WriteLn(ParamToText(P[0]), ' ', ParamToText(P[1]));
  P.Free;
end.
