--  AESXCL for Ada: see aesxcl-forms.ads
--  SPDX-License-Identifier: GPL-2.0-or-later

with Ada.Characters.Handling;
with Ada.Command_Line;
with Ada.Containers.Vectors;
with Ada.Directories;
with Ada.Streams.Stream_IO;
with AESXCL.Controls;
with AESXCL.Dialogs;
with AESXCL.Raw;
with Interfaces.C.Strings;
pragma Unreferenced (AESXCL.Controls, AESXCL.Dialogs);     --  their types, for components read

package body AESXCL.Forms is

   use Interfaces.C;
   use Interfaces.C.Strings;
   use type System.Address;

   function "+" (S : chars_ptr) return String is (if S = Null_Ptr then "" else Value (S));

   function New_Form return Component_Access is (new Form);

   procedure Made;
   procedure Made is
   begin
      if Form_Made /= null then
         Form_Made.all;
      end if;
   end Made;

   ------------
   -- Create --
   ------------

   procedure Create (Self : in out Form; Name : String := "") is
      Ax : Handle;
   begin
      Start;
      if Self.Ax /= No_Handle then
         raise AESXCL_Error with "this form is made already";
      end if;
      Ax := Raw.ax_create (Raw.Const.AX_FORM, No_Handle, To_C (Name));
      if Ax = No_Handle then
         raise AESXCL_Error with "no form made";
      end if;
      Adopt (Self, Ax);
      Made;
   end Create;

   procedure Create (Self : in out Form; Caption : String; Client_Width, Client_Height : Positive) is
   begin
      Create (Self);
      Self.Set_Caption (Caption);
      Self.Set_Client_Size (Client_Width, Client_Height);
   end Create;

   overriding procedure Create (Self : in out Form; Parent : in out Component'Class; Name : String := "") is
   begin
      raise AESXCL_Error with "a form has no parent";
   end Create;

   ----------
   -- Bind --
   ----------

   function "+" (S : String) return SU.Unbounded_String renames SU.To_Unbounded_String;

   function Bind (Name : String; Target : in out Component'Class) return Binding is
     (Kind => To_Component, Name => +Name, Target => Target'Unchecked_Access, others => <>);
   function Bind (Name : String; Handler : not null Notify_Handler) return Binding is
     (Kind => To_Notify, Name => +Name, Notify => Handler, others => <>);
   function Bind (Name : String; Handler : not null Key_Press_Handler) return Binding is
     (Kind => To_Key_Press, Name => +Name, Key_Press => Handler, others => <>);
   function Bind (Name : String; Handler : not null Key_Handler) return Binding is
     (Kind => To_Key, Name => +Name, Key => Handler, others => <>);
   function Bind (Name : String; Handler : not null Mouse_Handler) return Binding is
     (Kind => To_Mouse, Name => +Name, Mouse => Handler, others => <>);
   function Bind (Name : String; Handler : not null Close_Handler) return Binding is
     (Kind => To_Close, Name => +Name, Close => Handler, others => <>);
   function Bind (Name : String; Handler : not null Close_Query_Handler) return Binding is
     (Kind => To_Close_Query, Name => +Name, Close_Query => Handler, others => <>);
   function Bind (Name : String; Handler : not null Draw_Cell_Handler) return Binding is
     (Kind => To_Draw_Cell, Name => +Name, Draw_Cell => Handler, others => <>);

   ----------
   -- Load --
   ----------

   type Request is record          --  "OnClick = Button1Click"
      Ax      : Handle;
      Event   : SU.Unbounded_String;
      Handler : SU.Unbounded_String;
   end record;
   package Request_Vectors is new Ada.Containers.Vectors (Positive, Request);

   Requests : Request_Vectors.Vector;     --  the form being read's

   procedure On_Bind (C : Raw.AxControl; Event, Handler : chars_ptr; Data : System.Address)
     with Convention => C;
   procedure On_Bind (C : Raw.AxControl; Event, Handler : chars_ptr; Data : System.Address) is
      pragma Unreferenced (Data);
   begin
      Requests.Append (Request'(C, +(+Event), +(+Handler)));
   exception
      when others => null;               --  (Storage_Error: nothing may reach C)
   end On_Bind;

   --  A file's event name and the handlers it takes
   function Event_Of (Name : String; Event : out Event_Id) return Boolean;
   function Event_Of (Name : String; Event : out Event_Id) return Boolean is
      Upper : constant String := Ada.Characters.Handling.To_Upper (Name);
   begin
      Event := Click_Event;
      for E in Event_Id loop
         declare
            Image : constant String := E'Image;     --  DBL_CLICK_EVENT -> ONDBLCLICK
            Short : String := "ON" & Image (Image'First .. Image'Last - 6);
            Last  : Natural := Short'First - 1;
         begin
            for C of String'(Short) loop
               if C /= '_' then
                  Last := Last + 1;
                  Short (Last) := C;
               end if;
            end loop;
            if Short (Short'First .. Last) = Upper then
               Event := E;
               return True;
            end if;
         end;
      end loop;
      if Upper = "ONSELECTCELL" then
         Event := Select_Event;
      elsif Upper = "ONSECTIONCLICK" then
         Event := Column_Click_Event;
      elsif Upper = "ONSETEDITTEXT" then
         Event := Change_Event;
      else
         return False;
      end if;
      return True;
   end Event_Of;

   procedure Load_Text (Self : in out Form; Text : String; Bindings : Binding_List) is
      Wrong : SU.Unbounded_String;
      Used  : array (Bindings'Range) of Boolean := (others => False);
      Is_New : constant Boolean := Self.Ax = No_Handle;
      C_Text : chars_ptr;
      Ax    : Handle;
      On_Create : Notify_Handler;

      procedure Note (S : String);
      procedure Note (S : String) is
      begin
         SU.Append (Wrong, (if SU.Length (Wrong) = 0 then "" else "; ") & S);
      end Note;

      procedure Connect (R : Request);
      procedure Connect (R : Request) is
         Name  : constant String := SU.To_String (R.Handler);
         Event : Event_Id;
         Owner : constant Component_Access := Object_Of (R.Ax);
         Where : constant String := Owner.Name & "." & SU.To_String (R.Event);
         Create_Event : constant Boolean :=      --  not AESXCL's: Load's own, once all is connected
           R.Ax = Ax and then Ada.Characters.Handling.To_Upper (SU.To_String (R.Event)) = "ONCREATE";
      begin
         if not Create_Event and then not Event_Of (SU.To_String (R.Event), Event) then
            Note (Where & ": no such event");
            return;
         end if;
         for I in Bindings'Range loop
            declare
               B : Binding renames Bindings (I);
            begin
               if B.Kind /= To_Component and then SU.To_String (B.Name) = Name then
                  Used (I) := True;
                  if Create_Event and then B.Kind = To_Notify then
                     On_Create := B.Notify;
                  elsif Create_Event then
                     Note (Where & ": " & Name & " has not that event's parameters");
                  elsif B.Kind = To_Notify and then Event in Notify_Event_Id then
                     Set_Handler (Owner.all, Event, B.Notify);
                  elsif B.Kind = To_Mouse and then Event in Mouse_Event_Id then
                     Set_Handler (Owner.all, Event, B.Mouse);
                  elsif B.Kind = To_Key_Press and then Event = Key_Press_Event then
                     Set_Handler (Owner.all, B.Key_Press);
                  elsif B.Kind = To_Key and then Event in Key_Event_Id then
                     Set_Handler (Owner.all, Event, B.Key);
                  elsif B.Kind = To_Close and then Event = Close_Event then
                     Set_Handler (Owner.all, B.Close);
                  elsif B.Kind = To_Close_Query and then Event = Close_Query_Event then
                     Set_Handler (Owner.all, B.Close_Query);
                  elsif B.Kind = To_Draw_Cell and then Event = Draw_Cell_Event then
                     Set_Handler (Owner.all, B.Draw_Cell);
                  else
                     Note (Where & ": " & Name & " has not that event's parameters");
                  end if;
                  return;
               end if;
            end;
         end loop;
         Note (Where & ": " & Name & " is not bound");
      end Connect;

   begin
      Start;
      if Is_New then
         Create (Self);
      end if;
      Requests.Clear;
      C_Text := New_String (Text);
      Ax := Raw.ax_form_read_xfm (Self.Ax, C_Text, On_Bind'Access, System.Null_Address);
      Free (C_Text);
      if Ax = No_Handle then
         Note (+Raw.ax_xfm_error);
      else
         for I in Bindings'Range loop          --  the program's own objects first: handlers go to them
            if Bindings (I).Kind = To_Component then
               declare
                  Name   : constant String := SU.To_String (Bindings (I).Name);
                  Target : constant Component_Access := Bindings (I).Target;
                  Found  : constant Handle := Raw.ax_find (Ax, To_C (Name));
               begin
                  Used (I) := True;
                  if Found = No_Handle then
                     Note (Name & " is not in it");
                  elsif +Raw.ax_class_name (Found) /= Target.Class_Name then
                     Note (Name & " is a " & (+Raw.ax_class_name (Found)) & ", not a " & Target.Class_Name);
                  elsif Target.Ax /= Found then
                     Adopt (Target.all, Found);
                  end if;
               end;
            end if;
         end loop;
         for R of Requests loop
            Connect (R);
         end loop;
         for I in Bindings'Range loop
            if not Used (I) then
               Note (SU.To_String (Bindings (I).Name) & " is no handler of it");
            end if;
         end loop;
      end if;
      Requests.Clear;
      if SU.Length (Wrong) > 0 then
         if Is_New then
            Self.Destroy;
         end if;
         raise AESXCL_Error with "form: " & SU.To_String (Wrong);
      end if;
      if On_Create /= null then
         On_Create (Self);
      end if;
   end Load_Text;

   procedure Load (Self : in out Form; File : String; Bindings : Binding_List) is
      package IO renames Ada.Streams.Stream_IO;

      function Path return String;
      function Path return String is
         Here : constant String := Ada.Directories.Containing_Directory (Ada.Command_Line.Command_Name);
         Beside : constant String := Here & "/" & File;
      begin
         return (if Ada.Directories.Exists (Beside) then Beside else File);
      exception
         when others => return File;     --  (File is a whole path: not a name to put after a folder)
      end Path;

      F : IO.File_Type;
   begin
      begin
         IO.Open (F, IO.In_File, Path);
      exception
         when IO.Name_Error | IO.Use_Error =>
            raise AESXCL_Error with "form file " & File & ": not read";
      end;
      declare
         Text : String (1 .. Natural (IO.Size (F)));
      begin
         String'Read (IO.Stream (F), Text);
         IO.Close (F);
         Load_Text (Self, Text, Bindings);
      end;
   end Load;

   function Not_Set return String is (+Raw.ax_xfm_skipped);

   function To_Text (Self : Form) return String is
   begin
      if Form_Saving /= null then
         Form_Saving.all;
      end if;
      return T : constant String := Value_And_Free (Raw.ax_form_write_xfm (H (Self), System.Null_Address)) do
         Made;
      end return;
   end To_Text;

   procedure Save (Self : Form; File : String) is
      package IO renames Ada.Streams.Stream_IO;
      F : IO.File_Type;
      T : constant String := Self.To_Text;
   begin
      IO.Create (F, IO.Out_File, File);
      String'Write (IO.Stream (F), T);
      IO.Close (F);
   end Save;

   function Find (Self : Form; Name : String) return access Component'Class is
     (Object_Of (Raw.ax_find (H (Self), To_C (Name))));

   function Form_Of (Item : Component'Class) return not null access Form'Class is
      O : constant Component_Access := Object_Of (Raw.ax_form_of (H (Item)));
   begin
      if O = null then
         raise AESXCL_Error with Item.Class_Name & " is on no form";
      end if;
      return Form'Class (O.all)'Unchecked_Access;
   end Form_Of;

   --------------------
   -- What it can do --
   --------------------

   function Show_Modal (Self : in out Form) return Dialog_Result is
     (Dialog_Result (Raw.ax_show_modal (H (Self))));

   procedure Close (Self : in out Form) is
   begin
      Raw.ax_close (H (Self));
   end Close;

   procedure Bring_To_Front (Self : in out Form) is
   begin
      Raw.ax_bring_to_front (H (Self));
   end Bring_To_Front;

   function Modal_Result (Self : Form) return Dialog_Result is
     (Dialog_Result (Raw.ax_modal_result (H (Self))));

   procedure Set_Modal_Result (Self : in out Form; Value : Dialog_Result) is
   begin
      Raw.ax_set_modal_result (H (Self), int (Value));
   end Set_Modal_Result;

   function Border (Self : Form) return Border_Style is
     (Border_Style'Val (Raw.ax_border_style (H (Self))));

   procedure Set_Border (Self : in out Form; Value : Border_Style) is
   begin
      Raw.ax_set_border_style (H (Self), Border_Style'Pos (Value));
   end Set_Border;

   function Position (Self : Form) return Form_Position is
     (Form_Position'Val (Raw.ax_form_position (H (Self))));

   procedure Set_Position (Self : in out Form; Value : Form_Position) is
   begin
      Raw.ax_set_form_position (H (Self), Form_Position'Pos (Value));
   end Set_Position;

   procedure Set_Key_Preview (Self : in out Form; Value : Boolean) is
   begin
      Raw.ax_set_key_preview (H (Self), Boolean'Pos (Value));
   end Set_Key_Preview;

   procedure Set_Menu (Self : in out Form; Value : in out AESXCL.Menus.Main_Menu'Class) is
   begin
      Raw.ax_set_menu (H (Self), H (Value));
   end Set_Menu;

   function Active_Control (Self : Form) return access Component'Class is
     (Object_Of (Raw.ax_active_control (H (Self))));

   procedure On_Show (Self : in out Form; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Show_Event, Handler);
   end On_Show;

   procedure On_Hide (Self : in out Form; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Hide_Event, Handler);
   end On_Hide;

   procedure On_Activate (Self : in out Form; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Activate_Event, Handler);
   end On_Activate;

   procedure On_Deactivate (Self : in out Form; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Deactivate_Event, Handler);
   end On_Deactivate;

   procedure On_Close (Self : in out Form; Handler : Close_Handler) is
   begin
      Set_Handler (Self, Handler);
   end On_Close;

   procedure On_Close_Query (Self : in out Form; Handler : Close_Query_Handler) is
   begin
      Set_Handler (Self, Handler);
   end On_Close_Query;

   procedure On_Language_Change (Self : in out Form; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Language_Change_Event, Handler);
   end On_Language_Change;

begin
   Register ("TForm", New_Form'Access);
end AESXCL.Forms;
