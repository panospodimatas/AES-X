// error: 5: no type in common: Integer and TList
{$MODE DELPHI}
uses Classes;
begin
  WriteLn(if ParamCount > 1 then 1 else TList.Create);
end.
