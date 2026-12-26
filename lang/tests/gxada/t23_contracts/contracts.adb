with Ada.Assertions; with Ada.Text_IO; with Shapes; use Shapes;
procedure Contracts is
   Bad : Natural := 0;
   procedure Check (What : String; Ok : Boolean) is
   begin
      if not Ok then Bad := Bad + 1; Ada.Text_IO.Put_Line ("wrong: " & What); end if;
   end Check;
   function Counts (Obj : access Root'Class) return Boolean is
      N : Natural := 0;
   begin
      Obj.Count (N);
      return True;
   exception
      when Ada.Assertions.Assertion_Error => return False;
   end Counts;
   function Measure (N : Named'Class) return Natural is (N.Size);
   function Measure (B : Box'Class) return Natural is (B.Size);
   R : aliased Root; RL : aliased Root := (0, False);
   C : aliased Child; CL : aliased Child := (0, False, 0);
   T : Tag; Big : Big_Crate; Real : Real_Crate;
begin
   Check ("a true postcondition", Counts (R'Access) and R.I = 1);
   Check ("a true inherited postcondition", Counts (C'Access) and C.I = 10 and C.Extra = 1);
   Check ("a false postcondition", not Counts (RL'Access));
   Check ("a false inherited postcondition", not Counts (CL'Access));
   Check ("an access result", R.Self.I = 1 and C.Self.I = 10);
   Check ("through the interface", Measure (Named'Class (T)) = 6);
   Check ("through the parent", Measure (Box'Class (T)) = 6);
   Check ("the interface twice", Big.Size = 7 and Measure (Named'Class (Big)) = 7);
   Check ("the interface twice, abstract", Plain_Size (Real) = 7 and Measure (Named'Class (Real)) = 7);
   T.Side := 0;
   begin       --  the caller by way of Box is held to Box's precondition
      Check ("a false precondition", Measure (Box'Class (T)) = 99);
   exception
      when Ada.Assertions.Assertion_Error => null;
   end;
   Ada.Text_IO.Put_Line (if Bad = 0 then "PASS contracts" else "FAIL");
end Contracts;
