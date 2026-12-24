with Ada.Strings.Fixed; use Ada.Strings, Ada.Strings.Fixed;
with AESXCL.Dialogs;

package body Main_Form is

   procedure Who_Change (Sender : in out Component'Class) is
      pragma Unreferenced (Sender);
   begin
      Form.Greet.Set_Enabled (Trim (Form.Who.Text, Both) /= "");
   end Who_Change;

   procedure Greet_Click (Sender : in out Component'Class) is
      pragma Unreferenced (Sender);
   begin
      Form.Greetings := Form.Greetings + 1;
      Form.Greeting.Set_Caption
        ("Hello, " & Trim (Form.Who.Text, Both) & "! (" & Trim (Form.Greetings'Image, Both) & ")");
   end Greet_Click;

   procedure Quit_Click (Sender : in out Component'Class) is
      pragma Unreferenced (Sender);
   begin
      if Dialogs.Ask ("Close the greeter?") = Result_Yes then
         Form.Close;
      end if;
   end Quit_Click;

   procedure Load is
      use Forms;
   begin
      Form.Load
        ("mainform.xfm",
         [Bind ("who", Form.Who),
          Bind ("greeting", Form.Greeting),
          Bind ("greet", Form.Greet),
          Bind ("whoChange", Who_Change'Access),
          Bind ("greetClick", Greet_Click'Access),
          Bind ("quitClick", Quit_Click'Access)]);
      Form.Greet.Set_Enabled (False);
   end Load;

end Main_Form;
