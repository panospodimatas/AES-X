with Ada.Text_IO; use Ada.Text_IO;
with Ada.Containers.Vectors;
with Ada.Containers.Indefinite_Ordered_Maps;
procedure Gen is
   generic
      type T is private;
      with function "+" (L, R : T) return T is <>;
   function Sum3 (A, B, C : T) return T;
   function Sum3 (A, B, C : T) return T is (A + B + C);
   function Sum_Int is new Sum3 (Integer);
   function Sum_Flt is new Sum3 (Long_Float);
   package Vecs is new Ada.Containers.Vectors (Positive, Integer);
   package Sorting is new Vecs.Generic_Sorting;
   package Maps is new Ada.Containers.Indefinite_Ordered_Maps (String, Integer);
   V : Vecs.Vector;
   M : Maps.Map;
   Total : Integer := 0;
   Keys  : String (1 .. 3);
   N     : Natural := 0;
begin
   for I in reverse 1 .. 1000 loop
      V.Append (I);
   end loop;
   Sorting.Sort (V);
   for E of V loop
      Total := Total + E;
   end loop;
   M.Include ("c", 3); M.Include ("a", 1); M.Include ("b", 2);
   for C in M.Iterate loop
      N := N + 1;
      Keys (N .. N) := Maps.Key (C);
   end loop;
   if Total = 500_500 and V.First_Element = 1 and Keys = "abc"
     and Sum_Int (1, 2, 3) = 6 and Sum_Flt (0.5, 0.25, 0.25) = 1.0
   then
      Put_Line ("PASS generics");
   else
      Put_Line ("FAIL generics");
   end if;
end Gen;
