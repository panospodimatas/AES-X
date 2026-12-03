// error: 15: the assignment needs TIntFunc, not function
program RefWrong;

type
  TIntFunc = reference to function(X: Integer): Integer;

function Name(const S: string): string;
begin
  Result := S;
end;

var
  F: TIntFunc;
begin
  F := Name;
end.
