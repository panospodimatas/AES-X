--  AESXCL for Ada: aesxcl.h as it is -- written by tools/make-raw.py; not to be edited.
--  Functions have their C names, constants are in Const.  See the C header for what they do.
--  SPDX-License-Identifier: GPL-2.0-or-later

pragma Style_Checks (Off);

with Interfaces.C.Strings;
with System;

package AESXCL.Raw is

   use Interfaces.C;
   use Interfaces.C.Strings;

   pragma Linker_Options ("-laesxcl");

   subtype AxControl is System.Address;
   subtype AxCanvas is System.Address;

   type AxProc is access procedure with Convention => C;
   type AxDataProc is access procedure (data : System.Address) with Convention => C;
   type AxControlProc is access procedure (c : AxControl) with Convention => C;

   package Const is
      AX_FORM : constant := 1;
      AX_LABEL : constant := 2;
      AX_BUTTON : constant := 3;
      AX_EDIT : constant := 4;
      AX_CHECKBOX : constant := 5;
      AX_RADIOBUTTON : constant := 6;
      AX_PANEL : constant := 7;
      AX_GROUPBOX : constant := 8;
      AX_TABSHEET : constant := 16;
      AX_LISTBOX : constant := 32;
      AX_CHECKLISTBOX : constant := 33;
      AX_COMBOBOX : constant := 34;
      AX_MEMO : constant := 35;
      AX_SCROLLBAR : constant := 36;
      AX_TRACKBAR : constant := 37;
      AX_PROGRESSBAR : constant := 38;
      AX_UPDOWN : constant := 39;
      AX_TABCONTROL : constant := 40;
      AX_PAGECONTROL : constant := 41;
      AX_STATUSBAR : constant := 42;
      AX_SPLITTER : constant := 43;
      AX_BEVEL : constant := 44;
      AX_HEADERCONTROL : constant := 45;
      AX_LISTVIEW : constant := 46;
      AX_TREEVIEW : constant := 47;
      AX_STRINGGRID : constant := 48;
      AX_DRAWGRID : constant := 49;
      AX_MONTHCALENDAR : constant := 50;
      AX_DATETIMEPICKER : constant := 51;
      AX_COLORBOX : constant := 52;
      AX_TOOLBAR : constant := 53;
      AX_TOOLBUTTON : constant := 54;
      AX_SPEEDBUTTON : constant := 55;
      AX_PAINTBOX : constant := 56;
      AX_BITBTN : constant := 57;
      AX_IMAGE : constant := 58;
      AX_SHAPE : constant := 59;
      AX_CODEEDIT : constant := 60;
      AX_TIMER : constant := 64;
      AX_MAINMENU : constant := 65;
      AX_POPUPMENU : constant := 66;
      AX_MENUITEM : constant := 67;
      AX_OPENDIALOG : constant := 68;
      AX_SAVEDIALOG : constant := 69;
      AX_COLORDIALOG : constant := 70;
      AX_FONTDIALOG : constant := 71;
      AX_FINDDIALOG : constant := 72;
      AX_REPLACEDIALOG : constant := 73;
      AX_IMAGELIST : constant := 74;
      AX_ACTIONLIST : constant := 75;
      AX_ACTION : constant := 76;
      AX_ALNONE : constant := 0;
      AX_ALTOP : constant := 1;
      AX_ALBOTTOM : constant := 2;
      AX_ALLEFT : constant := 3;
      AX_ALRIGHT : constant := 4;
      AX_ALCLIENT : constant := 5;
      AX_AKLEFT : constant := 1;
      AX_AKTOP : constant := 2;
      AX_AKRIGHT : constant := 4;
      AX_AKBOTTOM : constant := 8;
      AX_TALEFTJUSTIFY : constant := 0;
      AX_TARIGHTJUSTIFY : constant := 1;
      AX_TACENTER : constant := 2;
      AX_CBUNCHECKED : constant := 0;
      AX_CBCHECKED : constant := 1;
      AX_CBGRAYED : constant := 2;
      AX_MRNONE : constant := 0;
      AX_MROK : constant := 1;
      AX_MRCANCEL : constant := 2;
      AX_MRABORT : constant := 3;
      AX_MRRETRY : constant := 4;
      AX_MRIGNORE : constant := 5;
      AX_MRYES : constant := 6;
      AX_MRNO : constant := 7;
      AX_MRCLOSE : constant := 8;
      AX_BSNONE : constant := 0;
      AX_BSSINGLE : constant := 1;
      AX_BSSIZEABLE : constant := 2;
      AX_BSDIALOG : constant := 3;
      AX_BSTOOLWINDOW : constant := 4;
      AX_BSSIZETOOLWIN : constant := 5;
      AX_PODESIGNED : constant := 0;
      AX_PODEFAULT : constant := 1;
      AX_PODEFAULTPOSONLY : constant := 2;
      AX_PODEFAULTSIZEONLY : constant := 3;
      AX_POSCREENCENTER : constant := 4;
      AX_PODESKTOPCENTER : constant := 5;
      AX_POMAINFORMCENTER : constant := 6;
      AX_POOWNERFORMCENTER : constant := 7;
      AX_BVNONE : constant := 0;
      AX_BVLOWERED : constant := 1;
      AX_BVRAISED : constant := 2;
      AX_BVSPACE : constant := 3;
      AX_CANONE : constant := 0;
      AX_CAHIDE : constant := 1;
      AX_CAFREE : constant := 2;
      AX_CAMINIMIZE : constant := 3;
      AX_SSSHIFT : constant := 3;
      AX_SSCTRL : constant := 4;
      AX_SSALT : constant := 8;
      AX_SSHWHEEL : constant := 256;
      AX_CFTEXT : constant := 1;
      AX_CFPICTURE : constant := 2;
      AX_CSDROPDOWN : constant := 0;
      AX_CSSIMPLE : constant := 1;
      AX_CSDROPDOWNLIST : constant := 2;
      AX_SSNONE : constant := 0;
      AX_SSHORIZONTAL : constant := 1;
      AX_SSVERTICAL : constant := 2;
      AX_SSBOTH : constant := 3;
      AX_SBHORIZONTAL : constant := 0;
      AX_SBVERTICAL : constant := 1;
      AX_HORIZONTAL : constant := 0;
      AX_VERTICAL : constant := 1;
      AX_SHBOX : constant := 0;
      AX_SHFRAME : constant := 1;
      AX_SHTOPLINE : constant := 2;
      AX_SHBOTTOMLINE : constant := 3;
      AX_SHLEFTLINE : constant := 4;
      AX_SHRIGHTLINE : constant := 5;
      AX_SHSPACER : constant := 6;
      AX_VSICON : constant := 0;
      AX_VSSMALLICON : constant := 1;
      AX_VSLIST : constant := 2;
      AX_VSREPORT : constant := 3;
      AX_GOFIXEDVERTLINE : constant := 1;
      AX_GOFIXEDHORZLINE : constant := 2;
      AX_GOVERTLINE : constant := 4;
      AX_GOHORZLINE : constant := 8;
      AX_GORANGESELECT : constant := 16;
      AX_GODRAWFOCUSSELECTED : constant := 32;
      AX_GOCOLSIZING : constant := 128;
      AX_GOEDITING : constant := 512;
      AX_GOTABS : constant := 1024;
      AX_GOROWSELECT : constant := 2048;
      AX_GOALWAYSSHOWEDITOR : constant := 4096;
      AX_GDSELECTED : constant := 1;
      AX_GDFOCUSED : constant := 2;
      AX_GDFIXED : constant := 4;
      AX_DTKDATE : constant := 0;
      AX_DTKTIME : constant := 1;
      AX_OFOVERWRITEPROMPT : constant := 1;
      AX_OFFILEMUSTEXIST : constant := 2;
      AX_OFPATHMUSTEXIST : constant := 4;
      AX_OFALLOWMULTISELECT : constant := 8;
      AX_FSBOLD : constant := 1;
      AX_FSITALIC : constant := 2;
      AX_FSUNDERLINE : constant := 4;
      AX_FSSTRIKEOUT : constant := 8;
      AX_FONT_MONO : constant := 1;
      AX_FDFIXEDPITCHONLY : constant := 256;
      AX_COLORS : constant := 1;
      AX_FRDOWN : constant := 1;
      AX_FRWHOLEWORD : constant := 2;
      AX_FRMATCHCASE : constant := 4;
      AX_FRREPLACE : constant := 16;
      AX_FRREPLACEALL : constant := 32;
      AX_MTWARNING : constant := 0;
      AX_MTERROR : constant := 1;
      AX_MTINFORMATION : constant := 2;
      AX_MTCONFIRMATION : constant := 3;
      AX_MTCUSTOM : constant := 4;
      AX_MBYES : constant := 1;
      AX_MBNO : constant := 2;
      AX_MBOK : constant := 4;
      AX_MBCANCEL : constant := 8;
      AX_MBABORT : constant := 16;
      AX_MBRETRY : constant := 32;
      AX_MBIGNORE : constant := 64;
      AX_MBLEFT : constant := 0;
      AX_MBRIGHT : constant := 1;
      AX_MBMIDDLE : constant := 2;
      AX_MBNONE : constant := -1;
      AX_CLSYSTEM : constant := 16#80000000#;
      AX_CLWINDOW : constant := 16#80000000#;
      AX_CLWINDOWTEXT : constant := 16#80000001#;
      AX_CLBTNFACE : constant := 16#80000002#;
      AX_CLHIGHLIGHT : constant := 16#80000003#;
      AX_CLHOTLIGHT : constant := 16#80000004#;
      AX_CLBTNSHADOW : constant := 16#80000005#;
      AX_CLBTNHIGHLIGHT : constant := 16#80000006#;
      AX_CLGRAYTEXT : constant := 16#80000007#;
      AX_PSSOLID : constant := 0;
      AX_PSDASH : constant := 1;
      AX_PSDOT : constant := 2;
      AX_PSDASHDOT : constant := 3;
      AX_PSDASHDOTDOT : constant := 4;
      AX_PSCLEAR : constant := 5;
      AX_PMBLACK : constant := 0;
      AX_PMWHITE : constant := 1;
      AX_PMNOP : constant := 2;
      AX_PMNOT : constant := 3;
      AX_PMCOPY : constant := 4;
      AX_PMNOTCOPY : constant := 5;
      AX_PMMERGEPENNOT : constant := 6;
      AX_PMMASKPENNOT : constant := 7;
      AX_PMMERGENOTPEN : constant := 8;
      AX_PMMASKNOTPEN : constant := 9;
      AX_PMMERGE : constant := 10;
      AX_PMNOTMERGE : constant := 11;
      AX_PMMASK : constant := 12;
      AX_PMNOTMASK : constant := 13;
      AX_PMXOR : constant := 14;
      AX_PMNOTXOR : constant := 15;
      AX_BSSOLID : constant := 0;
      AX_BSCLEAR : constant := 1;
      AX_CMSRCCOPY : constant := 13369376;
      AX_CMSRCPAINT : constant := 15597702;
      AX_CMSRCAND : constant := 8913094;
      AX_CMSRCINVERT : constant := 6684742;
      AX_CMDSTINVERT : constant := 5570569;
      AX_CMBLACKNESS : constant := 66;
      AX_CMWHITENESS : constant := 16711778;
      AX_TFLEFT : constant := 0;
      AX_TFCENTER : constant := 1;
      AX_TFRIGHT : constant := 2;
      AX_TFVCENTER : constant := 4;
      AX_TFBOTTOM : constant := 8;
      AX_TFWORDBREAK : constant := 16;
      AX_TFENDELLIPSIS : constant := 32;
      AX_TFSINGLELINE : constant := 64;
      AX_TFNOCLIP : constant := 128;
      AX_CLNONE : constant := 16#FFFFFFFF#;
      AX_TBSBUTTON : constant := 0;
      AX_TBSCHECK : constant := 1;
      AX_TBSDROPDOWN : constant := 2;
      AX_TBSSEPARATOR : constant := 3;
      AX_TBSDIVIDER : constant := 4;
      AX_BKCUSTOM : constant := 0;
      AX_BKOK : constant := 1;
      AX_BKCANCEL : constant := 2;
      AX_BKHELP : constant := 3;
      AX_BKYES : constant := 4;
      AX_BKNO : constant := 5;
      AX_BKCLOSE : constant := 6;
      AX_BKABORT : constant := 7;
      AX_BKRETRY : constant := 8;
      AX_BKIGNORE : constant := 9;
      AX_BKALL : constant := 10;
      AXV_NONE : constant := 0;
      AXV_STR : constant := 1;
      AXV_BOOL : constant := 2;
      AXV_INT : constant := 3;
      AXV_REAL : constant := 4;
      AX_MEMBER_OK : constant := 0;
      AX_MEMBER_KEPT : constant := 1;
      AX_MEMBER_NONE : constant := -1;
      AX_MEMBER_BADVALUE : constant := -2;
      AX_MEMBER_READONLY : constant := -3;
      AX_MEMBER_BADINDEX : constant := -4;
      AX_MEMBER_NOTNOW : constant := -5;
      AX_LA_START : constant := 0;
      AX_LA_CENTER : constant := 1;
      AX_LA_END : constant := 2;
      AX_LA_FILL : constant := 3;
      AX_RTUNKNOWN : constant := 0;
      AX_RTFREE : constant := 1;
      AX_RTMENU : constant := 2;
      AX_RTDIALOG : constant := 3;
      AX_RTALERT : constant := 4;
      AX_RTFRSTR : constant := 5;
      AX_RTFRIMG : constant := 6;
      AX_ACT_OK : constant := 0;
      AX_ACT_NOTFOUND : constant := -1;
      AX_ACT_REFUSED : constant := -2;
      AX_ACT_BADACTION : constant := -3;
      AX_ACT_BADVALUE : constant := -4;
   end Const;

   type AxValue is record
      type_C : int;
      i : Interfaces.Integer_64;
      r : double;
      s : chars_ptr;
   end record
     with Convention => C;

   type AxXfmHandler is record
      name : chars_ptr;
      fn : AxProc;
      data : System.Address;
   end record
     with Convention => C;

   type AxNotifyEvent is access procedure (sender : AxControl; data : System.Address)
     with Convention => C;
   type AxKeyPressEvent is access procedure
     (sender : AxControl; key : access Interfaces.Unsigned_32; data : System.Address)
     with Convention => C;
   type AxKeyEvent is access procedure
     (sender : AxControl; key : access Interfaces.Unsigned_16; shift : unsigned; data : System.Address)
     with Convention => C;
   type AxCloseEvent is access procedure (sender : AxControl; action : access int; data : System.Address)
     with Convention => C;
   type AxCloseQueryEvent is access procedure (sender : AxControl; can_close : access int; data : System.Address)
     with Convention => C;
   type AxDrawCellEvent is access procedure
     (sender : AxControl; col : int; row : int; x1 : int; y1 : int; x2 : int; y2 : int; state : int;
      data : System.Address)
     with Convention => C;
   type AxMouseEvent is access procedure
     (sender : AxControl; button : int; shift : unsigned; x : int; y : int; data : System.Address)
     with Convention => C;
   type AxMouseWheelEvent is access procedure
     (sender : AxControl; shift : unsigned; lines : int; x : int; y : int; handled : access int;
      data : System.Address)
     with Convention => C;
   type AxXfmBinder is access procedure (c : AxControl; event : chars_ptr; handler : chars_ptr; data : System.Address)
     with Convention => C;

   procedure ax_on_click (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_click";
   procedure ax_on_dbl_click (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_dbl_click";
   procedure ax_on_change (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_change";
   procedure ax_on_enter (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_enter";
   procedure ax_on_exit (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_exit";
   procedure ax_on_key_press (c : AxControl; fn : AxKeyPressEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_key_press";
   procedure ax_on_key_down (c : AxControl; fn : AxKeyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_key_down";
   procedure ax_on_key_up (c : AxControl; fn : AxKeyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_key_up";
   procedure ax_on_resize (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_resize";
   procedure ax_on_show (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_show";
   procedure ax_on_hide (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_hide";
   procedure ax_on_activate (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_activate";
   procedure ax_on_deactivate (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_deactivate";
   procedure ax_on_close (c : AxControl; fn : AxCloseEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_close";
   procedure ax_on_close_query (c : AxControl; fn : AxCloseQueryEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_close_query";
   procedure ax_on_timer (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_timer";
   procedure ax_on_select (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_select";
   procedure ax_on_drop_down (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_drop_down";
   procedure ax_on_close_up (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_close_up";
   procedure ax_on_click_check (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_click_check";
   procedure ax_on_scroll (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_scroll";
   procedure ax_on_popup (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_popup";
   procedure ax_on_moved (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_moved";
   procedure ax_on_column_click (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_column_click";
   procedure ax_on_section_resize (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_section_resize";
   procedure ax_on_expanded (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_expanded";
   procedure ax_on_collapsed (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_collapsed";
   procedure ax_on_find (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_find";
   procedure ax_on_replace (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_replace";
   procedure ax_on_execute (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_execute";
   procedure ax_on_update (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_update";
   function ax_init (argc : int; argv : System.Address) return int
     with Import, Convention => C, External_Name => "ax_init";
   procedure ax_run
     with Import, Convention => C, External_Name => "ax_run";
   function ax_process_messages return int
     with Import, Convention => C, External_Name => "ax_process_messages";
   procedure ax_terminate
     with Import, Convention => C, External_Name => "ax_terminate";
   procedure ax_done
     with Import, Convention => C, External_Name => "ax_done";
   function ax_main_form return AxControl
     with Import, Convention => C, External_Name => "ax_main_form";
   function ax_create (kind : int; parent : AxControl; name : char_array) return AxControl
     with Import, Convention => C, External_Name => "ax_create";
   function ax_create (kind : int; parent : AxControl; name : chars_ptr) return AxControl
     with Import, Convention => C, External_Name => "ax_create";
   procedure ax_free (c : AxControl)
     with Import, Convention => C, External_Name => "ax_free";
   function ax_kind (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_kind";
   function ax_name (c : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_name";
   function ax_parent (c : AxControl) return AxControl
     with Import, Convention => C, External_Name => "ax_parent";
   function ax_form_of (c : AxControl) return AxControl
     with Import, Convention => C, External_Name => "ax_form_of";
   function ax_count (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_count";
   function ax_control (c : AxControl; i : int) return AxControl
     with Import, Convention => C, External_Name => "ax_control";
   function ax_find (form : AxControl; name : char_array) return AxControl
     with Import, Convention => C, External_Name => "ax_find";
   function ax_find (form : AxControl; name : chars_ptr) return AxControl
     with Import, Convention => C, External_Name => "ax_find";
   procedure ax_set_bounds (c : AxControl; left : int; top : int; width : int; height : int)
     with Import, Convention => C, External_Name => "ax_set_bounds";
   procedure ax_set_left (c : AxControl; v : int)
     with Import, Convention => C, External_Name => "ax_set_left";
   procedure ax_set_top (c : AxControl; v : int)
     with Import, Convention => C, External_Name => "ax_set_top";
   procedure ax_set_width (c : AxControl; v : int)
     with Import, Convention => C, External_Name => "ax_set_width";
   procedure ax_set_height (c : AxControl; v : int)
     with Import, Convention => C, External_Name => "ax_set_height";
   function ax_left (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_left";
   function ax_top (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_top";
   function ax_width (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_width";
   function ax_height (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_height";
   procedure ax_set_client_size (c : AxControl; width : int; height : int)
     with Import, Convention => C, External_Name => "ax_set_client_size";
   function ax_client_width (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_client_width";
   function ax_client_height (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_client_height";
   procedure ax_set_align (c : AxControl; align : int)
     with Import, Convention => C, External_Name => "ax_set_align";
   function ax_align (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_align";
   procedure ax_set_anchors (c : AxControl; anchors : int)
     with Import, Convention => C, External_Name => "ax_set_anchors";
   function ax_anchors (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_anchors";
   procedure ax_set_caption (c : AxControl; s : char_array)
     with Import, Convention => C, External_Name => "ax_set_caption";
   procedure ax_set_caption (c : AxControl; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_caption";
   function ax_caption (c : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_caption";
   procedure ax_set_text (c : AxControl; s : char_array)
     with Import, Convention => C, External_Name => "ax_set_text";
   procedure ax_set_text (c : AxControl; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_text";
   function ax_text (c : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_text";
   procedure ax_set_enabled (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_enabled";
   function ax_enabled (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_enabled";
   procedure ax_set_visible (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_visible";
   function ax_visible (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_visible";
   procedure ax_show (c : AxControl)
     with Import, Convention => C, External_Name => "ax_show";
   procedure ax_hide (c : AxControl)
     with Import, Convention => C, External_Name => "ax_hide";
   procedure ax_set_tab_order (c : AxControl; order : int)
     with Import, Convention => C, External_Name => "ax_set_tab_order";
   function ax_tab_order (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_tab_order";
   procedure ax_set_tab_stop (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_tab_stop";
   function ax_tab_stop (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_tab_stop";
   procedure ax_set_tag (c : AxControl; tag : ptrdiff_t)
     with Import, Convention => C, External_Name => "ax_set_tag";
   function ax_tag (c : AxControl) return ptrdiff_t
     with Import, Convention => C, External_Name => "ax_tag";
   procedure ax_set_focus (c : AxControl)
     with Import, Convention => C, External_Name => "ax_set_focus";
   function ax_focused (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_focused";
   function ax_can_focus (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_can_focus";
   function ax_active_control (form : AxControl) return AxControl
     with Import, Convention => C, External_Name => "ax_active_control";
   procedure ax_repaint (c : AxControl)
     with Import, Convention => C, External_Name => "ax_repaint";
   procedure ax_begin_update (c : AxControl)
     with Import, Convention => C, External_Name => "ax_begin_update";
   procedure ax_end_update (c : AxControl)
     with Import, Convention => C, External_Name => "ax_end_update";
   procedure ax_set_default (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_default";
   function ax_default (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_default";
   procedure ax_set_cancel (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_cancel";
   function ax_cancel (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_cancel";
   procedure ax_set_modal_result (c : AxControl; mr : int)
     with Import, Convention => C, External_Name => "ax_set_modal_result";
   function ax_modal_result (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_modal_result";
   procedure ax_click (c : AxControl)
     with Import, Convention => C, External_Name => "ax_click";
   procedure ax_set_checked (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_checked";
   function ax_checked (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_checked";
   procedure ax_set_state (c : AxControl; state : int)
     with Import, Convention => C, External_Name => "ax_set_state";
   function ax_state (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_state";
   procedure ax_set_allow_grayed (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_allow_grayed";
   procedure ax_set_read_only (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_read_only";
   function ax_read_only (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_read_only";
   procedure ax_set_max_length (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_max_length";
   function ax_max_length (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_max_length";
   procedure ax_set_password_char (c : AxControl; ch : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_set_password_char";
   function ax_password_char (c : AxControl) return Interfaces.Unsigned_32
     with Import, Convention => C, External_Name => "ax_password_char";
   procedure ax_set_sel_start (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_sel_start";
   function ax_sel_start (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_sel_start";
   procedure ax_set_sel_length (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_sel_length";
   function ax_sel_length (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_sel_length";
   procedure ax_select_all (c : AxControl)
     with Import, Convention => C, External_Name => "ax_select_all";
   function ax_sel_text (c : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_sel_text";
   procedure ax_set_sel_text (c : AxControl; s : char_array)
     with Import, Convention => C, External_Name => "ax_set_sel_text";
   procedure ax_set_sel_text (c : AxControl; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_sel_text";
   procedure ax_clear (c : AxControl)
     with Import, Convention => C, External_Name => "ax_clear";
   procedure ax_copy_to_clipboard (c : AxControl)
     with Import, Convention => C, External_Name => "ax_copy_to_clipboard";
   function ax_clipboard_has (formats : int) return int
     with Import, Convention => C, External_Name => "ax_clipboard_has";
   function ax_clipboard_text return chars_ptr
     with Import, Convention => C, External_Name => "ax_clipboard_text";
   function ax_clipboard_set_text (utf8 : char_array) return int
     with Import, Convention => C, External_Name => "ax_clipboard_set_text";
   function ax_clipboard_set_text (utf8 : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_clipboard_set_text";
   function ax_clipboard_picture (width : access int; height : access int) return System.Address
     with Import, Convention => C, External_Name => "ax_clipboard_picture";
   function ax_clipboard_set_picture (argb : System.Address; width : int; height : int) return int
     with Import, Convention => C, External_Name => "ax_clipboard_set_picture";
   procedure ax_clipboard_clear
     with Import, Convention => C, External_Name => "ax_clipboard_clear";
   procedure ax_cut_to_clipboard (c : AxControl)
     with Import, Convention => C, External_Name => "ax_cut_to_clipboard";
   procedure ax_paste_from_clipboard (c : AxControl)
     with Import, Convention => C, External_Name => "ax_paste_from_clipboard";
   function ax_lang_load (dir : char_array) return int
     with Import, Convention => C, External_Name => "ax_lang_load";
   function ax_lang_load (dir : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_lang_load";
   procedure ax_lang_add (id : char_array; english : char_array)
     with Import, Convention => C, External_Name => "ax_lang_add";
   procedure ax_lang_add (id : chars_ptr; english : chars_ptr)
     with Import, Convention => C, External_Name => "ax_lang_add";
   function ax_tr (id : char_array) return chars_ptr
     with Import, Convention => C, External_Name => "ax_tr";
   function ax_tr (id : chars_ptr) return chars_ptr
     with Import, Convention => C, External_Name => "ax_tr";
   function ax_language return chars_ptr
     with Import, Convention => C, External_Name => "ax_language";
   function ax_system_language return chars_ptr
     with Import, Convention => C, External_Name => "ax_system_language";
   procedure ax_set_language (lang : char_array)
     with Import, Convention => C, External_Name => "ax_set_language";
   procedure ax_set_language (lang : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_language";
   function ax_lang_rejected return int
     with Import, Convention => C, External_Name => "ax_lang_rejected";
   procedure ax_on_language_change (form : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_language_change";
   procedure ax_set_alignment (c : AxControl; a : int)
     with Import, Convention => C, External_Name => "ax_set_alignment";
   function ax_alignment (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_alignment";
   procedure ax_set_auto_size (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_auto_size";
   function ax_auto_size (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_auto_size";
   procedure ax_set_focus_control (label : AxControl; c : AxControl)
     with Import, Convention => C, External_Name => "ax_set_focus_control";
   procedure ax_set_bevel_outer (c : AxControl; bevel : int)
     with Import, Convention => C, External_Name => "ax_set_bevel_outer";
   function ax_bevel_outer (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_bevel_outer";
   procedure ax_set_border_style (form : AxControl; style : int)
     with Import, Convention => C, External_Name => "ax_set_border_style";
   function ax_border_style (form : AxControl) return int
     with Import, Convention => C, External_Name => "ax_border_style";
   procedure ax_set_form_position (form : AxControl; pos : int)
     with Import, Convention => C, External_Name => "ax_set_form_position";
   function ax_form_position (form : AxControl) return int
     with Import, Convention => C, External_Name => "ax_form_position";
   procedure ax_set_key_preview (form : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_key_preview";
   function ax_show_modal (form : AxControl) return int
     with Import, Convention => C, External_Name => "ax_show_modal";
   procedure ax_close (form : AxControl)
     with Import, Convention => C, External_Name => "ax_close";
   procedure ax_bring_to_front (form : AxControl)
     with Import, Convention => C, External_Name => "ax_bring_to_front";
   function ax_items_count (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_items_count";
   function ax_item (c : AxControl; i : int) return chars_ptr
     with Import, Convention => C, External_Name => "ax_item";
   function ax_items_add (c : AxControl; s : char_array) return int
     with Import, Convention => C, External_Name => "ax_items_add";
   function ax_items_add (c : AxControl; s : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_items_add";
   procedure ax_items_insert (c : AxControl; i : int; s : char_array)
     with Import, Convention => C, External_Name => "ax_items_insert";
   procedure ax_items_insert (c : AxControl; i : int; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_items_insert";
   procedure ax_items_delete (c : AxControl; i : int)
     with Import, Convention => C, External_Name => "ax_items_delete";
   procedure ax_items_clear (c : AxControl)
     with Import, Convention => C, External_Name => "ax_items_clear";
   procedure ax_set_item (c : AxControl; i : int; s : char_array)
     with Import, Convention => C, External_Name => "ax_set_item";
   procedure ax_set_item (c : AxControl; i : int; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_item";
   function ax_items_index_of (c : AxControl; s : char_array) return int
     with Import, Convention => C, External_Name => "ax_items_index_of";
   function ax_items_index_of (c : AxControl; s : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_items_index_of";
   procedure ax_set_items_text (c : AxControl; lines : char_array)
     with Import, Convention => C, External_Name => "ax_set_items_text";
   procedure ax_set_items_text (c : AxControl; lines : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_items_text";
   procedure ax_set_item_index (c : AxControl; i : int)
     with Import, Convention => C, External_Name => "ax_set_item_index";
   function ax_item_index (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_item_index";
   procedure ax_set_selected (c : AxControl; i : int; on : int)
     with Import, Convention => C, External_Name => "ax_set_selected";
   function ax_selected (c : AxControl; i : int) return int
     with Import, Convention => C, External_Name => "ax_selected";
   function ax_sel_count (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_sel_count";
   procedure ax_set_multi_select (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_multi_select";
   procedure ax_set_sorted (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_sorted";
   procedure ax_set_top_index (c : AxControl; i : int)
     with Import, Convention => C, External_Name => "ax_set_top_index";
   function ax_top_index (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_top_index";
   procedure ax_set_item_height (c : AxControl; h : int)
     with Import, Convention => C, External_Name => "ax_set_item_height";
   function ax_item_height (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_item_height";
   procedure ax_set_item_checked (c : AxControl; i : int; on : int)
     with Import, Convention => C, External_Name => "ax_set_item_checked";
   procedure ax_set_item_color (c : AxControl; i : int; color : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_set_item_color";
   function ax_item_checked (c : AxControl; i : int) return int
     with Import, Convention => C, External_Name => "ax_item_checked";
   function ax_item_at_pos (c : AxControl; x : int; y : int) return int
     with Import, Convention => C, External_Name => "ax_item_at_pos";
   procedure ax_set_style (c : AxControl; style : int)
     with Import, Convention => C, External_Name => "ax_set_style";
   function ax_style (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_style";
   procedure ax_set_drop_down_count (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_drop_down_count";
   procedure ax_set_dropped_down (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_dropped_down";
   procedure ax_set_scroll_bars (c : AxControl; ss : int)
     with Import, Convention => C, External_Name => "ax_set_scroll_bars";
   procedure ax_set_want_tabs (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_want_tabs";
   procedure ax_set_want_returns (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_want_returns";
   procedure ax_append_text (c : AxControl; s : char_array)
     with Import, Convention => C, External_Name => "ax_append_text";
   procedure ax_append_text (c : AxControl; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_append_text";
   procedure ax_set_sb_kind (c : AxControl; kind : int)
     with Import, Convention => C, External_Name => "ax_set_sb_kind";
   procedure ax_set_min (c : AxControl; v : int)
     with Import, Convention => C, External_Name => "ax_set_min";
   procedure ax_set_max (c : AxControl; v : int)
     with Import, Convention => C, External_Name => "ax_set_max";
   procedure ax_set_position (c : AxControl; v : int)
     with Import, Convention => C, External_Name => "ax_set_position";
   function ax_min (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_min";
   function ax_max (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_max";
   function ax_position (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_position";
   procedure ax_set_page_size (c : AxControl; v : int)
     with Import, Convention => C, External_Name => "ax_set_page_size";
   procedure ax_set_small_change (c : AxControl; v : int)
     with Import, Convention => C, External_Name => "ax_set_small_change";
   procedure ax_set_large_change (c : AxControl; v : int)
     with Import, Convention => C, External_Name => "ax_set_large_change";
   function ax_form_scrollbar (form : AxControl; kind : int) return AxControl
     with Import, Convention => C, External_Name => "ax_form_scrollbar";
   procedure ax_set_orientation (c : AxControl; o : int)
     with Import, Convention => C, External_Name => "ax_set_orientation";
   function ax_orientation (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_orientation";
   procedure ax_set_frequency (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_frequency";
   procedure ax_set_line_size (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_line_size";
   procedure ax_set_step (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_step";
   procedure ax_step_it (c : AxControl)
     with Import, Convention => C, External_Name => "ax_step_it";
   procedure ax_step_by (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_step_by";
   procedure ax_set_increment (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_increment";
   procedure ax_set_wrap (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_wrap";
   procedure ax_set_associate (updown : AxControl; edit : AxControl)
     with Import, Convention => C, External_Name => "ax_set_associate";
   procedure ax_set_tab_index (c : AxControl; i : int)
     with Import, Convention => C, External_Name => "ax_set_tab_index";
   function ax_tab_index (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_tab_index";
   procedure ax_set_active_page (pages : AxControl; sheet : AxControl)
     with Import, Convention => C, External_Name => "ax_set_active_page";
   function ax_active_page (pages : AxControl) return AxControl
     with Import, Convention => C, External_Name => "ax_active_page";
   function ax_page_count (pages : AxControl) return int
     with Import, Convention => C, External_Name => "ax_page_count";
   function ax_page (pages : AxControl; i : int) return AxControl
     with Import, Convention => C, External_Name => "ax_page";
   function ax_panels_add (c : AxControl; width : int) return int
     with Import, Convention => C, External_Name => "ax_panels_add";
   function ax_panels_count (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_panels_count";
   procedure ax_set_panel_text (c : AxControl; i : int; s : char_array)
     with Import, Convention => C, External_Name => "ax_set_panel_text";
   procedure ax_set_panel_text (c : AxControl; i : int; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_panel_text";
   function ax_panel_text (c : AxControl; i : int) return chars_ptr
     with Import, Convention => C, External_Name => "ax_panel_text";
   procedure ax_set_panel_width (c : AxControl; i : int; width : int)
     with Import, Convention => C, External_Name => "ax_set_panel_width";
   procedure ax_set_simple_panel (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_simple_panel";
   procedure ax_set_simple_text (c : AxControl; s : char_array)
     with Import, Convention => C, External_Name => "ax_set_simple_text";
   procedure ax_set_simple_text (c : AxControl; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_simple_text";
   procedure ax_set_size_grip (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_size_grip";
   procedure ax_set_min_size (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_min_size";
   procedure ax_set_shape (c : AxControl; shape : int)
     with Import, Convention => C, External_Name => "ax_set_shape";
   procedure ax_set_bevel_style (c : AxControl; style : int)
     with Import, Convention => C, External_Name => "ax_set_bevel_style";
   function ax_sections_add (c : AxControl; text : char_array; width : int) return int
     with Import, Convention => C, External_Name => "ax_sections_add";
   function ax_sections_add (c : AxControl; text : chars_ptr; width : int) return int
     with Import, Convention => C, External_Name => "ax_sections_add";
   function ax_sections_count (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_sections_count";
   function ax_section_text (c : AxControl; i : int) return chars_ptr
     with Import, Convention => C, External_Name => "ax_section_text";
   procedure ax_set_section_width (c : AxControl; i : int; width : int)
     with Import, Convention => C, External_Name => "ax_set_section_width";
   procedure ax_set_section_text (c : AxControl; i : int; text : char_array)
     with Import, Convention => C, External_Name => "ax_set_section_text";
   procedure ax_set_section_text (c : AxControl; i : int; text : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_section_text";
   procedure ax_set_section_alignment (c : AxControl; i : int; align : int)
     with Import, Convention => C, External_Name => "ax_set_section_alignment";
   procedure ax_set_section_sort (c : AxControl; i : int; dir : int)
     with Import, Convention => C, External_Name => "ax_set_section_sort";
   function ax_section_width (c : AxControl; i : int) return int
     with Import, Convention => C, External_Name => "ax_section_width";
   function ax_clicked_section (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_clicked_section";
   procedure ax_set_view_style (c : AxControl; style : int)
     with Import, Convention => C, External_Name => "ax_set_view_style";
   function ax_columns_add (c : AxControl; caption : char_array; width : int) return int
     with Import, Convention => C, External_Name => "ax_columns_add";
   function ax_columns_add (c : AxControl; caption : chars_ptr; width : int) return int
     with Import, Convention => C, External_Name => "ax_columns_add";
   procedure ax_set_sub_item (c : AxControl; item : int; sub : int; s : char_array)
     with Import, Convention => C, External_Name => "ax_set_sub_item";
   procedure ax_set_sub_item (c : AxControl; item : int; sub : int; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_sub_item";
   function ax_sub_item (c : AxControl; item : int; sub : int) return chars_ptr
     with Import, Convention => C, External_Name => "ax_sub_item";
   procedure ax_set_check_boxes (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_check_boxes";
   procedure ax_set_row_select (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_row_select";
   procedure ax_set_grid_lines (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_grid_lines";
   function ax_node_add (c : AxControl; parent : int; text : char_array) return int
     with Import, Convention => C, External_Name => "ax_node_add";
   function ax_node_add (c : AxControl; parent : int; text : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_node_add";
   procedure ax_node_delete (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_node_delete";
   procedure ax_nodes_clear (c : AxControl)
     with Import, Convention => C, External_Name => "ax_nodes_clear";
   function ax_node_text (c : AxControl; n : int) return chars_ptr
     with Import, Convention => C, External_Name => "ax_node_text";
   procedure ax_node_set_text (c : AxControl; n : int; s : char_array)
     with Import, Convention => C, External_Name => "ax_node_set_text";
   procedure ax_node_set_text (c : AxControl; n : int; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_node_set_text";
   function ax_node_parent (c : AxControl; n : int) return int
     with Import, Convention => C, External_Name => "ax_node_parent";
   function ax_node_count (c : AxControl; n : int) return int
     with Import, Convention => C, External_Name => "ax_node_count";
   function ax_node_child (c : AxControl; n : int; i : int) return int
     with Import, Convention => C, External_Name => "ax_node_child";
   procedure ax_node_expand (c : AxControl; n : int; on : int)
     with Import, Convention => C, External_Name => "ax_node_expand";
   function ax_node_expanded (c : AxControl; n : int) return int
     with Import, Convention => C, External_Name => "ax_node_expanded";
   procedure ax_node_select (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_node_select";
   function ax_selected_node (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_selected_node";
   procedure ax_node_set_data (c : AxControl; n : int; data : ptrdiff_t)
     with Import, Convention => C, External_Name => "ax_node_set_data";
   function ax_node_data (c : AxControl; n : int) return ptrdiff_t
     with Import, Convention => C, External_Name => "ax_node_data";
   function ax_event_node (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_event_node";
   procedure ax_set_grid_options (c : AxControl; options : int)
     with Import, Convention => C, External_Name => "ax_set_grid_options";
   function ax_grid_options (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_grid_options";
   procedure ax_set_col_count (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_col_count";
   procedure ax_set_row_count (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_row_count";
   function ax_col_count (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_col_count";
   function ax_row_count (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_row_count";
   procedure ax_set_fixed_cols (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_fixed_cols";
   procedure ax_set_fixed_rows (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_fixed_rows";
   procedure ax_set_default_col_width (c : AxControl; w : int)
     with Import, Convention => C, External_Name => "ax_set_default_col_width";
   procedure ax_set_default_row_height (c : AxControl; h : int)
     with Import, Convention => C, External_Name => "ax_set_default_row_height";
   procedure ax_set_col_width (c : AxControl; col : int; w : int)
     with Import, Convention => C, External_Name => "ax_set_col_width";
   function ax_col_width (c : AxControl; col : int) return int
     with Import, Convention => C, External_Name => "ax_col_width";
   procedure ax_set_cell (c : AxControl; col : int; row : int; s : char_array)
     with Import, Convention => C, External_Name => "ax_set_cell";
   procedure ax_set_cell (c : AxControl; col : int; row : int; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_cell";
   function ax_cell (c : AxControl; col : int; row : int) return chars_ptr
     with Import, Convention => C, External_Name => "ax_cell";
   procedure ax_set_col (c : AxControl; col : int)
     with Import, Convention => C, External_Name => "ax_set_col";
   procedure ax_set_row (c : AxControl; row : int)
     with Import, Convention => C, External_Name => "ax_set_row";
   function ax_col (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_col";
   function ax_row (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_row";
   procedure ax_on_draw_cell (c : AxControl; fn : AxDrawCellEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_draw_cell";
   function ax_drawing_cell
     (c : AxControl; col : access int; row : access int; x1 : access int; y1 : access int; x2 : access int;
      y2 : access int) return int
     with Import, Convention => C, External_Name => "ax_drawing_cell";
   procedure ax_set_date (c : AxControl; year : int; month : int; day : int)
     with Import, Convention => C, External_Name => "ax_set_date";
   procedure ax_date (c : AxControl; year : access int; month : access int; day : access int)
     with Import, Convention => C, External_Name => "ax_date";
   procedure ax_set_time (c : AxControl; hour : int; minute : int; second : int)
     with Import, Convention => C, External_Name => "ax_set_time";
   procedure ax_time (c : AxControl; hour : access int; minute : access int; second : access int)
     with Import, Convention => C, External_Name => "ax_time";
   procedure ax_set_date_kind (c : AxControl; kind : int)
     with Import, Convention => C, External_Name => "ax_set_date_kind";
   procedure ax_set_first_day_of_week (c : AxControl; day : int)
     with Import, Convention => C, External_Name => "ax_set_first_day_of_week";
   procedure ax_set_selected_color (c : AxControl; rgb : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_set_selected_color";
   function ax_selected_color (c : AxControl) return Interfaces.Unsigned_32
     with Import, Convention => C, External_Name => "ax_selected_color";
   function ax_colors_add (c : AxControl; name : char_array; rgb : Interfaces.Unsigned_32) return int
     with Import, Convention => C, External_Name => "ax_colors_add";
   function ax_colors_add (c : AxControl; name : chars_ptr; rgb : Interfaces.Unsigned_32) return int
     with Import, Convention => C, External_Name => "ax_colors_add";
   function ax_color_at (c : AxControl; i : int) return Interfaces.Unsigned_32
     with Import, Convention => C, External_Name => "ax_color_at";
   procedure ax_set_color_style (c : AxControl; extended : int)
     with Import, Convention => C, External_Name => "ax_set_color_style";
   function ax_color_style (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_color_style";
   function ax_execute (dialog : AxControl) return int
     with Import, Convention => C, External_Name => "ax_execute";
   procedure ax_set_file_name (d : AxControl; path : char_array)
     with Import, Convention => C, External_Name => "ax_set_file_name";
   procedure ax_set_file_name (d : AxControl; path : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_file_name";
   function ax_file_name (d : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_file_name";
   procedure ax_set_filter (d : AxControl; filter : char_array)
     with Import, Convention => C, External_Name => "ax_set_filter";
   procedure ax_set_filter (d : AxControl; filter : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_filter";
   procedure ax_set_filter_index (d : AxControl; i : int)
     with Import, Convention => C, External_Name => "ax_set_filter_index";
   function ax_filter_index (d : AxControl) return int
     with Import, Convention => C, External_Name => "ax_filter_index";
   procedure ax_set_initial_dir (d : AxControl; dir : char_array)
     with Import, Convention => C, External_Name => "ax_set_initial_dir";
   procedure ax_set_initial_dir (d : AxControl; dir : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_initial_dir";
   procedure ax_set_default_ext (d : AxControl; ext : char_array)
     with Import, Convention => C, External_Name => "ax_set_default_ext";
   procedure ax_set_default_ext (d : AxControl; ext : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_default_ext";
   procedure ax_set_title (d : AxControl; title : char_array)
     with Import, Convention => C, External_Name => "ax_set_title";
   procedure ax_set_title (d : AxControl; title : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_title";
   procedure ax_set_options (d : AxControl; options : int)
     with Import, Convention => C, External_Name => "ax_set_options";
   procedure ax_set_color (d : AxControl; rgb : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_set_color";
   function ax_color (d : AxControl) return Interfaces.Unsigned_32
     with Import, Convention => C, External_Name => "ax_color";
   procedure ax_set_font (d : AxControl; name : char_array; size : int; style : int)
     with Import, Convention => C, External_Name => "ax_set_font";
   procedure ax_set_font (d : AxControl; name : chars_ptr; size : int; style : int)
     with Import, Convention => C, External_Name => "ax_set_font";
   function ax_font_name (d : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_font_name";
   function ax_font_size (d : AxControl) return int
     with Import, Convention => C, External_Name => "ax_font_size";
   function ax_font_style (d : AxControl) return int
     with Import, Convention => C, External_Name => "ax_font_style";
   procedure ax_set_font_color (c : AxControl; color : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_set_font_color";
   function ax_font_color (c : AxControl) return Interfaces.Unsigned_32
     with Import, Convention => C, External_Name => "ax_font_color";
   procedure ax_set_parent_font (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_parent_font";
   function ax_parent_font (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_parent_font";
   procedure ax_set_font_mono (fontdialog : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_font_mono";
   function ax_font_mono (fontdialog : AxControl) return int
     with Import, Convention => C, External_Name => "ax_font_mono";
   function ax_colors_list return System.Address
     with Import, Convention => C, External_Name => "ax_colors_list";
   function ax_colors_label (scheme : char_array) return chars_ptr
     with Import, Convention => C, External_Name => "ax_colors_label";
   function ax_colors_label (scheme : chars_ptr) return chars_ptr
     with Import, Convention => C, External_Name => "ax_colors_label";
   function ax_colors_dark (scheme : char_array) return int
     with Import, Convention => C, External_Name => "ax_colors_dark";
   function ax_colors_dark (scheme : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_colors_dark";
   function ax_colors_exists (scheme : char_array) return int
     with Import, Convention => C, External_Name => "ax_colors_exists";
   function ax_colors_exists (scheme : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_colors_exists";
   function ax_colors_get (scheme : char_array; key : char_array; rgb : access Interfaces.Unsigned_32) return int
     with Import, Convention => C, External_Name => "ax_colors_get";
   function ax_colors_get (scheme : chars_ptr; key : chars_ptr; rgb : access Interfaces.Unsigned_32) return int
     with Import, Convention => C, External_Name => "ax_colors_get";
   procedure ax_colors_add_dir (dir : char_array)
     with Import, Convention => C, External_Name => "ax_colors_add_dir";
   procedure ax_colors_add_dir (dir : chars_ptr)
     with Import, Convention => C, External_Name => "ax_colors_add_dir";
   procedure ax_colors_reload
     with Import, Convention => C, External_Name => "ax_colors_reload";
   function ax_colors_theme return chars_ptr
     with Import, Convention => C, External_Name => "ax_colors_theme";
   procedure ax_set_hint (c : AxControl; s : char_array)
     with Import, Convention => C, External_Name => "ax_set_hint";
   procedure ax_set_hint (c : AxControl; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_hint";
   function ax_hint (c : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_hint";
   function ax_hint_shown return AxControl
     with Import, Convention => C, External_Name => "ax_hint_shown";
   procedure ax_set_text_hint (c : AxControl; s : char_array)
     with Import, Convention => C, External_Name => "ax_set_text_hint";
   procedure ax_set_text_hint (c : AxControl; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_text_hint";
   procedure ax_set_word_wrap (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_word_wrap";
   function ax_word_wrap (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_word_wrap";
   function ax_text_hint (c : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_text_hint";
   procedure ax_set_find_text (d : AxControl; s : char_array)
     with Import, Convention => C, External_Name => "ax_set_find_text";
   procedure ax_set_find_text (d : AxControl; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_find_text";
   function ax_find_text (d : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_find_text";
   procedure ax_set_replace_text (d : AxControl; s : char_array)
     with Import, Convention => C, External_Name => "ax_set_replace_text";
   procedure ax_set_replace_text (d : AxControl; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_replace_text";
   function ax_replace_text (d : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_replace_text";
   procedure ax_set_find_options (d : AxControl; options : int)
     with Import, Convention => C, External_Name => "ax_set_find_options";
   function ax_find_options (d : AxControl) return int
     with Import, Convention => C, External_Name => "ax_find_options";
   procedure ax_close_dialog (d : AxControl)
     with Import, Convention => C, External_Name => "ax_close_dialog";
   procedure ax_show_message (text : char_array)
     with Import, Convention => C, External_Name => "ax_show_message";
   procedure ax_show_message (text : chars_ptr)
     with Import, Convention => C, External_Name => "ax_show_message";
   function ax_message_dlg (text : char_array; type_C : int; buttons : int) return int
     with Import, Convention => C, External_Name => "ax_message_dlg";
   function ax_message_dlg (text : chars_ptr; type_C : int; buttons : int) return int
     with Import, Convention => C, External_Name => "ax_message_dlg";
   function ax_input_query (caption : char_array; prompt : char_array; value : System.Address; room : int) return int
     with Import, Convention => C, External_Name => "ax_input_query";
   function ax_input_query (caption : chars_ptr; prompt : chars_ptr; value : System.Address; room : int) return int
     with Import, Convention => C, External_Name => "ax_input_query";
   procedure ax_set_image_size (c : AxControl; width : int; height : int)
     with Import, Convention => C, External_Name => "ax_set_image_size";
   function ax_images_add_file (c : AxControl; path : char_array) return int
     with Import, Convention => C, External_Name => "ax_images_add_file";
   function ax_images_add_file (c : AxControl; path : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_images_add_file";
   function ax_images_add_name (c : AxControl; path : char_array) return int
     with Import, Convention => C, External_Name => "ax_images_add_name";
   function ax_images_add_name (c : AxControl; path : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_images_add_name";
   function ax_images_add_rgba (c : AxControl; pixels : System.Address; width : int; height : int) return int
     with Import, Convention => C, External_Name => "ax_images_add_rgba";
   function ax_images_count (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_images_count";
   procedure ax_images_delete (c : AxControl; i : int)
     with Import, Convention => C, External_Name => "ax_images_delete";
   procedure ax_images_clear (c : AxControl)
     with Import, Convention => C, External_Name => "ax_images_clear";
   procedure ax_set_images (c : AxControl; image_list : AxControl)
     with Import, Convention => C, External_Name => "ax_set_images";
   procedure ax_set_image_index (c : AxControl; i : int)
     with Import, Convention => C, External_Name => "ax_set_image_index";
   procedure ax_set_item_image (c : AxControl; item : int; image : int)
     with Import, Convention => C, External_Name => "ax_set_item_image";
   procedure ax_set_action (c : AxControl; action : AxControl)
     with Import, Convention => C, External_Name => "ax_set_action";
   function ax_action (c : AxControl) return AxControl
     with Import, Convention => C, External_Name => "ax_action";
   procedure ax_execute_action (action : AxControl)
     with Import, Convention => C, External_Name => "ax_execute_action";
   procedure ax_on_paint (c : AxControl; fn : AxNotifyEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_paint";
   procedure ax_on_mouse_down (c : AxControl; fn : AxMouseEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_mouse_down";
   function ax_mouse_clicks return int
     with Import, Convention => C, External_Name => "ax_mouse_clicks";
   procedure ax_on_mouse_move (c : AxControl; fn : AxMouseEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_mouse_move";
   procedure ax_on_mouse_up (c : AxControl; fn : AxMouseEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_mouse_up";
   procedure ax_on_mouse_over (c : AxControl; fn : AxMouseEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_mouse_over";
   procedure ax_on_mouse_wheel (c : AxControl; fn : AxMouseWheelEvent; data : System.Address)
     with Import, Convention => C, External_Name => "ax_on_mouse_wheel";
   procedure ax_canvas_fill_rect (c : AxControl; x : int; y : int; w : int; h : int; color : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_canvas_fill_rect";
   procedure ax_canvas_frame_rect (c : AxControl; x : int; y : int; w : int; h : int; color : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_canvas_frame_rect";
   procedure ax_canvas_line (c : AxControl; x0 : int; y0 : int; x1 : int; y1 : int; color : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_canvas_line";
   procedure ax_canvas_dotted_rect (c : AxControl; x : int; y : int; w : int; h : int)
     with Import, Convention => C, External_Name => "ax_canvas_dotted_rect";
   procedure ax_canvas_text_out (c : AxControl; x : int; y : int; s : char_array; color : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_canvas_text_out";
   procedure ax_canvas_text_out (c : AxControl; x : int; y : int; s : chars_ptr; color : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_canvas_text_out";
   function ax_canvas_text_width (s : char_array) return int
     with Import, Convention => C, External_Name => "ax_canvas_text_width";
   function ax_canvas_text_width (s : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_canvas_text_width";
   function ax_canvas_text_height return int
     with Import, Convention => C, External_Name => "ax_canvas_text_height";
   procedure ax_canvas_image (c : AxControl; x : int; y : int; argb : System.Address; w : int; h : int)
     with Import, Convention => C, External_Name => "ax_canvas_image";
   function ax_cv_new (width : int; height : int) return AxCanvas
     with Import, Convention => C, External_Name => "ax_cv_new";
   procedure ax_cv_free (cv : AxCanvas)
     with Import, Convention => C, External_Name => "ax_cv_free";
   function ax_canvas (c : AxControl) return AxCanvas
     with Import, Convention => C, External_Name => "ax_canvas";
   function ax_cv_width (cv : AxCanvas) return int
     with Import, Convention => C, External_Name => "ax_cv_width";
   function ax_cv_height (cv : AxCanvas) return int
     with Import, Convention => C, External_Name => "ax_cv_height";
   procedure ax_cv_set_size (cv : AxCanvas; width : int; height : int)
     with Import, Convention => C, External_Name => "ax_cv_set_size";
   procedure ax_cv_pen (cv : AxCanvas; color : Interfaces.Unsigned_32; width : int; style : int)
     with Import, Convention => C, External_Name => "ax_cv_pen";
   procedure ax_cv_pen_mode (cv : AxCanvas; mode : int)
     with Import, Convention => C, External_Name => "ax_cv_pen_mode";
   procedure ax_cv_brush (cv : AxCanvas; color : Interfaces.Unsigned_32; style : int)
     with Import, Convention => C, External_Name => "ax_cv_brush";
   procedure ax_cv_font
     (cv : AxCanvas; name : char_array; points : double; style : int; color : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_cv_font";
   procedure ax_cv_font
     (cv : AxCanvas; name : chars_ptr; points : double; style : int; color : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_cv_font";
   procedure ax_cv_copy_mode (cv : AxCanvas; rop3 : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_cv_copy_mode";
   procedure ax_cv_clip (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int)
     with Import, Convention => C, External_Name => "ax_cv_clip";
   procedure ax_cv_unclip (cv : AxCanvas)
     with Import, Convention => C, External_Name => "ax_cv_unclip";
   procedure ax_cv_move_to (cv : AxCanvas; x : int; y : int)
     with Import, Convention => C, External_Name => "ax_cv_move_to";
   procedure ax_cv_line_to (cv : AxCanvas; x : int; y : int)
     with Import, Convention => C, External_Name => "ax_cv_line_to";
   procedure ax_cv_line (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int)
     with Import, Convention => C, External_Name => "ax_cv_line";
   procedure ax_cv_rectangle (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int)
     with Import, Convention => C, External_Name => "ax_cv_rectangle";
   procedure ax_cv_ellipse (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int)
     with Import, Convention => C, External_Name => "ax_cv_ellipse";
   procedure ax_cv_round_rect (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int; rx : int; ry : int)
     with Import, Convention => C, External_Name => "ax_cv_round_rect";
   procedure ax_cv_fill_rect (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int)
     with Import, Convention => C, External_Name => "ax_cv_fill_rect";
   procedure ax_cv_frame_rect (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int)
     with Import, Convention => C, External_Name => "ax_cv_frame_rect";
   procedure ax_cv_focus_rect (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int)
     with Import, Convention => C, External_Name => "ax_cv_focus_rect";
   procedure ax_cv_polygon (cv : AxCanvas; xy : System.Address; n : int)
     with Import, Convention => C, External_Name => "ax_cv_polygon";
   procedure ax_cv_polyline (cv : AxCanvas; xy : System.Address; n : int)
     with Import, Convention => C, External_Name => "ax_cv_polyline";
   procedure ax_cv_arc (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int; x3 : int; y3 : int; x4 : int; y4 : int)
     with Import, Convention => C, External_Name => "ax_cv_arc";
   procedure ax_cv_pie (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int; x3 : int; y3 : int; x4 : int; y4 : int)
     with Import, Convention => C, External_Name => "ax_cv_pie";
   procedure ax_cv_chord
     (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int; x3 : int; y3 : int; x4 : int; y4 : int)
     with Import, Convention => C, External_Name => "ax_cv_chord";
   procedure ax_cv_text_out (cv : AxCanvas; x : int; y : int; s : char_array)
     with Import, Convention => C, External_Name => "ax_cv_text_out";
   procedure ax_cv_text_out (cv : AxCanvas; x : int; y : int; s : chars_ptr)
     with Import, Convention => C, External_Name => "ax_cv_text_out";
   procedure ax_cv_text_size (cv : AxCanvas; s : char_array; width : access int; height : access int)
     with Import, Convention => C, External_Name => "ax_cv_text_size";
   procedure ax_cv_text_size (cv : AxCanvas; s : chars_ptr; width : access int; height : access int)
     with Import, Convention => C, External_Name => "ax_cv_text_size";
   function ax_cv_text_width (cv : AxCanvas; s : char_array) return int
     with Import, Convention => C, External_Name => "ax_cv_text_width";
   function ax_cv_text_width (cv : AxCanvas; s : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_cv_text_width";
   function ax_cv_text_height (cv : AxCanvas; s : char_array) return int
     with Import, Convention => C, External_Name => "ax_cv_text_height";
   function ax_cv_text_height (cv : AxCanvas; s : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_cv_text_height";
   procedure ax_cv_text_rect (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int; s : char_array; format : int)
     with Import, Convention => C, External_Name => "ax_cv_text_rect";
   procedure ax_cv_text_rect (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int; s : chars_ptr; format : int)
     with Import, Convention => C, External_Name => "ax_cv_text_rect";
   procedure ax_cv_draw (cv : AxCanvas; x : int; y : int; src : AxCanvas)
     with Import, Convention => C, External_Name => "ax_cv_draw";
   procedure ax_cv_stretch_draw (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int; src : AxCanvas)
     with Import, Convention => C, External_Name => "ax_cv_stretch_draw";
   procedure ax_cv_copy_rect
     (cv : AxCanvas; dx1 : int; dy1 : int; dx2 : int; dy2 : int; src : AxCanvas; sx1 : int; sy1 : int; sx2 : int;
      sy2 : int)
     with Import, Convention => C, External_Name => "ax_cv_copy_rect";
   procedure ax_cv_image
     (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int; argb : System.Address; w : int; h : int)
     with Import, Convention => C, External_Name => "ax_cv_image";
   procedure ax_cv_fill_alpha (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int; argb : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_cv_fill_alpha";
   procedure ax_cv_gradient
     (cv : AxCanvas; x1 : int; y1 : int; x2 : int; y2 : int; from : Interfaces.Unsigned_32;
      to : Interfaces.Unsigned_32; vertical : int)
     with Import, Convention => C, External_Name => "ax_cv_gradient";
   function ax_cv_pixel (cv : AxCanvas; x : int; y : int) return Interfaces.Unsigned_32
     with Import, Convention => C, External_Name => "ax_cv_pixel";
   procedure ax_cv_set_pixel (cv : AxCanvas; x : int; y : int; color : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_cv_set_pixel";
   function ax_cv_load (cv : AxCanvas; path : char_array) return int
     with Import, Convention => C, External_Name => "ax_cv_load";
   function ax_cv_load (cv : AxCanvas; path : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_cv_load";
   function ax_cv_save (cv : AxCanvas; path : char_array) return int
     with Import, Convention => C, External_Name => "ax_cv_save";
   function ax_cv_save (cv : AxCanvas; path : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_cv_save";
   procedure ax_cv_assign (cv : AxCanvas; src : AxCanvas)
     with Import, Convention => C, External_Name => "ax_cv_assign";
   function ax_cv_pixels (cv : AxCanvas; w : access int; h : access int) return System.Address
     with Import, Convention => C, External_Name => "ax_cv_pixels";
   procedure ax_cv_changed (cv : AxCanvas)
     with Import, Convention => C, External_Name => "ax_cv_changed";
   procedure ax_cv_on_change (cv : AxCanvas; fn : AxDataProc; data : System.Address)
     with Import, Convention => C, External_Name => "ax_cv_on_change";
   procedure ax_cv_paint_begin (cv : AxCanvas; w : int; h : int; back : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_cv_paint_begin";
   function ax_cv_paint_end (cv : AxCanvas; w : access int; h : access int) return System.Address
     with Import, Convention => C, External_Name => "ax_cv_paint_end";
   procedure ax_cv_control (cv : AxCanvas; back : Interfaces.Unsigned_32)
     with Import, Convention => C, External_Name => "ax_cv_control";
   procedure ax_cv_shape
     (cv : AxCanvas; kind : int; x1 : int; y1 : int; x2 : int; y2 : int; rx : int; ry : int; fill : int;
      frame : int)
     with Import, Convention => C, External_Name => "ax_cv_shape";
   procedure ax_set_button_style (c : AxControl; style : int)
     with Import, Convention => C, External_Name => "ax_set_button_style";
   procedure ax_set_down (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_down";
   function ax_down (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_down";
   procedure ax_set_grouped (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_grouped";
   procedure ax_set_group_index (c : AxControl; n : int)
     with Import, Convention => C, External_Name => "ax_set_group_index";
   procedure ax_set_allow_all_up (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_allow_all_up";
   procedure ax_set_flat (c : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_flat";
   procedure ax_set_button_size (toolbar : AxControl; width : int; height : int)
     with Import, Convention => C, External_Name => "ax_set_button_size";
   procedure ax_set_show_captions (toolbar : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_show_captions";
   function ax_set_glyph (c : AxControl; path : char_array) return int
     with Import, Convention => C, External_Name => "ax_set_glyph";
   function ax_set_glyph (c : AxControl; path : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_set_glyph";
   procedure ax_set_glyph_rgba (c : AxControl; pixels : System.Address; width : int; height : int)
     with Import, Convention => C, External_Name => "ax_set_glyph_rgba";
   procedure ax_set_bitbtn_kind (c : AxControl; kind : int)
     with Import, Convention => C, External_Name => "ax_set_bitbtn_kind";
   function ax_load_picture (image : AxControl; path : char_array) return int
     with Import, Convention => C, External_Name => "ax_load_picture";
   function ax_load_picture (image : AxControl; path : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_load_picture";
   procedure ax_set_picture_rgba (image : AxControl; pixels : System.Address; width : int; height : int)
     with Import, Convention => C, External_Name => "ax_set_picture_rgba";
   procedure ax_set_stretch (image : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_stretch";
   procedure ax_set_proportional (image : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_proportional";
   procedure ax_set_center (image : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_center";
   procedure ax_picture_size (image : AxControl; width : access int; height : access int)
     with Import, Convention => C, External_Name => "ax_picture_size";
   function ax_picture_pixels (c : AxControl; width : access int; height : access int) return System.Address
     with Import, Convention => C, External_Name => "ax_picture_pixels";
   function ax_decode_picture
     (data : System.Address; size : int; width : access int; height : access int) return System.Address
     with Import, Convention => C, External_Name => "ax_decode_picture";
   procedure ax_set_interval (c : AxControl; ms : int)
     with Import, Convention => C, External_Name => "ax_set_interval";
   function ax_interval (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_interval";
   procedure ax_set_menu (form : AxControl; main_menu : AxControl)
     with Import, Convention => C, External_Name => "ax_set_menu";
   procedure ax_set_popup_menu (c : AxControl; popup : AxControl)
     with Import, Convention => C, External_Name => "ax_set_popup_menu";
   procedure ax_set_short_cut (item : AxControl; keys : char_array)
     with Import, Convention => C, External_Name => "ax_set_short_cut";
   procedure ax_set_short_cut (item : AxControl; keys : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_short_cut";
   function ax_short_cut (item : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_short_cut";
   procedure ax_set_radio_item (item : AxControl; on : int)
     with Import, Convention => C, External_Name => "ax_set_radio_item";
   procedure ax_popup (popup : AxControl; x : int; y : int)
     with Import, Convention => C, External_Name => "ax_popup";
   function ax_evnt (evnt : System.Address) return int
     with Import, Convention => C, External_Name => "ax_evnt";
   function ax_evnt_timeout return long
     with Import, Convention => C, External_Name => "ax_evnt_timeout";
   procedure ax_evnt_m1 (x : access short; y : access short; w : access short; h : access short)
     with Import, Convention => C, External_Name => "ax_evnt_m1";
   function ax_tree (form : AxControl) return System.Address
     with Import, Convention => C, External_Name => "ax_tree";
   function ax_object (c : AxControl) return short
     with Import, Convention => C, External_Name => "ax_object";
   function ax_window (form : AxControl) return short
     with Import, Convention => C, External_Name => "ax_window";
   function ax_control_of (form : AxControl; obj : short) return AxControl
     with Import, Convention => C, External_Name => "ax_control_of";
   function ax_form_of_window (handle : short) return AxControl
     with Import, Convention => C, External_Name => "ax_form_of_window";
   function ax_create_component (class_name : char_array; parent : AxControl; name : char_array) return AxControl
     with Import, Convention => C, External_Name => "ax_create_component";
   function ax_create_component (class_name : chars_ptr; parent : AxControl; name : chars_ptr) return AxControl
     with Import, Convention => C, External_Name => "ax_create_component";
   function ax_class_name (c : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_class_name";
   function ax_member_get
     (c : AxControl; name : char_array; args : System.Address; nargs : int; out_C : access AxValue) return int
     with Import, Convention => C, External_Name => "ax_member_get";
   function ax_member_get
     (c : AxControl; name : chars_ptr; args : System.Address; nargs : int; out_C : access AxValue) return int
     with Import, Convention => C, External_Name => "ax_member_get";
   function ax_member_set
     (c : AxControl; name : char_array; args : System.Address; nargs : int; value : System.Address) return int
     with Import, Convention => C, External_Name => "ax_member_set";
   function ax_member_set
     (c : AxControl; name : chars_ptr; args : System.Address; nargs : int; value : System.Address) return int
     with Import, Convention => C, External_Name => "ax_member_set";
   function ax_member_call
     (c : AxControl; name : char_array; args : System.Address; nargs : int; out_C : access AxValue) return int
     with Import, Convention => C, External_Name => "ax_member_call";
   function ax_member_call
     (c : AxControl; name : chars_ptr; args : System.Address; nargs : int; out_C : access AxValue) return int
     with Import, Convention => C, External_Name => "ax_member_call";
   function ax_create_layout
     (parent : AxControl; name : char_array; ncols : int; nrows : int; group : char_array) return AxControl
     with Import, Convention => C, External_Name => "ax_create_layout";
   function ax_create_layout
     (parent : AxControl; name : chars_ptr; ncols : int; nrows : int; group : chars_ptr) return AxControl
     with Import, Convention => C, External_Name => "ax_create_layout";
   procedure ax_layout_put (layout : AxControl; c : AxControl; col : int; row : int)
     with Import, Convention => C, External_Name => "ax_layout_put";
   function ax_layout_get (layout : AxControl; col : int; row : int) return AxControl
     with Import, Convention => C, External_Name => "ax_layout_get";
   procedure ax_layout_cell
     (layout : AxControl; col : int; row : int; halign : int; valign : int; width : int; height : int)
     with Import, Convention => C, External_Name => "ax_layout_cell";
   procedure ax_layout_col (layout : AxControl; col : int; width : int; margin : int; expand : double)
     with Import, Convention => C, External_Name => "ax_layout_col";
   procedure ax_layout_row (layout : AxControl; row : int; height : int; margin : int; expand : double)
     with Import, Convention => C, External_Name => "ax_layout_row";
   procedure ax_layout_margins (layout : AxControl; top : int; right : int; bottom : int; left : int)
     with Import, Convention => C, External_Name => "ax_layout_margins";
   procedure ax_layout_natural (layout : AxControl; width : access int; height : access int)
     with Import, Convention => C, External_Name => "ax_layout_natural";
   function ax_form_load_xfm
     (form : AxControl; path : char_array; bind : AxXfmBinder; data : System.Address) return AxControl
     with Import, Convention => C, External_Name => "ax_form_load_xfm";
   function ax_form_load_xfm
     (form : AxControl; path : chars_ptr; bind : AxXfmBinder; data : System.Address) return AxControl
     with Import, Convention => C, External_Name => "ax_form_load_xfm";
   function ax_form_read_xfm
     (form : AxControl; text : char_array; bind : AxXfmBinder; data : System.Address) return AxControl
     with Import, Convention => C, External_Name => "ax_form_read_xfm";
   function ax_form_read_xfm
     (form : AxControl; text : chars_ptr; bind : AxXfmBinder; data : System.Address) return AxControl
     with Import, Convention => C, External_Name => "ax_form_read_xfm";
   function ax_form_load_xfm_table (path : char_array; handlers : System.Address) return AxControl
     with Import, Convention => C, External_Name => "ax_form_load_xfm_table";
   function ax_form_load_xfm_table (path : chars_ptr; handlers : System.Address) return AxControl
     with Import, Convention => C, External_Name => "ax_form_load_xfm_table";
   function ax_xfm_error return chars_ptr
     with Import, Convention => C, External_Name => "ax_xfm_error";
   function ax_form_write_xfm (form : AxControl; class_of : System.Address) return chars_ptr
     with Import, Convention => C, External_Name => "ax_form_write_xfm";
   function ax_form_save_xfm (form : AxControl; path : char_array; class_of : System.Address) return int
     with Import, Convention => C, External_Name => "ax_form_save_xfm";
   function ax_form_save_xfm (form : AxControl; path : chars_ptr; class_of : System.Address) return int
     with Import, Convention => C, External_Name => "ax_form_save_xfm";
   function ax_xfm_skipped return chars_ptr
     with Import, Convention => C, External_Name => "ax_xfm_skipped";
   function ax_on_event (c : AxControl; event : char_array; fn : AxProc; data : System.Address) return int
     with Import, Convention => C, External_Name => "ax_on_event";
   function ax_on_event (c : AxControl; event : chars_ptr; fn : AxProc; data : System.Address) return int
     with Import, Convention => C, External_Name => "ax_on_event";
   procedure ax_set_name (c : AxControl; name : char_array)
     with Import, Convention => C, External_Name => "ax_set_name";
   procedure ax_set_name (c : AxControl; name : chars_ptr)
     with Import, Convention => C, External_Name => "ax_set_name";
   procedure ax_set_parent (c : AxControl; parent : AxControl)
     with Import, Convention => C, External_Name => "ax_set_parent";
   procedure ax_on_free (fn : AxControlProc)
     with Import, Convention => C, External_Name => "ax_on_free";
   function ax_rsc_load (path : char_array) return int
     with Import, Convention => C, External_Name => "ax_rsc_load";
   function ax_rsc_load (path : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_rsc_load";
   function ax_rsc_names_file return chars_ptr
     with Import, Convention => C, External_Name => "ax_rsc_names_file";
   function ax_rsc_tree_count return int
     with Import, Convention => C, External_Name => "ax_rsc_tree_count";
   function ax_rsc_tree_name (tree : int) return chars_ptr
     with Import, Convention => C, External_Name => "ax_rsc_tree_name";
   function ax_rsc_tree_type (tree : int) return int
     with Import, Convention => C, External_Name => "ax_rsc_tree_type";
   function ax_rsc_tree_index (name : char_array) return int
     with Import, Convention => C, External_Name => "ax_rsc_tree_index";
   function ax_rsc_tree_index (name : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_rsc_tree_index";
   function ax_rsc_object_name (tree : int; obj : int) return chars_ptr
     with Import, Convention => C, External_Name => "ax_rsc_object_name";
   function ax_form_from_rsc (tree : int) return AxControl
     with Import, Convention => C, External_Name => "ax_form_from_rsc";
   function ax_form_load_rsc (path : char_array; tree : char_array) return AxControl
     with Import, Convention => C, External_Name => "ax_form_load_rsc";
   function ax_form_load_rsc (path : chars_ptr; tree : chars_ptr) return AxControl
     with Import, Convention => C, External_Name => "ax_form_load_rsc";
   function ax_menu_from_rsc (form : AxControl; tree : int) return AxControl
     with Import, Convention => C, External_Name => "ax_menu_from_rsc";
   function ax_form_from_tree
     (tree : System.Address; name : char_array; names : System.Address; nnames : int) return AxControl
     with Import, Convention => C, External_Name => "ax_form_from_tree";
   function ax_form_from_tree
     (tree : System.Address; name : chars_ptr; names : System.Address; nnames : int) return AxControl
     with Import, Convention => C, External_Name => "ax_form_from_tree";
   function ax_menu_from_tree
     (form : AxControl; tree : System.Address; names : System.Address; nnames : int) return AxControl
     with Import, Convention => C, External_Name => "ax_menu_from_tree";
   function ax_rsc_control (form : AxControl; obj : int) return AxControl
     with Import, Convention => C, External_Name => "ax_rsc_control";
   function ax_rsc_menu_item (form : AxControl; obj : int) return AxControl
     with Import, Convention => C, External_Name => "ax_rsc_menu_item";
   function ax_rsc_object (c : AxControl) return int
     with Import, Convention => C, External_Name => "ax_rsc_object";
   function ax_rsc_exit_object (form : AxControl) return int
     with Import, Convention => C, External_Name => "ax_rsc_exit_object";
   function ax_describe (c : AxControl) return chars_ptr
     with Import, Convention => C, External_Name => "ax_describe";
   function ax_act (control : char_array; action : char_array; value : char_array) return int
     with Import, Convention => C, External_Name => "ax_act";
   function ax_act (control : chars_ptr; action : chars_ptr; value : chars_ptr) return int
     with Import, Convention => C, External_Name => "ax_act";
   function ax_act_error (result : int) return chars_ptr
     with Import, Convention => C, External_Name => "ax_act_error";
   function ax_act_json (request : char_array) return chars_ptr
     with Import, Convention => C, External_Name => "ax_act_json";
   function ax_act_json (request : chars_ptr) return chars_ptr
     with Import, Convention => C, External_Name => "ax_act_json";
   function ax_find_path (control : char_array) return AxControl
     with Import, Convention => C, External_Name => "ax_find_path";
   function ax_find_path (control : chars_ptr) return AxControl
     with Import, Convention => C, External_Name => "ax_find_path";
   procedure ax_client_rect (c : AxControl; x : access int; y : access int; w : access int; h : access int)
     with Import, Convention => C, External_Name => "ax_client_rect";

end AESXCL.Raw;
