--  An object named by pragma Linker_Options (test.py makes twice.o in the folder it runs gxada in)
with Ada.Text_IO;
with Interfaces.C; use Interfaces.C;
procedure Lopt is
   pragma Linker_Options ("../../twice.o");
   function Twice (X : int) return int with Import, Convention => C, External_Name => "twice";
begin
   Ada.Text_IO.Put_Line ((if Twice (21) = 42 then "PASS" else "FAIL") & " linker options");
end Lopt;
