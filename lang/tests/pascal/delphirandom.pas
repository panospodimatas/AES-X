program DelphiRandom;
{ Delphi's Random: its generator over RandSeed, so a seed gives Delphi's numbers }

var
  I: Integer;
begin
  RandSeed := 42;
  for I := 1 to 5 do
    Write(' ', Random(1000));
  WriteLn;
  WriteLn(RandSeed);
  RandSeed := 42;
  WriteLn(Random(1000));
end.
