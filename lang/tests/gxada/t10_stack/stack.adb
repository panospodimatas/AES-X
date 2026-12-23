--  A stack overflow is Storage_Error, each time: in the main program and in a task
with Ada.Text_IO; use Ada.Text_IO;
procedure Stack is
   Caught : Natural := 0 with Atomic;

   procedure Deep (K : Integer) is
      A : array (1 .. 250) of Integer := [others => K] with Volatile;
   begin
      if A (3) >= 0 then
         Deep (K + 1);
      end if;
      A (5) := A (2);
   end Deep;

   procedure Try is
   begin
      Deep (1);
   exception
      when Storage_Error => Caught := Caught + 1;
   end Try;

   task type T with Storage_Size => 1_000_000;
   task body T is
   begin
      for I in 1 .. 3 loop
         Try;
      end loop;
   end T;
begin
   for I in 1 .. 3 loop
      Try;
   end loop;
   declare
      One : T;
   begin
      null;
   end;
   Put_Line ((if Caught = 6 then "PASS" else "FAIL") & " stack" & Caught'Image);
end Stack;
