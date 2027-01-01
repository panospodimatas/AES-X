unit MySQL55Conn;
{ gxPascal's MySQL55Conn: SQLDB's connection to MySQL 5.5, by Free Pascal's names. All of it is in unit MySQLConn. }

{$MODE DELPHI}
{$H+}

interface

uses
  SQLDB, MySQLConn;

type
  TMySQL55Connection = class(TCustomMySQLConnection);

  TMySQL55ConnectionDef = class(TMySQLConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
  end;

implementation

class function TMySQL55ConnectionDef.TypeName: string;
begin
  Result := 'MySQL 5.5';
end;

class function TMySQL55ConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TMySQL55Connection;
end;

initialization
  RegisterConnection(TMySQL55ConnectionDef);

finalization
  UnRegisterConnection(TMySQL55ConnectionDef);
end.
