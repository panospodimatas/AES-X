--  Faults the Alire crates found: "others" of a case statement in a generic, beside a wide range of values, took the
--  values of the other choices; and a handler of Storage_Error around a plain "new" was passed over.
with Ada.Text_IO;
with Interfaces; use Interfaces;
procedure Cases is
   generic
   function Kind (C : Wide_Wide_Character) return Integer;

   function Kind (C : Wide_Wide_Character) return Integer is
      subtype Beyond is Wide_Wide_Character range Wide_Wide_Character'Val (16#80#) .. Wide_Wide_Character'Last;
   begin
      case C is
         when '0' .. '9' | 'a' .. 'f' | 'A' .. 'F' => return 1;
         when '_' => return 2;
         when 'g' .. 'z' | 'G' .. 'Z' | Beyond => return 3;
         when '-' | ':' => return 4;
         when '.' => return 5;
         when others => return 6;
      end case;
   end Kind;

   function K is new Kind;

   type Big is array (1 .. Integer_64 (2) ** 46) of Integer;
   type Big_Access is access Big;

   function Try return Big_Access is
   begin
      return new Big;
   exception
      when Storage_Error => return null;
   end Try;

   Text : constant Wide_Wide_String := "3hHaA_-:. " & Wide_Wide_Character'Val (233);
   Good : constant array (Text'Range) of Integer := (1, 3, 3, 1, 1, 2, 4, 4, 5, 6, 3);
begin
   for I in Text'Range loop
      if K (Text (I)) /= Good (I) then
         Ada.Text_IO.Put_Line ("FAIL case" & I'Image & K (Text (I))'Image);
      end if;
   end loop;
   Ada.Text_IO.Put_Line (if Try = null then "PASS cases" else "FAIL new");
end Cases;
