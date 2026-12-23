with Ada.Text_IO; use Ada.Text_IO;
with Ada.Exceptions; use Ada.Exceptions;
procedure Exc is
   subtype Age is Integer range 0 .. 130;
   Mine : exception;
   Hits : Natural := 0;
   A    : array (1 .. 3) of Integer := (1, 2, 3);
   function Id (X : Integer) return Integer with No_Inline;
   function Id (X : Integer) return Integer is (X);
   procedure Deep (N : Natural) is
   begin
      if N = 0 then
         raise Mine with "deep";
      end if;
      Deep (N - 1);
   end Deep;
   procedure Contract (X : Integer) with Pre => X > 0;
   procedure Contract (X : Integer) is null;
begin
   begin
      declare P : Age := Id (131); begin Put_Line (P'Image); end;
   exception when Constraint_Error => Hits := Hits + 1;
   end;
   begin
      A (Id (4)) := 0;
   exception when Constraint_Error => Hits := Hits + 1;
   end;
   begin
      Deep (50);
   exception when E : Mine =>
      if Exception_Message (E) = "deep" then Hits := Hits + 1; end if;
   end;
   begin
      A (1) := Id (1) / Id (0);
   exception when Constraint_Error => Hits := Hits + 1;
   end;
   begin
      Contract (Id (0));
   exception when others => Hits := Hits + 1;
   end;
   Put_Line ((if Hits = 5 then "PASS" else "FAIL") & " exceptions" & Hits'Image);
end Exc;
