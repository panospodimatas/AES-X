package body Recursion is
   N : Integer := 1 with Volatile;
   procedure Deeper;
   procedure Two (Left, Other : Natural);
   pragma No_Inline (Two);
   procedure Two (Left, Other : Natural) is
   begin
      if Left = 0 then
         Deeper;
      else
         Two (Left - 1, Other);
      end if;
      N := N + Other;
   end Two;
   procedure One (Left : Natural);
   pragma No_Inline (One);
   Twos_Left : Natural := 0;
   procedure One (Left : Natural) is
   begin
      if Left = 0 then
         Two (Twos_Left, N);
      else
         One (Left - 1);
      end if;
      N := N - 1;
   end One;
   procedure Deeper is
   begin
      N := N + 1;
      if N /= 0 then
         Deeper;
      end if;
      N := N - 1;       --  (so that it stays a call)
   end Deeper;
   procedure Go (Ones, Twos : Natural) is
   begin
      N := 1;
      Twos_Left := Twos;
      One (Ones);
   end Go;
end Recursion;
