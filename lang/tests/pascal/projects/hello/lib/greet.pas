unit Greet;

interface

function Greeting(const Who: string): string;

implementation

uses
  SysUtils;

function Greeting(const Who: string): string;
begin
  Result := 'Hello from ' + UpperCase(Who);
end;

end.
