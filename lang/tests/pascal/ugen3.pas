unit UGen3;
{ P14: generic routines of one name and one number of types (overloads), declared here and
  implemented below in the other order (geninfer) }

interface

function Count<T>(const A: array of T): Integer; overload;
function Count<T>(const A: array of T; const V: T): Integer; overload;

implementation

function Count<T>(const A: array of T; const V: T): Integer;
var
  I: Integer;
begin
  Result := 0;
  for I := 0 to High(A) do
    if A[I] = V then
      Inc(Result);
end;

function Count<T>(const A: array of T): Integer;
begin
  Result := Length(A);
end;

end.
