unit MySQL41Conn;
{ gxPascal's MySQL41Conn: SQLDB's connection to MySQL 4.1, by Free Pascal's names. All of it is in unit MySQLConn. }

{$MODE DELPHI}
{$H+}

interface

uses
  SQLDB, MySQLConn;

type
  TMySQL41Connection = class(TCustomMySQLConnection);

  TMySQL41ConnectionDef = class(TMySQLConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
  end;

implementation

class function TMySQL41ConnectionDef.TypeName: string;
begin
  Result := 'MySQL 4.1';
end;

class function TMySQL41ConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TMySQL41Connection;
end;

initialization
  RegisterConnection(TMySQL41ConnectionDef);

finalization
  UnRegisterConnection(TMySQL41ConnectionDef);
end.
