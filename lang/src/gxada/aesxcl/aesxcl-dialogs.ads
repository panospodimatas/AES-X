--  Written by tools/make-controls.py from AESXCL's component table; not to be edited.
--  SPDX-License-Identifier: GPL-2.0-or-later

with Ada.Strings.Unbounded;

package AESXCL.Dialogs is


   --  Open dialog: The system's dialog to choose a file to open
   type Open_Dialog is new Component with private;
   overriding function Class_Name (Self : Open_Dialog) return String is ("TOpenDialog");
   function Title (Self : Open_Dialog) return String;
   procedure Set_Title (Self : in out Open_Dialog; Value : String);
   function Filter (Self : Open_Dialog) return String;
   procedure Set_Filter (Self : in out Open_Dialog; Value : String);
   function Filter_Index (Self : Open_Dialog) return Integer;
   procedure Set_Filter_Index (Self : in out Open_Dialog; Value : Integer);
   function Initial_Dir (Self : Open_Dialog) return String;
   procedure Set_Initial_Dir (Self : in out Open_Dialog; Value : String);
   function Default_Ext (Self : Open_Dialog) return String;
   procedure Set_Default_Ext (Self : in out Open_Dialog; Value : String);
   function File_Name (Self : Open_Dialog) return String;
   procedure Set_File_Name (Self : in out Open_Dialog; Value : String);
   function File_Title (Self : Open_Dialog) return String;
   function Execute (Self : in out Open_Dialog) return Boolean;

   --  Save dialog: The system's dialog to choose where to save a file
   type Save_Dialog is new Component with private;
   overriding function Class_Name (Self : Save_Dialog) return String is ("TSaveDialog");
   function Title (Self : Save_Dialog) return String;
   procedure Set_Title (Self : in out Save_Dialog; Value : String);
   function Filter (Self : Save_Dialog) return String;
   procedure Set_Filter (Self : in out Save_Dialog; Value : String);
   function Filter_Index (Self : Save_Dialog) return Integer;
   procedure Set_Filter_Index (Self : in out Save_Dialog; Value : Integer);
   function Initial_Dir (Self : Save_Dialog) return String;
   procedure Set_Initial_Dir (Self : in out Save_Dialog; Value : String);
   function Default_Ext (Self : Save_Dialog) return String;
   procedure Set_Default_Ext (Self : in out Save_Dialog; Value : String);
   function File_Name (Self : Save_Dialog) return String;
   procedure Set_File_Name (Self : in out Save_Dialog; Value : String);
   function File_Title (Self : Save_Dialog) return String;
   function Execute (Self : in out Save_Dialog) return Boolean;

   --  Folder dialog: The system's dialog to choose a folder
   type Folder_Dialog is new Component with private;
   overriding function Class_Name (Self : Folder_Dialog) return String is ("TSelectDirectoryDialog");
   function Title (Self : Folder_Dialog) return String;
   procedure Set_Title (Self : in out Folder_Dialog; Value : String);
   function Initial_Dir (Self : Folder_Dialog) return String;
   procedure Set_Initial_Dir (Self : in out Folder_Dialog; Value : String);
   function File_Name (Self : Folder_Dialog) return String;
   procedure Set_File_Name (Self : in out Folder_Dialog; Value : String);
   function Execute (Self : in out Folder_Dialog) return Boolean;

   --  Colour dialog: The system's dialog to choose a colour
   type Color_Dialog is new Component with private;
   overriding function Class_Name (Self : Color_Dialog) return String is ("TColorDialog");
   function Chosen_Color (Self : Color_Dialog) return Color;
   procedure Set_Chosen_Color (Self : in out Color_Dialog; Value : Color);
   function Execute (Self : in out Color_Dialog) return Boolean;

   --  Font dialog: The system's dialog to choose a font
   type Font_Dialog is new Component with private;
   overriding function Class_Name (Self : Font_Dialog) return String is ("TFontDialog");
   function Font (Self : Font_Dialog) return Part;
   function Execute (Self : in out Font_Dialog) return Boolean;

   --  Find dialog: Asks what to find; OnFind as the user asks for the next one
   type Find_Dialog is new Component with private;
   overriding function Class_Name (Self : Find_Dialog) return String is ("TFindDialog");
   function Find_Text (Self : Find_Dialog) return String;
   procedure Set_Find_Text (Self : in out Find_Dialog; Value : String);
   function Match_Case (Self : Find_Dialog) return Boolean;
   procedure Set_Match_Case (Self : in out Find_Dialog; Value : Boolean);
   function Whole_Word (Self : Find_Dialog) return Boolean;
   procedure Set_Whole_Word (Self : in out Find_Dialog; Value : Boolean);
   function Up (Self : Find_Dialog) return Boolean;
   procedure Set_Up (Self : in out Find_Dialog; Value : Boolean);
   function Execute (Self : in out Find_Dialog) return Boolean;
   procedure Close_Dialog (Self : in out Find_Dialog);
   procedure On_Find (Self : in out Find_Dialog; Handler : Notify_Handler);

   --  Replace dialog: Asks what to find and what to put instead; OnFind, OnReplace
   type Replace_Dialog is new Component with private;
   overriding function Class_Name (Self : Replace_Dialog) return String is ("TReplaceDialog");
   function Find_Text (Self : Replace_Dialog) return String;
   procedure Set_Find_Text (Self : in out Replace_Dialog; Value : String);
   function Match_Case (Self : Replace_Dialog) return Boolean;
   procedure Set_Match_Case (Self : in out Replace_Dialog; Value : Boolean);
   function Whole_Word (Self : Replace_Dialog) return Boolean;
   procedure Set_Whole_Word (Self : in out Replace_Dialog; Value : Boolean);
   function Up (Self : Replace_Dialog) return Boolean;
   procedure Set_Up (Self : in out Replace_Dialog; Value : Boolean);
   function Execute (Self : in out Replace_Dialog) return Boolean;
   procedure Close_Dialog (Self : in out Replace_Dialog);
   function Replace_Text (Self : Replace_Dialog) return String;
   procedure Set_Replace_Text (Self : in out Replace_Dialog; Value : String);
   function Replace_All (Self : Replace_Dialog) return Boolean;
   procedure On_Find (Self : in out Replace_Dialog; Handler : Notify_Handler);
   procedure On_Replace (Self : in out Replace_Dialog; Handler : Notify_Handler);

   --  Messages

   type Message_Kind is (Warning, Error, Information, Confirmation, Custom);
   type Message_Button is (Yes, No, OK, Cancel, Abort_It, Retry, Ignore);
   type Message_Buttons is array (Message_Button) of Boolean;
   OK_Only   : constant Message_Buttons := [OK => True, others => False];
   OK_Cancel : constant Message_Buttons := [OK | Cancel => True, others => False];
   Yes_No    : constant Message_Buttons := [Yes | No => True, others => False];

   procedure Show_Message (Text : String);
   function Ask
     (Text : String; Kind : Message_Kind := Confirmation; Buttons : Message_Buttons := Yes_No)
      return Dialog_Result;
   --  The button's Result_...

   function Input_Query
     (Caption, Prompt : String; Value : in out Ada.Strings.Unbounded.Unbounded_String) return Boolean;
   --  A line of text (up to 4000 bytes); True: OK

private

   type Open_Dialog is new Component with null record;
   type Save_Dialog is new Component with null record;
   type Folder_Dialog is new Component with null record;
   type Color_Dialog is new Component with null record;
   type Font_Dialog is new Component with null record;
   type Find_Dialog is new Component with null record;
   type Replace_Dialog is new Component with null record;

end AESXCL.Dialogs;
