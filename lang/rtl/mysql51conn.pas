unit MySQL51Conn;
{ gxPascal's MySQL51Conn: SQLDB's connection to MySQL 5.1, by Free Pascal's names. All of it is in unit MySQLConn. }

{$MODE DELPHI}
{$H+}

interface

uses
  SQLDB, MySQLConn;

type
  TMySQL51Connection = class(TCustomMySQLConnection);

  TMySQL51ConnectionDef = class(TMySQLConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
  end;

implementation

class function TMySQL51ConnectionDef.TypeName: string;
begin
  Result := 'MySQL 5.1';
end;

class function TMySQL51ConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TMySQL51Connection;
end;

initialization
  RegisterConnection(TMySQL51ConnectionDef);

finalization
  UnRegisterConnection(TMySQL51ConnectionDef);
end.
