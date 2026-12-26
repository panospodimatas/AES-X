--  A stack overflow at each instruction that can meet it: the recursive procedure starts at another place each time.
--  LLVM's unwinder on 32-bit Windows did not find a procedure's first instruction, so that one exception in two to four
--  passed its handler; but only the first in each procedure, as it remembers those it has found.  So each start has a
--  copy of its own (a generic's instance).  In tasks, whose stacks are small.
with Ada.Text_IO; with Recursion;
procedure Overflow is
   Caught : Natural := 0;
   generic
      Ones, Twos : Natural;
   package Start is end Start;
   package body Start is
      package Copy is new Recursion;
      task Runner with Storage_Size => 128 * 1024;
      task body Runner is
      begin
         Copy.Go (Ones, Twos);
      exception
         when Storage_Error => Caught := Caught + 1;
      end Runner;
   begin
      while not Runner'Terminated loop       --  one after the other
         delay 0.001;
      end loop;
   end Start;
   generic
      Twos : Natural;
   package Starts is end Starts;
   package body Starts is
      package A is new Start (0, Twos); package B is new Start (1, Twos);
      package C is new Start (2, Twos); package D is new Start (3, Twos);
   end Starts;
begin
   declare
      package A is new Starts (0); package B is new Starts (1); package C is new Starts (2); package D is new Starts (3);
   begin
      null;
   end;
   Ada.Text_IO.Put_Line ((if Caught = 16 then "PASS" else "FAIL") & " overflow" & Caught'Image);
end Overflow;
