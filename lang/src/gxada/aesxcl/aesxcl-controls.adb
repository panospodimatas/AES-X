--  Written by tools/make-controls.py from AESXCL's component table; not to be edited.
--  SPDX-License-Identifier: GPL-2.0-or-later

with AESXCL.Raw;
with Interfaces.C.Strings;

package body AESXCL.Controls is

   use Interfaces.C;

   function Text_Of (S : Interfaces.C.Strings.chars_ptr) return String is
     (if Interfaces.C.Strings."=" (S, Interfaces.C.Strings.Null_Ptr) then ""
      else Interfaces.C.Strings.Value (S));

   function Delphi (C : Color) return Integer is     --  16#BBGGRR#, as the members have colours
     (Integer (C mod 256) * 65_536 + Integer (C / 256 mod 256) * 256 + Integer (C / 65_536 mod 256));

   ----------------
   -- Image_List --
   ----------------

   function Images (Self : Image_List) return Item_List is
     (List_Of (Self, "Images"));

   function Count (Self : Image_List) return Integer is
     (Get_Integer (Self, "Count"));

   function File_Name_At (Self : Image_List; Index : Integer) return String is
     (Get_Text (Self, "FileNames", [1 => Arg (Index)]));

   function Add (Self : in out Image_List; Name : String) return Integer is
     (Call_Integer (Self, "Add", [1 => Arg (Name)]));

   procedure Delete (Self : in out Image_List; Index : Integer) is
   begin
      Call (Self, "Delete", [1 => Arg (Index)]);
   end Delete;

   procedure Clear (Self : in out Image_List) is
   begin
      Call (Self, "Clear");
   end Clear;

   procedure Set_Image_Size (Self : in out Image_List; Width, Height : Integer) is
   begin
      Raw.ax_set_image_size (H (Self), int (Width), int (Height));
   end Set_Image_Size;

   ---------------
   -- Tab_Sheet --
   ---------------

   -----------
   -- Label --
   -----------

   function Alignment (Self : Label) return Text_Alignment is
     (Text_Alignment'Val (Get_Integer (Self, "Alignment")));

   procedure Set_Alignment (Self : in out Label; Value : Text_Alignment) is
   begin
      Set_Member (Self, "Alignment", Arg (Integer (Text_Alignment'Pos (Value))));
   end Set_Alignment;

   function Word_Wrap (Self : Label) return Boolean is
     (Get_Boolean (Self, "WordWrap"));

   procedure Set_Word_Wrap (Self : in out Label; Value : Boolean) is
   begin
      Set_Member (Self, "WordWrap", Arg (Value));
   end Set_Word_Wrap;

   procedure Set_Auto_Size (Self : in out Label; Value : Boolean) is
   begin
      Raw.ax_set_auto_size (H (Self), Boolean'Pos (Value));
   end Set_Auto_Size;

   procedure Set_Focus_Control (Self : in out Label; Value : in out Window_Control'Class) is
   begin
      Raw.ax_set_focus_control (H (Self), H (Value));
   end Set_Focus_Control;

   ------------
   -- Button --
   ------------

   function Default (Self : Button) return Boolean is
     (Get_Boolean (Self, "Default"));

   procedure Set_Default (Self : in out Button; Value : Boolean) is
   begin
      Set_Member (Self, "Default", Arg (Value));
   end Set_Default;

   function Cancel (Self : Button) return Boolean is
     (Get_Boolean (Self, "Cancel"));

   procedure Set_Cancel (Self : in out Button; Value : Boolean) is
   begin
      Set_Member (Self, "Cancel", Arg (Value));
   end Set_Cancel;

   function Modal_Result (Self : Button) return Dialog_Result is
     (Dialog_Result (Get_Integer (Self, "ModalResult")));

   procedure Set_Modal_Result (Self : in out Button; Value : Dialog_Result) is
   begin
      Set_Member (Self, "ModalResult", Arg (Integer (Value)));
   end Set_Modal_Result;

   procedure Click (Self : in out Button) is
   begin
      Raw.ax_click (H (Self));
   end Click;

   ---------------
   -- Check_Box --
   ---------------

   function Checked (Self : Check_Box) return Boolean is
     (Get_Boolean (Self, "Checked"));

   procedure Set_Checked (Self : in out Check_Box; Value : Boolean) is
   begin
      Set_Member (Self, "Checked", Arg (Value));
   end Set_Checked;

   function State (Self : Check_Box) return Check_State is
     (Check_State'Val (Get_Integer (Self, "State")));

   procedure Set_State (Self : in out Check_Box; Value : Check_State) is
   begin
      Set_Member (Self, "State", Arg (Integer (Check_State'Pos (Value))));
   end Set_State;

   function Allow_Grayed (Self : Check_Box) return Boolean is
     (Get_Boolean (Self, "AllowGrayed"));

   procedure Set_Allow_Grayed (Self : in out Check_Box; Value : Boolean) is
   begin
      Set_Member (Self, "AllowGrayed", Arg (Value));
   end Set_Allow_Grayed;

   -----------------
   -- Check_Box_3 --
   -----------------

   function Checked (Self : Check_Box_3) return Boolean is
     (Get_Boolean (Self, "Checked"));

   procedure Set_Checked (Self : in out Check_Box_3; Value : Boolean) is
   begin
      Set_Member (Self, "Checked", Arg (Value));
   end Set_Checked;

   ------------------
   -- Radio_Button --
   ------------------

   function Checked (Self : Radio_Button) return Boolean is
     (Get_Boolean (Self, "Checked"));

   procedure Set_Checked (Self : in out Radio_Button; Value : Boolean) is
   begin
      Set_Member (Self, "Checked", Arg (Value));
   end Set_Checked;

   ----------
   -- Edit --
   ----------

   function Alignment (Self : Edit) return Text_Alignment is
     (Text_Alignment'Val (Get_Integer (Self, "Alignment")));

   procedure Set_Alignment (Self : in out Edit; Value : Text_Alignment) is
   begin
      Set_Member (Self, "Alignment", Arg (Integer (Text_Alignment'Pos (Value))));
   end Set_Alignment;

   function Text_Hint (Self : Edit) return String is
     (Get_Text (Self, "TextHint"));

   procedure Set_Text_Hint (Self : in out Edit; Value : String) is
   begin
      Set_Member (Self, "TextHint", Arg (Value));
   end Set_Text_Hint;

   function Password (Self : Edit) return Boolean is
     (Get_Boolean (Self, "Password"));

   procedure Set_Password (Self : in out Edit; Value : Boolean) is
   begin
      Set_Member (Self, "Password", Arg (Value));
   end Set_Password;

   function Multi_Line (Self : Edit) return Boolean is
     (Get_Boolean (Self, "MultiLine"));

   procedure Set_Multi_Line (Self : in out Edit; Value : Boolean) is
   begin
      Set_Member (Self, "MultiLine", Arg (Value));
   end Set_Multi_Line;

   function Read_Only (Self : Edit) return Boolean is
     (Get_Boolean (Self, "ReadOnly"));

   procedure Set_Read_Only (Self : in out Edit; Value : Boolean) is
   begin
      Set_Member (Self, "ReadOnly", Arg (Value));
   end Set_Read_Only;

   function Max_Length (Self : Edit) return Integer is
     (Get_Integer (Self, "MaxLength"));

   procedure Set_Max_Length (Self : in out Edit; Value : Integer) is
   begin
      Set_Member (Self, "MaxLength", Arg (Value));
   end Set_Max_Length;

   function Password_Char (Self : Edit) return String is
     (Get_Text (Self, "PasswordChar"));

   procedure Set_Password_Char (Self : in out Edit; Value : String) is
   begin
      Set_Member (Self, "PasswordChar", Arg (Value));
   end Set_Password_Char;

   function Sel_Start (Self : Edit) return Integer is
     (Get_Integer (Self, "SelStart"));

   procedure Set_Sel_Start (Self : in out Edit; Value : Integer) is
   begin
      Set_Member (Self, "SelStart", Arg (Value));
   end Set_Sel_Start;

   function Sel_Length (Self : Edit) return Integer is
     (Get_Integer (Self, "SelLength"));

   procedure Set_Sel_Length (Self : in out Edit; Value : Integer) is
   begin
      Set_Member (Self, "SelLength", Arg (Value));
   end Set_Sel_Length;

   function Sel_Text (Self : Edit) return String is
     (Get_Text (Self, "SelText"));

   procedure Set_Sel_Text (Self : in out Edit; Value : String) is
   begin
      Set_Member (Self, "SelText", Arg (Value));
   end Set_Sel_Text;

   procedure Select_All (Self : in out Edit) is
   begin
      Raw.ax_select_all (H (Self));
   end Select_All;

   procedure Clear (Self : in out Edit) is
   begin
      Raw.ax_clear (H (Self));
   end Clear;

   procedure Copy_To_Clipboard (Self : in out Edit) is
   begin
      Raw.ax_copy_to_clipboard (H (Self));
   end Copy_To_Clipboard;

   procedure Cut_To_Clipboard (Self : in out Edit) is
   begin
      Raw.ax_cut_to_clipboard (H (Self));
   end Cut_To_Clipboard;

   procedure Paste_From_Clipboard (Self : in out Edit) is
   begin
      Raw.ax_paste_from_clipboard (H (Self));
   end Paste_From_Clipboard;

   ---------------
   -- Mask_Edit --
   ---------------

   function Alignment (Self : Mask_Edit) return Text_Alignment is
     (Text_Alignment'Val (Get_Integer (Self, "Alignment")));

   procedure Set_Alignment (Self : in out Mask_Edit; Value : Text_Alignment) is
   begin
      Set_Member (Self, "Alignment", Arg (Integer (Text_Alignment'Pos (Value))));
   end Set_Alignment;

   function Read_Only (Self : Mask_Edit) return Boolean is
     (Get_Boolean (Self, "ReadOnly"));

   procedure Set_Read_Only (Self : in out Mask_Edit; Value : Boolean) is
   begin
      Set_Member (Self, "ReadOnly", Arg (Value));
   end Set_Read_Only;

   function Edit_Mask (Self : Mask_Edit) return String is
     (Get_Text (Self, "EditMask"));

   procedure Set_Edit_Mask (Self : in out Mask_Edit; Value : String) is
   begin
      Set_Member (Self, "EditMask", Arg (Value));
   end Set_Edit_Mask;

   function Clip_Text (Self : Mask_Edit) return String is
     (Get_Text (Self, "ClipText"));

   function Is_Complete (Self : Mask_Edit) return Boolean is
     (Get_Boolean (Self, "IsComplete"));

   ---------------
   -- Combo_Box --
   ---------------

   function Items (Self : Combo_Box) return Item_List is
     (List_Of (Self, "Items"));

   function Alignment (Self : Combo_Box) return Text_Alignment is
     (Text_Alignment'Val (Get_Integer (Self, "Alignment")));

   procedure Set_Alignment (Self : in out Combo_Box; Value : Text_Alignment) is
   begin
      Set_Member (Self, "Alignment", Arg (Integer (Text_Alignment'Pos (Value))));
   end Set_Alignment;

   function Text_Hint (Self : Combo_Box) return String is
     (Get_Text (Self, "TextHint"));

   procedure Set_Text_Hint (Self : in out Combo_Box; Value : String) is
   begin
      Set_Member (Self, "TextHint", Arg (Value));
   end Set_Text_Hint;

   function Item_Index (Self : Combo_Box) return Integer is
     (Get_Integer (Self, "ItemIndex"));

   procedure Set_Item_Index (Self : in out Combo_Box; Value : Integer) is
   begin
      Set_Member (Self, "ItemIndex", Arg (Value));
   end Set_Item_Index;

   procedure Clear (Self : in out Combo_Box) is
   begin
      Call (Self, "Clear");
   end Clear;

   function Style (Self : Combo_Box) return Combo_Style is
     (Combo_Style'Val (Get_Integer (Self, "Style")));

   procedure Set_Style (Self : in out Combo_Box; Value : Combo_Style) is
   begin
      Set_Member (Self, "Style", Arg (Integer (Combo_Style'Pos (Value))));
   end Set_Style;

   function Drop_Down_Count (Self : Combo_Box) return Integer is
     (Get_Integer (Self, "DropDownCount"));

   procedure Set_Drop_Down_Count (Self : in out Combo_Box; Value : Integer) is
   begin
      Set_Member (Self, "DropDownCount", Arg (Value));
   end Set_Drop_Down_Count;

   function Sorted (Self : Combo_Box) return Boolean is
     (Get_Boolean (Self, "Sorted"));

   procedure Set_Sorted (Self : in out Combo_Box; Value : Boolean) is
   begin
      Set_Member (Self, "Sorted", Arg (Value));
   end Set_Sorted;

   procedure Set_Dropped_Down (Self : in out Combo_Box; Value : Boolean) is
   begin
      Raw.ax_set_dropped_down (H (Self), Boolean'Pos (Value));
   end Set_Dropped_Down;

   procedure On_Select (Self : in out Combo_Box; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Select_Event, Handler);
   end On_Select;

   procedure On_Drop_Down (Self : in out Combo_Box; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Drop_Down_Event, Handler);
   end On_Drop_Down;

   procedure On_Close_Up (Self : in out Combo_Box; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Close_Up_Event, Handler);
   end On_Close_Up;

   --------------------
   -- Drop_Down_List --
   --------------------

   function Items (Self : Drop_Down_List) return Item_List is
     (List_Of (Self, "Items"));

   function Item_Index (Self : Drop_Down_List) return Integer is
     (Get_Integer (Self, "ItemIndex"));

   procedure Set_Item_Index (Self : in out Drop_Down_List; Value : Integer) is
   begin
      Set_Member (Self, "ItemIndex", Arg (Value));
   end Set_Item_Index;

   procedure Clear (Self : in out Drop_Down_List) is
   begin
      Call (Self, "Clear");
   end Clear;

   procedure On_Select (Self : in out Drop_Down_List; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Select_Event, Handler);
   end On_Select;

   procedure On_Drop_Down (Self : in out Drop_Down_List; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Drop_Down_Event, Handler);
   end On_Drop_Down;

   procedure On_Close_Up (Self : in out Drop_Down_List; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Close_Up_Event, Handler);
   end On_Close_Up;

   --------------
   -- List_Box --
   --------------

   function Items (Self : List_Box) return Item_List is
     (List_Of (Self, "Items"));

   function Item_Index (Self : List_Box) return Integer is
     (Get_Integer (Self, "ItemIndex"));

   procedure Set_Item_Index (Self : in out List_Box; Value : Integer) is
   begin
      Set_Member (Self, "ItemIndex", Arg (Value));
   end Set_Item_Index;

   function Check_Boxes (Self : List_Box) return Boolean is
     (Get_Boolean (Self, "CheckBoxes"));

   procedure Set_Check_Boxes (Self : in out List_Box; Value : Boolean) is
   begin
      Set_Member (Self, "CheckBoxes", Arg (Value));
   end Set_Check_Boxes;

   function Multi_Select (Self : List_Box) return Boolean is
     (Get_Boolean (Self, "MultiSelect"));

   procedure Set_Multi_Select (Self : in out List_Box; Value : Boolean) is
   begin
      Set_Member (Self, "MultiSelect", Arg (Value));
   end Set_Multi_Select;

   procedure Clear (Self : in out List_Box) is
   begin
      Call (Self, "Clear");
   end Clear;

   function Sorted (Self : List_Box) return Boolean is
     (Get_Boolean (Self, "Sorted"));

   procedure Set_Sorted (Self : in out List_Box; Value : Boolean) is
   begin
      Set_Member (Self, "Sorted", Arg (Value));
   end Set_Sorted;

   function Item_Height (Self : List_Box) return Integer is
     (Get_Integer (Self, "ItemHeight"));

   procedure Set_Item_Height (Self : in out List_Box; Value : Integer) is
   begin
      Set_Member (Self, "ItemHeight", Arg (Value));
   end Set_Item_Height;

   function Selected (Self : List_Box; Index : Integer) return Boolean is
     (Raw.ax_selected (H (Self), int (Index)) /= 0);

   procedure Set_Selected (Self : in out List_Box; Index : Integer; Value : Boolean) is
   begin
      Raw.ax_set_selected (H (Self), int (Index), Boolean'Pos (Value));
   end Set_Selected;

   function Sel_Count (Self : List_Box) return Integer is
     (Integer (Raw.ax_sel_count (H (Self))));

   function Top_Index (Self : List_Box) return Integer is
     (Integer (Raw.ax_top_index (H (Self))));

   procedure Set_Top_Index (Self : in out List_Box; Value : Integer) is
   begin
      Raw.ax_set_top_index (H (Self), int (Value));
   end Set_Top_Index;

   function Item_At (Self : List_Box; X, Y : Integer) return Integer is
     (Integer (Raw.ax_item_at_pos (H (Self), int (X), int (Y))));

   procedure Set_Item_Color (Self : in out List_Box; Index : Integer; Value : Color) is
   begin
      Raw.ax_set_item_color (H (Self), int (Index), Interfaces.Unsigned_32 (Value));
   end Set_Item_Color;

   --------------------
   -- Check_List_Box --
   --------------------

   function Items (Self : Check_List_Box) return Item_List is
     (List_Of (Self, "Items"));

   function Item_Index (Self : Check_List_Box) return Integer is
     (Get_Integer (Self, "ItemIndex"));

   procedure Set_Item_Index (Self : in out Check_List_Box; Value : Integer) is
   begin
      Set_Member (Self, "ItemIndex", Arg (Value));
   end Set_Item_Index;

   function Multi_Select (Self : Check_List_Box) return Boolean is
     (Get_Boolean (Self, "MultiSelect"));

   procedure Set_Multi_Select (Self : in out Check_List_Box; Value : Boolean) is
   begin
      Set_Member (Self, "MultiSelect", Arg (Value));
   end Set_Multi_Select;

   procedure Clear (Self : in out Check_List_Box) is
   begin
      Call (Self, "Clear");
   end Clear;

   function Checked (Self : Check_List_Box; Index : Integer) return Boolean is
     (Raw.ax_item_checked (H (Self), int (Index)) /= 0);

   procedure Set_Checked (Self : in out Check_List_Box; Index : Integer; Value : Boolean) is
   begin
      Raw.ax_set_item_checked (H (Self), int (Index), Boolean'Pos (Value));
   end Set_Checked;

   procedure On_Click_Check (Self : in out Check_List_Box; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Click_Check_Event, Handler);
   end On_Click_Check;

   ---------------------
   -- Drive_Combo_Box --
   ---------------------

   function Drive (Self : Drive_Combo_Box) return String is
     (Get_Text (Self, "Drive"));

   procedure Set_Drive (Self : in out Drive_Combo_Box; Value : String) is
   begin
      Set_Member (Self, "Drive", Arg (Value));
   end Set_Drive;

   function Item_Index (Self : Drive_Combo_Box) return Integer is
     (Get_Integer (Self, "ItemIndex"));

   procedure Set_Item_Index (Self : in out Drive_Combo_Box; Value : Integer) is
   begin
      Set_Member (Self, "ItemIndex", Arg (Value));
   end Set_Item_Index;

   procedure Refresh (Self : in out Drive_Combo_Box) is
   begin
      Call (Self, "Refresh");
   end Refresh;

   ------------------------
   -- Directory_List_Box --
   ------------------------

   function Directory (Self : Directory_List_Box) return String is
     (Get_Text (Self, "Directory"));

   procedure Set_Directory (Self : in out Directory_List_Box; Value : String) is
   begin
      Set_Member (Self, "Directory", Arg (Value));
   end Set_Directory;

   function Item_Index (Self : Directory_List_Box) return Integer is
     (Get_Integer (Self, "ItemIndex"));

   procedure Set_Item_Index (Self : in out Directory_List_Box; Value : Integer) is
   begin
      Set_Member (Self, "ItemIndex", Arg (Value));
   end Set_Item_Index;

   procedure Refresh (Self : in out Directory_List_Box) is
   begin
      Call (Self, "Refresh");
   end Refresh;

   -------------------
   -- File_List_Box --
   -------------------

   function Mask (Self : File_List_Box) return String is
     (Get_Text (Self, "Mask"));

   procedure Set_Mask (Self : in out File_List_Box; Value : String) is
   begin
      Set_Member (Self, "Mask", Arg (Value));
   end Set_Mask;

   function Multi_Select (Self : File_List_Box) return Boolean is
     (Get_Boolean (Self, "MultiSelect"));

   procedure Set_Multi_Select (Self : in out File_List_Box; Value : Boolean) is
   begin
      Set_Member (Self, "MultiSelect", Arg (Value));
   end Set_Multi_Select;

   function Directory (Self : File_List_Box) return String is
     (Get_Text (Self, "Directory"));

   procedure Set_Directory (Self : in out File_List_Box; Value : String) is
   begin
      Set_Member (Self, "Directory", Arg (Value));
   end Set_Directory;

   function File_Name (Self : File_List_Box) return String is
     (Get_Text (Self, "FileName"));

   procedure Set_File_Name (Self : in out File_List_Box; Value : String) is
   begin
      Set_Member (Self, "FileName", Arg (Value));
   end Set_File_Name;

   function Item_Index (Self : File_List_Box) return Integer is
     (Get_Integer (Self, "ItemIndex"));

   procedure Set_Item_Index (Self : in out File_List_Box; Value : Integer) is
   begin
      Set_Member (Self, "ItemIndex", Arg (Value));
   end Set_Item_Index;

   procedure Refresh (Self : in out File_List_Box) is
   begin
      Call (Self, "Refresh");
   end Refresh;

   ---------------
   -- Track_Bar --
   ---------------

   function Position (Self : Track_Bar) return Integer is
     (Get_Integer (Self, "Position"));

   procedure Set_Position (Self : in out Track_Bar; Value : Integer) is
   begin
      Set_Member (Self, "Position", Arg (Value));
   end Set_Position;

   function Steps (Self : Track_Bar) return Integer is
     (Get_Integer (Self, "Steps"));

   procedure Set_Steps (Self : in out Track_Bar; Value : Integer) is
   begin
      Set_Member (Self, "Steps", Arg (Value));
   end Set_Steps;

   function Vertical (Self : Track_Bar) return Boolean is
     (Get_Boolean (Self, "Vertical"));

   procedure Set_Vertical (Self : in out Track_Bar; Value : Boolean) is
   begin
      Set_Member (Self, "Vertical", Arg (Value));
   end Set_Vertical;

   function Min (Self : Track_Bar) return Integer is
     (Get_Integer (Self, "Min"));

   procedure Set_Min (Self : in out Track_Bar; Value : Integer) is
   begin
      Set_Member (Self, "Min", Arg (Value));
   end Set_Min;

   function Max (Self : Track_Bar) return Integer is
     (Get_Integer (Self, "Max"));

   procedure Set_Max (Self : in out Track_Bar; Value : Integer) is
   begin
      Set_Member (Self, "Max", Arg (Value));
   end Set_Max;

   function Frequency (Self : Track_Bar) return Integer is
     (Get_Integer (Self, "Frequency"));

   procedure Set_Frequency (Self : in out Track_Bar; Value : Integer) is
   begin
      Set_Member (Self, "Frequency", Arg (Value));
   end Set_Frequency;

   -------------
   -- Up_Down --
   -------------

   function Min (Self : Up_Down) return Integer is
     (Get_Integer (Self, "Min"));

   procedure Set_Min (Self : in out Up_Down; Value : Integer) is
   begin
      Set_Member (Self, "Min", Arg (Value));
   end Set_Min;

   function Max (Self : Up_Down) return Integer is
     (Get_Integer (Self, "Max"));

   procedure Set_Max (Self : in out Up_Down; Value : Integer) is
   begin
      Set_Member (Self, "Max", Arg (Value));
   end Set_Max;

   function Position (Self : Up_Down) return Integer is
     (Get_Integer (Self, "Position"));

   procedure Set_Position (Self : in out Up_Down; Value : Integer) is
   begin
      Set_Member (Self, "Position", Arg (Value));
   end Set_Position;

   function Increment (Self : Up_Down) return Integer is
     (Get_Integer (Self, "Increment"));

   procedure Set_Increment (Self : in out Up_Down; Value : Integer) is
   begin
      Set_Member (Self, "Increment", Arg (Value));
   end Set_Increment;

   function Wrap (Self : Up_Down) return Boolean is
     (Get_Boolean (Self, "Wrap"));

   procedure Set_Wrap (Self : in out Up_Down; Value : Boolean) is
   begin
      Set_Member (Self, "Wrap", Arg (Value));
   end Set_Wrap;

   procedure Set_Associate (Self : in out Up_Down; Value : in out Window_Control'Class) is
   begin
      Raw.ax_set_associate (H (Self), H (Value));
   end Set_Associate;

   ---------------
   -- Rich_Edit --
   ---------------

   function Read_Only (Self : Rich_Edit) return Boolean is
     (Get_Boolean (Self, "ReadOnly"));

   procedure Set_Read_Only (Self : in out Rich_Edit; Value : Boolean) is
   begin
      Set_Member (Self, "ReadOnly", Arg (Value));
   end Set_Read_Only;

   function Word_Wrap (Self : Rich_Edit) return Boolean is
     (Get_Boolean (Self, "WordWrap"));

   procedure Set_Word_Wrap (Self : in out Rich_Edit; Value : Boolean) is
   begin
      Set_Member (Self, "WordWrap", Arg (Value));
   end Set_Word_Wrap;

   function Sel_Attributes (Self : Rich_Edit) return Part is
     (Part_Of (Self, "SelAttributes"));

   procedure Set_Sel_Text (Self : in out Rich_Edit; Value : String) is
   begin
      Set_Member (Self, "SelText", Arg (Value));
   end Set_Sel_Text;

   procedure Append (Self : in out Rich_Edit; Text : String) is
   begin
      Call (Self, "Append", [1 => Arg (Text)]);
   end Append;

   procedure Select_Range (Self : in out Rich_Edit; Start : Integer; Length : Integer) is
   begin
      Call (Self, "Select", [Arg (Start), Arg (Length)]);
   end Select_Range;

   procedure Apply_To_Selection (Self : in out Rich_Edit) is
   begin
      Call (Self, "ApplyToSelection");
   end Apply_To_Selection;

   procedure Clear (Self : in out Rich_Edit) is
   begin
      Call (Self, "Clear");
   end Clear;

   function Lines (Self : Rich_Edit) return Item_List is
     (List_Of (Self, "Lines"));

   ----------
   -- Memo --
   ----------

   function Read_Only (Self : Memo) return Boolean is
     (Get_Boolean (Self, "ReadOnly"));

   procedure Set_Read_Only (Self : in out Memo; Value : Boolean) is
   begin
      Set_Member (Self, "ReadOnly", Arg (Value));
   end Set_Read_Only;

   function Word_Wrap (Self : Memo) return Boolean is
     (Get_Boolean (Self, "WordWrap"));

   procedure Set_Word_Wrap (Self : in out Memo; Value : Boolean) is
   begin
      Set_Member (Self, "WordWrap", Arg (Value));
   end Set_Word_Wrap;

   function Lines (Self : Memo) return Item_List is
     (List_Of (Self, "Lines"));

   function Scroll_Bars (Self : Memo) return Scroll_Bars_Shown is
     (Scroll_Bars_Shown'Val (Get_Integer (Self, "ScrollBars")));

   procedure Set_Scroll_Bars (Self : in out Memo; Value : Scroll_Bars_Shown) is
   begin
      Set_Member (Self, "ScrollBars", Arg (Integer (Scroll_Bars_Shown'Pos (Value))));
   end Set_Scroll_Bars;

   function Sel_Start (Self : Memo) return Integer is
     (Get_Integer (Self, "SelStart"));

   procedure Set_Sel_Start (Self : in out Memo; Value : Integer) is
   begin
      Set_Member (Self, "SelStart", Arg (Value));
   end Set_Sel_Start;

   function Sel_Length (Self : Memo) return Integer is
     (Get_Integer (Self, "SelLength"));

   procedure Set_Sel_Length (Self : in out Memo; Value : Integer) is
   begin
      Set_Member (Self, "SelLength", Arg (Value));
   end Set_Sel_Length;

   procedure Select_All (Self : in out Memo) is
   begin
      Raw.ax_select_all (H (Self));
   end Select_All;

   procedure Clear (Self : in out Memo) is
   begin
      Raw.ax_clear (H (Self));
   end Clear;

   procedure Copy_To_Clipboard (Self : in out Memo) is
   begin
      Raw.ax_copy_to_clipboard (H (Self));
   end Copy_To_Clipboard;

   procedure Cut_To_Clipboard (Self : in out Memo) is
   begin
      Raw.ax_cut_to_clipboard (H (Self));
   end Cut_To_Clipboard;

   procedure Paste_From_Clipboard (Self : in out Memo) is
   begin
      Raw.ax_paste_from_clipboard (H (Self));
   end Paste_From_Clipboard;

   procedure Append (Self : in out Memo; Value : String) is
   begin
      Raw.ax_append_text (H (Self), To_C (Value));
   end Append;

   procedure Set_Want_Tabs (Self : in out Memo; Value : Boolean) is
   begin
      Raw.ax_set_want_tabs (H (Self), Boolean'Pos (Value));
   end Set_Want_Tabs;

   procedure Set_Want_Returns (Self : in out Memo; Value : Boolean) is
   begin
      Raw.ax_set_want_returns (H (Self), Boolean'Pos (Value));
   end Set_Want_Returns;

   function Sel_Text (Self : Memo) return String is
     (Text_Of (Raw.ax_sel_text (H (Self))));

   procedure Set_Sel_Text (Self : in out Memo; Value : String) is
   begin
      Raw.ax_set_sel_text (H (Self), To_C (Value));
   end Set_Sel_Text;

   ------------------
   -- Progress_Bar --
   ------------------

   function Position (Self : Progress_Bar) return Integer is
     (Get_Integer (Self, "Position"));

   procedure Set_Position (Self : in out Progress_Bar; Value : Integer) is
   begin
      Set_Member (Self, "Position", Arg (Value));
   end Set_Position;

   function Min (Self : Progress_Bar) return Integer is
     (Get_Integer (Self, "Min"));

   procedure Set_Min (Self : in out Progress_Bar; Value : Integer) is
   begin
      Set_Member (Self, "Min", Arg (Value));
   end Set_Min;

   function Max (Self : Progress_Bar) return Integer is
     (Get_Integer (Self, "Max"));

   procedure Set_Max (Self : in out Progress_Bar; Value : Integer) is
   begin
      Set_Member (Self, "Max", Arg (Value));
   end Set_Max;

   procedure Set_Step (Self : in out Progress_Bar; Value : Integer) is
   begin
      Raw.ax_set_step (H (Self), int (Value));
   end Set_Step;

   procedure Step_It (Self : in out Progress_Bar) is
   begin
      Raw.ax_step_it (H (Self));
   end Step_It;

   -----------
   -- Image --
   -----------

   function Picture (Self : Image) return String is
     (Get_Text (Self, "Picture"));

   procedure Set_Picture (Self : in out Image; Value : String) is
   begin
      Set_Member (Self, "Picture", Arg (Value));
   end Set_Picture;

   function Stretch (Self : Image) return Boolean is
     (Get_Boolean (Self, "Stretch"));

   procedure Set_Stretch (Self : in out Image; Value : Boolean) is
   begin
      Set_Member (Self, "Stretch", Arg (Value));
   end Set_Stretch;

   procedure Set_Proportional (Self : in out Image; Value : Boolean) is
   begin
      Raw.ax_set_proportional (H (Self), Boolean'Pos (Value));
   end Set_Proportional;

   procedure Set_Center (Self : in out Image; Value : Boolean) is
   begin
      Raw.ax_set_center (H (Self), Boolean'Pos (Value));
   end Set_Center;

   -----------------
   -- Picture_Box --
   -----------------

   function Picture (Self : Picture_Box) return String is
     (Get_Text (Self, "Picture"));

   procedure Set_Picture (Self : in out Picture_Box; Value : String) is
   begin
      Set_Member (Self, "Picture", Arg (Value));
   end Set_Picture;

   procedure Refresh (Self : in out Picture_Box) is
   begin
      Call (Self, "Refresh");
   end Refresh;

   -------------------
   -- Shape_Control --
   -------------------

   function Shape (Self : Shape_Control) return Shape_Kind is
     (Shape_Kind'Val (Get_Integer (Self, "Shape")));

   procedure Set_Shape (Self : in out Shape_Control; Value : Shape_Kind) is
   begin
      Set_Member (Self, "Shape", Arg (Integer (Shape_Kind'Pos (Value))));
   end Set_Shape;

   function Pen (Self : Shape_Control) return Part is
     (Part_Of (Self, "Pen"));

   function Brush (Self : Shape_Control) return Part is
     (Part_Of (Self, "Brush"));

   ---------------
   -- List_View --
   ---------------

   function Columns (Self : List_View) return Item_List is
     (List_Of (Self, "Columns"));

   function Multi_Select (Self : List_View) return Boolean is
     (Get_Boolean (Self, "MultiSelect"));

   procedure Set_Multi_Select (Self : in out List_View; Value : Boolean) is
   begin
      Set_Member (Self, "MultiSelect", Arg (Value));
   end Set_Multi_Select;

   function Row_Select (Self : List_View) return Boolean is
     (Get_Boolean (Self, "RowSelect"));

   procedure Set_Row_Select (Self : in out List_View; Value : Boolean) is
   begin
      Set_Member (Self, "RowSelect", Arg (Value));
   end Set_Row_Select;

   function Grid_Lines (Self : List_View) return Boolean is
     (Get_Boolean (Self, "GridLines"));

   procedure Set_Grid_Lines (Self : in out List_View; Value : Boolean) is
   begin
      Set_Member (Self, "GridLines", Arg (Value));
   end Set_Grid_Lines;

   function View_Style (Self : List_View) return Integer is
     (Get_Integer (Self, "ViewStyle"));

   procedure Set_View_Style (Self : in out List_View; Value : Integer) is
   begin
      Set_Member (Self, "ViewStyle", Arg (Value));
   end Set_View_Style;

   function Item_Index (Self : List_View) return Integer is
     (Integer (Raw.ax_item_index (H (Self))));

   procedure Set_Item_Index (Self : in out List_View; Value : Integer) is
   begin
      Raw.ax_set_item_index (H (Self), int (Value));
   end Set_Item_Index;

   function Selected (Self : List_View; Index : Integer) return Boolean is
     (Raw.ax_selected (H (Self), int (Index)) /= 0);

   procedure Set_Selected (Self : in out List_View; Index : Integer; Value : Boolean) is
   begin
      Raw.ax_set_selected (H (Self), int (Index), Boolean'Pos (Value));
   end Set_Selected;

   procedure Add_Column (Self : in out List_View; Caption : String; Width : Integer) is
   begin
      if Raw.ax_columns_add (H (Self), To_C (Caption), int (Width)) < 0 then
         raise AESXCL_Error with "Add_Column: not added";
      end if;
   end Add_Column;

   procedure Set_Column_Alignment (Self : in out List_View; Index : Integer; Value : Text_Alignment) is
   begin
      Raw.ax_set_section_alignment (H (Self), int (Index), (case Value is when Left => 0, when Right => 1, when Center => 2));
   end Set_Column_Alignment;

   function Clicked_Column (Self : List_View) return Integer is
     (Integer (Raw.ax_clicked_section (H (Self))));

   function Sub_Item (Self : List_View; Index, Sub : Integer) return String is
     (Text_Of (Raw.ax_sub_item (H (Self), int (Index), int (Sub))));

   procedure Set_Sub_Item (Self : in out List_View; Index, Sub : Integer; Value : String) is
   begin
      Raw.ax_set_sub_item (H (Self), int (Index), int (Sub), To_C (Value));
   end Set_Sub_Item;

   procedure Set_Check_Boxes (Self : in out List_View; Value : Boolean) is
   begin
      Raw.ax_set_check_boxes (H (Self), Boolean'Pos (Value));
   end Set_Check_Boxes;

   function Checked (Self : List_View; Index : Integer) return Boolean is
     (Raw.ax_item_checked (H (Self), int (Index)) /= 0);

   procedure Set_Checked (Self : in out List_View; Index : Integer; Value : Boolean) is
   begin
      Raw.ax_set_item_checked (H (Self), int (Index), Boolean'Pos (Value));
   end Set_Checked;

   procedure Set_Images (Self : in out List_View; Value : in out Image_List'Class) is
   begin
      Raw.ax_set_images (H (Self), H (Value));
   end Set_Images;

   procedure Set_Item_Image (Self : in out List_View; Index, Image : Integer) is
   begin
      Raw.ax_set_item_image (H (Self), int (Index), int (Image));
   end Set_Item_Image;

   function Items (Self : List_View) return Item_List is
     (List_Of (Self, "Items"));

   procedure On_Select (Self : in out List_View; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Select_Event, Handler);
   end On_Select;

   procedure On_Column_Click (Self : in out List_View; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Column_Click_Event, Handler);
   end On_Column_Click;

   procedure On_Section_Resize (Self : in out List_View; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Section_Resize_Event, Handler);
   end On_Section_Resize;

   -----------------
   -- Web_Browser --
   -----------------

   function URL (Self : Web_Browser) return String is
     (Get_Text (Self, "URL"));

   procedure Set_URL (Self : in out Web_Browser; Value : String) is
   begin
      Set_Member (Self, "URL", Arg (Value));
   end Set_URL;

   procedure Navigate (Self : in out Web_Browser; URL : String) is
   begin
      Call (Self, "Navigate", [1 => Arg (URL)]);
   end Navigate;

   ---------------
   -- Paint_Box --
   ---------------

   function Scrollbars (Self : Paint_Box) return Boolean is
     (Get_Boolean (Self, "Scrollbars"));

   procedure Set_Scrollbars (Self : in out Paint_Box; Value : Boolean) is
   begin
      Set_Member (Self, "Scrollbars", Arg (Value));
   end Set_Scrollbars;

   ---------------------
   -- Horizontal_Line --
   ---------------------

   function Length (Self : Horizontal_Line) return Integer is
     (Get_Integer (Self, "Length"));

   procedure Set_Length (Self : in out Horizontal_Line; Value : Integer) is
   begin
      Set_Member (Self, "Length", Arg (Value));
   end Set_Length;

   -------------------
   -- Vertical_Line --
   -------------------

   function Length (Self : Vertical_Line) return Integer is
     (Get_Integer (Self, "Length"));

   procedure Set_Length (Self : in out Vertical_Line; Value : Integer) is
   begin
      Set_Member (Self, "Length", Arg (Value));
   end Set_Length;

   -----------
   -- Timer --
   -----------

   function Interval (Self : Timer) return Integer is
     (Get_Integer (Self, "Interval"));

   procedure Set_Interval (Self : in out Timer; Value : Integer) is
   begin
      Set_Member (Self, "Interval", Arg (Value));
   end Set_Interval;

   function Enabled (Self : Timer) return Boolean is
     (Get_Boolean (Self, "Enabled"));

   procedure Set_Enabled (Self : in out Timer; Value : Boolean) is
   begin
      Set_Member (Self, "Enabled", Arg (Value));
   end Set_Enabled;

   procedure On_Timer (Self : in out Timer; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Timer_Event, Handler);
   end On_Timer;

   -----------------
   -- Action_List --
   -----------------

   function Actions (Self : Action_List) return Item_List is
     (List_Of (Self, "Actions"));

   function Count (Self : Action_List) return Integer is
     (Get_Integer (Self, "Count"));

   function Action_Name_At (Self : Action_List; Index : Integer) return String is
     (Get_Text (Self, "ActionNames", [1 => Arg (Index)]));

   function Action_Name (Self : Action_List) return String is
     (Get_Text (Self, "ActionName"));

   function Execute (Self : in out Action_List; Action : String) return Boolean is
     (Call_Integer (Self, "Execute", [1 => Arg (Action)]) /= 0);

   procedure Set_Enabled (Self : in out Action_List; Action : String; Value : Boolean) is
   begin
      Call (Self, "SetEnabled", [Arg (Action), Arg (Value)]);
   end Set_Enabled;

   function Is_Enabled (Self : in out Action_List; Action : String) return Boolean is
     (Call_Integer (Self, "IsEnabled", [1 => Arg (Action)]) /= 0);

   procedure Add (Self : in out Action_List; Name : String) is
   begin
      Call (Self, "Add", [1 => Arg (Name)]);
   end Add;

   procedure On_Execute (Self : in out Action_List; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Execute_Event, Handler);
   end On_Execute;

   -----------
   -- Panel --
   -----------

   function Bevel_Outer (Self : Panel) return Bevel_Cut is
     (Bevel_Cut'Val (Get_Integer (Self, "BevelOuter")));

   procedure Set_Bevel_Outer (Self : in out Panel; Value : Bevel_Cut) is
   begin
      Set_Member (Self, "BevelOuter", Arg (Integer (Bevel_Cut'Pos (Value))));
   end Set_Bevel_Outer;

   ---------------
   -- Group_Box --
   ---------------

   ----------------
   -- Scroll_Box --
   ----------------

   --------------
   -- Tool_Bar --
   --------------

   function Show_Captions (Self : Tool_Bar) return Boolean is
     (Get_Boolean (Self, "ShowCaptions"));

   procedure Set_Show_Captions (Self : in out Tool_Bar; Value : Boolean) is
   begin
      Set_Member (Self, "ShowCaptions", Arg (Value));
   end Set_Show_Captions;

   procedure Set_Images (Self : in out Tool_Bar; Value : in out Image_List'Class) is
   begin
      Raw.ax_set_images (H (Self), H (Value));
   end Set_Images;

   procedure Set_Button_Size (Self : in out Tool_Bar; Width, Height : Integer) is
   begin
      Raw.ax_set_button_size (H (Self), int (Width), int (Height));
   end Set_Button_Size;

   -----------------
   -- Radio_Group --
   -----------------

   function Items (Self : Radio_Group) return Item_List is
     (List_Of (Self, "Items"));

   function Item_Index (Self : Radio_Group) return Integer is
     (Get_Integer (Self, "ItemIndex"));

   procedure Set_Item_Index (Self : in out Radio_Group; Value : Integer) is
   begin
      Set_Member (Self, "ItemIndex", Arg (Value));
   end Set_Item_Index;

   -----------------
   -- Tab_Control --
   -----------------

   function Tabs (Self : Tab_Control) return Item_List is
     (List_Of (Self, "Tabs"));

   function Tab_Index (Self : Tab_Control) return Integer is
     (Get_Integer (Self, "TabIndex"));

   procedure Set_Tab_Index (Self : in out Tab_Control; Value : Integer) is
   begin
      Set_Member (Self, "TabIndex", Arg (Value));
   end Set_Tab_Index;

   function Tab_Count (Self : Tab_Control) return Integer is
     (Get_Integer (Self, "TabCount"));

   function Tab_Text (Self : Tab_Control; Index : Integer) return String is
     (Get_Text (Self, "TabText", [1 => Arg (Index)]));

   ------------------
   -- Page_Control --
   ------------------

   function Pages (Self : Page_Control) return Item_List is
     (List_Of (Self, "Pages"));

   function Active_Page_Index (Self : Page_Control) return Integer is
     (Get_Integer (Self, "ActivePageIndex"));

   procedure Set_Active_Page_Index (Self : in out Page_Control; Value : Integer) is
   begin
      Set_Member (Self, "ActivePageIndex", Arg (Value));
   end Set_Active_Page_Index;

   function Page_Count (Self : Page_Control) return Integer is
     (Get_Integer (Self, "PageCount"));

   procedure Set_Active_Page (Self : in out Page_Control; Value : in out Tab_Sheet'Class) is
   begin
      Raw.ax_set_active_page (H (Self), H (Value));
   end Set_Active_Page;

   --------------
   -- Splitter --
   --------------

   function Position (Self : Splitter) return Integer is
     (Get_Integer (Self, "Position"));

   procedure Set_Position (Self : in out Splitter; Value : Integer) is
   begin
      Set_Member (Self, "Position", Arg (Value));
   end Set_Position;

   procedure On_Moved (Self : in out Splitter; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Moved_Event, Handler);
   end On_Moved;

   -----------
   -- Bevel --
   -----------

   function Shape (Self : Bevel) return Bevel_Shape is
     (Bevel_Shape'Val (Get_Integer (Self, "Shape")));

   procedure Set_Shape (Self : in out Bevel; Value : Bevel_Shape) is
   begin
      Set_Member (Self, "Shape", Arg (Integer (Bevel_Shape'Pos (Value))));
   end Set_Shape;

   function Style (Self : Bevel) return Bevel_Style is
     (Bevel_Style'Val (Get_Integer (Self, "Style")));

   procedure Set_Style (Self : in out Bevel; Value : Bevel_Style) is
   begin
      Set_Member (Self, "Style", Arg (Integer (Bevel_Style'Pos (Value))));
   end Set_Style;

   --------------------
   -- Header_Control --
   --------------------

   function Sections (Self : Header_Control) return Item_List is
     (List_Of (Self, "Sections"));

   function Section_Count (Self : Header_Control) return Integer is
     (Get_Integer (Self, "SectionCount"));

   function Section_Text (Self : Header_Control; Index : Integer) return String is
     (Get_Text (Self, "SectionText", [1 => Arg (Index)]));

   function Clicked_Section (Self : Header_Control) return Integer is
     (Get_Integer (Self, "ClickedSection"));

   procedure Add_Section (Self : in out Header_Control; Text : String) is
   begin
      Call (Self, "AddSection", [1 => Arg (Text)]);
   end Add_Section;

   procedure Clear_Sections (Self : in out Header_Control) is
   begin
      Call (Self, "ClearSections");
   end Clear_Sections;

   procedure Add_Section (Self : in out Header_Control; Text : String; Width : Integer) is
   begin
      if Raw.ax_sections_add (H (Self), To_C (Text), int (Width)) < 0 then
         raise AESXCL_Error with "Add_Section: not added";
      end if;
   end Add_Section;

   function Section_Width (Self : Header_Control; Index : Integer) return Integer is
     (Integer (Raw.ax_section_width (H (Self), int (Index))));

   procedure Set_Section_Width (Self : in out Header_Control; Index, Value : Integer) is
   begin
      Raw.ax_set_section_width (H (Self), int (Index), int (Value));
   end Set_Section_Width;

   procedure On_Column_Click (Self : in out Header_Control; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Column_Click_Event, Handler);
   end On_Column_Click;

   procedure On_Section_Resize (Self : in out Header_Control; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Section_Resize_Event, Handler);
   end On_Section_Resize;

   -----------------
   -- String_Grid --
   -----------------

   function Col_Count (Self : String_Grid) return Integer is
     (Get_Integer (Self, "ColCount"));

   procedure Set_Col_Count (Self : in out String_Grid; Value : Integer) is
   begin
      Set_Member (Self, "ColCount", Arg (Value));
   end Set_Col_Count;

   function Row_Count (Self : String_Grid) return Integer is
     (Get_Integer (Self, "RowCount"));

   procedure Set_Row_Count (Self : in out String_Grid; Value : Integer) is
   begin
      Set_Member (Self, "RowCount", Arg (Value));
   end Set_Row_Count;

   function Fixed_Cols (Self : String_Grid) return Integer is
     (Get_Integer (Self, "FixedCols"));

   procedure Set_Fixed_Cols (Self : in out String_Grid; Value : Integer) is
   begin
      Set_Member (Self, "FixedCols", Arg (Value));
   end Set_Fixed_Cols;

   function Fixed_Rows (Self : String_Grid) return Integer is
     (Get_Integer (Self, "FixedRows"));

   procedure Set_Fixed_Rows (Self : in out String_Grid; Value : Integer) is
   begin
      Set_Member (Self, "FixedRows", Arg (Value));
   end Set_Fixed_Rows;

   function Col (Self : String_Grid) return Integer is
     (Get_Integer (Self, "Col"));

   procedure Set_Col (Self : in out String_Grid; Value : Integer) is
   begin
      Set_Member (Self, "Col", Arg (Value));
   end Set_Col;

   function Row (Self : String_Grid) return Integer is
     (Get_Integer (Self, "Row"));

   procedure Set_Row (Self : in out String_Grid; Value : Integer) is
   begin
      Set_Member (Self, "Row", Arg (Value));
   end Set_Row;

   function Default_Col_Width (Self : String_Grid) return Integer is
     (Get_Integer (Self, "DefaultColWidth"));

   procedure Set_Default_Col_Width (Self : in out String_Grid; Value : Integer) is
   begin
      Set_Member (Self, "DefaultColWidth", Arg (Value));
   end Set_Default_Col_Width;

   function Default_Row_Height (Self : String_Grid) return Integer is
     (Get_Integer (Self, "DefaultRowHeight"));

   procedure Set_Default_Row_Height (Self : in out String_Grid; Value : Integer) is
   begin
      Set_Member (Self, "DefaultRowHeight", Arg (Value));
   end Set_Default_Row_Height;

   function Cell (Self : String_Grid; Col : Integer; Row : Integer) return String is
     (Get_Text (Self, "Cells", [Arg (Col), Arg (Row)]));

   procedure Set_Cell (Self : in out String_Grid; Col : Integer; Row : Integer; Value : String) is
   begin
      Call (Self, "SetCell", [Arg (Col), Arg (Row), Arg (Value)]);
   end Set_Cell;

   function Col_Width (Self : String_Grid; Col : Integer) return Integer is
     (Integer (Raw.ax_col_width (H (Self), int (Col))));

   procedure Set_Col_Width (Self : in out String_Grid; Col, Value : Integer) is
   begin
      Raw.ax_set_col_width (H (Self), int (Col), int (Value));
   end Set_Col_Width;

   procedure Set_Editing (Self : in out String_Grid; Value : Boolean) is
   begin
      Raw.ax_set_grid_options
        (H (Self), int ((Interfaces.C.unsigned (Raw.ax_grid_options (H (Self))) and not Raw.Const.AX_GOEDITING)
         or (if Value then Raw.Const.AX_GOEDITING else 0)));
   end Set_Editing;

   procedure On_Select (Self : in out String_Grid; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Select_Event, Handler);
   end On_Select;

   procedure On_Section_Resize (Self : in out String_Grid; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Section_Resize_Event, Handler);
   end On_Section_Resize;

   procedure On_Draw_Cell (Self : in out String_Grid; Handler : Draw_Cell_Handler) is
   begin
      Set_Handler (Self, Handler);
   end On_Draw_Cell;

   ---------------
   -- Draw_Grid --
   ---------------

   function Col_Count (Self : Draw_Grid) return Integer is
     (Get_Integer (Self, "ColCount"));

   procedure Set_Col_Count (Self : in out Draw_Grid; Value : Integer) is
   begin
      Set_Member (Self, "ColCount", Arg (Value));
   end Set_Col_Count;

   function Row_Count (Self : Draw_Grid) return Integer is
     (Get_Integer (Self, "RowCount"));

   procedure Set_Row_Count (Self : in out Draw_Grid; Value : Integer) is
   begin
      Set_Member (Self, "RowCount", Arg (Value));
   end Set_Row_Count;

   function Fixed_Cols (Self : Draw_Grid) return Integer is
     (Get_Integer (Self, "FixedCols"));

   procedure Set_Fixed_Cols (Self : in out Draw_Grid; Value : Integer) is
   begin
      Set_Member (Self, "FixedCols", Arg (Value));
   end Set_Fixed_Cols;

   function Fixed_Rows (Self : Draw_Grid) return Integer is
     (Get_Integer (Self, "FixedRows"));

   procedure Set_Fixed_Rows (Self : in out Draw_Grid; Value : Integer) is
   begin
      Set_Member (Self, "FixedRows", Arg (Value));
   end Set_Fixed_Rows;

   function Col (Self : Draw_Grid) return Integer is
     (Get_Integer (Self, "Col"));

   procedure Set_Col (Self : in out Draw_Grid; Value : Integer) is
   begin
      Set_Member (Self, "Col", Arg (Value));
   end Set_Col;

   function Row (Self : Draw_Grid) return Integer is
     (Get_Integer (Self, "Row"));

   procedure Set_Row (Self : in out Draw_Grid; Value : Integer) is
   begin
      Set_Member (Self, "Row", Arg (Value));
   end Set_Row;

   function Default_Col_Width (Self : Draw_Grid) return Integer is
     (Get_Integer (Self, "DefaultColWidth"));

   procedure Set_Default_Col_Width (Self : in out Draw_Grid; Value : Integer) is
   begin
      Set_Member (Self, "DefaultColWidth", Arg (Value));
   end Set_Default_Col_Width;

   function Default_Row_Height (Self : Draw_Grid) return Integer is
     (Get_Integer (Self, "DefaultRowHeight"));

   procedure Set_Default_Row_Height (Self : in out Draw_Grid; Value : Integer) is
   begin
      Set_Member (Self, "DefaultRowHeight", Arg (Value));
   end Set_Default_Row_Height;

   function Draw_Col (Self : Draw_Grid) return Integer is
     (Get_Integer (Self, "DrawCol"));

   function Draw_Row (Self : Draw_Grid) return Integer is
     (Get_Integer (Self, "DrawRow"));

   function Cell_Width (Self : Draw_Grid) return Integer is
     (Get_Integer (Self, "CellWidth"));

   function Cell_Height (Self : Draw_Grid) return Integer is
     (Get_Integer (Self, "CellHeight"));

   procedure Fill_Cell (Self : in out Draw_Grid; Value : Color) is
   begin
      Call (Self, "FillCell", [1 => Arg (Delphi (Value))]);
   end Fill_Cell;

   procedure Text_Out (Self : in out Draw_Grid; X : Integer; Y : Integer; Text : String) is
   begin
      Call (Self, "TextOut", [Arg (X), Arg (Y), Arg (Text)]);
   end Text_Out;

   procedure Line
     (Self : in out Draw_Grid; X1 : Integer; Y1 : Integer; X2 : Integer; Y2 : Integer; Value : Color) is
   begin
      Call (Self, "Line", [Arg (X1), Arg (Y1), Arg (X2), Arg (Y2), Arg (Delphi (Value))]);
   end Line;

   function Col_Width (Self : Draw_Grid; Col : Integer) return Integer is
     (Integer (Raw.ax_col_width (H (Self), int (Col))));

   procedure Set_Col_Width (Self : in out Draw_Grid; Col, Value : Integer) is
   begin
      Raw.ax_set_col_width (H (Self), int (Col), int (Value));
   end Set_Col_Width;

   procedure On_Select (Self : in out Draw_Grid; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Select_Event, Handler);
   end On_Select;

   procedure On_Section_Resize (Self : in out Draw_Grid; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Section_Resize_Event, Handler);
   end On_Section_Resize;

   procedure On_Draw_Cell (Self : in out Draw_Grid; Handler : Draw_Cell_Handler) is
   begin
      Set_Handler (Self, Handler);
   end On_Draw_Cell;

   ---------------
   -- Tree_View --
   ---------------

   function Items (Self : Tree_View) return Item_List is
     (List_Of (Self, "Items"));

   function Count (Self : Tree_View) return Integer is
     (Get_Integer (Self, "Count"));

   function Item_Text (Self : Tree_View; Index : Integer) return String is
     (Get_Text (Self, "ItemText", [1 => Arg (Index)]));

   function Parent_Index (Self : Tree_View; Index : Integer) return Integer is
     (Get_Integer (Self, "ParentIndex", [1 => Arg (Index)]));

   function Selected (Self : Tree_View) return Integer is
     (Get_Integer (Self, "Selected"));

   procedure Set_Selected (Self : in out Tree_View; Value : Integer) is
   begin
      Set_Member (Self, "Selected", Arg (Value));
   end Set_Selected;

   function Selected_Path (Self : Tree_View) return String is
     (Get_Text (Self, "SelectedPath"));

   function Add_Child (Self : in out Tree_View; Parent : Integer; Text : String) return Integer is
     (Call_Integer (Self, "AddChild", [Arg (Parent), Arg (Text)]));

   procedure Expand (Self : in out Tree_View; Index : Integer) is
   begin
      Call (Self, "Expand", [1 => Arg (Index)]);
   end Expand;

   procedure Collapse (Self : in out Tree_View; Index : Integer) is
   begin
      Call (Self, "Collapse", [1 => Arg (Index)]);
   end Collapse;

   procedure Clear (Self : in out Tree_View) is
   begin
      Call (Self, "Clear");
   end Clear;

   function Event_Item (Self : Tree_View) return Integer is
     (Integer (Raw.ax_event_node (H (Self))));

   procedure Set_Item_Text (Self : in out Tree_View; Index : Integer; Value : String) is
   begin
      Raw.ax_node_set_text (H (Self), int (Index), To_C (Value));
   end Set_Item_Text;

   function Child_Count (Self : Tree_View; Index : Integer) return Integer is
     (Integer (Raw.ax_node_count (H (Self), int (Index))));

   function Child (Self : Tree_View; Index, Place : Integer) return Integer is
     (Integer (Raw.ax_node_child (H (Self), int (Index), int (Place))));

   function Expanded (Self : Tree_View; Index : Integer) return Boolean is
     (Raw.ax_node_expanded (H (Self), int (Index)) /= 0);

   procedure Delete_Item (Self : in out Tree_View; Index : Integer) is
   begin
      Raw.ax_node_delete (H (Self), int (Index));
   end Delete_Item;

   procedure Set_Images (Self : in out Tree_View; Value : in out Image_List'Class) is
   begin
      Raw.ax_set_images (H (Self), H (Value));
   end Set_Images;

   procedure Set_Item_Image (Self : in out Tree_View; Index, Image : Integer) is
   begin
      Raw.ax_set_item_image (H (Self), int (Index), int (Image));
   end Set_Item_Image;

   procedure On_Expanded (Self : in out Tree_View; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Expanded_Event, Handler);
   end On_Expanded;

   procedure On_Collapsed (Self : in out Tree_View; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Collapsed_Event, Handler);
   end On_Collapsed;

   -----------------------
   -- Value_List_Editor --
   -----------------------

   function Strings (Self : Value_List_Editor) return Item_List is
     (List_Of (Self, "Strings"));

   function Col (Self : Value_List_Editor) return Integer is
     (Get_Integer (Self, "Col"));

   procedure Set_Col (Self : in out Value_List_Editor; Value : Integer) is
   begin
      Set_Member (Self, "Col", Arg (Value));
   end Set_Col;

   function Row (Self : Value_List_Editor) return Integer is
     (Get_Integer (Self, "Row"));

   procedure Set_Row (Self : in out Value_List_Editor; Value : Integer) is
   begin
      Set_Member (Self, "Row", Arg (Value));
   end Set_Row;

   function Default_Col_Width (Self : Value_List_Editor) return Integer is
     (Get_Integer (Self, "DefaultColWidth"));

   procedure Set_Default_Col_Width (Self : in out Value_List_Editor; Value : Integer) is
   begin
      Set_Member (Self, "DefaultColWidth", Arg (Value));
   end Set_Default_Col_Width;

   function Default_Row_Height (Self : Value_List_Editor) return Integer is
     (Get_Integer (Self, "DefaultRowHeight"));

   procedure Set_Default_Row_Height (Self : in out Value_List_Editor; Value : Integer) is
   begin
      Set_Member (Self, "DefaultRowHeight", Arg (Value));
   end Set_Default_Row_Height;

   function Count (Self : Value_List_Editor) return Integer is
     (Get_Integer (Self, "Count"));

   function Key (Self : Value_List_Editor; Index : Integer) return String is
     (Get_Text (Self, "Keys", [1 => Arg (Index)]));

   function Value_Of (Self : Value_List_Editor; Key : String) return String is
     (Get_Text (Self, "Values", [1 => Arg (Key)]));

   procedure Insert_Row (Self : in out Value_List_Editor; Key : String; Value : String) is
   begin
      Call (Self, "InsertRow", [Arg (Key), Arg (Value)]);
   end Insert_Row;

   procedure Set_Key (Self : in out Value_List_Editor; Index : Integer; Value : String) is
   begin
      Raw.ax_set_cell (H (Self), 0, int (Index) + 1, To_C (Value));
   end Set_Key;

   procedure Set_Value_Of (Self : in out Value_List_Editor; Key : String; Value : String) is
   begin
      for I in 0 .. Integer (Raw.ax_row_count (H (Self))) - 2 loop
         if Self.Key (I) = Key then
            Raw.ax_set_cell (H (Self), 1, int (I) + 1, To_C (Value));
            return;
         end if;
      end loop;
      Self.Insert_Row (Key, Value);
   end Set_Value_Of;

   --------------------
   -- Month_Calendar --
   --------------------

   function Date (Self : Month_Calendar) return String is
     (Get_Text (Self, "Date"));

   procedure Set_Date (Self : in out Month_Calendar; Value : String) is
   begin
      Set_Member (Self, "Date", Arg (Value));
   end Set_Date;

   function First_Day_Of_Week (Self : Month_Calendar) return Week_Day is
     (Week_Day'Val (Get_Integer (Self, "FirstDayOfWeek")));

   procedure Set_First_Day_Of_Week (Self : in out Month_Calendar; Value : Week_Day) is
   begin
      Set_Member (Self, "FirstDayOfWeek", Arg (Integer (Week_Day'Pos (Value))));
   end Set_First_Day_Of_Week;

   function Year (Self : Month_Calendar) return Integer is
     (Get_Integer (Self, "Year"));

   procedure Set_Year (Self : in out Month_Calendar; Value : Integer) is
   begin
      Set_Member (Self, "Year", Arg (Value));
   end Set_Year;

   function Month (Self : Month_Calendar) return Integer is
     (Get_Integer (Self, "Month"));

   procedure Set_Month (Self : in out Month_Calendar; Value : Integer) is
   begin
      Set_Member (Self, "Month", Arg (Value));
   end Set_Month;

   function Day (Self : Month_Calendar) return Integer is
     (Get_Integer (Self, "Day"));

   procedure Set_Day (Self : in out Month_Calendar; Value : Integer) is
   begin
      Set_Member (Self, "Day", Arg (Value));
   end Set_Day;

   function Day_Of_Week (Self : Month_Calendar) return Integer is
     (Get_Integer (Self, "DayOfWeek"));

   ---------------
   -- Color_Box --
   ---------------

   function Style (Self : Color_Box) return Integer is
     (Get_Integer (Self, "Style"));

   procedure Set_Style (Self : in out Color_Box; Value : Integer) is
   begin
      Set_Member (Self, "Style", Arg (Value));
   end Set_Style;

   function Custom_Colors (Self : Color_Box) return Item_List is
     (List_Of (Self, "CustomColors"));

   function Selected (Self : Color_Box) return Color is
     (Get_Color (Self, "Selected"));

   procedure Set_Selected (Self : in out Color_Box; Value : Color) is
   begin
      Set_Color_Member (Self, "Selected", Value);
   end Set_Selected;

   function Item_Index (Self : Color_Box) return Integer is
     (Get_Integer (Self, "ItemIndex"));

   procedure Set_Item_Index (Self : in out Color_Box; Value : Integer) is
   begin
      Set_Member (Self, "ItemIndex", Arg (Value));
   end Set_Item_Index;

   function Count (Self : Color_Box) return Integer is
     (Get_Integer (Self, "Count"));

   function Color_At (Self : Color_Box; Index : Integer) return Color is
     (Get_Color (Self, "Colors", [1 => Arg (Index)]));

   function Color_Name (Self : Color_Box; Index : Integer) return String is
     (Get_Text (Self, "ColorNames", [1 => Arg (Index)]));

   procedure Add_Color (Self : in out Color_Box; Value : Color; Name : String) is
   begin
      Call (Self, "AddColor", [Arg (Delphi (Value)), Arg (Name)]);
   end Add_Color;

   ----------------------
   -- Date_Time_Picker --
   ----------------------

   function Date (Self : Date_Time_Picker) return String is
     (Get_Text (Self, "Date"));

   procedure Set_Date (Self : in out Date_Time_Picker; Value : String) is
   begin
      Set_Member (Self, "Date", Arg (Value));
   end Set_Date;

   function Time (Self : Date_Time_Picker) return String is
     (Get_Text (Self, "Time"));

   procedure Set_Time (Self : in out Date_Time_Picker; Value : String) is
   begin
      Set_Member (Self, "Time", Arg (Value));
   end Set_Time;

   function Kind (Self : Date_Time_Picker) return Picker_Kind is
     (Picker_Kind'Val (Get_Integer (Self, "Kind")));

   procedure Set_Kind (Self : in out Date_Time_Picker; Value : Picker_Kind) is
   begin
      Set_Member (Self, "Kind", Arg (Integer (Picker_Kind'Pos (Value))));
   end Set_Kind;

   function Year (Self : Date_Time_Picker) return Integer is
     (Get_Integer (Self, "Year"));

   procedure Set_Year (Self : in out Date_Time_Picker; Value : Integer) is
   begin
      Set_Member (Self, "Year", Arg (Value));
   end Set_Year;

   function Month (Self : Date_Time_Picker) return Integer is
     (Get_Integer (Self, "Month"));

   procedure Set_Month (Self : in out Date_Time_Picker; Value : Integer) is
   begin
      Set_Member (Self, "Month", Arg (Value));
   end Set_Month;

   function Day (Self : Date_Time_Picker) return Integer is
     (Get_Integer (Self, "Day"));

   procedure Set_Day (Self : in out Date_Time_Picker; Value : Integer) is
   begin
      Set_Member (Self, "Day", Arg (Value));
   end Set_Day;

   function Day_Of_Week (Self : Date_Time_Picker) return Integer is
     (Get_Integer (Self, "DayOfWeek"));

   function Hour (Self : Date_Time_Picker) return Integer is
     (Get_Integer (Self, "Hour"));

   procedure Set_Hour (Self : in out Date_Time_Picker; Value : Integer) is
   begin
      Set_Member (Self, "Hour", Arg (Value));
   end Set_Hour;

   function Minute (Self : Date_Time_Picker) return Integer is
     (Get_Integer (Self, "Minute"));

   procedure Set_Minute (Self : in out Date_Time_Picker; Value : Integer) is
   begin
      Set_Member (Self, "Minute", Arg (Value));
   end Set_Minute;

   function Second (Self : Date_Time_Picker) return Integer is
     (Get_Integer (Self, "Second"));

   procedure Set_Second (Self : in out Date_Time_Picker; Value : Integer) is
   begin
      Set_Member (Self, "Second", Arg (Value));
   end Set_Second;

   -------------------
   -- Bitmap_Button --
   -------------------

   function Glyph (Self : Bitmap_Button) return String is
     (Get_Text (Self, "Glyph"));

   procedure Set_Glyph (Self : in out Bitmap_Button; Value : String) is
   begin
      Set_Member (Self, "Glyph", Arg (Value));
   end Set_Glyph;

   function Default (Self : Bitmap_Button) return Boolean is
     (Get_Boolean (Self, "Default"));

   procedure Set_Default (Self : in out Bitmap_Button; Value : Boolean) is
   begin
      Set_Member (Self, "Default", Arg (Value));
   end Set_Default;

   function Cancel (Self : Bitmap_Button) return Boolean is
     (Get_Boolean (Self, "Cancel"));

   procedure Set_Cancel (Self : in out Bitmap_Button; Value : Boolean) is
   begin
      Set_Member (Self, "Cancel", Arg (Value));
   end Set_Cancel;

   function Modal_Result (Self : Bitmap_Button) return Dialog_Result is
     (Dialog_Result (Get_Integer (Self, "ModalResult")));

   procedure Set_Modal_Result (Self : in out Bitmap_Button; Value : Dialog_Result) is
   begin
      Set_Member (Self, "ModalResult", Arg (Integer (Value)));
   end Set_Modal_Result;

   function Kind (Self : Bitmap_Button) return Button_Kind is
     (Button_Kind'Val (Get_Integer (Self, "Kind")));

   procedure Set_Kind (Self : in out Bitmap_Button; Value : Button_Kind) is
   begin
      Set_Member (Self, "Kind", Arg (Integer (Button_Kind'Pos (Value))));
   end Set_Kind;

   procedure Click (Self : in out Bitmap_Button) is
   begin
      Raw.ax_click (H (Self));
   end Click;

   ------------------
   -- Speed_Button --
   ------------------

   function Glyph (Self : Speed_Button) return String is
     (Get_Text (Self, "Glyph"));

   procedure Set_Glyph (Self : in out Speed_Button; Value : String) is
   begin
      Set_Member (Self, "Glyph", Arg (Value));
   end Set_Glyph;

   function Down (Self : Speed_Button) return Boolean is
     (Get_Boolean (Self, "Down"));

   procedure Set_Down (Self : in out Speed_Button; Value : Boolean) is
   begin
      Set_Member (Self, "Down", Arg (Value));
   end Set_Down;

   function Group_Index (Self : Speed_Button) return Integer is
     (Get_Integer (Self, "GroupIndex"));

   procedure Set_Group_Index (Self : in out Speed_Button; Value : Integer) is
   begin
      Set_Member (Self, "GroupIndex", Arg (Value));
   end Set_Group_Index;

   function Flat (Self : Speed_Button) return Boolean is
     (Get_Boolean (Self, "Flat"));

   procedure Set_Flat (Self : in out Speed_Button; Value : Boolean) is
   begin
      Set_Member (Self, "Flat", Arg (Value));
   end Set_Flat;

   function Allow_All_Up (Self : Speed_Button) return Boolean is
     (Get_Boolean (Self, "AllowAllUp"));

   procedure Set_Allow_All_Up (Self : in out Speed_Button; Value : Boolean) is
   begin
      Set_Member (Self, "AllowAllUp", Arg (Value));
   end Set_Allow_All_Up;

   procedure Click (Self : in out Speed_Button) is
   begin
      Raw.ax_click (H (Self));
   end Click;

   ------------------
   -- Labeled_Edit --
   ------------------

   function Edit_Label (Self : Labeled_Edit) return Part is
     (Part_Of (Self, "EditLabel"));

   function Text_Hint (Self : Labeled_Edit) return String is
     (Get_Text (Self, "TextHint"));

   procedure Set_Text_Hint (Self : in out Labeled_Edit; Value : String) is
   begin
      Set_Member (Self, "TextHint", Arg (Value));
   end Set_Text_Hint;

   function Password (Self : Labeled_Edit) return Boolean is
     (Get_Boolean (Self, "Password"));

   procedure Set_Password (Self : in out Labeled_Edit; Value : Boolean) is
   begin
      Set_Member (Self, "Password", Arg (Value));
   end Set_Password;

   function Read_Only (Self : Labeled_Edit) return Boolean is
     (Get_Boolean (Self, "ReadOnly"));

   procedure Set_Read_Only (Self : in out Labeled_Edit; Value : Boolean) is
   begin
      Set_Member (Self, "ReadOnly", Arg (Value));
   end Set_Read_Only;

   -----------------
   -- Static_Text --
   -----------------

   function Alignment (Self : Static_Text) return Text_Alignment is
     (Text_Alignment'Val (Get_Integer (Self, "Alignment")));

   procedure Set_Alignment (Self : in out Static_Text; Value : Text_Alignment) is
   begin
      Set_Member (Self, "Alignment", Arg (Integer (Text_Alignment'Pos (Value))));
   end Set_Alignment;

   ----------------
   -- Status_Bar --
   ----------------

   function Simple_Text (Self : Status_Bar) return String is
     (Get_Text (Self, "SimpleText"));

   procedure Set_Simple_Text (Self : in out Status_Bar; Value : String) is
   begin
      Set_Member (Self, "SimpleText", Arg (Value));
   end Set_Simple_Text;

   function Simple_Panel (Self : Status_Bar) return Boolean is
     (Get_Boolean (Self, "SimplePanel"));

   procedure Set_Simple_Panel (Self : in out Status_Bar; Value : Boolean) is
   begin
      Set_Member (Self, "SimplePanel", Arg (Value));
   end Set_Simple_Panel;

   procedure Add_Panel (Self : in out Status_Bar; Width : Integer) is
   begin
      if Raw.ax_panels_add (H (Self), int (Width)) < 0 then
         raise AESXCL_Error with "Add_Panel: not added";
      end if;
   end Add_Panel;

   function Panel_Count (Self : Status_Bar) return Integer is
     (Integer (Raw.ax_panels_count (H (Self))));

   function Panel_Text (Self : Status_Bar; Index : Integer) return String is
     (Text_Of (Raw.ax_panel_text (H (Self), int (Index))));

   procedure Set_Panel_Text (Self : in out Status_Bar; Index : Integer; Value : String) is
   begin
      Raw.ax_set_panel_text (H (Self), int (Index), To_C (Value));
   end Set_Panel_Text;

   procedure Set_Panel_Width (Self : in out Status_Bar; Index, Value : Integer) is
   begin
      Raw.ax_set_panel_width (H (Self), int (Index), int (Value));
   end Set_Panel_Width;

   ------------
   -- Layout --
   ------------

   ----------------
   -- Scroll_Bar --
   ----------------

   function Position (Self : Scroll_Bar) return Integer is
     (Integer (Raw.ax_position (H (Self))));

   procedure Set_Position (Self : in out Scroll_Bar; Value : Integer) is
   begin
      Raw.ax_set_position (H (Self), int (Value));
   end Set_Position;

   function Min (Self : Scroll_Bar) return Integer is
     (Integer (Raw.ax_min (H (Self))));

   procedure Set_Min (Self : in out Scroll_Bar; Value : Integer) is
   begin
      Raw.ax_set_min (H (Self), int (Value));
   end Set_Min;

   function Max (Self : Scroll_Bar) return Integer is
     (Integer (Raw.ax_max (H (Self))));

   procedure Set_Max (Self : in out Scroll_Bar; Value : Integer) is
   begin
      Raw.ax_set_max (H (Self), int (Value));
   end Set_Max;

   procedure Set_Vertical (Self : in out Scroll_Bar; Value : Boolean) is
   begin
      Raw.ax_set_sb_kind (H (Self), Boolean'Pos (Value));
   end Set_Vertical;

   procedure Set_Page_Size (Self : in out Scroll_Bar; Value : Integer) is
   begin
      Raw.ax_set_page_size (H (Self), int (Value));
   end Set_Page_Size;

   procedure Set_Small_Change (Self : in out Scroll_Bar; Value : Integer) is
   begin
      Raw.ax_set_small_change (H (Self), int (Value));
   end Set_Small_Change;

   procedure Set_Large_Change (Self : in out Scroll_Bar; Value : Integer) is
   begin
      Raw.ax_set_large_change (H (Self), int (Value));
   end Set_Large_Change;

   procedure On_Scroll (Self : in out Scroll_Bar; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Scroll_Event, Handler);
   end On_Scroll;

   -----------------
   -- Tool_Button --
   -----------------

   function Down (Self : Tool_Button) return Boolean is
     (Raw.ax_down (H (Self)) /= 0);

   procedure Set_Down (Self : in out Tool_Button; Value : Boolean) is
   begin
      Raw.ax_set_down (H (Self), Boolean'Pos (Value));
   end Set_Down;

   procedure Set_Image_Index (Self : in out Tool_Button; Value : Integer) is
   begin
      Raw.ax_set_image_index (H (Self), int (Value));
   end Set_Image_Index;

   procedure Set_Grouped (Self : in out Tool_Button; Value : Boolean) is
   begin
      Raw.ax_set_grouped (H (Self), Boolean'Pos (Value));
   end Set_Grouped;

   procedure Click (Self : in out Tool_Button) is
   begin
      Raw.ax_click (H (Self));
   end Click;

   ------------
   -- Action --
   ------------

   function Caption (Self : Action) return String is
     (Text_Of (Raw.ax_caption (H (Self))));

   procedure Set_Caption (Self : in out Action; Value : String) is
   begin
      Raw.ax_set_caption (H (Self), To_C (Value));
   end Set_Caption;

   function Enabled (Self : Action) return Boolean is
     (Raw.ax_enabled (H (Self)) /= 0);

   procedure Set_Enabled (Self : in out Action; Value : Boolean) is
   begin
      Raw.ax_set_enabled (H (Self), Boolean'Pos (Value));
   end Set_Enabled;

   function Checked (Self : Action) return Boolean is
     (Raw.ax_checked (H (Self)) /= 0);

   procedure Set_Checked (Self : in out Action; Value : Boolean) is
   begin
      Raw.ax_set_checked (H (Self), Boolean'Pos (Value));
   end Set_Checked;

   procedure Execute (Self : in out Action) is
   begin
      Raw.ax_execute_action (H (Self));
   end Execute;

   procedure Set_Short_Cut (Self : in out Action; Value : String) is
   begin
      Raw.ax_set_short_cut (H (Self), To_C (Value));
   end Set_Short_Cut;

   procedure Set_Image_Index (Self : in out Action; Value : Integer) is
   begin
      Raw.ax_set_image_index (H (Self), int (Value));
   end Set_Image_Index;

   procedure On_Execute (Self : in out Action; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Execute_Event, Handler);
   end On_Execute;

   procedure On_Update (Self : in out Action; Handler : Notify_Handler) is
   begin
      Set_Handler (Self, Update_Event, Handler);
   end On_Update;

   procedure Set_Action (Self : in out Component'Class; Value : in out Action'Class) is
   begin
      Raw.ax_set_action (H (Self), H (Value));
   end Set_Action;

   ------------------
   -- For forms read --
   ------------------

   function New_Image_List return Component_Access is (new Image_List);
   function New_Tab_Sheet return Component_Access is (new Tab_Sheet);
   function New_Label return Component_Access is (new Label);
   function New_Button return Component_Access is (new Button);
   function New_Check_Box return Component_Access is (new Check_Box);
   function New_Check_Box_3 return Component_Access is (new Check_Box_3);
   function New_Radio_Button return Component_Access is (new Radio_Button);
   function New_Edit return Component_Access is (new Edit);
   function New_Mask_Edit return Component_Access is (new Mask_Edit);
   function New_Combo_Box return Component_Access is (new Combo_Box);
   function New_Drop_Down_List return Component_Access is (new Drop_Down_List);
   function New_List_Box return Component_Access is (new List_Box);
   function New_Check_List_Box return Component_Access is (new Check_List_Box);
   function New_Drive_Combo_Box return Component_Access is (new Drive_Combo_Box);
   function New_Directory_List_Box return Component_Access is (new Directory_List_Box);
   function New_File_List_Box return Component_Access is (new File_List_Box);
   function New_Track_Bar return Component_Access is (new Track_Bar);
   function New_Up_Down return Component_Access is (new Up_Down);
   function New_Rich_Edit return Component_Access is (new Rich_Edit);
   function New_Memo return Component_Access is (new Memo);
   function New_Progress_Bar return Component_Access is (new Progress_Bar);
   function New_Image return Component_Access is (new Image);
   function New_Picture_Box return Component_Access is (new Picture_Box);
   function New_Shape_Control return Component_Access is (new Shape_Control);
   function New_List_View return Component_Access is (new List_View);
   function New_Web_Browser return Component_Access is (new Web_Browser);
   function New_Paint_Box return Component_Access is (new Paint_Box);
   function New_Horizontal_Line return Component_Access is (new Horizontal_Line);
   function New_Vertical_Line return Component_Access is (new Vertical_Line);
   function New_Timer return Component_Access is (new Timer);
   function New_Action_List return Component_Access is (new Action_List);
   function New_Panel return Component_Access is (new Panel);
   function New_Group_Box return Component_Access is (new Group_Box);
   function New_Scroll_Box return Component_Access is (new Scroll_Box);
   function New_Tool_Bar return Component_Access is (new Tool_Bar);
   function New_Radio_Group return Component_Access is (new Radio_Group);
   function New_Tab_Control return Component_Access is (new Tab_Control);
   function New_Page_Control return Component_Access is (new Page_Control);
   function New_Splitter return Component_Access is (new Splitter);
   function New_Bevel return Component_Access is (new Bevel);
   function New_Header_Control return Component_Access is (new Header_Control);
   function New_String_Grid return Component_Access is (new String_Grid);
   function New_Draw_Grid return Component_Access is (new Draw_Grid);
   function New_Tree_View return Component_Access is (new Tree_View);
   function New_Value_List_Editor return Component_Access is (new Value_List_Editor);
   function New_Month_Calendar return Component_Access is (new Month_Calendar);
   function New_Color_Box return Component_Access is (new Color_Box);
   function New_Date_Time_Picker return Component_Access is (new Date_Time_Picker);
   function New_Bitmap_Button return Component_Access is (new Bitmap_Button);
   function New_Speed_Button return Component_Access is (new Speed_Button);
   function New_Labeled_Edit return Component_Access is (new Labeled_Edit);
   function New_Static_Text return Component_Access is (new Static_Text);
   function New_Status_Bar return Component_Access is (new Status_Bar);
   function New_Layout return Component_Access is (new Layout);
   function New_Scroll_Bar return Component_Access is (new Scroll_Bar);
   function New_Tool_Button return Component_Access is (new Tool_Button);
   function New_Action return Component_Access is (new Action);

begin
   Register ("TImageList", New_Image_List'Access);
   Register ("TTabSheet", New_Tab_Sheet'Access);
   Register ("TLabel", New_Label'Access);
   Register ("TButton", New_Button'Access);
   Register ("TCheckBox", New_Check_Box'Access);
   Register ("TCheckBox3", New_Check_Box_3'Access);
   Register ("TRadioButton", New_Radio_Button'Access);
   Register ("TEdit", New_Edit'Access);
   Register ("TMaskEdit", New_Mask_Edit'Access);
   Register ("TComboBox", New_Combo_Box'Access);
   Register ("TDropDownList", New_Drop_Down_List'Access);
   Register ("TListBox", New_List_Box'Access);
   Register ("TCheckListBox", New_Check_List_Box'Access);
   Register ("TDriveComboBox", New_Drive_Combo_Box'Access);
   Register ("TDirectoryListBox", New_Directory_List_Box'Access);
   Register ("TFileListBox", New_File_List_Box'Access);
   Register ("TTrackBar", New_Track_Bar'Access);
   Register ("TUpDown", New_Up_Down'Access);
   Register ("TRichEdit", New_Rich_Edit'Access);
   Register ("TMemo", New_Memo'Access);
   Register ("TProgressBar", New_Progress_Bar'Access);
   Register ("TImage", New_Image'Access);
   Register ("TPictureBox", New_Picture_Box'Access);
   Register ("TShape", New_Shape_Control'Access);
   Register ("TListView", New_List_View'Access);
   Register ("TWebBrowser", New_Web_Browser'Access);
   Register ("TPaintBox", New_Paint_Box'Access);
   Register ("THLine", New_Horizontal_Line'Access);
   Register ("TVLine", New_Vertical_Line'Access);
   Register ("TTimer", New_Timer'Access);
   Register ("TActionList", New_Action_List'Access);
   Register ("TPanel", New_Panel'Access);
   Register ("TGroupBox", New_Group_Box'Access);
   Register ("TScrollBox", New_Scroll_Box'Access);
   Register ("TToolBar", New_Tool_Bar'Access);
   Register ("TRadioGroup", New_Radio_Group'Access);
   Register ("TTabControl", New_Tab_Control'Access);
   Register ("TPageControl", New_Page_Control'Access);
   Register ("TSplitter", New_Splitter'Access);
   Register ("TBevel", New_Bevel'Access);
   Register ("THeaderControl", New_Header_Control'Access);
   Register ("TStringGrid", New_String_Grid'Access);
   Register ("TDrawGrid", New_Draw_Grid'Access);
   Register ("TTreeView", New_Tree_View'Access);
   Register ("TValueListEditor", New_Value_List_Editor'Access);
   Register ("TMonthCalendar", New_Month_Calendar'Access);
   Register ("TColorBox", New_Color_Box'Access);
   Register ("TDateTimePicker", New_Date_Time_Picker'Access);
   Register ("TBitBtn", New_Bitmap_Button'Access);
   Register ("TSpeedButton", New_Speed_Button'Access);
   Register ("TLabeledEdit", New_Labeled_Edit'Access);
   Register ("TStaticText", New_Static_Text'Access);
   Register ("TStatusBar", New_Status_Bar'Access);
   Register ("TLayout", New_Layout'Access);
   Register ("TScrollBar", New_Scroll_Bar'Access);
   Register ("TToolButton", New_Tool_Button'Access);
   Register ("TAction", New_Action'Access);
end AESXCL.Controls;
