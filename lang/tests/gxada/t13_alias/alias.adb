--  A parameter changed by another way than its own name (RM 6.2): the new value must be read when the parameter is
--  explicitly aliased, or its type is always passed by reference (tagged, limited with a limited part, atomic).
with Ada.Text_IO;
procedure Alias is
   type Plain is record A, B, C, D, E : Integer := 0; end record;
   type Tagged_One is tagged record A, B, C, D, E : Integer := 0; end record;
   type Holder is record T : Tagged_One; end record;
   task type Idle;
   task body Idle is begin null; end Idle;
   type Limited_One is limited record T : Idle; A, B, C, D, E : Integer := 0; end record;
   type Atomic_One is record A : Integer := 0; end record with Atomic;

   P : aliased Plain;  T : Tagged_One;  H : Holder;  L : Limited_One;  V : Atomic_One;
   Bad : Boolean := False;

   procedure Check (Name : String; Got : Integer) is
   begin
      if Got /= 10 then
         Ada.Text_IO.Put_Line ("FAIL " & Name & Got'Image);
         Bad := True;
      end if;
   end Check;

   generic
      type Item (<>) is limited private;
      with function Get (X : Item) return Integer;
      with procedure Step;
   procedure Walk (X : in out Item; N : Natural; Sum : in out Integer);
   procedure Walk (X : in out Item; N : Natural; Sum : in out Integer) is
   begin
      if N > 0 then
         Step;
         Sum := Sum + Get (X);
         Walk (X, N - 1, Sum);
      end if;
   end Walk;

   procedure Walk_Aliased (X : aliased in out Plain; N : Natural; Sum : in out Integer) is
   begin
      if N > 0 then
         P.E := P.E + 1;
         Sum := Sum + X.E;
         Walk_Aliased (X, N - 1, Sum);
      end if;
   end Walk_Aliased;

   procedure Step_T is begin T.E := T.E + 1; end Step_T;
   procedure Step_H is begin H.T.E := H.T.E + 1; end Step_H;
   procedure Step_L is begin L.E := L.E + 1; end Step_L;
   procedure Step_V is begin V := (A => V.A + 1); end Step_V;
   function Get (X : Tagged_One) return Integer is (X.E);
   function Get (X : Holder) return Integer is (X.T.E);
   function Get (X : Limited_One) return Integer is (X.E);
   function Get (X : Atomic_One) return Integer is (X.A);
   procedure Walk_T is new Walk (Tagged_One, Get, Step_T);
   procedure Walk_H is new Walk (Holder, Get, Step_H);
   procedure Walk_L is new Walk (Limited_One, Get, Step_L);
   procedure Walk_V is new Walk (Atomic_One, Get, Step_V);
   S : Integer;
begin
   S := 0; Walk_Aliased (P, 4, S); Check ("aliased", S);
   S := 0; Walk_T (T, 4, S); Check ("tagged", S);
   S := 0; Walk_H (H, 4, S); Check ("with a tagged part", S);
   S := 0; Walk_L (L, 4, S); Check ("limited", S);
   S := 0; Walk_V (V, 4, S); Check ("atomic", S);
   if not Bad then Ada.Text_IO.Put_Line ("PASS alias"); end if;
end Alias;
