pragma Warnings (Off, "return code*");
with Ada.Text_IO; with Interfaces.C; use Interfaces.C; with Win32; use Win32;
procedure Stdc is
   pragma Linker_Options ("-luser32");
   Ok   : Boolean := True;
   Done : int;
   V    : array (1 .. 6) of aliased int := [5, 3, 9, -1, 7, 0];
begin
   for I in 1 .. 1_000 loop          --  a stack left wrong by a call shows itself
      Seen := 0;
      Sum := 0;
      Done := Enum_Windows (Each'Access, 7);
      Ok := Ok and Done = 0 and Seen = 5 and Sum = 35 and Mul_Div (int (I), 6, 3) = int (2 * I);
   end loop;
   Sort (V'Address, V'Length, int'Size / 8, Less'Access);
   Ok := Ok and V = [-1, 0, 3, 5, 7, 9];
   Ada.Text_IO.Put_Line ((if Ok then "PASS" else "FAIL") & " stdcall");
end Stdc;
