unit Shapes;

interface

type
  TShape = class
    Name: string;
    function Area: Double; virtual;
    procedure Grow(Factor: Double; const Why: string);
  end;

function Twice(X: Integer): Integer; overload;
function Twice(const S: string; Sep: Char): string; overload;

implementation

function TShape.Area: Double;
begin
  Result := 0;
end;

procedure TShape.Grow(Factor: Double; const Why: string);
begin
end;

function Twice(X: Integer): Integer;
begin
  Result := X * 2;
end;

function Twice(const S: string; Sep: Char): string;
begin
  Result := S + Sep + S;
end;

end.
