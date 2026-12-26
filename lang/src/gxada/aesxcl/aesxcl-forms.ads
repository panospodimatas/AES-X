--  AESXCL for Ada: forms, made in code or read from AESBuilder's .xfm files
--  SPDX-License-Identifier: GPL-2.0-or-later

with AESXCL.Menus;

package AESXCL.Forms is

   type Border_Style is (No_Border, Single, Sizeable, Dialog, Tool_Window, Sizeable_Tool_Window);
   type Form_Position is
     (Designed, Default, Default_Position_Only, Default_Size_Only, Screen_Center, Desktop_Center,
      Main_Form_Center, Owner_Form_Center);

   type Form is new Window_Control with private;
   overriding function Class_Name (Self : Form) return String is ("TForm");

   --  The first form made is the main one: the program ends when it is closed

   procedure Create (Self : in out Form; Name : String := "");
   procedure Create (Self : in out Form; Caption : String; Client_Width, Client_Height : Positive);

   overriding procedure Create (Self : in out Form; Parent : in out Component'Class; Name : String := "");
   --  A form has no parent: AESXCL_Error

   -----------------
   -- Form files --
   -----------------

   --  A form file's text names components and handlers; these say what they are in the program:
   --
   --     Self.Load ("main.xfm", [Bind ("Button1", Self.Button1),
   --                             Bind ("Button1Click", Button1_Click'Access)]);
   --
   --  A component that is not bound still has its look and its handlers, and Find gives it.
   --  AESXCL_Error: the file is not a form; a name bound is not in it, or is of another class or kind; a
   --  handler it names is not bound.  All of them are listed.
   --
   --  The form's OnCreate runs last, in Load; what it raises, Load raises.  There is no OnDestroy: a form
   --  type of the program's can have a Finalize.

   type Binding is private;
   type Binding_List is array (Positive range <>) of Binding;

   function Bind (Name : String; Target : in out Component'Class) return Binding;
   function Bind (Name : String; Handler : not null Notify_Handler) return Binding;
   function Bind (Name : String; Handler : not null Key_Press_Handler) return Binding;
   function Bind (Name : String; Handler : not null Key_Handler) return Binding;
   function Bind (Name : String; Handler : not null Mouse_Handler) return Binding;
   function Bind (Name : String; Handler : not null Close_Handler) return Binding;
   function Bind (Name : String; Handler : not null Close_Query_Handler) return Binding;
   function Bind (Name : String; Handler : not null Draw_Cell_Handler) return Binding;

   procedure Load (Self : in out Form; File : String; Bindings : Binding_List);
   --  Create the form from a file: beside the program, or in the current folder.  UTF-8.
   procedure Load_Text (Self : in out Form; Text : String; Bindings : Binding_List);
   function Not_Set return String;
   --  What the last file had that was not set ("Image1.Picture.Data"); "" nothing

   procedure Save (Self : Form; File : String);     --  as a form file
   function To_Text (Self : Form) return String;

   function Find (Self : Form; Name : String) return access Component'Class;
   --  A component by its name; null: none.  It is of its own type: Button (F.Find ("OK").all)
   function Form_Of (Item : Component'Class) return not null access Form'Class;
   --  The form a component is on (a form: itself)

   --------------------
   -- What it can do --
   --------------------

   function Show_Modal (Self : in out Form) return Dialog_Result;
   procedure Close (Self : in out Form);
   procedure Bring_To_Front (Self : in out Form);
   function Modal_Result (Self : Form) return Dialog_Result;
   procedure Set_Modal_Result (Self : in out Form; Value : Dialog_Result);     --  not None: a modal form closes
   function Border (Self : Form) return Border_Style;
   procedure Set_Border (Self : in out Form; Value : Border_Style);
   function Position (Self : Form) return Form_Position;
   procedure Set_Position (Self : in out Form; Value : Form_Position);
   procedure Set_Key_Preview (Self : in out Form; Value : Boolean);     --  On_Key_Press sees every key first
   procedure Set_Menu (Self : in out Form; Value : in out AESXCL.Menus.Main_Menu'Class);
   function Active_Control (Self : Form) return access Component'Class;

   procedure On_Show (Self : in out Form; Handler : Notify_Handler);
   procedure On_Hide (Self : in out Form; Handler : Notify_Handler);
   procedure On_Activate (Self : in out Form; Handler : Notify_Handler);
   procedure On_Deactivate (Self : in out Form; Handler : Notify_Handler);
   --  Its window comes on top; another form of the program takes its place there
   procedure On_Close (Self : in out Form; Handler : Close_Handler);
   procedure On_Close_Query (Self : in out Form; Handler : Close_Query_Handler);
   procedure On_Language_Change (Self : in out Form; Handler : Notify_Handler);

private

   type Form is new Window_Control with null record;

   type Binding_Kind is
     (To_Component, To_Notify, To_Key_Press, To_Key, To_Mouse, To_Close, To_Close_Query, To_Draw_Cell);
   type Binding is record
      Kind        : Binding_Kind := To_Component;
      Name        : SU.Unbounded_String;
      Target      : Component_Access;
      Notify      : Notify_Handler;
      Key_Press   : Key_Press_Handler;
      Key         : Key_Handler;
      Mouse       : Mouse_Handler;
      Close       : Close_Handler;
      Close_Query : Close_Query_Handler;
      Draw_Cell   : Draw_Cell_Handler;
   end record;

end AESXCL.Forms;
