--  Parses a TOML file, writes it, parses that again and compares; or shows the parse error
with Ada.Command_Line; with Ada.Text_IO; with TOML; with TOML.File_IO;
procedure Tomlrun is
   use type TOML.TOML_Value;
   R : constant TOML.Read_Result := TOML.File_IO.Load_File (Ada.Command_Line.Argument (1));
begin
   if not R.Success then
      Ada.Text_IO.Put_Line ("error " & TOML.Format_Error (R));
   else
      declare
         S : constant String := R.Value.Dump_As_String;
         Q : constant TOML.Read_Result := TOML.Load_String (S);
      begin
         Ada.Text_IO.Put_Line (if Q.Success and then Q.Value.Dump_As_String = S then "ok" else "FAIL second read");
         Ada.Text_IO.Put_Line (S);
      end;
   end if;
end Tomlrun;
