with Ada.Environment_Variables; with Ada.Exceptions; with Ada.Strings.Fixed; with Ada.Strings.Unbounded; use Ada.Strings.Unbounded;
with AESXCL.Application; with AESXCL.Automation; with AESXCL.Canvases;
with Checks; use Checks;
package body App is
   use AESXCL.Controls; use AESXCL.Forms; use AESXCL.Menus;
   Errors, Changes, Paints, Quits, Closes : Natural := 0;
   Last_Error : Unbounded_String;
   Text_Wide  : Natural := 0;

   procedure Hello_Click (Sender : in out Component'Class) is
      Me : Counter_Button renames Counter_Button (Sender);          --  the program's own object
      F  : Main_Form renames Main_Form (Form_Of (Sender).all);
   begin
      Me.Count := Me.Count + 1;
      F.Greeting.Set_Caption ("Γειά σου, " & F.Name_Edit.Text & "!");
   end Hello_Click;
   procedure Name_Change (Sender : in out Component'Class) is
      pragma Unreferenced (Sender);
   begin
      Changes := Changes + 1;
   end Name_Change;
   procedure Failing (Sender : in out Component'Class) is
      pragma Unreferenced (Sender);
      X : Integer := Paints;
   begin
      X := X - X;
      X := 1 / X;
      Changes := X;
   end Failing;
   procedure Suicide (Sender : in out Component'Class) is
   begin
      Sender.Destroy;                                               --  freed in its own handler
      Check (not Sender.Is_Created, "destroyed in its handler");
   end Suicide;
   procedure Quit_Click (Sender : in out Component'Class) is
      pragma Unreferenced (Sender);
   begin
      Quits := Quits + 1;
   end Quit_Click;
   procedure Paint (Sender : in out Component'Class) is
      use AESXCL.Canvases;
      C : constant Canvas := Canvas_Of (Control'Class (Sender));
   begin
      Paints := Paints + 1;
      C.Set_Pen (Navy, 2);
      C.Set_Brush (Yellow);
      C.Draw_Rectangle ((0, 0, C.Width, C.Height));
      C.Set_Brush (Red);
      C.Polygon ([(10, 40), (30, 10), (50, 40)]);
      C.Set_Font ("", 10.0, [Bold => True, others => False], Black);
      C.Set_Brush (Yellow, Canvases.Clear);
      C.Text_In ((55, 5, C.Width - 5, C.Height - 5), "Καμβάς", Align => Center, Place => Middle);
      Text_Wide := C.Text_Width ("Καμβάς");
   end Paint;
   procedure On_Error (E : Ada.Exceptions.Exception_Occurrence) is
   begin
      Errors := Errors + 1;
      Last_Error := To_Unbounded_String (Ada.Exceptions.Exception_Name (E));
   end On_Error;
   procedure Closing (Sender : in out Component'Class; Action : in out Close_Action) is
      pragma Unreferenced (Sender, Action);
   begin
      Closes := Closes + 1;
   end Closing;

   procedure Raises (Wanted : String; Action : not null access procedure; What : String) is
   begin
      Action.all;
      Check (False, What & ": no exception");
   exception
      when E : others => Equal (Ada.Exceptions.Exception_Name (E), Wanted, What);
   end Raises;

   procedure Test_Controls;
   procedure Tick (Sender : in out Component'Class) is
   begin
      Timer (Sender).Set_Enabled (False);
      Test_Controls;
      AESXCL.Automation.Act (Form.Name, "close");
   exception
      when E : others =>
         Check (False, "the test stopped: " & Ada.Exceptions.Exception_Information (E));
         Application.Terminate_Run;
   end Tick;

   procedure Test_Controls is
      use AESXCL.Automation;
      F : Main_Form renames Form;
      procedure No_Item is
         S : constant String := F.List.Items.Item (99);
      begin
         Check (S = "", "never here");
      end No_Item;
      procedure No_Member is
      begin
         F.List.Set_Member ("NoSuchThing", Arg (1));
      end No_Member;
      procedure Not_Created is
         B : Button;
      begin
         B.Set_Caption ("?");
      end Not_Created;
      procedure Twice is
      begin
         F.Hello.Create (F);
      end Twice;
   begin
      --  what a user does
      Act ("NameEdit", "set_text", "Πάνο");
      Check (Changes >= 1, "OnChange");
      Act ("Hello", "click");
      Act ("Hello", "click");
      Check (F.Hello.Count = 2, "the button's own field" & F.Hello.Count'Image);
      Equal (F.Greeting.Caption, "Γειά σου, Πάνο!", "Greek caption");
      Act ("Agree", "check", "1");
      Check (F.Agree.Checked, "Checked");
      Act ("List", "select", "Ada");
      Check (F.List.Item_Index = 1, "Item_Index" & F.List.Item_Index'Image);
      Act ("Quit", "click");
      Check (Quits = 1, "menu item");

      --  lists
      Check (F.List.Items.Count = 3, "Count");
      Equal (F.List.Items.Item (2), "Pascal", "Item");
      Check (F.List.Items.Index_Of ("Pascal") = 2 and F.List.Items.Index_Of ("?") = -1, "Index_Of");
      F.List.Items.Insert (0, "Assembly");
      F.List.Items.Delete (1);
      Equal (F.List.Items.Text, "Assembly" & ASCII.LF & "Ada" & ASCII.LF & "Pascal" & ASCII.LF, "list's Text");
      Check (F.Notes.Lines.Count = 2, "memo lines" & F.Notes.Lines.Count'Image);
      F.Notes.Lines.Add ("τρία");
      Equal (F.Notes.Lines.Item (2), "τρία", "memo line");
      Raises ("CONSTRAINT_ERROR", No_Item'Access, "item 99");

      --  members, colours, fonts, places
      F.Combo.Set_Item_Index (1);
      Equal (F.Combo.Text, "δύο", "combo");
      F.Bar.Set_Max (50);
      F.Bar.Set_Position (30);
      Check (F.Bar.Max = 50 and F.Bar.Position = 30, "track bar");
      F.Grid.Set_Cell (1, 1, "κελί");
      Equal (F.Grid.Cell (1, 1), "κελί", "cell");
      declare
         K : Value_List_Editor; T : Tree_View; V : List_View; N : Integer;
      begin
         K.Create (F, 295, 100, 80, 40, Name => "Pairs");
         K.Insert_Row ("κλειδί", "τιμή");
         Equal (K.Value_Of ("κλειδί"), "τιμή", "value list");
         K.Insert_Row ("δύο", "2");
         K.Set_Value_Of ("κλειδί", "νέα");
         K.Set_Value_Of ("τρία", "3");
         K.Set_Key (1, "ΔΥΟ");
         Check (K.Value_Of ("κλειδί") = "νέα" and K.Value_Of ("τρία") = "3" and K.Value_Of ("ΔΥΟ") = "2", "value list set");
         T.Create (F, 295, 250, 80, 40, Name => "Tree2");
         T.Items.Add ("ρίζα");
         N := T.Add_Child (0, "παιδί");
         Equal (T.Item_Text (N), "παιδί", "tree's child");
         T.Set_Item_Text (N, "άλλο");
         Equal (T.Item_Text (N), "άλλο", "tree's text set");
         Check (T.Parent_Index (N) = 0 and T.Child_Count (0) = 1 and T.Child_Count (-1) = 1, "tree");
         V.Create (F, 295, 290, 80, 40, Name => "View");
         V.Add_Column ("Στήλη", 50);
         V.Add_Column ("Άλλη", 30);
         V.Items.Add ("α");
         V.Set_Sub_Item (0, 0, "β");
         Equal (V.Sub_Item (0, 0), "β", "sub-item");
      end;
      F.Shape.Set_Shape (Ellipse);
      Check (F.Shape.Shape = Ellipse, "enumeration");
      F.Shape.Brush.Set_Color (Red);
      Check (F.Shape.Brush.Get_Color = Red, "Brush.Color" & F.Shape.Brush.Get_Color'Image);
      F.Shape.Pen.Set_Width (3);
      Check (F.Shape.Pen.Width = 3, "Pen.Width");
      F.Name_Edit.Set_Ground (RGB (255, 250, 200));
      Check (F.Name_Edit.Ground = 16#FFFAC8#, "Ground");
      F.Hello.Set_Font (Style => [Bold | Italic => True, others => False]);
      Check (F.Hello.Font_Style_Of (Bold) and not F.Hello.Font_Style_Of (Underline), "font style");
      F.Hello.Set_Bounds (5, 6, 107, 28);
      Check (F.Hello.Left = 5 and F.Hello.Top = 6 and F.Hello.Width = 107 and F.Hello.Height = 28, "bounds");
      F.List.Set_Anchors ([Left | Top | Bottom => True, Right => False]);
      Check (F.List.Anchors = [Left | Top | Bottom => True, Right => False], "Anchors");
      declare
         Value : constant Long_Long_Integer := (if Standard'Address_Size = 64 then -12345678901 else -1234567890);
      begin
         F.Hello.Set_Tag (Value);
         Check (F.Hello.Tag = Value, "Tag");
      end;
      F.Hello.Set_Enabled (False);
      Check (not F.Hello.Enabled, "Enabled");
      Raises ("AESXCL.AESXCL_ERROR", No_Member'Access, "no member");
      Raises ("AESXCL.AESXCL_ERROR", Not_Created'Access, "not created");
      Raises ("AESXCL.AESXCL_ERROR", Twice'Access, "created twice");

      --  an exception in a handler stops there; one of the button's handlers frees it
      declare
         B : Button;
      begin
         B.Create (F, 5, 300, 60, 20, "Error", "Fails");
         B.On_Click (Failing'Access);
         Act ("Fails", "click");
         Check (Errors = 1, "exception hook" & Errors'Image);
         Equal (To_String (Last_Error), "CONSTRAINT_ERROR", "the exception");
         B.On_Click (Suicide'Access);
         Act ("Fails", "click");
         Check (not B.Is_Created, "freed by its handler");
      end;
      for I in 1 .. 50 loop           --  objects that come and go
         declare
            P : Panel; L : Label;
         begin
            P.Create (F, 0, 0, 10, 10, Name => "Coming");
            L.Create (P, 0, 0, 5, 5, "x", "Inner");
            Check (F.Find ("Inner") /= null, "found");
         end;
         Check (F.Find ("Coming") = null, "gone with its object");
      end loop;

      --  pictures
      declare
         use AESXCL.Canvases;
         P, Q : Bitmap;
      begin
         P.Set_Size (40, 30);
         P.Canvas_Of.Set_Brush (Lime);
         P.Canvas_Of.Fill ((0, 0, 40, 30));
         P.Canvas_Of.Set_Pixel (3, 4, Red);
         Q.Assign (P);
         Check (Q.Width = 40 and Q.Canvas_Of.Pixel (3, 4) = Red and Q.Canvas_Of.Pixel (10, 10) = Lime, "bitmap");
      end;
      F.Area.Repaint;
      Application.Process_Messages;
      Check (Paints >= 1, "OnPaint");
      Check (Text_Wide > 10, "text width" & Text_Wide'Image);
      Check (Ada.Strings.Fixed.Index (Describe, "Γειά σου, Πάνο!") > 0, "described");
      if Ada.Environment_Variables.Exists ("CLIPBOARD_TEST") and then Canvases.Clipboard_Has_Text then
         declare      --  the user's own: put back
            Old : constant String := Canvases.Clipboard_Text;
         begin
            Canvases.Set_Clipboard_Text ("πρόχειρο");
            Equal (Canvases.Clipboard_Text, "πρόχειρο", "clipboard");
            Canvases.Set_Clipboard_Text (Old);
         end;
      end if;
   end Test_Controls;

   procedure Go is
      F : Main_Form renames Form;
   begin
      Create (F, "Δοκιμή gxAda", 460, 340);
      F.Set_Name ("Form1");
      F.On_Close (Closing'Access);
      F.Menu.Create (F, "MainMenu");
      F.File.Add_To (F.Menu, "&Αρχείο");
      F.Quit.Add_To (F.File, "Έ&ξοδος", Quit_Click'Access, "Ctrl+Q", "Quit");
      F.Set_Menu (F.Menu);
      F.Name_Edit.Create (F, 5, 40, 120, 24, Name => "NameEdit");
      F.Name_Edit.On_Change (Name_Change'Access);
      F.Hello.Create (F, 5, 5, 120, 28, "&Χαιρετισμός", "Hello");
      F.Hello.On_Click (Hello_Click'Access);
      F.Greeting.Create (F, 135, 12, 200, 20, "", "Greeting");
      F.Agree.Create (F, 5, 70, 120, 20, "Συμφωνώ", "Agree");
      F.List.Create (F, 5, 95, 120, 80, Name => "List");
      F.List.Items.Add ("C");
      F.List.Items.Add ("Ada");
      F.List.Items.Add ("Pascal");
      F.Combo.Create (F, 5, 180, 120, 24, Name => "Combo");
      F.Combo.Items.Add ("ένα");
      F.Combo.Items.Add ("δύο");
      F.Notes.Create (F, 135, 40, 150, 100, Name => "Notes");
      F.Notes.Set_Text ("ένα" & ASCII.LF & "δύο");
      F.Bar.Create (F, 5, 210, 120, 30, Name => "Bar");
      F.Grid.Create (F, 135, 150, 150, 90, Name => "Grid");
      F.Tree.Create (F, 295, 150, 150, 90, Name => "Tree");
      F.Shape.Create (F, 295, 40, 70, 60, Name => "Shape");
      F.Area.Create (F, 135, 250, 150, 50, Name => "Area");
      F.Area.On_Paint (Paint'Access);
      F.Clock.Create (F, "Clock");
      F.Clock.Set_Interval (200);
      F.Clock.On_Timer (Tick'Access);
      Application.On_Exception (On_Error'Access);
      Application.Run (F);
      Check (Closes = 1, "OnClose" & Closes'Image);
   end Go;
end App;
