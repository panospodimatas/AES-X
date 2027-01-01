unit MariaDBConn;
{ gxPascal's MariaDBConn: SQLDB's connection to MariaDB. All of it is in unit MySQLConn. }

{$MODE DELPHI}
{$H+}

interface

uses
  SQLDB, MySQLConn;

type
  TMariaDBConnection = class(TCustomMySQLConnection);

  TMariaDBConnectionDef = class(TMySQLConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
  end;

implementation

class function TMariaDBConnectionDef.TypeName: string;
begin
  Result := 'MariaDB';
end;

class function TMariaDBConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TMariaDBConnection;
end;

initialization
  RegisterConnection(TMariaDBConnectionDef);

finalization
  UnRegisterConnection(TMariaDBConnectionDef);
end.
