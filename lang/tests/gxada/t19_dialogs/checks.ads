--  PASS or FAIL, for the programs with windows
package Checks is
   procedure Check (Ok : Boolean; What : String);
   procedure Equal (Got, Wanted : String; What : String);
   procedure Report (Name : String);     --  "PASS name", or what failed, and the exit code
end Checks;
