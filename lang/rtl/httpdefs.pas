unit httpdefs;

{ gxPascal's RTL: the part of Free Pascal's HTTPDefs unit a client needs, EHTTP. The rest of it is the web server's
  side (TRequest, TResponse). }

{$MODE OBJFPC}
{$H+}

interface

uses
  Classes, SysUtils;

type
  { StatusCode: the server's answer, 404 (0: the error isn't one the server gave) }
  EHTTP = class(Exception)
  private
    FStatusCode: Integer;
    FStatusText: string;
    function GetStatusCode: Integer; virtual;
  public
    property StatusCode: Integer read GetStatusCode write FStatusCode;
    property StatusText: string read FStatusText write FStatusText;
  end;
  HTTPError = EHTTP;

implementation

function EHTTP.GetStatusCode: Integer;
begin
  Result := FStatusCode;
  if Result = 0 then
    Result := HelpContext;
end;

end.
