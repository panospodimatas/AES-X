--  Fault the crate vss_text found: a parameter whose type its package sees through "limited with", used in a nested procedure.
with Ada.Text_IO; with Lists; with Split;
procedure Limwith is
   A : Lists.Node_Access;
   P : Lists.Pair;
begin
   Split.Go (21, A, P);
   Ada.Text_IO.Put_Line (if A.N = 42 and P.Y = 42 then "PASS limwith" else "FAIL limwith");
end Limwith;
