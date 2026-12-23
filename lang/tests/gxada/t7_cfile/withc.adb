with Ada.Text_IO;
with Interfaces.C; use Interfaces.C;
procedure Withc is
   function Twice (X : int) return int with Import, Convention => C, External_Name => "twice";
begin
   Ada.Text_IO.Put_Line ((if Twice (21) = 42 then "PASS" else "FAIL") & " cfile");
end Withc;
