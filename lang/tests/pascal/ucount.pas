unit UCount;
{ a unit using another in its implementation, a hidden variable, Turbo Pascal's begin ... end. as initialization }

interface

var
  Count: Integer;

procedure Bump;
function Calls: string;

implementation

uses
  UGeom;

var
  Log: string;

procedure Bump;
begin
  Inc(Count);
  Log := Log + '*';
end;

function Calls: string;
begin
  Calls := Log + Describe(MakePoint(Count, -Count));
end;

begin
  Count := 0;
  Log := '';
  WriteLn('UCount ready');
end.
