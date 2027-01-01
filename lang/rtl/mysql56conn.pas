unit MySQL56Conn;
{ gxPascal's MySQL56Conn: SQLDB's connection to MySQL 5.6, by Free Pascal's names. All of it is in unit MySQLConn. }

{$MODE DELPHI}
{$H+}

interface

uses
  SQLDB, MySQLConn;

type
  TMySQL56Connection = class(TCustomMySQLConnection);

  TMySQL56ConnectionDef = class(TMySQLConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
  end;

implementation

class function TMySQL56ConnectionDef.TypeName: string;
begin
  Result := 'MySQL 5.6';
end;

class function TMySQL56ConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TMySQL56Connection;
end;

initialization
  RegisterConnection(TMySQL56ConnectionDef);

finalization
  UnRegisterConnection(TMySQL56ConnectionDef);
end.
