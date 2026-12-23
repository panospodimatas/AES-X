with Ada.Text_IO; use Ada.Text_IO;
with Ada.Calendar; use Ada.Calendar;
procedure Tsk is
   protected Counter is
      procedure Add;
      entry Wait_Full (V : out Integer);
   private
      N : Integer := 0;
   end Counter;
   protected body Counter is
      procedure Add is begin N := N + 1; end Add;
      entry Wait_Full (V : out Integer) when N = 40_000 is begin V := N; end Wait_Full;
   end Counter;
   task type Worker;
   task body Worker is
   begin
      for I in 1 .. 10_000 loop Counter.Add; end loop;
   end Worker;
   task Echo is
      entry Ask (X : Integer; Y : out Integer);
   end Echo;
   task body Echo is
   begin
      loop
         select
            accept Ask (X : Integer; Y : out Integer) do Y := X * 2; end Ask;
         or
            terminate;
         end select;
      end loop;
   end Echo;
   V, Y : Integer := 0;
   Timed : Boolean := False;
   T0 : constant Time := Clock;
begin
   declare W : array (1 .. 4) of Worker; begin null; end;
   Counter.Wait_Full (V);
   Echo.Ask (21, Y);
   select
      delay 0.05; Timed := True;
   then abort
      loop delay 0.001; end loop;
   end select;
   Put_Line ((if V = 40_000 and Y = 42 and Timed and Clock - T0 < 20.0 then "PASS" else "FAIL") & " tasks");
end Tsk;
