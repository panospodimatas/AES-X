--  Written by tools/make-controls.py from AESXCL's component table; not to be edited.
--  SPDX-License-Identifier: GPL-2.0-or-later

package AESXCL.Controls is

   type Shape_Kind is (Rectangle_Shape, Square, Ellipse, Circle, Round_Rectangle, Round_Square);
   type Bevel_Shape is (Box, Frame, Top_Line, Bottom_Line, Left_Line, Right_Line, Spacer);
   type Bevel_Style is (Lowered, Raised);
   type Week_Day is (Monday, Tuesday, Wednesday, Thursday, Friday, Saturday, Sunday);
   type Picker_Kind is (Date_Picker, Time_Picker);
   type Check_State is (Unchecked, Checked, Grayed);
   type Scroll_Bars_Shown is (No_Bars, Horizontal, Vertical, Both);
   type Combo_Style is (Drop_Down, Simple, Drop_Down_List_Only);
   type Bevel_Cut is (No_Bevel, Lowered, Raised, Space);
   type Button_Kind is (Custom, OK, Cancel, Help, Yes, No, Close, Abort_It, Retry, Ignore, All_Items);

   --  Image list: Pictures by index
   type Image_List is new Component with private;
   overriding function Class_Name (Self : Image_List) return String is ("TImageList");
   function Images (Self : Image_List) return Item_List;
   function Count (Self : Image_List) return Integer;
   function File_Name_At (Self : Image_List; Index : Integer) return String;
   function Add (Self : in out Image_List; Name : String) return Integer;
   procedure Delete (Self : in out Image_List; Index : Integer);
   procedure Clear (Self : in out Image_List);
   procedure Set_Image_Size (Self : in out Image_List; Width, Height : Integer);

   --  Tab sheet: a page control's page
   type Tab_Sheet is new Window_Control with private;
   overriding function Class_Name (Self : Tab_Sheet) return String is ("TTabSheet");

   --  Label: Text the user does not edit
   type Label is new Control with private;
   overriding function Class_Name (Self : Label) return String is ("TLabel");
   function Alignment (Self : Label) return Text_Alignment;
   procedure Set_Alignment (Self : in out Label; Value : Text_Alignment);
   function Word_Wrap (Self : Label) return Boolean;
   procedure Set_Word_Wrap (Self : in out Label; Value : Boolean);
   procedure Set_Auto_Size (Self : in out Label; Value : Boolean);
   procedure Set_Focus_Control (Self : in out Label; Value : in out Window_Control'Class);

   --  Button: A push button
   type Button is new Window_Control with private;
   overriding function Class_Name (Self : Button) return String is ("TButton");
   function Default (Self : Button) return Boolean;
   procedure Set_Default (Self : in out Button; Value : Boolean);
   function Cancel (Self : Button) return Boolean;
   procedure Set_Cancel (Self : in out Button; Value : Boolean);
   function Modal_Result (Self : Button) return Dialog_Result;
   procedure Set_Modal_Result (Self : in out Button; Value : Dialog_Result);
   procedure Click (Self : in out Button);

   --  Check box: On or off
   type Check_Box is new Window_Control with private;
   overriding function Class_Name (Self : Check_Box) return String is ("TCheckBox");
   function Checked (Self : Check_Box) return Boolean;
   procedure Set_Checked (Self : in out Check_Box; Value : Boolean);
   function State (Self : Check_Box) return Check_State;
   procedure Set_State (Self : in out Check_Box; Value : Check_State);
   function Allow_Grayed (Self : Check_Box) return Boolean;
   procedure Set_Allow_Grayed (Self : in out Check_Box; Value : Boolean);

   --  Three-state check box: On, off or mixed (Delphi's TCheckBox with AllowGrayed)
   type Check_Box_3 is new Window_Control with private;
   overriding function Class_Name (Self : Check_Box_3) return String is ("TCheckBox3");
   function Checked (Self : Check_Box_3) return Boolean;
   procedure Set_Checked (Self : in out Check_Box_3; Value : Boolean);

   --  Radio button: One of a group: the radio buttons of one layout
   type Radio_Button is new Window_Control with private;
   overriding function Class_Name (Self : Radio_Button) return String is ("TRadioButton");
   function Checked (Self : Radio_Button) return Boolean;
   procedure Set_Checked (Self : in out Radio_Button; Value : Boolean);

   --  Edit: A line of text the user edits (or several, multiline)
   type Edit is new Window_Control with private;
   overriding function Class_Name (Self : Edit) return String is ("TEdit");
   function Alignment (Self : Edit) return Text_Alignment;
   procedure Set_Alignment (Self : in out Edit; Value : Text_Alignment);
   function Text_Hint (Self : Edit) return String;
   procedure Set_Text_Hint (Self : in out Edit; Value : String);
   function Password (Self : Edit) return Boolean;
   procedure Set_Password (Self : in out Edit; Value : Boolean);
   function Multi_Line (Self : Edit) return Boolean;
   procedure Set_Multi_Line (Self : in out Edit; Value : Boolean);
   function Read_Only (Self : Edit) return Boolean;
   procedure Set_Read_Only (Self : in out Edit; Value : Boolean);
   function Max_Length (Self : Edit) return Integer;
   procedure Set_Max_Length (Self : in out Edit; Value : Integer);
   function Password_Char (Self : Edit) return String;
   procedure Set_Password_Char (Self : in out Edit; Value : String);
   function Sel_Start (Self : Edit) return Integer;
   procedure Set_Sel_Start (Self : in out Edit; Value : Integer);
   function Sel_Length (Self : Edit) return Integer;
   procedure Set_Sel_Length (Self : in out Edit; Value : Integer);
   function Sel_Text (Self : Edit) return String;
   procedure Set_Sel_Text (Self : in out Edit; Value : String);
   procedure Select_All (Self : in out Edit);
   procedure Clear (Self : in out Edit);
   procedure Copy_To_Clipboard (Self : in out Edit);
   procedure Cut_To_Clipboard (Self : in out Edit);
   procedure Paste_From_Clipboard (Self : in out Edit);

   --  Mask edit: An edit that takes only what its mask lets in (EditMask: 0 digit, L letter, A either, C
   --  any; lower case: may be left out)
   type Mask_Edit is new Window_Control with private;
   overriding function Class_Name (Self : Mask_Edit) return String is ("TMaskEdit");
   function Alignment (Self : Mask_Edit) return Text_Alignment;
   procedure Set_Alignment (Self : in out Mask_Edit; Value : Text_Alignment);
   function Read_Only (Self : Mask_Edit) return Boolean;
   procedure Set_Read_Only (Self : in out Mask_Edit; Value : Boolean);
   function Edit_Mask (Self : Mask_Edit) return String;
   procedure Set_Edit_Mask (Self : in out Mask_Edit; Value : String);
   function Clip_Text (Self : Mask_Edit) return String;
   function Is_Complete (Self : Mask_Edit) return Boolean;

   --  Combo box: An edit with a list to choose from
   type Combo_Box is new Window_Control with private;
   overriding function Class_Name (Self : Combo_Box) return String is ("TComboBox");
   function Items (Self : Combo_Box) return Item_List;
   function Alignment (Self : Combo_Box) return Text_Alignment;
   procedure Set_Alignment (Self : in out Combo_Box; Value : Text_Alignment);
   function Text_Hint (Self : Combo_Box) return String;
   procedure Set_Text_Hint (Self : in out Combo_Box; Value : String);
   function Item_Index (Self : Combo_Box) return Integer;
   procedure Set_Item_Index (Self : in out Combo_Box; Value : Integer);
   procedure Clear (Self : in out Combo_Box);
   function Style (Self : Combo_Box) return Combo_Style;
   procedure Set_Style (Self : in out Combo_Box; Value : Combo_Style);
   function Drop_Down_Count (Self : Combo_Box) return Integer;
   procedure Set_Drop_Down_Count (Self : in out Combo_Box; Value : Integer);
   function Sorted (Self : Combo_Box) return Boolean;
   procedure Set_Sorted (Self : in out Combo_Box; Value : Boolean);
   procedure Set_Dropped_Down (Self : in out Combo_Box; Value : Boolean);
   procedure On_Select (Self : in out Combo_Box; Handler : Notify_Handler);
   procedure On_Drop_Down (Self : in out Combo_Box; Handler : Notify_Handler);
   procedure On_Close_Up (Self : in out Combo_Box; Handler : Notify_Handler);

   --  Pop-up list: A list that drops down, one element chosen (Delphi's TComboBox with csDropDownList)
   type Drop_Down_List is new Window_Control with private;
   overriding function Class_Name (Self : Drop_Down_List) return String is ("TDropDownList");
   function Items (Self : Drop_Down_List) return Item_List;
   function Item_Index (Self : Drop_Down_List) return Integer;
   procedure Set_Item_Index (Self : in out Drop_Down_List; Value : Integer);
   procedure Clear (Self : in out Drop_Down_List);
   procedure On_Select (Self : in out Drop_Down_List; Handler : Notify_Handler);
   procedure On_Drop_Down (Self : in out Drop_Down_List; Handler : Notify_Handler);
   procedure On_Close_Up (Self : in out Drop_Down_List; Handler : Notify_Handler);

   --  List box: A list of elements
   type List_Box is new Window_Control with private;
   overriding function Class_Name (Self : List_Box) return String is ("TListBox");
   function Items (Self : List_Box) return Item_List;
   function Item_Index (Self : List_Box) return Integer;
   procedure Set_Item_Index (Self : in out List_Box; Value : Integer);
   function Check_Boxes (Self : List_Box) return Boolean;
   procedure Set_Check_Boxes (Self : in out List_Box; Value : Boolean);
   function Multi_Select (Self : List_Box) return Boolean;
   procedure Set_Multi_Select (Self : in out List_Box; Value : Boolean);
   procedure Clear (Self : in out List_Box);
   function Sorted (Self : List_Box) return Boolean;
   procedure Set_Sorted (Self : in out List_Box; Value : Boolean);
   function Item_Height (Self : List_Box) return Integer;
   procedure Set_Item_Height (Self : in out List_Box; Value : Integer);
   function Selected (Self : List_Box; Index : Integer) return Boolean;
   procedure Set_Selected (Self : in out List_Box; Index : Integer; Value : Boolean);
   function Sel_Count (Self : List_Box) return Integer;
   function Top_Index (Self : List_Box) return Integer;
   procedure Set_Top_Index (Self : in out List_Box; Value : Integer);
   function Item_At (Self : List_Box; X, Y : Integer) return Integer;
   procedure Set_Item_Color (Self : in out List_Box; Index : Integer; Value : Color);

   --  Check list box: A list of elements, each with a check box
   type Check_List_Box is new Window_Control with private;
   overriding function Class_Name (Self : Check_List_Box) return String is ("TCheckListBox");
   function Items (Self : Check_List_Box) return Item_List;
   function Item_Index (Self : Check_List_Box) return Integer;
   procedure Set_Item_Index (Self : in out Check_List_Box; Value : Integer);
   function Multi_Select (Self : Check_List_Box) return Boolean;
   procedure Set_Multi_Select (Self : in out Check_List_Box; Value : Boolean);
   procedure Clear (Self : in out Check_List_Box);
   function Checked (Self : Check_List_Box; Index : Integer) return Boolean;
   procedure Set_Checked (Self : in out Check_List_Box; Index : Integer; Value : Boolean);
   procedure On_Click_Check (Self : in out Check_List_Box; Handler : Notify_Handler);

   --  Drive list: The drives, to choose one
   type Drive_Combo_Box is new Window_Control with private;
   overriding function Class_Name (Self : Drive_Combo_Box) return String is ("TDriveComboBox");
   function Drive (Self : Drive_Combo_Box) return String;
   procedure Set_Drive (Self : in out Drive_Combo_Box; Value : String);
   function Item_Index (Self : Drive_Combo_Box) return Integer;
   procedure Set_Item_Index (Self : in out Drive_Combo_Box; Value : Integer);
   procedure Refresh (Self : in out Drive_Combo_Box);

   --  Folder list: The folders down to one, and its folders
   type Directory_List_Box is new Window_Control with private;
   overriding function Class_Name (Self : Directory_List_Box) return String is ("TDirectoryListBox");
   function Directory (Self : Directory_List_Box) return String;
   procedure Set_Directory (Self : in out Directory_List_Box; Value : String);
   function Item_Index (Self : Directory_List_Box) return Integer;
   procedure Set_Item_Index (Self : in out Directory_List_Box; Value : Integer);
   procedure Refresh (Self : in out Directory_List_Box);

   --  File list: A folder's files
   type File_List_Box is new Window_Control with private;
   overriding function Class_Name (Self : File_List_Box) return String is ("TFileListBox");
   function Mask (Self : File_List_Box) return String;
   procedure Set_Mask (Self : in out File_List_Box; Value : String);
   function Multi_Select (Self : File_List_Box) return Boolean;
   procedure Set_Multi_Select (Self : in out File_List_Box; Value : Boolean);
   function Directory (Self : File_List_Box) return String;
   procedure Set_Directory (Self : in out File_List_Box; Value : String);
   function File_Name (Self : File_List_Box) return String;
   procedure Set_File_Name (Self : in out File_List_Box; Value : String);
   function Item_Index (Self : File_List_Box) return Integer;
   procedure Set_Item_Index (Self : in out File_List_Box; Value : Integer);
   procedure Refresh (Self : in out File_List_Box);

   --  Slider: A value the user drags
   type Track_Bar is new Window_Control with private;
   overriding function Class_Name (Self : Track_Bar) return String is ("TTrackBar");
   function Position (Self : Track_Bar) return Integer;
   procedure Set_Position (Self : in out Track_Bar; Value : Integer);
   function Steps (Self : Track_Bar) return Integer;
   procedure Set_Steps (Self : in out Track_Bar; Value : Integer);
   function Vertical (Self : Track_Bar) return Boolean;
   procedure Set_Vertical (Self : in out Track_Bar; Value : Boolean);
   function Min (Self : Track_Bar) return Integer;
   procedure Set_Min (Self : in out Track_Bar; Value : Integer);
   function Max (Self : Track_Bar) return Integer;
   procedure Set_Max (Self : in out Track_Bar; Value : Integer);
   function Frequency (Self : Track_Bar) return Integer;
   procedure Set_Frequency (Self : in out Track_Bar; Value : Integer);

   --  Up-down: Two arrows, up and down
   type Up_Down is new Window_Control with private;
   overriding function Class_Name (Self : Up_Down) return String is ("TUpDown");
   function Min (Self : Up_Down) return Integer;
   procedure Set_Min (Self : in out Up_Down; Value : Integer);
   function Max (Self : Up_Down) return Integer;
   procedure Set_Max (Self : in out Up_Down; Value : Integer);
   function Position (Self : Up_Down) return Integer;
   procedure Set_Position (Self : in out Up_Down; Value : Integer);
   function Increment (Self : Up_Down) return Integer;
   procedure Set_Increment (Self : in out Up_Down; Value : Integer);
   function Wrap (Self : Up_Down) return Boolean;
   procedure Set_Wrap (Self : in out Up_Down; Value : Boolean);
   procedure Set_Associate (Self : in out Up_Down; Value : in out Window_Control'Class);

   --  Rich edit: Text of many lines in fonts, sizes and colours
   type Rich_Edit is new Window_Control with private;
   overriding function Class_Name (Self : Rich_Edit) return String is ("TRichEdit");
   function Read_Only (Self : Rich_Edit) return Boolean;
   procedure Set_Read_Only (Self : in out Rich_Edit; Value : Boolean);
   function Word_Wrap (Self : Rich_Edit) return Boolean;
   procedure Set_Word_Wrap (Self : in out Rich_Edit; Value : Boolean);
   function Sel_Attributes (Self : Rich_Edit) return Part;
   procedure Set_Sel_Text (Self : in out Rich_Edit; Value : String);
   procedure Append (Self : in out Rich_Edit; Text : String);
   procedure Select_Range (Self : in out Rich_Edit; Start : Integer; Length : Integer);
   procedure Apply_To_Selection (Self : in out Rich_Edit);
   procedure Clear (Self : in out Rich_Edit);
   function Lines (Self : Rich_Edit) return Item_List;

   --  Text view: Text of many lines
   type Memo is new Window_Control with private;
   overriding function Class_Name (Self : Memo) return String is ("TMemo");
   function Read_Only (Self : Memo) return Boolean;
   procedure Set_Read_Only (Self : in out Memo; Value : Boolean);
   function Word_Wrap (Self : Memo) return Boolean;
   procedure Set_Word_Wrap (Self : in out Memo; Value : Boolean);
   function Lines (Self : Memo) return Item_List;
   function Scroll_Bars (Self : Memo) return Scroll_Bars_Shown;
   procedure Set_Scroll_Bars (Self : in out Memo; Value : Scroll_Bars_Shown);
   function Sel_Start (Self : Memo) return Integer;
   procedure Set_Sel_Start (Self : in out Memo; Value : Integer);
   function Sel_Length (Self : Memo) return Integer;
   procedure Set_Sel_Length (Self : in out Memo; Value : Integer);
   procedure Select_All (Self : in out Memo);
   procedure Clear (Self : in out Memo);
   procedure Copy_To_Clipboard (Self : in out Memo);
   procedure Cut_To_Clipboard (Self : in out Memo);
   procedure Paste_From_Clipboard (Self : in out Memo);
   procedure Append (Self : in out Memo; Value : String);
   procedure Set_Want_Tabs (Self : in out Memo; Value : Boolean);
   procedure Set_Want_Returns (Self : in out Memo; Value : Boolean);
   function Sel_Text (Self : Memo) return String;
   procedure Set_Sel_Text (Self : in out Memo; Value : String);

   --  Progress bar: How far something has got
   type Progress_Bar is new Window_Control with private;
   overriding function Class_Name (Self : Progress_Bar) return String is ("TProgressBar");
   function Position (Self : Progress_Bar) return Integer;
   procedure Set_Position (Self : in out Progress_Bar; Value : Integer);
   function Min (Self : Progress_Bar) return Integer;
   procedure Set_Min (Self : in out Progress_Bar; Value : Integer);
   function Max (Self : Progress_Bar) return Integer;
   procedure Set_Max (Self : in out Progress_Bar; Value : Integer);
   procedure Set_Step (Self : in out Progress_Bar; Value : Integer);
   procedure Step_It (Self : in out Progress_Bar);

   --  Image: A picture
   type Image is new Control with private;
   overriding function Class_Name (Self : Image) return String is ("TImage");
   function Picture (Self : Image) return String;
   procedure Set_Picture (Self : in out Image; Value : String);
   function Stretch (Self : Image) return Boolean;
   procedure Set_Stretch (Self : in out Image; Value : Boolean);
   procedure Set_Proportional (Self : in out Image; Value : Boolean);
   procedure Set_Center (Self : in out Image; Value : Boolean);

   --  Picture box: A picture, a colour, and what the program draws
   type Picture_Box is new Control with private;
   overriding function Class_Name (Self : Picture_Box) return String is ("TPictureBox");
   function Picture (Self : Picture_Box) return String;
   procedure Set_Picture (Self : in out Picture_Box; Value : String);
   procedure Refresh (Self : in out Picture_Box);

   --  Shape: A rectangle, a square, an oval or a circle
   type Shape_Control is new Control with private;
   overriding function Class_Name (Self : Shape_Control) return String is ("TShape");
   function Shape (Self : Shape_Control) return Shape_Kind;
   procedure Set_Shape (Self : in out Shape_Control; Value : Shape_Kind);
   function Pen (Self : Shape_Control) return Part;
   function Brush (Self : Shape_Control) return Part;

   --  Table view: Rows and columns
   type List_View is new Window_Control with private;
   overriding function Class_Name (Self : List_View) return String is ("TListView");
   function Columns (Self : List_View) return Item_List;
   function Multi_Select (Self : List_View) return Boolean;
   procedure Set_Multi_Select (Self : in out List_View; Value : Boolean);
   function Row_Select (Self : List_View) return Boolean;
   procedure Set_Row_Select (Self : in out List_View; Value : Boolean);
   function Grid_Lines (Self : List_View) return Boolean;
   procedure Set_Grid_Lines (Self : in out List_View; Value : Boolean);
   function View_Style (Self : List_View) return Integer;
   procedure Set_View_Style (Self : in out List_View; Value : Integer);
   function Item_Index (Self : List_View) return Integer;
   procedure Set_Item_Index (Self : in out List_View; Value : Integer);
   function Selected (Self : List_View; Index : Integer) return Boolean;
   procedure Set_Selected (Self : in out List_View; Index : Integer; Value : Boolean);
   procedure Add_Column (Self : in out List_View; Caption : String; Width : Integer);
   procedure Set_Column_Alignment (Self : in out List_View; Index : Integer; Value : Text_Alignment);
   function Clicked_Column (Self : List_View) return Integer;
   function Sub_Item (Self : List_View; Index, Sub : Integer) return String;
   procedure Set_Sub_Item (Self : in out List_View; Index, Sub : Integer; Value : String);
   procedure Set_Check_Boxes (Self : in out List_View; Value : Boolean);
   function Checked (Self : List_View; Index : Integer) return Boolean;
   procedure Set_Checked (Self : in out List_View; Index : Integer; Value : Boolean);
   procedure Set_Images (Self : in out List_View; Value : in out Image_List'Class);
   procedure Set_Item_Image (Self : in out List_View; Index, Image : Integer);
   function Items (Self : List_View) return Item_List;
   procedure On_Select (Self : in out List_View; Handler : Notify_Handler);
   procedure On_Column_Click (Self : in out List_View; Handler : Notify_Handler);
   procedure On_Section_Resize (Self : in out List_View; Handler : Notify_Handler);

   --  Web view: A web page
   type Web_Browser is new Window_Control with private;
   overriding function Class_Name (Self : Web_Browser) return String is ("TWebBrowser");
   function URL (Self : Web_Browser) return String;
   procedure Set_URL (Self : in out Web_Browser; Value : String);
   procedure Navigate (Self : in out Web_Browser; URL : String);

   --  View: A surface the program draws (its OnDraw)
   type Paint_Box is new Control with private;
   overriding function Class_Name (Self : Paint_Box) return String is ("TPaintBox");
   function Scrollbars (Self : Paint_Box) return Boolean;
   procedure Set_Scrollbars (Self : in out Paint_Box; Value : Boolean);

   --  Horizontal line: A horizontal line
   type Horizontal_Line is new Control with private;
   overriding function Class_Name (Self : Horizontal_Line) return String is ("THLine");
   function Length (Self : Horizontal_Line) return Integer;
   procedure Set_Length (Self : in out Horizontal_Line; Value : Integer);

   --  Vertical line: A vertical line
   type Vertical_Line is new Control with private;
   overriding function Class_Name (Self : Vertical_Line) return String is ("TVLine");
   function Length (Self : Vertical_Line) return Integer;
   procedure Set_Length (Self : in out Vertical_Line; Value : Integer);

   --  Timer: Calls its OnTimer every Interval milliseconds
   type Timer is new Component with private;
   overriding function Class_Name (Self : Timer) return String is ("TTimer");
   function Interval (Self : Timer) return Integer;
   procedure Set_Interval (Self : in out Timer; Value : Integer);
   function Enabled (Self : Timer) return Boolean;
   procedure Set_Enabled (Self : in out Timer; Value : Boolean);
   procedure On_Timer (Self : in out Timer; Handler : Notify_Handler);

   --  Action list: Named actions, each enabled or not; OnExecute runs them
   type Action_List is new Component with private;
   overriding function Class_Name (Self : Action_List) return String is ("TActionList");
   function Actions (Self : Action_List) return Item_List;
   function Count (Self : Action_List) return Integer;
   function Action_Name_At (Self : Action_List; Index : Integer) return String;
   function Action_Name (Self : Action_List) return String;
   function Execute (Self : in out Action_List; Action : String) return Boolean;
   procedure Set_Enabled (Self : in out Action_List; Action : String; Value : Boolean);
   function Is_Enabled (Self : in out Action_List; Action : String) return Boolean;
   procedure Add (Self : in out Action_List; Name : String);
   procedure On_Execute (Self : in out Action_List; Handler : Notify_Handler);

   --  Panel: A framed area with its own layout
   type Panel is new Window_Control with private;
   overriding function Class_Name (Self : Panel) return String is ("TPanel");
   function Bevel_Outer (Self : Panel) return Bevel_Cut;
   procedure Set_Bevel_Outer (Self : in out Panel; Value : Bevel_Cut);

   --  Group box: A titled frame around its own layout (VB6's Frame)
   type Group_Box is new Window_Control with private;
   overriding function Class_Name (Self : Group_Box) return String is ("TGroupBox");

   --  Scroll box: Its own layout, larger than its place, scrolled
   type Scroll_Box is new Window_Control with private;
   overriding function Class_Name (Self : Scroll_Box) return String is ("TScrollBox");

   --  Tool bar: A row of tool buttons (speed buttons) in its own layout
   type Tool_Bar is new Window_Control with private;
   overriding function Class_Name (Self : Tool_Bar) return String is ("TToolBar");
   function Show_Captions (Self : Tool_Bar) return Boolean;
   procedure Set_Show_Captions (Self : in out Tool_Bar; Value : Boolean);
   procedure Set_Images (Self : in out Tool_Bar; Value : in out Image_List'Class);
   procedure Set_Button_Size (Self : in out Tool_Bar; Width, Height : Integer);

   --  Radio group: Radio buttons from its items, in a titled frame
   type Radio_Group is new Window_Control with private;
   overriding function Class_Name (Self : Radio_Group) return String is ("TRadioGroup");
   function Items (Self : Radio_Group) return Item_List;
   function Item_Index (Self : Radio_Group) return Integer;
   procedure Set_Item_Index (Self : in out Radio_Group; Value : Integer);

   --  Tab control: Tabs over one layout; OnChange as the user picks one
   type Tab_Control is new Window_Control with private;
   overriding function Class_Name (Self : Tab_Control) return String is ("TTabControl");
   function Tabs (Self : Tab_Control) return Item_List;
   function Tab_Index (Self : Tab_Control) return Integer;
   procedure Set_Tab_Index (Self : in out Tab_Control; Value : Integer);
   function Tab_Count (Self : Tab_Control) return Integer;
   function Tab_Text (Self : Tab_Control; Index : Integer) return String;

   --  Page control: Pages under tabs: each column of its layout is a page
   type Page_Control is new Window_Control with private;
   overriding function Class_Name (Self : Page_Control) return String is ("TPageControl");
   function Pages (Self : Page_Control) return Item_List;
   function Active_Page_Index (Self : Page_Control) return Integer;
   procedure Set_Active_Page_Index (Self : in out Page_Control; Value : Integer);
   function Page_Count (Self : Page_Control) return Integer;
   procedure Set_Active_Page (Self : in out Page_Control; Value : in out Tab_Sheet'Class);

   --  Splitter: Its layout's two cells (two columns or two rows) with a bar between them the user drags;
   --  Position: the first one's size
   type Splitter is new Window_Control with private;
   overriding function Class_Name (Self : Splitter) return String is ("TSplitter");
   function Position (Self : Splitter) return Integer;
   procedure Set_Position (Self : in out Splitter; Value : Integer);
   procedure On_Moved (Self : in out Splitter; Handler : Notify_Handler);

   --  Bevel: A sunken or raised line or box
   type Bevel is new Control with private;
   overriding function Class_Name (Self : Bevel) return String is ("TBevel");
   function Shape (Self : Bevel) return Bevel_Shape;
   procedure Set_Shape (Self : in out Bevel; Value : Bevel_Shape);
   function Style (Self : Bevel) return Bevel_Style;
   procedure Set_Style (Self : in out Bevel; Value : Bevel_Style);

   --  Header: Column titles in sections; OnClick tells which (ClickedSection)
   type Header_Control is new Window_Control with private;
   overriding function Class_Name (Self : Header_Control) return String is ("THeaderControl");
   function Sections (Self : Header_Control) return Item_List;
   function Section_Count (Self : Header_Control) return Integer;
   function Section_Text (Self : Header_Control; Index : Integer) return String;
   function Clicked_Section (Self : Header_Control) return Integer;
   procedure Add_Section (Self : in out Header_Control; Text : String);
   procedure Clear_Sections (Self : in out Header_Control);
   procedure Add_Section (Self : in out Header_Control; Text : String; Width : Integer);
   function Section_Width (Self : Header_Control; Index : Integer) return Integer;
   procedure Set_Section_Width (Self : in out Header_Control; Index, Value : Integer);
   procedure On_Column_Click (Self : in out Header_Control; Handler : Notify_Handler);
   procedure On_Section_Resize (Self : in out Header_Control; Handler : Notify_Handler);

   --  String grid: Rows and columns of text; a click or an arrow key chooses a cell
   type String_Grid is new Window_Control with private;
   overriding function Class_Name (Self : String_Grid) return String is ("TStringGrid");
   function Col_Count (Self : String_Grid) return Integer;
   procedure Set_Col_Count (Self : in out String_Grid; Value : Integer);
   function Row_Count (Self : String_Grid) return Integer;
   procedure Set_Row_Count (Self : in out String_Grid; Value : Integer);
   function Fixed_Cols (Self : String_Grid) return Integer;
   procedure Set_Fixed_Cols (Self : in out String_Grid; Value : Integer);
   function Fixed_Rows (Self : String_Grid) return Integer;
   procedure Set_Fixed_Rows (Self : in out String_Grid; Value : Integer);
   function Col (Self : String_Grid) return Integer;
   procedure Set_Col (Self : in out String_Grid; Value : Integer);
   function Row (Self : String_Grid) return Integer;
   procedure Set_Row (Self : in out String_Grid; Value : Integer);
   function Default_Col_Width (Self : String_Grid) return Integer;
   procedure Set_Default_Col_Width (Self : in out String_Grid; Value : Integer);
   function Default_Row_Height (Self : String_Grid) return Integer;
   procedure Set_Default_Row_Height (Self : in out String_Grid; Value : Integer);
   function Cell (Self : String_Grid; Col : Integer; Row : Integer) return String;
   procedure Set_Cell (Self : in out String_Grid; Col : Integer; Row : Integer; Value : String);
   function Col_Width (Self : String_Grid; Col : Integer) return Integer;
   procedure Set_Col_Width (Self : in out String_Grid; Col, Value : Integer);
   procedure Set_Editing (Self : in out String_Grid; Value : Boolean);
   procedure On_Select (Self : in out String_Grid; Handler : Notify_Handler);
   procedure On_Section_Resize (Self : in out String_Grid; Handler : Notify_Handler);
   procedure On_Draw_Cell (Self : in out String_Grid; Handler : Draw_Cell_Handler);

   --  Draw grid: Rows and columns the program draws, a cell at a time (OnDrawCell)
   type Draw_Grid is new Window_Control with private;
   overriding function Class_Name (Self : Draw_Grid) return String is ("TDrawGrid");
   function Col_Count (Self : Draw_Grid) return Integer;
   procedure Set_Col_Count (Self : in out Draw_Grid; Value : Integer);
   function Row_Count (Self : Draw_Grid) return Integer;
   procedure Set_Row_Count (Self : in out Draw_Grid; Value : Integer);
   function Fixed_Cols (Self : Draw_Grid) return Integer;
   procedure Set_Fixed_Cols (Self : in out Draw_Grid; Value : Integer);
   function Fixed_Rows (Self : Draw_Grid) return Integer;
   procedure Set_Fixed_Rows (Self : in out Draw_Grid; Value : Integer);
   function Col (Self : Draw_Grid) return Integer;
   procedure Set_Col (Self : in out Draw_Grid; Value : Integer);
   function Row (Self : Draw_Grid) return Integer;
   procedure Set_Row (Self : in out Draw_Grid; Value : Integer);
   function Default_Col_Width (Self : Draw_Grid) return Integer;
   procedure Set_Default_Col_Width (Self : in out Draw_Grid; Value : Integer);
   function Default_Row_Height (Self : Draw_Grid) return Integer;
   procedure Set_Default_Row_Height (Self : in out Draw_Grid; Value : Integer);
   function Draw_Col (Self : Draw_Grid) return Integer;
   function Draw_Row (Self : Draw_Grid) return Integer;
   function Cell_Width (Self : Draw_Grid) return Integer;
   function Cell_Height (Self : Draw_Grid) return Integer;
   procedure Fill_Cell (Self : in out Draw_Grid; Value : Color);
   procedure Text_Out (Self : in out Draw_Grid; X : Integer; Y : Integer; Text : String);
   procedure Line
     (Self : in out Draw_Grid; X1 : Integer; Y1 : Integer; X2 : Integer; Y2 : Integer; Value : Color);
   function Col_Width (Self : Draw_Grid; Col : Integer) return Integer;
   procedure Set_Col_Width (Self : in out Draw_Grid; Col, Value : Integer);
   procedure On_Select (Self : in out Draw_Grid; Handler : Notify_Handler);
   procedure On_Section_Resize (Self : in out Draw_Grid; Handler : Notify_Handler);
   procedure On_Draw_Cell (Self : in out Draw_Grid; Handler : Draw_Cell_Handler);

   --  Tree view: Nodes under nodes, opened and closed; a click or an arrow key chooses one
   type Tree_View is new Window_Control with private;
   overriding function Class_Name (Self : Tree_View) return String is ("TTreeView");
   function Items (Self : Tree_View) return Item_List;
   function Count (Self : Tree_View) return Integer;
   function Item_Text (Self : Tree_View; Index : Integer) return String;
   function Parent_Index (Self : Tree_View; Index : Integer) return Integer;
   function Selected (Self : Tree_View) return Integer;
   procedure Set_Selected (Self : in out Tree_View; Value : Integer);
   function Selected_Path (Self : Tree_View) return String;
   function Add_Child (Self : in out Tree_View; Parent : Integer; Text : String) return Integer;
   procedure Expand (Self : in out Tree_View; Index : Integer);
   procedure Collapse (Self : in out Tree_View; Index : Integer);
   procedure Clear (Self : in out Tree_View);
   function Event_Item (Self : Tree_View) return Integer;
   procedure Set_Item_Text (Self : in out Tree_View; Index : Integer; Value : String);
   function Child_Count (Self : Tree_View; Index : Integer) return Integer;
   function Child (Self : Tree_View; Index, Place : Integer) return Integer;
   function Expanded (Self : Tree_View; Index : Integer) return Boolean;
   procedure Delete_Item (Self : in out Tree_View; Index : Integer);
   procedure Set_Images (Self : in out Tree_View; Value : in out Image_List'Class);
   procedure Set_Item_Image (Self : in out Tree_View; Index, Image : Integer);
   procedure On_Expanded (Self : in out Tree_View; Handler : Notify_Handler);
   procedure On_Collapsed (Self : in out Tree_View; Handler : Notify_Handler);

   --  Value list: Keys and their values, a row each
   type Value_List_Editor is new Window_Control with private;
   overriding function Class_Name (Self : Value_List_Editor) return String is ("TValueListEditor");
   function Strings (Self : Value_List_Editor) return Item_List;
   function Col (Self : Value_List_Editor) return Integer;
   procedure Set_Col (Self : in out Value_List_Editor; Value : Integer);
   function Row (Self : Value_List_Editor) return Integer;
   procedure Set_Row (Self : in out Value_List_Editor; Value : Integer);
   function Default_Col_Width (Self : Value_List_Editor) return Integer;
   procedure Set_Default_Col_Width (Self : in out Value_List_Editor; Value : Integer);
   function Default_Row_Height (Self : Value_List_Editor) return Integer;
   procedure Set_Default_Row_Height (Self : in out Value_List_Editor; Value : Integer);
   function Count (Self : Value_List_Editor) return Integer;
   function Key (Self : Value_List_Editor; Index : Integer) return String;
   function Value_Of (Self : Value_List_Editor; Key : String) return String;
   procedure Insert_Row (Self : in out Value_List_Editor; Key : String; Value : String);
   procedure Set_Key (Self : in out Value_List_Editor; Index : Integer; Value : String);
   procedure Set_Value_Of (Self : in out Value_List_Editor; Key : String; Value : String);

   --  Month calendar: A month's days; a click or an arrow key chooses one
   type Month_Calendar is new Window_Control with private;
   overriding function Class_Name (Self : Month_Calendar) return String is ("TMonthCalendar");
   function Date (Self : Month_Calendar) return String;
   procedure Set_Date (Self : in out Month_Calendar; Value : String);
   function First_Day_Of_Week (Self : Month_Calendar) return Week_Day;
   procedure Set_First_Day_Of_Week (Self : in out Month_Calendar; Value : Week_Day);
   function Year (Self : Month_Calendar) return Integer;
   procedure Set_Year (Self : in out Month_Calendar; Value : Integer);
   function Month (Self : Month_Calendar) return Integer;
   procedure Set_Month (Self : in out Month_Calendar; Value : Integer);
   function Day (Self : Month_Calendar) return Integer;
   procedure Set_Day (Self : in out Month_Calendar; Value : Integer);
   function Day_Of_Week (Self : Month_Calendar) return Integer;

   --  Colour box: A colour chosen from a list that drops down, each with its swatch
   type Color_Box is new Window_Control with private;
   overriding function Class_Name (Self : Color_Box) return String is ("TColorBox");
   function Style (Self : Color_Box) return Integer;
   procedure Set_Style (Self : in out Color_Box; Value : Integer);
   function Custom_Colors (Self : Color_Box) return Item_List;
   function Selected (Self : Color_Box) return Color;
   procedure Set_Selected (Self : in out Color_Box; Value : Color);
   function Item_Index (Self : Color_Box) return Integer;
   procedure Set_Item_Index (Self : in out Color_Box; Value : Integer);
   function Count (Self : Color_Box) return Integer;
   function Color_At (Self : Color_Box; Index : Integer) return Color;
   function Color_Name (Self : Color_Box; Index : Integer) return String;
   procedure Add_Color (Self : in out Color_Box; Value : Color; Name : String);

   --  Date and time picker: A date (or a time) whose parts the arrow keys change; a calendar drops down
   type Date_Time_Picker is new Window_Control with private;
   overriding function Class_Name (Self : Date_Time_Picker) return String is ("TDateTimePicker");
   function Date (Self : Date_Time_Picker) return String;
   procedure Set_Date (Self : in out Date_Time_Picker; Value : String);
   function Time (Self : Date_Time_Picker) return String;
   procedure Set_Time (Self : in out Date_Time_Picker; Value : String);
   function Kind (Self : Date_Time_Picker) return Picker_Kind;
   procedure Set_Kind (Self : in out Date_Time_Picker; Value : Picker_Kind);
   function Year (Self : Date_Time_Picker) return Integer;
   procedure Set_Year (Self : in out Date_Time_Picker; Value : Integer);
   function Month (Self : Date_Time_Picker) return Integer;
   procedure Set_Month (Self : in out Date_Time_Picker; Value : Integer);
   function Day (Self : Date_Time_Picker) return Integer;
   procedure Set_Day (Self : in out Date_Time_Picker; Value : Integer);
   function Day_Of_Week (Self : Date_Time_Picker) return Integer;
   function Hour (Self : Date_Time_Picker) return Integer;
   procedure Set_Hour (Self : in out Date_Time_Picker; Value : Integer);
   function Minute (Self : Date_Time_Picker) return Integer;
   procedure Set_Minute (Self : in out Date_Time_Picker; Value : Integer);
   function Second (Self : Date_Time_Picker) return Integer;
   procedure Set_Second (Self : in out Date_Time_Picker; Value : Integer);

   --  Button with picture: A push button with a picture beside its caption
   type Bitmap_Button is new Window_Control with private;
   overriding function Class_Name (Self : Bitmap_Button) return String is ("TBitBtn");
   function Glyph (Self : Bitmap_Button) return String;
   procedure Set_Glyph (Self : in out Bitmap_Button; Value : String);
   function Default (Self : Bitmap_Button) return Boolean;
   procedure Set_Default (Self : in out Bitmap_Button; Value : Boolean);
   function Cancel (Self : Bitmap_Button) return Boolean;
   procedure Set_Cancel (Self : in out Bitmap_Button; Value : Boolean);
   function Modal_Result (Self : Bitmap_Button) return Dialog_Result;
   procedure Set_Modal_Result (Self : in out Bitmap_Button; Value : Dialog_Result);
   function Kind (Self : Bitmap_Button) return Button_Kind;
   procedure Set_Kind (Self : in out Bitmap_Button; Value : Button_Kind);
   procedure Click (Self : in out Bitmap_Button);

   --  Speed button: A flat button with a picture, as tool bars have
   type Speed_Button is new Control with private;
   overriding function Class_Name (Self : Speed_Button) return String is ("TSpeedButton");
   function Glyph (Self : Speed_Button) return String;
   procedure Set_Glyph (Self : in out Speed_Button; Value : String);
   function Down (Self : Speed_Button) return Boolean;
   procedure Set_Down (Self : in out Speed_Button; Value : Boolean);
   function Group_Index (Self : Speed_Button) return Integer;
   procedure Set_Group_Index (Self : in out Speed_Button; Value : Integer);
   function Flat (Self : Speed_Button) return Boolean;
   procedure Set_Flat (Self : in out Speed_Button; Value : Boolean);
   function Allow_All_Up (Self : Speed_Button) return Boolean;
   procedure Set_Allow_All_Up (Self : in out Speed_Button; Value : Boolean);
   procedure Click (Self : in out Speed_Button);

   --  Labeled edit: An edit with its caption beside it
   type Labeled_Edit is new Window_Control with private;
   overriding function Class_Name (Self : Labeled_Edit) return String is ("TLabeledEdit");
   function Edit_Label (Self : Labeled_Edit) return Part;
   function Text_Hint (Self : Labeled_Edit) return String;
   procedure Set_Text_Hint (Self : in out Labeled_Edit; Value : String);
   function Password (Self : Labeled_Edit) return Boolean;
   procedure Set_Password (Self : in out Labeled_Edit; Value : Boolean);
   function Read_Only (Self : Labeled_Edit) return Boolean;
   procedure Set_Read_Only (Self : in out Labeled_Edit; Value : Boolean);

   --  Static text: A label in a frame
   type Static_Text is new Window_Control with private;
   overriding function Class_Name (Self : Static_Text) return String is ("TStaticText");
   function Alignment (Self : Static_Text) return Text_Alignment;
   procedure Set_Alignment (Self : in out Static_Text; Value : Text_Alignment);

   --  Status bar: A bar with a line of text, for a form's bottom
   type Status_Bar is new Window_Control with private;
   overriding function Class_Name (Self : Status_Bar) return String is ("TStatusBar");
   function Simple_Text (Self : Status_Bar) return String;
   procedure Set_Simple_Text (Self : in out Status_Bar; Value : String);
   function Simple_Panel (Self : Status_Bar) return Boolean;
   procedure Set_Simple_Panel (Self : in out Status_Bar; Value : Boolean);
   procedure Add_Panel (Self : in out Status_Bar; Width : Integer);
   function Panel_Count (Self : Status_Bar) return Integer;
   function Panel_Text (Self : Status_Bar; Index : Integer) return String;
   procedure Set_Panel_Text (Self : in out Status_Bar; Index : Integer; Value : String);
   procedure Set_Panel_Width (Self : in out Status_Bar; Index, Value : Integer);

   --  Layout: a panel without a frame
   type Layout is new Window_Control with private;
   overriding function Class_Name (Self : Layout) return String is ("TLayout");

   --  Scroll bar
   type Scroll_Bar is new Window_Control with private;
   overriding function Class_Name (Self : Scroll_Bar) return String is ("TScrollBar");
   function Position (Self : Scroll_Bar) return Integer;
   procedure Set_Position (Self : in out Scroll_Bar; Value : Integer);
   function Min (Self : Scroll_Bar) return Integer;
   procedure Set_Min (Self : in out Scroll_Bar; Value : Integer);
   function Max (Self : Scroll_Bar) return Integer;
   procedure Set_Max (Self : in out Scroll_Bar; Value : Integer);
   procedure Set_Vertical (Self : in out Scroll_Bar; Value : Boolean);
   procedure Set_Page_Size (Self : in out Scroll_Bar; Value : Integer);
   procedure Set_Small_Change (Self : in out Scroll_Bar; Value : Integer);
   procedure Set_Large_Change (Self : in out Scroll_Bar; Value : Integer);
   procedure On_Scroll (Self : in out Scroll_Bar; Handler : Notify_Handler);

   --  Tool button: a tool bar's
   type Tool_Button is new Control with private;
   overriding function Class_Name (Self : Tool_Button) return String is ("TToolButton");
   function Down (Self : Tool_Button) return Boolean;
   procedure Set_Down (Self : in out Tool_Button; Value : Boolean);
   procedure Set_Image_Index (Self : in out Tool_Button; Value : Integer);
   procedure Set_Grouped (Self : in out Tool_Button; Value : Boolean);
   procedure Click (Self : in out Tool_Button);

   --  Action: an action list's; what several controls do
   type Action is new Component with private;
   overriding function Class_Name (Self : Action) return String is ("TAction");
   function Caption (Self : Action) return String;
   procedure Set_Caption (Self : in out Action; Value : String);
   function Enabled (Self : Action) return Boolean;
   procedure Set_Enabled (Self : in out Action; Value : Boolean);
   function Checked (Self : Action) return Boolean;
   procedure Set_Checked (Self : in out Action; Value : Boolean);
   procedure Execute (Self : in out Action);
   procedure Set_Short_Cut (Self : in out Action; Value : String);
   procedure Set_Image_Index (Self : in out Action; Value : Integer);
   procedure On_Execute (Self : in out Action; Handler : Notify_Handler);
   procedure On_Update (Self : in out Action; Handler : Notify_Handler);

   --  An action's caption, state and handler for a button, a menu item...
   procedure Set_Action (Self : in out Component'Class; Value : in out Action'Class);

private

   type Image_List is new Component with null record;
   type Tab_Sheet is new Window_Control with null record;
   type Label is new Control with null record;
   type Button is new Window_Control with null record;
   type Check_Box is new Window_Control with null record;
   type Check_Box_3 is new Window_Control with null record;
   type Radio_Button is new Window_Control with null record;
   type Edit is new Window_Control with null record;
   type Mask_Edit is new Window_Control with null record;
   type Combo_Box is new Window_Control with null record;
   type Drop_Down_List is new Window_Control with null record;
   type List_Box is new Window_Control with null record;
   type Check_List_Box is new Window_Control with null record;
   type Drive_Combo_Box is new Window_Control with null record;
   type Directory_List_Box is new Window_Control with null record;
   type File_List_Box is new Window_Control with null record;
   type Track_Bar is new Window_Control with null record;
   type Up_Down is new Window_Control with null record;
   type Rich_Edit is new Window_Control with null record;
   type Memo is new Window_Control with null record;
   type Progress_Bar is new Window_Control with null record;
   type Image is new Control with null record;
   type Picture_Box is new Control with null record;
   type Shape_Control is new Control with null record;
   type List_View is new Window_Control with null record;
   type Web_Browser is new Window_Control with null record;
   type Paint_Box is new Control with null record;
   type Horizontal_Line is new Control with null record;
   type Vertical_Line is new Control with null record;
   type Timer is new Component with null record;
   type Action_List is new Component with null record;
   type Panel is new Window_Control with null record;
   type Group_Box is new Window_Control with null record;
   type Scroll_Box is new Window_Control with null record;
   type Tool_Bar is new Window_Control with null record;
   type Radio_Group is new Window_Control with null record;
   type Tab_Control is new Window_Control with null record;
   type Page_Control is new Window_Control with null record;
   type Splitter is new Window_Control with null record;
   type Bevel is new Control with null record;
   type Header_Control is new Window_Control with null record;
   type String_Grid is new Window_Control with null record;
   type Draw_Grid is new Window_Control with null record;
   type Tree_View is new Window_Control with null record;
   type Value_List_Editor is new Window_Control with null record;
   type Month_Calendar is new Window_Control with null record;
   type Color_Box is new Window_Control with null record;
   type Date_Time_Picker is new Window_Control with null record;
   type Bitmap_Button is new Window_Control with null record;
   type Speed_Button is new Control with null record;
   type Labeled_Edit is new Window_Control with null record;
   type Static_Text is new Window_Control with null record;
   type Status_Bar is new Window_Control with null record;
   type Layout is new Window_Control with null record;
   type Scroll_Bar is new Window_Control with null record;
   type Tool_Button is new Control with null record;
   type Action is new Component with null record;

end AESXCL.Controls;
