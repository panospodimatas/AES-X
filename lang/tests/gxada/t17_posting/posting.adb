--  Tasks and windows: messages in order, calls that wait, errors where they belong
with Work; with Checks;
procedure Posting is
begin
   Work.Go;
   Checks.Report ("posting");
end Posting;
