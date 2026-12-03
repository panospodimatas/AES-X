// runtime: Runtime error 211
program Abstract;
type
  TBase = class
    procedure Run; virtual; abstract;
  end;
var B: TBase;
begin
  B := TBase.Create;
  B.Run;
end.
