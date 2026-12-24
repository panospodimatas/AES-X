--  Written by tools/make-controls.py from AESXCL's component table; not to be edited.
--  SPDX-License-Identifier: GPL-2.0-or-later

with AESXCL.Raw;
with Interfaces.C;

package body AESXCL.Dialogs is

   use Interfaces.C;

   -----------------
   -- Open_Dialog --
   -----------------

   function Title (Self : Open_Dialog) return String is
     (Get_Text (Self, "Title"));

   procedure Set_Title (Self : in out Open_Dialog; Value : String) is
   begin
      Set_Member (Self, "Title", Arg (Value));
   end Set_Title;

   function Filter (Self : Open_Dialog) return String is
     (Get_Text (Self, "Filter"));

   procedure Set_Filter (Self : in out Open_Dialog; Value : String) is
   begin
      Set_Member (Self, "Filter", Arg (Value));
   end Set_Filter;

   function Filter_Index (Self : Open_Dialog) return Integer is
     (Get_Integer (Self, "FilterIndex"));

   procedure Set_Filter_Index (Self : in out Open_Dialog; Value : Integer) is
   begin
      Set_Member (Self, "FilterIndex", Arg (Value));
   end Set_Filter_Index;

   function Initial_Dir (Self : Open_Dialog) return String is
     (Get_Text (Self, "InitialDir"));

   procedure Set_Initial_Dir (Self : in out Open_Dialog; Value : String) is
   begin
      Set_Member (Self, "InitialDir", Arg (Value));
   end Set_Initial_Dir;

   function Default_Ext (Self : Open_Dialog) return String is
     (Get_Text (Self, "DefaultExt"));

   procedure Set_Default_Ext (Self : in out Open_Dialog; Value : String) is
   begin
      Set_Member (Self, "DefaultExt", Arg (Value));
   end Set_Default_Ext;

   function File_Name (Self : Open_Dialog) return String is
     (Get_Text (Self, "FileName"));

   procedure Set_File_Name (Self : in out Open_Dialog; Value : String) is
   begin
      Set_Member (Self, "FileName", Arg (Value));
   end Set_File_Name;

   function File_Title (Self : Open_Dialog) return String is
     (Get_Text (Self, "FileTitle"));

   function Execute (Self : in out Open_Dialog) return Boolean is
     (Call_Integer (Self, "Execute") /= 0);

   -----------------
   -- Save_Dialog --
   -----------------

   function Title (Self : Save_Dialog) return String is
     (Get_Text (Self, "Title"));

   procedure Set_Title (Self : in out Save_Dialog; Value : String) is
   begin
      Set_Member (Self, "Title", Arg (Value));
   end Set_Title;

   function Filter (Self : Save_Dialog) return String is
     (Get_Text (Self, "Filter"));

   procedure Set_Filter (Self : in out Save_Dialog; Value : String) is
   begin
      Set_Member (Self, "Filter", Arg (Value));
   end Set_Filter;

   function Filter_Index (Self : Save_Dialog) return Integer is
     (Get_Integer (Self, "FilterIndex"));

   procedure Set_Filter_Index (Self : in out Save_Dialog; Value : Integer) is
   begin
      Set_Member (Self, "FilterIndex", Arg (Value));
   end Set_Filter_Index;

   function Initial_Dir (Self : Save_Dialog) return String is
     (Get_Text (Self, "InitialDir"));

   procedure Set_Initial_Dir (Self : in out Save_Dialog; Value : String) is
   begin
      Set_Member (Self, "InitialDir", Arg (Value));
   end Set_Initial_Dir;

   function Default_Ext (Self : Save_Dialog) return String is
     (Get_Text (Self, "DefaultExt"));

   procedure Set_Default_Ext (Self : in out Save_Dialog; Value : String) is
   begin
      Set_Member (Self, "DefaultExt", Arg (Value));
   end Set_Default_Ext;

   function File_Name (Self : Save_Dialog) return String is
     (Get_Text (Self, "FileName"));

   procedure Set_File_Name (Self : in out Save_Dialog; Value : String) is
   begin
      Set_Member (Self, "FileName", Arg (Value));
   end Set_File_Name;

   function File_Title (Self : Save_Dialog) return String is
     (Get_Text (Self, "FileTitle"));

   function Execute (Self : in out Save_Dialog) return Boolean is
     (Call_Integer (Self, "Execute") /= 0);

   -------------------
   -- Folder_Dialog --
   -------------------

   function Title (Self : Folder_Dialog) return String is
     (Get_Text (Self, "Title"));

   procedure Set_Title (Self : in out Folder_Dialog; Value : String) is
   begin
      Set_Member (Self, "Title", Arg (Value));
   end Set_Title;

   function Initial_Dir (Self : Folder_Dialog) return String is
     (Get_Text (Self, "InitialDir"));

   procedure Set_Initial_Dir (Self : in out Folder_Dialog; Value : String) is
   begin
      Set_Member (Self, "InitialDir", Arg (Value));
   end Set_Initial_Dir;

   function File_Name (Self : Folder_Dialog) return String is
     (Get_Text (Self, "FileName"));

   procedure Set_File_Name (Self : in out Folder_Dialog; Value : String) is
   begin
      Set_Member (Self, "FileName", Arg (Value));
   end Set_File_Name;

   function Execute (Self : in out Folder_Dialog) return Boolean is
     (Call_Integer (Self, "Execute") /= 0);

   ------------------
   -- Color_Dialog --
   ------------------

   function Chosen_Color (Self : Color_Dialog) return Color is
     (Get_Color (Self, "Color"));

   procedure Set_Chosen_Color (Self : in out Color_Dialog; Value : Color) is
   begin
      Set_Color_Member (Self, "Color", Value);
   end Set_Chosen_Color;

   function Execute (Self : in out Color_Dialog) return Boolean is
     (Call_Integer (Self, "Execute") /= 0);

   -----------------
   -- Font_Dialog --
   -----------------

   function Font (Self : Font_Dialog) return Part is
     (Part_Of (Self, "Font"));

   function Execute (Self : in out Font_Dialog) return Boolean is
     (Call_Integer (Self, "Execute") /= 0);

   -----------------
   -- Find_Dialog --
   -----------------

   function Find_Text (Self : Find_Dialog) return String is
     (Get_Text (Self, "FindText"));

   procedure Set_Find_Text (Self : in out Find_Dialog; Value : String) is
   begin
      Set_Member (Self, "FindText", Arg (Value));
   end Set_Find_Text;

   function Match_Case (Self : Find_Dialog) return Boolean is
     (Get_Boolean (Self, "MatchCase"));

   procedure Set_Match_Case (Self : in out Find_Dialog; Value : Boolean) is
   begin
      Set_Member (Self, "MatchCase", Arg (Value));
   end Set_Match_Case;

   function Whole_Word (Self : Find_Dialog) return Boolean is
     (Get_Boolean (Self, "WholeWord"));

   procedure Set_Whole_Word (Self : in out Find_Dialog; Value : Boolean) is
   begin
      Set_Member (Self, "WholeWord", Arg (Value));
   end Set_Whole_Word;

   function Up (Self : Find_Dialog) return Boolean is
     (Get_Boolean (Self, "Up"));

   procedure Set_Up (Self : in out Find_Dialog; Value : Boolean) is
   begin
      Set_Member (Self, "Up", Arg (Value));
   end Set_Up;

   function Execute (Self : in out Find_Dialog) return Boolean is
     (Call_Integer (Self, "Execute") /= 0);

   procedure Close_Dialog (Self : in out Find_Dialog) is
   begin
      Call (Self, "CloseDialog");
   end Close_Dialog;

   procedure On_Find (Self : in out Find_Dialog; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Find_Event, Handler);
   end On_Find;

   --------------------
   -- Replace_Dialog --
   --------------------

   function Find_Text (Self : Replace_Dialog) return String is
     (Get_Text (Self, "FindText"));

   procedure Set_Find_Text (Self : in out Replace_Dialog; Value : String) is
   begin
      Set_Member (Self, "FindText", Arg (Value));
   end Set_Find_Text;

   function Match_Case (Self : Replace_Dialog) return Boolean is
     (Get_Boolean (Self, "MatchCase"));

   procedure Set_Match_Case (Self : in out Replace_Dialog; Value : Boolean) is
   begin
      Set_Member (Self, "MatchCase", Arg (Value));
   end Set_Match_Case;

   function Whole_Word (Self : Replace_Dialog) return Boolean is
     (Get_Boolean (Self, "WholeWord"));

   procedure Set_Whole_Word (Self : in out Replace_Dialog; Value : Boolean) is
   begin
      Set_Member (Self, "WholeWord", Arg (Value));
   end Set_Whole_Word;

   function Up (Self : Replace_Dialog) return Boolean is
     (Get_Boolean (Self, "Up"));

   procedure Set_Up (Self : in out Replace_Dialog; Value : Boolean) is
   begin
      Set_Member (Self, "Up", Arg (Value));
   end Set_Up;

   function Execute (Self : in out Replace_Dialog) return Boolean is
     (Call_Integer (Self, "Execute") /= 0);

   procedure Close_Dialog (Self : in out Replace_Dialog) is
   begin
      Call (Self, "CloseDialog");
   end Close_Dialog;

   function Replace_Text (Self : Replace_Dialog) return String is
     (Get_Text (Self, "ReplaceText"));

   procedure Set_Replace_Text (Self : in out Replace_Dialog; Value : String) is
   begin
      Set_Member (Self, "ReplaceText", Arg (Value));
   end Set_Replace_Text;

   function Replace_All (Self : Replace_Dialog) return Boolean is
     (Get_Boolean (Self, "ReplaceAll"));

   procedure On_Find (Self : in out Replace_Dialog; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Find_Event, Handler);
   end On_Find;

   procedure On_Replace (Self : in out Replace_Dialog; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Replace_Event, Handler);
   end On_Replace;

   procedure Show_Message (Text : String) is
   begin
      Start;
      Raw.ax_show_message (To_C (Text));
   end Show_Message;

   function Ask
     (Text : String; Kind : Message_Kind := Confirmation; Buttons : Message_Buttons := Yes_No)
      return Dialog_Result
   is
      Bits : int := 0;
   begin
      Start;
      for B in Message_Button loop
         Bits := Bits + (if Buttons (B) then 2 ** Message_Button'Pos (B) else 0);
      end loop;
      return Dialog_Result (Raw.ax_message_dlg (To_C (Text), Message_Kind'Pos (Kind), Bits));
   end Ask;

   function Input_Query
     (Caption, Prompt : String; Value : in out Ada.Strings.Unbounded.Unbounded_String) return Boolean
   is
      Room : constant := 4001;
      V    : constant char_array := To_C (Ada.Strings.Unbounded.To_String (Value));
      B    : aliased char_array (1 .. Room) := [others => nul];
   begin
      if V'Length > Room then
         raise Constraint_Error with "Input_Query: more than 4000 bytes";
      end if;
      Start;
      B (1 .. V'Length) := V;
      return OK : constant Boolean :=
        Raw.ax_input_query (To_C (Caption), To_C (Prompt), B'Address, Room) /= 0
      do
         if OK then
            Value := Ada.Strings.Unbounded.To_Unbounded_String (To_Ada (B));
         end if;
      end return;
   end Input_Query;

   ------------------
   -- For forms read --
   ------------------

   function New_Open_Dialog return Component_Access is (new Open_Dialog);
   function New_Save_Dialog return Component_Access is (new Save_Dialog);
   function New_Folder_Dialog return Component_Access is (new Folder_Dialog);
   function New_Color_Dialog return Component_Access is (new Color_Dialog);
   function New_Font_Dialog return Component_Access is (new Font_Dialog);
   function New_Find_Dialog return Component_Access is (new Find_Dialog);
   function New_Replace_Dialog return Component_Access is (new Replace_Dialog);

begin
   Register ("TOpenDialog", New_Open_Dialog'Access);
   Register ("TSaveDialog", New_Save_Dialog'Access);
   Register ("TSelectDirectoryDialog", New_Folder_Dialog'Access);
   Register ("TColorDialog", New_Color_Dialog'Access);
   Register ("TFontDialog", New_Font_Dialog'Access);
   Register ("TFindDialog", New_Find_Dialog'Access);
   Register ("TReplaceDialog", New_Replace_Dialog'Access);
end AESXCL.Dialogs;
