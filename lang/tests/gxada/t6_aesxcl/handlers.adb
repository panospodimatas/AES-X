with Interfaces.C; use Interfaces.C;
package body Handlers is
   procedure Clicked (Sender : Ax.Control; Data : System.Address) is
   begin
      Clicks := Clicks + 1;
      Ax.Set_Caption (Label, To_C ("Clicks:" & Clicks'Image));
      raise Program_Error;          --  must stop here, not reach C
   exception
      when Program_Error => Caught := Caught + 1;
   end Clicked;
   procedure Tick (Sender : Ax.Control; Data : System.Address) is
   begin
      Ticks := Ticks + 1;
      if Ticks <= 3 then
         Ax.Click (Button);
      elsif Ticks >= 16 then
         Ax.Terminate_App;
      end if;
   end Tick;
end Handlers;
