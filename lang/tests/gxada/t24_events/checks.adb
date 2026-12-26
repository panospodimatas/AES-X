with Ada.Command_Line; with Ada.Text_IO; use Ada.Text_IO;
package body Checks is
   Bad, All_Of_Them : Natural := 0;
   procedure Check (Ok : Boolean; What : String) is
   begin
      All_Of_Them := All_Of_Them + 1;
      if not Ok then
         Bad := Bad + 1;
         Put_Line ("wrong: " & What);
      end if;
   end Check;
   procedure Equal (Got, Wanted : String; What : String) is
   begin
      Check (Got = Wanted, What & ": """ & Got & """, not """ & Wanted & """");
   end Equal;
   procedure Report (Name : String) is
   begin
      Put_Line ((if Bad = 0 then "PASS " else "FAIL ") & Name & All_Of_Them'Image & " checks,"
                & Bad'Image & " wrong");
      if Bad > 0 then
         Ada.Command_Line.Set_Exit_Status (1);
      end if;
   end Report;
end Checks;
