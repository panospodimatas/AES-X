unit UGen2;
{ P6e: generic routines declared in a unit's interface, used by genroutines.pas }

interface

type
  TArr<T> = array of T;

function Repeated<T>(const Value: T; N: Integer): TArr<T>;
function Count<T>(const A: array of T; const Value: T): Integer;

implementation

function Repeated<T>(const Value: T; N: Integer): TArr<T>;
var
  I: Integer;
begin
  SetLength(Result, N);
  for I := 0 to N - 1 do
    Result[I] := Value;
end;

function Count<T>(const A: array of T; const Value: T): Integer;
var
  I: Integer;
begin
  Result := 0;
  for I := 0 to High(A) do
    if A[I] = Value then
      Inc(Result);
end;

end.
