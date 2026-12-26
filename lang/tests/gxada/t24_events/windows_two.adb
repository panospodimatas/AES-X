with Ada.Characters.Latin_1; with Ada.Exceptions; with Ada.Strings.Unbounded; use Ada.Strings.Unbounded;
with AESXCL.Application; with AESXCL.Controls; with AESXCL.Forms;
with Checks; use Checks;
package body Windows_Two is
   use AESXCL;
   use AESXCL.Forms;

   Main, Other, Third : Forms.Form;
   Edit  : Controls.Edit;
   Clock : Controls.Timer;
   Log   : Unbounded_String;
   Step  : Natural := 0;
   Taken : Boolean := False;

   procedure Note (S : String) is
   begin
      Append (Log, S & ' ');
   end Note;

   procedure Activated (Sender : in out Component'Class) is
   begin
      Note (Sender.Name & "+");
   end Activated;
   procedure Deactivated (Sender : in out Component'Class) is
   begin
      Note (Sender.Name & "-");
   end Deactivated;
   procedure Key_Press (Sender : in out Component'Class; Key : in out Wide_Wide_Character) is
      pragma Unreferenced (Sender);
   begin
      Note ("press" & Wide_Wide_Character'Pos (Key)'Image);
   end Key_Press;
   procedure Key_Down (Sender : in out Component'Class; Key : in out Key_Code; Shift : Shift_State) is
      pragma Unreferenced (Sender, Shift);
   begin
      Note ("down" & Key'Image);
   end Key_Down;
   procedure Key_Up (Sender : in out Component'Class; Key : in out Key_Code; Shift : Shift_State) is
      pragma Unreferenced (Shift);
   begin
      Note (Sender.Name & ".up" & Key'Image);
      if Sender.Name = "Form1" and then Taken then
         Key := 0;                          --  the form has it: the edit field gets none
      end if;
   end Key_Up;

   --  Waits (Tick after Tick) until as much has come as is wanted, then compares
   Waited : Natural := 0;
   function Has (Wanted, What : String) return Boolean is
   begin
      Waited := Waited + 1;
      if Length (Log) < Wanted'Length and then Waited < 60 then
         return False;
      end if;
      Equal (To_String (Log), Wanted, What);
      Log := Null_Unbounded_String;
      Waited := 0;
      Step := Step + 1;
      return True;
   end Has;

   procedure Tick (Sender : in out Component'Class) is
      pragma Unreferenced (Sender);
   begin
      case Step is
         when 0 =>
            if Has ("Form1+ ", "the first form shown") then
               Edit.Set_Focus;
            end if;
         when 1 =>                          --  the script presses a
            if Has ("down 97 press 97 Edit1.up 97 ", "a key") then
               Equal (Edit.Text, "a", "it was typed");
               Edit.On_Key_Up (null);
               Main.On_Key_Up (Key_Up'Access);
               Main.Set_Key_Preview (True);
            end if;
         when 2 =>                          --  and b
            if Has ("down 98 press 98 Form1.up 98 ", "the form's, KeyPreview set; the field has none now") then
               Edit.On_Key_Up (Key_Up'Access);
            end if;
         when 3 =>                          --  and c: the form's first, then the field's
            if Has ("down 99 press 99 Form1.up 99 Edit1.up 99 ", "both have one") then
               Taken := True;
            end if;
         when 4 =>                          --  and d
            if Has ("down 100 press 100 Form1.up 100 ", "taken back by the form") then
               Other.Show;
            end if;
         when 5 =>
            if Has ("Form1- Form2+ ", "another form on top") then
               Main.Bring_To_Front;
            end if;
         when 6 =>
            if Has ("Form2- Form1+ ", "the first one again") then
               Other.On_Activate (null);
               Main.On_Deactivate (null);
               Other.Bring_To_Front;
            end if;
         when 7 .. 9 => Step := Step + 1;
         when others =>
            Equal (To_String (Log), "", "no handlers any more");
            Main.Close;
      end case;
   exception
      when E : others =>
         Check (False, "the test stopped: " & Ada.Exceptions.Exception_Information (E));
         Application.Terminate_Run;
   end Tick;

   procedure Go is
      NL   : constant String := [Ada.Characters.Latin_1.LF];
      Text : constant String :=
        "object Form1: TForm1" & NL & "  Left = 100" & NL & "  Top = 100" & NL & "  ClientHeight = 120" & NL
        & "  ClientWidth = 240" & NL & "  OnActivate = Activated" & NL & "  OnDeactivate = Deactivated" & NL
        & "  object Edit1: TEdit" & NL & "    Left = 10" & NL & "    Top = 10" & NL & "    Width = 150" & NL
        & "    Height = 24" & NL & "    OnKeyDown = KeyDown" & NL & "    OnKeyPress = KeyPress" & NL
        & "    OnKeyUp = KeyUp" & NL & "  end" & NL & "end" & NL;
      Handlers : constant Binding_List :=
        [Bind ("Activated", Activated'Access), Bind ("Deactivated", Deactivated'Access),
         Bind ("KeyDown", Key_Down'Access), Bind ("KeyPress", Key_Press'Access)];
   begin
      begin                                 --  OnKeyUp takes a key's handler, no other
         Third.Load_Text (Text, Handlers & Bind ("KeyUp", Activated'Access));
         Check (False, "a wrong handler taken");
      exception
         when AESXCL_Error => null;
      end;
      Main.Load_Text (Text, Handlers & Bind ("KeyUp", Key_Up'Access) & Bind ("Edit1", Edit));
      Other.Create ("Form2");
      Other.Set_Bounds (420, 120, 200, 120);
      Other.On_Activate (Activated'Access);
      Other.On_Deactivate (Deactivated'Access);
      Clock.Create (Main);
      Clock.Set_Interval (300);
      Clock.On_Timer (Tick'Access);
      Application.Run (Main);
      Check (Step = 10, "steps" & Step'Image);
   end Go;
end Windows_Two;
