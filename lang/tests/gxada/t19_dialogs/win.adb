with AESXCL.Application; with AESXCL.Automation; with AESXCL.Controls; with AESXCL.Dialogs; with AESXCL.Forms;
with Checks; use Checks;
package body Win is
   use AESXCL;
   Form             : Forms.Form;
   Ask, Fail, Modal : Controls.Button;
   Asked, Failed, Shown : Natural := 0;

   procedure Ask_Click (Sender : in out Component'Class) is
      pragma Unreferenced (Sender);
   begin
      Asked := Asked + 1;
      Check (Dialogs.Ask ("Να συνεχίσω;") = Result_Yes, "Ask");
   end Ask_Click;
   procedure Fail_Click (Sender : in out Component'Class) is
      pragma Unreferenced (Sender);
   begin
      Failed := Failed + 1;
      raise Constraint_Error with "αυτό δείχνει το πλαίσιο";
   end Fail_Click;
   procedure Press_OK (Sender : in out Component'Class) is
   begin
      Controls.Timer (Sender).Set_Enabled (False);
      Automation.Act ("Second.OK", "click");
   end Press_OK;
   procedure Modal_Click (Sender : in out Component'Class) is
      pragma Unreferenced (Sender);
      Second : Forms.Form;                --  a form of the handler's: gone with it
      OK     : Controls.Button;
      Clock  : Controls.Timer;
   begin
      Second.Create ("Second");
      Second.Set_Bounds (50, 50, 200, 100);
      Second.Set_Position (Forms.Screen_Center);
      OK.Create (Second, 10, 10, 80, 25, "OK", "OK");
      OK.Set_Modal_Result (Result_OK);
      Clock.Create (Second);
      Clock.Set_Interval (100);
      Clock.On_Timer (Press_OK'Access);
      Check (Second.Show_Modal = Result_OK, "Show_Modal");
      Shown := Shown + 1;
   end Modal_Click;
   procedure Go is
   begin
      Form.Create ("Dialogs", 300, 60);
      Ask.Create (Form, 10, 10, 80, 25, "Ask");
      Ask.On_Click (Ask_Click'Access);
      Fail.Create (Form, 100, 10, 80, 25, "Fail");
      Fail.On_Click (Fail_Click'Access);
      Modal.Create (Form, 190, 10, 80, 25, "Modal");
      Modal.On_Click (Modal_Click'Access);
      Application.Run (Form);
      Check (Asked = 1 and Failed = 1 and Shown = 1, "clicks" & Asked'Image & Failed'Image & Shown'Image);
   end Go;
end Win;
