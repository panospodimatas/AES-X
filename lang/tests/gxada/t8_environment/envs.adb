--  Environment variables: Greek values, seen by Ada and by a program it starts; unset; clear
with Ada.Command_Line;          use Ada.Command_Line;
with Ada.Environment_Variables; use Ada.Environment_Variables;
with Ada.Text_IO;               use Ada.Text_IO;
with GNAT.OS_Lib;
procedure Envs is
   Greek : constant String := "Ελληνικά και κενά";
   Seen  : Natural := 0;
   Bad   : exception;

   procedure See (Name, Value : String) is
   begin
      if Name = "GXADA_T" and then Value = Greek then
         Seen := Seen + 1;
      end if;
   end See;
begin
   if Argument_Count = 1 then      --  the started program
      Set_Exit_Status (if Value ("GXADA_T") = Greek and then Argument (1) = Greek then 7 else 1);
      return;
   end if;
   Set ("GXADA_T", Greek);
   if Value ("GXADA_T") /= Greek then
      raise Bad with "value";
   end if;
   Iterate (See'Access);
   if Seen /= 1 then
      raise Bad with "iterate";
   end if;
   if GNAT.OS_Lib.Spawn (Command_Name, [new String'(Greek)]) /= 7 then
      raise Bad with "child";
   end if;
   Clear ("GXADA_T");
   if Exists ("GXADA_T") then
      raise Bad with "clear one";
   end if;
   Set ("GXADA_T", "x");
   Clear;
   if Exists ("GXADA_T") or else Exists ("PATH") then
      raise Bad with "clear all";
   end if;
   Put_Line ("PASS environment");
end Envs;
