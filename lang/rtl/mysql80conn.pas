unit MySQL80Conn;
{ gxPascal's MySQL80Conn: SQLDB's connection to MySQL 8.0, by Free Pascal's names. All of it is in unit MySQLConn. }

{$MODE DELPHI}
{$H+}

interface

uses
  SQLDB, MySQLConn;

type
  TMySQL80Connection = class(TCustomMySQLConnection);

  TMySQL80ConnectionDef = class(TMySQLConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
  end;

implementation

class function TMySQL80ConnectionDef.TypeName: string;
begin
  Result := 'MySQL 8.0';
end;

class function TMySQL80ConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TMySQL80Connection;
end;

initialization
  RegisterConnection(TMySQL80ConnectionDef);

finalization
  UnRegisterConnection(TMySQL80ConnectionDef);
end.
