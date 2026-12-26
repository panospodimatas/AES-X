--  AESXCL for Ada: the VCL's components on the AES, as Ada objects
--  SPDX-License-Identifier: GPL-2.0-or-later
--
--  This package has what every component has in common.  The components themselves are in
--  AESXCL.Controls, .Menus and .Dialogs, forms in .Forms, the program's run in .Application,
--  drawing in .Canvases, other tasks' way to the windows in .Posting.  AESXCL.Raw is the C API.
--
--  A component is an object of the program's (a variable, a form's field); Create makes its control on
--  its parent.  The object frees its control when it goes away, and forgets it when AESXCL frees it (its
--  form was freed): using it then, or before Create, raises AESXCL_Error.
--
--  Texts are UTF-8.  Items, rows and columns count from 0 and -1 is none, as in AESXCL.
--  Everything here is for the task that runs the application; see AESXCL.Posting for the others.

with Ada.Exceptions;
with Interfaces;
private with Ada.Finalization;
private with Ada.Strings.Unbounded;
private with Interfaces.C.Strings;
private with System;

package AESXCL is

   AESXCL_Error : exception;

   ------------
   -- Values --
   ------------

   type Color is new Interfaces.Unsigned_32;     --  16#RRGGBB#, or one of the system's below

   type Color_Part is range 0 .. 255;
   function RGB (Red, Green, Blue : Color_Part) return Color is
     (Color (Red) * 16#1_0000# + Color (Green) * 16#100# + Color (Blue));

   Black   : constant Color := 16#000000#;
   Maroon  : constant Color := 16#800000#;
   Green   : constant Color := 16#008000#;
   Olive   : constant Color := 16#808000#;
   Navy    : constant Color := 16#000080#;
   Purple  : constant Color := 16#800080#;
   Teal    : constant Color := 16#008080#;
   Gray    : constant Color := 16#808080#;
   Silver  : constant Color := 16#C0C0C0#;
   Red     : constant Color := 16#FF0000#;
   Lime    : constant Color := 16#00FF00#;
   Yellow  : constant Color := 16#FFFF00#;
   Blue    : constant Color := 16#0000FF#;
   Fuchsia : constant Color := 16#FF00FF#;
   Aqua    : constant Color := 16#00FFFF#;
   White   : constant Color := 16#FFFFFF#;

   Window_Color           : constant Color := 16#8000_0000#;
   Window_Text_Color      : constant Color := 16#8000_0001#;
   Button_Face_Color      : constant Color := 16#8000_0002#;
   Highlight_Color        : constant Color := 16#8000_0003#;
   Accent_Color           : constant Color := 16#8000_0004#;
   Button_Shadow_Color    : constant Color := 16#8000_0005#;
   Button_Highlight_Color : constant Color := 16#8000_0006#;
   Gray_Text_Color        : constant Color := 16#8000_0007#;
   Theme_Color            : constant Color := 16#FFFF_FFFF#;     --  none of its own: the theme's

   type Rectangle is record
      Left, Top, Right, Bottom : Integer := 0;     --  Right and Bottom are outside it
   end record;

   type Align_Mode is (No_Align, Top, Bottom, Left, Right, Client);

   type Anchor is (Left, Top, Right, Bottom);
   type Anchor_Set is array (Anchor) of Boolean;

   type Text_Alignment is (Left, Center, Right);

   type Font_Style is (Bold, Italic, Underline, Strikeout);
   type Font_Styles is array (Font_Style) of Boolean;
   Plain : constant Font_Styles := [others => False];

   type Shift_State is record
      Shift, Ctrl, Alt : Boolean := False;
      Horizontal       : Boolean := False;     --  the horizontal wheel (On_Mouse_Wheel)
   end record;

   type Mouse_Button is (None, Left, Right, Middle);

   type Close_Action is (Keep_Open, Hide, Free, Minimize);

   type Cell_State is record
      Selected, Focused, Fixed : Boolean := False;
   end record;

   type Key_Code is new Interfaces.Unsigned_16;     --  GEM's key: scan code * 256 + ASCII

   type Dialog_Result is new Integer;     --  a modal form's; 100 and more are the program's own
   Result_None   : constant Dialog_Result := 0;
   Result_OK     : constant Dialog_Result := 1;
   Result_Cancel : constant Dialog_Result := 2;
   Result_Abort  : constant Dialog_Result := 3;
   Result_Retry  : constant Dialog_Result := 4;
   Result_Ignore : constant Dialog_Result := 5;
   Result_Yes    : constant Dialog_Result := 6;
   Result_No     : constant Dialog_Result := 7;
   Result_Close  : constant Dialog_Result := 8;

   ----------------
   -- Components --
   ----------------

   type Component is tagged limited private;

   function Class_Name (Self : Component) return String;
   --  AESXCL's name of the class: "TButton"

   procedure Create (Self : in out Component; Parent : in out Component'Class; Name : String := "");
   --  Make its control, a child of Parent's.  A derived type is made as its ancestor.

   function Is_Created (Self : Component) return Boolean;
   procedure Destroy (Self : in out Component);
   --  Free its control (and the control's children) before the object's own end

   function Name (Self : Component) return String;
   procedure Set_Name (Self : in out Component; Value : String);
   function Tag (Self : Component) return Long_Long_Integer;     --  the program's own number, as large as an address:
   --  on 32-bit targets a larger Value raises Constraint_Error
   procedure Set_Tag (Self : in out Component; Value : Long_Long_Integer);

   --------------
   -- Handlers --
   --------------

   --  Sender is the component itself: a form handler's is the form, so Main_Form (Sender) has its
   --  fields; from a control, AESXCL.Forms.Form_Of (Sender).  Handlers are library-level procedures.
   --  An exception a handler does not handle goes to AESXCL.Application's On_Exception, never into C.

   type Notify_Handler is access procedure (Sender : in out Component'Class);
   type Key_Press_Handler is access procedure
     (Sender : in out Component'Class; Key : in out Wide_Wide_Character);     --  NUL: eaten
   type Key_Handler is access procedure
     (Sender : in out Component'Class; Key : in out Key_Code; Shift : Shift_State);     --  0: eaten
   type Mouse_Handler is access procedure
     (Sender : in out Component'Class; Button : Mouse_Button; Shift : Shift_State; X, Y : Integer);
   type Wheel_Handler is access procedure
     (Sender : in out Component'Class; Shift : Shift_State; Lines, X, Y : Integer; Handled : in out Boolean);
   type Close_Handler is access procedure (Sender : in out Component'Class; Action : in out Close_Action);
   type Close_Query_Handler is access procedure
     (Sender : in out Component'Class; Can_Close : in out Boolean);
   type Draw_Cell_Handler is access procedure
     (Sender : in out Component'Class; Col, Row : Integer; Area : Rectangle; State : Cell_State);

   type Event_Id is
     (Click_Event, Dbl_Click_Event, Change_Event, Enter_Event, Exit_Event, Resize_Event, Show_Event,
      Hide_Event, Timer_Event, Select_Event, Drop_Down_Event, Close_Up_Event, Click_Check_Event,
      Scroll_Event, Popup_Event, Moved_Event, Column_Click_Event, Section_Resize_Event, Expanded_Event,
      Collapsed_Event, Find_Event, Replace_Event, Execute_Event, Update_Event, Paint_Event,
      Activate_Event, Deactivate_Event, Language_Change_Event,
      --  the others have handlers of their own kind
      Key_Press_Event, Key_Down_Event, Key_Up_Event, Mouse_Down_Event, Mouse_Move_Event,
      Mouse_Up_Event, Mouse_Over_Event, Mouse_Wheel_Event, Close_Event, Close_Query_Event, Draw_Cell_Event);
   subtype Notify_Event_Id is Event_Id range Click_Event .. Language_Change_Event;
   subtype Key_Event_Id is Event_Id range Key_Down_Event .. Key_Up_Event;
   subtype Mouse_Event_Id is Event_Id range Mouse_Down_Event .. Mouse_Over_Event;

   --  Any component's events by name; each type has its own as On_Click and the like.  null: none.

   procedure Set_Handler (Self : in out Component'Class; Event : Notify_Event_Id; Handler : Notify_Handler);
   procedure Set_Handler (Self : in out Component'Class; Event : Mouse_Event_Id; Handler : Mouse_Handler);
   procedure Set_Handler (Self : in out Component'Class; Handler : Key_Press_Handler);
   procedure Set_Handler (Self : in out Component'Class; Event : Key_Event_Id; Handler : Key_Handler);
   procedure Set_Handler (Self : in out Component'Class; Handler : Key_Handler);     --  Key_Down_Event's
   procedure Set_Handler (Self : in out Component'Class; Handler : Wheel_Handler);
   procedure Set_Handler (Self : in out Component'Class; Handler : Close_Handler);
   procedure Set_Handler (Self : in out Component'Class; Handler : Close_Query_Handler);
   procedure Set_Handler (Self : in out Component'Class; Handler : Draw_Cell_Handler);

   --------------
   -- Controls --
   --------------

   type Control is new Component with private;     --  what has a place on a form

   procedure Create
     (Self : in out Control; Parent : in out Component'Class;
      Left, Top, Width, Height : Integer; Caption : String := ""; Name : String := "");

   function Left (Self : Control) return Integer;
   function Top (Self : Control) return Integer;
   function Width (Self : Control) return Integer;
   function Height (Self : Control) return Integer;
   procedure Set_Left (Self : in out Control; Value : Integer);
   procedure Set_Top (Self : in out Control; Value : Integer);
   procedure Set_Width (Self : in out Control; Value : Integer);
   procedure Set_Height (Self : in out Control; Value : Integer);
   procedure Set_Bounds (Self : in out Control; Left, Top, Width, Height : Integer);
   function Client_Width (Self : Control) return Integer;
   function Client_Height (Self : Control) return Integer;
   procedure Set_Client_Size (Self : in out Control; Width, Height : Integer);
   function Align (Self : Control) return Align_Mode;
   procedure Set_Align (Self : in out Control; Value : Align_Mode);
   function Anchors (Self : Control) return Anchor_Set;
   procedure Set_Anchors (Self : in out Control; Value : Anchor_Set);

   function Caption (Self : Control) return String;
   procedure Set_Caption (Self : in out Control; Value : String);     --  '&' marks its shortcut
   function Text (Self : Control) return String;
   procedure Set_Text (Self : in out Control; Value : String);
   function Hint (Self : Control) return String;
   procedure Set_Hint (Self : in out Control; Value : String);
   function Enabled (Self : Control) return Boolean;
   procedure Set_Enabled (Self : in out Control; Value : Boolean);
   function Visible (Self : Control) return Boolean;
   procedure Set_Visible (Self : in out Control; Value : Boolean);
   procedure Show (Self : in out Control);
   procedure Hide (Self : in out Control);
   procedure Repaint (Self : in out Control);
   procedure Begin_Update (Self : in out Control);     --  its form's painting held (counted)
   procedure End_Update (Self : in out Control);
   procedure Set_Parent (Self : in out Control; Parent : in out Component'Class);

   function Ground (Self : Control) return Color;     --  the VCL's Color
   procedure Set_Ground (Self : in out Control; Value : Color);
   function Font_Name (Self : Control) return String;
   function Font_Size (Self : Control) return Natural;
   function Font_Style_Of (Self : Control) return Font_Styles;
   function Font_Color (Self : Control) return Color;
   procedure Set_Font
     (Self : in out Control; Name : String := ""; Size : Natural := 0; Style : Font_Styles := Plain);
   --  Name "" and Size 0 keep what it has
   procedure Set_Font_Color (Self : in out Control; Value : Color);

   procedure On_Click (Self : in out Control; Handler : Notify_Handler);
   procedure On_Dbl_Click (Self : in out Control; Handler : Notify_Handler);
   procedure On_Change (Self : in out Control; Handler : Notify_Handler);
   procedure On_Resize (Self : in out Control; Handler : Notify_Handler);
   procedure On_Paint (Self : in out Control; Handler : Notify_Handler);
   procedure On_Mouse_Down (Self : in out Control; Handler : Mouse_Handler);
   procedure On_Mouse_Move (Self : in out Control; Handler : Mouse_Handler);     --  a button held
   procedure On_Mouse_Up (Self : in out Control; Handler : Mouse_Handler);
   procedure On_Mouse_Over (Self : in out Control; Handler : Mouse_Handler);     --  none held; X = Y = -1: it left
   procedure On_Mouse_Wheel (Self : in out Control; Handler : Wheel_Handler);

   type Window_Control is new Control with private;     --  what can have the focus, or controls in it

   function Tab_Order (Self : Window_Control) return Integer;
   procedure Set_Tab_Order (Self : in out Window_Control; Value : Integer);
   function Tab_Stop (Self : Window_Control) return Boolean;
   procedure Set_Tab_Stop (Self : in out Window_Control; Value : Boolean);
   procedure Set_Focus (Self : in out Window_Control);
   function Focused (Self : Window_Control) return Boolean;
   function Can_Focus (Self : Window_Control) return Boolean;
   procedure On_Enter (Self : in out Window_Control; Handler : Notify_Handler);
   procedure On_Exit (Self : in out Window_Control; Handler : Notify_Handler);
   procedure On_Key_Press (Self : in out Window_Control; Handler : Key_Press_Handler);
   procedure On_Key_Down (Self : in out Window_Control; Handler : Key_Handler);
   procedure On_Key_Up (Self : in out Window_Control; Handler : Key_Handler);
   --  AESXCL is not told of a key's release: On_Key_Up comes once the key has done its work

   -----------
   -- Lists --
   -----------

   --  A component's Items, Lines, Tabs...:  Box.Items.Add ("Ada").  Made for a call at a time; it does
   --  not outlive its component.

   type Item_List (<>) is tagged limited private;

   function List_Of (Self : Component'Class; Member : String) return Item_List;     --  by the member's name
   function Count (List : Item_List) return Natural;
   function Item (List : Item_List; Index : Integer) return String;     --  Constraint_Error: no such item
   function Index_Of (List : Item_List; Value : String) return Integer;     --  -1: not there
   function Text (List : Item_List) return String;     --  one item a line
   procedure Add (List : Item_List; Value : String);
   function Add (List : Item_List; Value : String) return Integer;     --  where it went
   procedure Insert (List : Item_List; Index : Integer; Value : String);
   procedure Set_Item (List : Item_List; Index : Integer; Value : String);
   procedure Delete (List : Item_List; Index : Integer);
   procedure Clear (List : Item_List);
   procedure Set_Text (List : Item_List; Value : String);

   -----------
   -- Parts --
   -----------

   --  A component's Pen, Brush, SelAttributes...:  Shape.Pen.Set_Color (Red).  As Item_List: for a call.

   type Part (<>) is tagged limited private;

   function Part_Of (Self : Component'Class; Prefix : String) return Part;
   function Get_Color (P : Part) return Color;
   procedure Set_Color (P : Part; Value : Color);
   function Width (P : Part) return Integer;
   procedure Set_Width (P : Part; Value : Integer);
   function Name (P : Part) return String;
   procedure Set_Name (P : Part; Value : String);
   function Caption (P : Part) return String;
   procedure Set_Caption (P : Part; Value : String);
   function Size (P : Part) return Integer;
   procedure Set_Size (P : Part; Value : Integer);
   function Style (P : Part) return Font_Styles;
   procedure Set_Style (P : Part; Value : Font_Styles);

   ---------------------
   -- Members by name --
   ---------------------

   --  Any member of AESXCL's component table, under its Delphi name ("ItemIndex").  The typed
   --  subprograms of the component packages are made of these.  AESXCL_Error: no such member, or it
   --  cannot be read or set; Constraint_Error: an index it does not have.

   type Argument is private;
   type Argument_List is array (Positive range <>) of Argument;
   No_Arguments : constant Argument_List;

   function Arg (Value : String) return Argument;
   function Arg (Value : Integer) return Argument;
   function Arg (Value : Long_Float) return Argument;
   function Arg (Value : Boolean) return Argument;

   function Get_Text
     (Self : Component'Class; Member : String; Args : Argument_List := No_Arguments) return String;
   function Get_Integer
     (Self : Component'Class; Member : String; Args : Argument_List := No_Arguments) return Integer;
   function Get_Real
     (Self : Component'Class; Member : String; Args : Argument_List := No_Arguments) return Long_Float;
   function Get_Boolean
     (Self : Component'Class; Member : String; Args : Argument_List := No_Arguments) return Boolean;
   function Get_Color
     (Self : Component'Class; Member : String; Args : Argument_List := No_Arguments) return Color;
   procedure Set_Member
     (Self : in out Component'Class; Member : String; Value : Argument; Args : Argument_List := No_Arguments);
   procedure Set_Color_Member
     (Self : in out Component'Class; Member : String; Value : Color; Args : Argument_List := No_Arguments);
   procedure Call (Self : in out Component'Class; Member : String; Args : Argument_List := No_Arguments);
   function Call_Integer
     (Self : in out Component'Class; Member : String; Args : Argument_List := No_Arguments) return Integer;
   function Call_Text
     (Self : in out Component'Class; Member : String; Args : Argument_List := No_Arguments) return String;

private

   package SU renames Ada.Strings.Unbounded;

   subtype Handle is System.Address;     --  Raw.AxControl
   No_Handle : Handle renames System.Null_Address;

   type Slot;
   type Slot_Access is access Slot;

   type Component is new Ada.Finalization.Limited_Controlled with record
      Ax    : Handle := System.Null_Address;
      Slots : Slot_Access;                --  its events' handlers
      Proxy : Boolean := False;           --  made by Object_Of, freed with its control
   end record;
   overriding procedure Finalize (Self : in out Component);

   type Control is new Component with null record;
   type Window_Control is new Control with null record;

   type Item_List is tagged limited record
      Ax     : Handle;
      Member : SU.Unbounded_String;
      Direct : Boolean;                   --  AESXCL's ax_items_ calls know it
   end record;

   type Part is tagged limited record
      Owner  : access Component'Class;
      Prefix : SU.Unbounded_String;
   end record;

   type Argument_Kind is (Text_Argument, Integer_Argument, Real_Argument, Boolean_Argument);
   type Argument is record
      Kind : Argument_Kind := Integer_Argument;
      I    : Long_Long_Integer := 0;
      R    : Long_Float := 0.0;
      S    : SU.Unbounded_String;
   end record;
   No_Arguments : constant Argument_List (1 .. 0) := [others => <>];

   --  For the packages below

   type Component_Access is access all Component'Class;

   type Slot is limited record
      Owner       : Component_Access;
      Event       : Event_Id;
      Next        : Slot_Access;
      Notify      : Notify_Handler;
      Key_Press   : Key_Press_Handler;
      Key         : Key_Handler;
      Mouse       : Mouse_Handler;
      Wheel       : Wheel_Handler;
      Close       : Close_Handler;
      Close_Query : Close_Query_Handler;
      Draw_Cell   : Draw_Cell_Handler;
   end record;

   procedure Start;
   --  AESXCL started, once; the calling task is the application's from then on

   procedure Check_Task;
   --  AESXCL_Error in any other task

   function H (Self : Component'Class) return Handle;
   --  Its control; AESXCL_Error when it has none, or in another task

   procedure Adopt (Self : in out Component'Class; Ax : Handle);
   --  Self is Ax's object from now on

   function Object_Of (Ax : Handle) return Component_Access;
   --  Ax's object, made now (of its own type) when the program has none for it; null for no control

   type Maker is access function return Component_Access;
   procedure Register (Class : String; Make : Maker);
   --  How Object_Of makes a component of that class

   type Exception_Handler is access procedure (Error : Ada.Exceptions.Exception_Occurrence);
   Exception_Hook : Exception_Handler;
   procedure Handle_Exception (Error : Ada.Exceptions.Exception_Occurrence);
   --  What a handler's exception meets: Exception_Hook, else a message box

   type Hook is access procedure;
   Form_Made, Form_Saving, Run_Ended : Hook;     --  AESXCL.Posting's (its timer is not the form's)

   function Value_And_Free (Text : Interfaces.C.Strings.chars_ptr) return String;
   --  A text AESXCL gives away

end AESXCL;
