--  OnKeyUp, OnActivate, OnDeactivate: named by a form file and set in code; the script's keys, two forms
with Windows_Two; with Checks;
procedure Events is
begin
   Windows_Two.Go;
   Checks.Report ("events");
end Events;
