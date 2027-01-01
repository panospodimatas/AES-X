unit MySQL50Conn;
{ gxPascal's MySQL50Conn: SQLDB's connection to MySQL 5.0, by Free Pascal's names. All of it is in unit MySQLConn. }

{$MODE DELPHI}
{$H+}

interface

uses
  SQLDB, MySQLConn;

type
  TMySQL50Connection = class(TCustomMySQLConnection);

  TMySQL50ConnectionDef = class(TMySQLConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
  end;

implementation

class function TMySQL50ConnectionDef.TypeName: string;
begin
  Result := 'MySQL 5.0';
end;

class function TMySQL50ConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TMySQL50Connection;
end;

initialization
  RegisterConnection(TMySQL50ConnectionDef);

finalization
  UnRegisterConnection(TMySQL50ConnectionDef);
end.
