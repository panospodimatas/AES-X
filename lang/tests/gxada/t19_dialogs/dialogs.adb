--  Message boxes, a modal form, and what a handler does not handle.  Run with AESW_INJECT (test.py: DIALOGS)
with Win; with Checks;
procedure Dialogs is
begin
   Win.Go;
   Checks.Report ("dialogs");
end Dialogs;
