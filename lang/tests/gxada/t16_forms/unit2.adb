with Ada.Exceptions; with Ada.Strings.Fixed; with Ada.Strings.Unbounded; use Ada.Strings.Unbounded;
with AESXCL.Application; with AESXCL.Automation;
with Checks; use Checks;
package body Unit2 is
   use AESXCL.Forms;
   Created, Closed, Changed : Natural := 0;
   Last : Unbounded_String;

   procedure Form_Create (Sender : in out Component'Class) is
   begin
      Created := Created + 1;
      Check (Sender in Form_2'Class, "OnCreate's sender is the program's form");
      Equal (Form_2 (Sender).Edit_1.Text, "Ελένη", "OnCreate has the controls");
   end Form_Create;
   procedure Form_Close (Sender : in out Component'Class; Action : in out Close_Action) is
      pragma Unreferenced (Sender);
   begin
      Closed := Closed + 1;
      if Closed = 1 then
         Action := Keep_Open;
      end if;
   end Form_Close;
   procedure Button_1_Click (Sender : in out Component'Class) is
      F : Form_2 renames Form_2 (Form_Of (Sender).all);
   begin
      F.Clicks := F.Clicks + 1;
      Last := To_Unbounded_String (Sender.Name);
   end Button_1_Click;
   procedure Edit_1_Change (Sender : in out Component'Class) is
      pragma Unreferenced (Sender);
   begin
      Changed := Changed + 1;
   end Edit_1_Change;
   procedure Edit_1_Key (Sender : in out Component'Class; Key : in out Wide_Wide_Character) is null;

   Handlers : constant Binding_List :=
     [Bind ("FormCreate", Form_Create'Access), Bind ("FormClose", Form_Close'Access),
      Bind ("Edit1Change", Edit_1_Change'Access), Bind ("Edit1KeyPress", Edit_1_Key'Access),
      Bind ("Button1Click", Button_1_Click'Access)];

   procedure Expect (What, Part : String; Bindings : Binding_List; Text : String := "") is
      F : Forms.Form;
   begin
      if Text = "" then
         F.Load ("main.xfm", Bindings);
      else
         F.Load_Text (Text, Bindings);
      end if;
      Check (False, What & ": read");
   exception
      when E : AESXCL_Error =>
         Check (Ada.Strings.Fixed.Index (Ada.Exceptions.Exception_Message (E), Part) > 0,
                What & ": " & Ada.Exceptions.Exception_Message (E));
         Check (not F.Is_Created, What & ": no form left");
   end Expect;

   procedure Tick (Sender : in out Component'Class) is
      use AESXCL.Automation;
      B : Controls.Edit;
      procedure No_File is
         F : Forms.Form;
      begin
         F.Load ("nowhere.xfm", []);
         Check (False, "no file");
      exception
         when AESXCL_Error => null;
      end No_File;
   begin
      Controls.Timer (Sender).Set_Enabled (False);
      Act ("Form2.Button1", "click");
      Equal (To_String (Last), "Button1", "sender");
      Act ("Form2.CheckBox1", "click");
      Equal (To_String (Last), "CheckBox1", "sender without a field");
      Check (Form.Clicks = 2, "clicks" & Form.Clicks'Image);
      Check (Form.Find ("CheckBox1").all in Controls.Check_Box, "Find gives its type");
      Check (Controls.Check_Box (Form.Find ("CheckBox1").all).Checked, "and its state");
      Check (Form.Find ("CheckBox1") = Form.Find ("CheckBox1"), "one object for a control");
      Act ("Form2.Edit1", "set_text", "Νίκος");
      Check (Changed >= 1, "OnChange");

      Expect ("not bound", "Button1Click is not bound", Handlers (1 .. 4));
      Expect ("wrong kind", "has not that event's parameters",
              Handlers (1 .. 4) & Bind ("Button1Click", Form_Close'Access));
      Expect ("no such component", "Edit9 is not in it", Handlers & Bind ("Edit9", B));
      Expect ("wrong class", "Button1 is a TButton, not a TEdit", Handlers & Bind ("Button1", B));
      Expect ("unused", "Nobody is no handler", Handlers & Bind ("Nobody", Edit_1_Change'Access));
      Expect ("not a form", "form:", Handlers, "hello, this is nothing");
      No_File;

      declare        --  written and read again
         Text : constant String := Form.To_Text;
         Copy : Forms.Form;
      begin
         Copy.Load_Text (Text, []);
         Equal (Controls.Edit (Copy.Find ("Edit1").all).Text, "Νίκος", "saved and read");
         Check (Ada.Strings.Fixed.Index (Text, "AxPosting") = 0, "only the program's own in it");
      exception
         when E : AESXCL_Error => Check (False, "copy: " & Ada.Exceptions.Exception_Message (E));
      end;

      Form.Close;
      Check (Form.Visible, "kept open");
      Form.Close;
   exception
      when E : others =>
         Check (False, "the test stopped: " & Ada.Exceptions.Exception_Information (E));
         Application.Terminate_Run;
   end Tick;

   procedure Go is
      Clock : Controls.Timer;
   begin
      Form.Load ("main.xfm",
                 Handlers & Bind ("Edit1", Form.Edit_1) & Bind ("Button1", Form.Button_1));
      Check (Created = 1, "OnCreate" & Created'Image);
      Equal (Form.Caption, "Φόρμα από αρχείο", "caption");
      Equal (Form.Name, "Form2", "name");
      Equal (Not_Set, "", "all set");
      Clock.Create (Form);
      Clock.Set_Interval (150);
      Clock.On_Timer (Tick'Access);
      Application.Run (Form);
      Check (Closed = 2, "OnClose" & Closed'Image);
   end Go;
end Unit2;
