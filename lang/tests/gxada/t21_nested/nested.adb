--  A nested procedure given to C as a callback: C knows nothing of the pointer to its surroundings, so the compiler makes
--  a small piece of code on the stack (a trampoline) that supplies it.  In the main program and in tasks, and an
--  exception goes through no C code here: it is handled in the callback.
with Ada.Text_IO;
with Interfaces.C; use Interfaces.C;
procedure Nested is
   type Compare is access function (A, B : access constant int) return int with Convention => C;
   type Ints is array (size_t range <>) of aliased int with Convention => C;
   procedure Qsort (Base : in out Ints; Count, Size : size_t; By : Compare) with Import, Convention => C, External_Name => "qsort";
   Bad : Natural := 0 with Atomic;

   procedure Sort (Down : Boolean) is
      Calls : Natural := 0;  V : Ints (1 .. 50);  Caught : Natural := 0;
      function By (A, B : access constant int) return int with Convention => C;
      function By (A, B : access constant int) return int is
      begin
         Calls := Calls + 1;
         begin
            if Calls mod 10 = 0 then raise Constraint_Error; end if;
         exception
            when Constraint_Error => Caught := Caught + 1;
         end;
         return (if Down then B.all - A.all else A.all - B.all);
      end By;
   begin
      for I in V'Range loop V (I) := int ((I * 37) mod 101); end loop;
      Qsort (V, V'Length, int'Size / 8, By'Unrestricted_Access);
      for I in 2 .. V'Last loop
         if (if Down then V (I) > V (I - 1) else V (I) < V (I - 1)) then Bad := Bad + 1; end if;
      end loop;
      if Calls = 0 or Caught /= Calls / 10 then Bad := Bad + 1; end if;
   end Sort;

   task type T (Down : Boolean);
   task body T is begin for I in 1 .. 100 loop Sort (Down); end loop; exception when others => Bad := Bad + 1; end T;
begin
   Sort (True); Sort (False);
   declare A : T (True); B : T (False); begin null; end;
   Ada.Text_IO.Put_Line ((if Bad = 0 then "PASS" else "FAIL") & " nested" & Bad'Image);
end Nested;
