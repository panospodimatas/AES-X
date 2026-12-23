with Ada.Text_IO;
with Interfaces.C; use Interfaces.C;
with Interfaces.C.Strings; use Interfaces.C.Strings;
with System;
with Ax; with Handlers; use Handlers;
procedure Win is
begin
   if Ax.Init (0, System.Null_Address) /= 0 then
      Ada.Text_IO.Put_Line ("FAIL aesxcl init"); return;
   end if;
   Form := Ax.Create (Ax.Kind_Form, System.Null_Address, To_C ("Form1"));
   Ax.Set_Caption (Form, To_C ("gxAda"));
   Ax.Set_Bounds (Form, 200, 160, 320, 180);
   Label := Ax.Create (Ax.Kind_Label, Form, To_C ("Label1"));
   Ax.Set_Caption (Label, To_C ("Ada on AESXCL"));
   Ax.Set_Bounds (Label, 24, 24, 240, 24);
   Button := Ax.Create (Ax.Kind_Button, Form, To_C ("Button1"));
   Ax.Set_Caption (Button, To_C ("Click"));
   Ax.Set_Bounds (Button, 24, 72, 96, 32);
   Ax.On_Click (Button, Clicked'Access, System.Null_Address);
   Timer := Ax.Create (Ax.Kind_Timer, Form, To_C ("Timer1"));
   Ax.Set_Interval (Timer, 250);
   Ax.On_Timer (Timer, Tick'Access, System.Null_Address);
   Ax.Run;
   Ada.Text_IO.Put_Line ((if Clicks = 3 and Caught = 3 and String'(Value (Ax.Caption (Label))) = "Clicks: 3"
              then "PASS" else "FAIL") & " aesxcl" & Clicks'Image & Caught'Image & Ticks'Image);
   Ax.Done;
end Win;
