package body Win32 is
   function Each (Window : Handle; Data : ptrdiff_t) return int is
      pragma Unreferenced (Window);
   begin
      Seen := Seen + 1;
      Sum := Sum + Data;
      return (if Seen < 5 then 1 else 0);
   end Each;
   function Less (A, B : System.Address) return int is
      X : int with Import, Address => A;
      Y : int with Import, Address => B;
   begin
      return X - Y;
   end Less;
end Win32;
