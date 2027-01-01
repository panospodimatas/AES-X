unit MySQL57Conn;
{ gxPascal's MySQL57Conn: SQLDB's connection to MySQL 5.7, by Free Pascal's names. All of it is in unit MySQLConn. }

{$MODE DELPHI}
{$H+}

interface

uses
  SQLDB, MySQLConn;

type
  TMySQL57Connection = class(TCustomMySQLConnection);

  TMySQL57ConnectionDef = class(TMySQLConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
  end;

implementation

class function TMySQL57ConnectionDef.TypeName: string;
begin
  Result := 'MySQL 5.7';
end;

class function TMySQL57ConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TMySQL57Connection;
end;

initialization
  RegisterConnection(TMySQL57ConnectionDef);

finalization
  UnRegisterConnection(TMySQL57ConnectionDef);
end.
