--  Faults the Alire crates found in the compiler: a parameter named through its procedure (Copy.A'Range) in the type
--  of a local record, used by a nested procedure, which crashed or hung the compiler; and with -g, an array bound
--  computed with a constant outside 32 bits, which crashed it.
with Ada.Text_IO;
with Interfaces; use Interfaces;
procedure Bounds is
   type Arr is array (Positive range <>) of Integer;
   type Bytes is array (Integer range <>) of Unsigned_8;

   procedure Copy (A : in out Arr; Last : out Natural);

   procedure Copy (A : in out Arr; Last : out Natural) is
      type List is record
         A    : Arr (Copy.A'Range);
         Last : Natural := 0;
      end record;

      procedure Append (X : Integer; L : in out List) is
      begin
         L.Last := L.Last + 1;
         L.A (L.Last) := X;
      end Append;

      procedure Put_Back (L : List) is
      begin
         for I in 1 .. L.Last loop
            A (I) := L.A (I);
         end loop;
      end Put_Back;

      Even : List;
   begin
      for X of A loop
         if X mod 2 = 0 then
            Append (X, Even);
         end if;
      end loop;
      Put_Back (Even);
      Last := Even.Last;
   end Copy;

   function Tail (X : Unsigned_64; N : Integer) return Integer is
      B : Bytes (1 .. Integer ((X + 16#FFFF_FFFF_0000#) mod 16#1_0000_0000_0000#) + N) := (others => 7);
      S : Integer := 0;
   begin
      for V of B loop
         S := S + Integer (V);
      end loop;
      return S;
   end Tail;

   A    : Arr (1 .. 5) := (1, 2, 3, 4, 6);
   Last : Natural;
begin
   Copy (A, Last);
   if Last = 3 and then A = (2, 4, 6, 4, 6) and then Tail (16#1_0005#, 2) = 49 then
      Ada.Text_IO.Put_Line ("PASS bounds");
   else
      Ada.Text_IO.Put_Line ("FAIL bounds" & Last'Image & Integer'Image (Tail (16#1_0005#, 2)));
   end if;
end Bounds;
