(* gemsubs.pas - ST Pascal Plus's and Personal Pascal's GEM library (PASGEM) for gxPascal on GemX

  The routines of Personal Pascal's manual (section 7), in C over GemX's AES and VDI
  (src/nprt/npstgem.c, in nprt for GemX). Included after the program's declarations it uses
  (ST Pascal Plus: CONST {$I GEMCONST} TYPE {$I GEMTYPE} ... {$I GEMSUBS}) or right after
  PROGRAM (Personal Pascal: {$I GEMSUBS.PAS} alone, which brings the constants and types).

  As on the Atari: positions of New_Dialog and Add_DItem are characters; graphics are relative
  to the window Set_Window chose (0: the screen); Set_Clip, Work_Rect, Border_Rect and
  Get_Event's mouse are the screen's pixels. Strings are UTF-8, as GemX's. A path is GemX's:
  Get_In_File's 'A:\*.*' becomes the current folder, \ becomes /. Not here: Save_Scrn,
  Restr_Scrn, Read_Scrn, Write_Scrn (DEGAS pictures of the ST's screen). *)

{$IFNDEF NP_GEMCONST}
CONST
{$I gemconst.pas}
{$ENDIF}
{$IFNDEF NP_GEMTYPE}
TYPE
{$I gemtype.pas}
{$ENDIF}

{ access }
FUNCTION Init_Gem: Short_Integer; EXTERNAL NAME 'npg_Init_Gem';
PROCEDURE Exit_Gem; EXTERNAL NAME 'npg_Exit_Gem';

{ alerts }
FUNCTION Do_Alert(Prompt: Str255; Default: Short_Integer): Short_Integer; EXTERNAL NAME 'npg_Do_Alert';

{ dialogs }
FUNCTION New_Dialog(item_count, left, top, width, height: Short_Integer): Dialog_Ptr; EXTERNAL NAME 'npg_New_Dialog';
FUNCTION Add_DItem(box: Dialog_Ptr; item_type, flags, item_left, item_top, item_width, item_height,
                   border, color: Short_Integer): Short_Integer; EXTERNAL NAME 'npg_Add_DItem';
FUNCTION D_Color(border, text: Short_Integer; text_mode: Boolean; pattern, fill: Short_Integer): Short_Integer; EXTERNAL NAME 'npg_D_Color';
PROCEDURE Set_DText(box: Dialog_Ptr; item: Tree_Index; text: Str255; font: Short_Integer; justify: TE_Just); EXTERNAL NAME 'npg_Set_DText';
PROCEDURE Set_DEdit(box: Dialog_Ptr; item: Tree_Index; template, validation, initial: Str255;
                    font: Short_Integer; justify: TE_Just); EXTERNAL NAME 'npg_Set_DEdit';
PROCEDURE Get_DEdit(box: Dialog_Ptr; item: Tree_Index; VAR edited: Str255); EXTERNAL NAME 'npg_Get_DEdit';
PROCEDURE Obj_SetState(box: Dialog_Ptr; item: Tree_Index; state: Short_Integer; redraw: Boolean); EXTERNAL NAME 'npg_Obj_SetState';
FUNCTION Obj_State(box: Dialog_Ptr; item: Tree_Index): Short_Integer; EXTERNAL NAME 'npg_Obj_State';
PROCEDURE Obj_SetFlags(box: Dialog_Ptr; item: Tree_Index; flags: Short_Integer); EXTERNAL NAME 'npg_Obj_SetFlags';
FUNCTION Obj_Flags(box: Dialog_Ptr; item: Tree_Index): Short_Integer; EXTERNAL NAME 'npg_Obj_Flags';
PROCEDURE Obj_ReDraw(box: Dialog_Ptr; item: Tree_Index); EXTERNAL NAME 'npg_Obj_ReDraw';
PROCEDURE Center_Dialog(box: Dialog_Ptr); EXTERNAL NAME 'npg_Center_Dialog';
FUNCTION Do_Dialog(box: Dialog_Ptr; start_item: Tree_Index): Tree_Index; EXTERNAL NAME 'npg_Do_Dialog';
FUNCTION Redo_Dialog(box: Dialog_Ptr; start_item: Tree_Index): Tree_Index; EXTERNAL NAME 'npg_Redo_Dialog';
PROCEDURE Show_Dialog(box: Dialog_Ptr); EXTERNAL NAME 'npg_Show_Dialog';
PROCEDURE End_Dialog(box: Dialog_Ptr); EXTERNAL NAME 'npg_End_Dialog';
PROCEDURE Delete_Dialog(box: Dialog_Ptr); EXTERNAL NAME 'npg_Delete_Dialog';

{ the file selector }
FUNCTION Get_In_File(VAR path, name: Path_Name): Boolean; EXTERNAL NAME 'npg_Get_In_File';
FUNCTION Get_Out_File(prompt: Str255; VAR name: Path_Name): Boolean; EXTERNAL NAME 'npg_Get_Out_File';

{ menus }
FUNCTION New_Menu(count: Short_Integer; about: Str255): Menu_Ptr; EXTERNAL NAME 'npg_New_Menu';
FUNCTION Add_MTitle(menu: Menu_Ptr; title: Str255): Short_Integer; EXTERNAL NAME 'npg_Add_MTitle';
FUNCTION Add_MItem(menu: Menu_Ptr; title_index: Short_Integer; item: Str255): Short_Integer; EXTERNAL NAME 'npg_Add_MItem';
PROCEDURE Menu_Check(menu: Menu_Ptr; item_index: Short_Integer; check: Boolean); EXTERNAL NAME 'npg_Menu_Check';
PROCEDURE Menu_Enable(menu: Menu_Ptr; item_index: Short_Integer); EXTERNAL NAME 'npg_Menu_Enable';
PROCEDURE Menu_Disable(menu: Menu_Ptr; item_index: Short_Integer); EXTERNAL NAME 'npg_Menu_Disable';
PROCEDURE Menu_Hilight(menu: Menu_Ptr; title_index: Short_Integer); EXTERNAL NAME 'npg_Menu_Hilight';
PROCEDURE Menu_Normal(menu: Menu_Ptr; title_index: Short_Integer); EXTERNAL NAME 'npg_Menu_Normal';
PROCEDURE Menu_Text(menu: Menu_Ptr; item_index: Short_Integer; new_text: Str255); EXTERNAL NAME 'npg_Menu_Text';
PROCEDURE Draw_Menu(menu: Menu_Ptr); EXTERNAL NAME 'npg_Draw_Menu';
PROCEDURE Erase_Menu(menu: Menu_Ptr); EXTERNAL NAME 'npg_Erase_Menu';
PROCEDURE Delete_Menu(menu: Menu_Ptr); EXTERNAL NAME 'npg_Delete_Menu';
FUNCTION Menu_Register(id: Short_Integer; VAR name: Str255): Short_Integer; EXTERNAL NAME 'npg_Menu_Register';

{ windows }
FUNCTION New_Window(flags: Short_Integer; VAR title: Window_Title; x, y, w, h: Short_Integer): Short_Integer; EXTERNAL NAME 'npg_New_Window';
PROCEDURE Open_Window(handle: Short_Integer; x, y, w, h: Short_Integer); EXTERNAL NAME 'npg_Open_Window';
PROCEDURE Close_Window(handle: Short_Integer); EXTERNAL NAME 'npg_Close_Window';
PROCEDURE Delete_Window(handle: Short_Integer); EXTERNAL NAME 'npg_Delete_Window';
PROCEDURE Set_WName(handle: Short_Integer; VAR title: Window_Title); EXTERNAL NAME 'npg_Set_WName';
PROCEDURE Set_WInfo(handle: Short_Integer; VAR info: Window_Title); EXTERNAL NAME 'npg_Set_WInfo';
PROCEDURE Set_Window(handle: Short_Integer); EXTERNAL NAME 'npg_Set_Window';
FUNCTION Get_Window: Short_Integer; EXTERNAL NAME 'npg_Get_Window';
PROCEDURE Bring_To_Front(handle: Short_Integer); EXTERNAL NAME 'npg_Bring_To_Front';
FUNCTION Front_Window: Short_Integer; EXTERNAL NAME 'npg_Front_Window';
PROCEDURE Work_Rect(handle: Short_Integer; VAR x, y, w, h: Short_Integer); EXTERNAL NAME 'npg_Work_Rect';
PROCEDURE Border_Rect(handle: Short_Integer; VAR x, y, w, h: Short_Integer); EXTERNAL NAME 'npg_Border_Rect';
PROCEDURE Set_WSize(handle: Short_Integer; x, y, w, h: Short_Integer); EXTERNAL NAME 'npg_Set_WSize';
PROCEDURE Set_Clip(x, y, w, h: Short_Integer); EXTERNAL NAME 'npg_Set_Clip';
PROCEDURE First_Rect(handle: Short_Integer; VAR x, y, w, h: Short_Integer); EXTERNAL NAME 'npg_First_Rect';
PROCEDURE Next_Rect(handle: Short_Integer; VAR x, y, w, h: Short_Integer); EXTERNAL NAME 'npg_Next_Rect';
FUNCTION Rect_Intersect(x1, y1, w1, h1: Short_Integer; VAR x2, y2, w2, h2: Short_Integer): Boolean; EXTERNAL NAME 'npg_Rect_Intersect';
PROCEDURE Wind_Get(handle, request: Short_Integer; VAR v1, v2, v3, v4: Short_Integer); EXTERNAL NAME 'npg_Wind_Get';
PROCEDURE Wind_Set(handle, request, v1, v2, v3, v4: Short_Integer); EXTERNAL NAME 'npg_Wind_Set';

{ text and graphics }
PROCEDURE Set_Color(register: Color_Reg; red, green, blue: Short_Integer); EXTERNAL NAME 'npg_Set_Color';
PROCEDURE Text_Color(color: Color_Reg); EXTERNAL NAME 'npg_Text_Color';
PROCEDURE Line_Color(color: Color_Reg); EXTERNAL NAME 'npg_Line_Color';
PROCEDURE Paint_Color(color: Color_Reg); EXTERNAL NAME 'npg_Paint_Color';
PROCEDURE Text_Style(style: Short_Integer); EXTERNAL NAME 'npg_Text_Style';
PROCEDURE Text_Height(height: Short_Integer); EXTERNAL NAME 'npg_Text_Height';
PROCEDURE Draw_Mode(mode: Short_Integer); EXTERNAL NAME 'npg_Draw_Mode';
PROCEDURE Line_Style(l_style: Short_Integer); EXTERNAL NAME 'npg_Line_Style';
PROCEDURE Paint_Style(p_style: Short_Integer); EXTERNAL NAME 'npg_Paint_Style';
PROCEDURE Paint_Outline(flag: Boolean); EXTERNAL NAME 'npg_Paint_Outline';
PROCEDURE Draw_String(x, y: Short_Integer; text: Str255); EXTERNAL NAME 'npg_Draw_String';
PROCEDURE Move_To(x, y: Short_Integer); EXTERNAL NAME 'npg_Move_To';
PROCEDURE Plot(x, y: Short_Integer); EXTERNAL NAME 'npg_Plot';
PROCEDURE Line(from_x, from_y, to_x, to_y: Short_Integer); EXTERNAL NAME 'npg_Line';
PROCEDURE Line_To(x, y: Short_Integer); EXTERNAL NAME 'npg_Line_To';
PROCEDURE Paint_Rect(x, y, w, h: Short_Integer); EXTERNAL NAME 'npg_Paint_Rect';
PROCEDURE Frame_Rect(x, y, w, h: Short_Integer); EXTERNAL NAME 'npg_Frame_Rect';
PROCEDURE Paint_Round_Rect(x, y, w, h: Short_Integer); EXTERNAL NAME 'npg_Paint_Round_Rect';
PROCEDURE Frame_Round_Rect(x, y, w, h: Short_Integer); EXTERNAL NAME 'npg_Frame_Round_Rect';
PROCEDURE Paint_Oval(x_center, y_center, x_radius, y_radius: Short_Integer); EXTERNAL NAME 'npg_Paint_Oval';
PROCEDURE Frame_Oval(x_center, y_center, x_radius, y_radius: Short_Integer); EXTERNAL NAME 'npg_Frame_Oval';
PROCEDURE Paint_Arc(x_center, y_center, x_radius, y_radius, start_angle, end_angle: Short_Integer); EXTERNAL NAME 'npg_Paint_Arc';
PROCEDURE Frame_Arc(x_center, y_center, x_radius, y_radius, start_angle, end_angle: Short_Integer); EXTERNAL NAME 'npg_Frame_Arc';

{ the mouse }
PROCEDURE Hide_Mouse; EXTERNAL NAME 'npg_Hide_Mouse';
PROCEDURE Show_Mouse; EXTERNAL NAME 'npg_Show_Mouse';
PROCEDURE Init_Mouse; EXTERNAL NAME 'npg_Init_Mouse';
PROCEDURE Set_Mouse(shape: Mouse_Type); EXTERNAL NAME 'npg_Set_Mouse';
PROCEDURE Set_MForm(VAR form: Mouse_Form); EXTERNAL NAME 'npg_Set_MForm';
PROCEDURE Begin_Mouse; EXTERNAL NAME 'npg_Begin_Mouse';
PROCEDURE End_Mouse; EXTERNAL NAME 'npg_End_Mouse';

{ events }
FUNCTION Get_Event(event_mask, btn_mask, btn_state, n_clicks: Short_Integer; ticks: Long_Integer;
                   r1_flag: Boolean; r1_x, r1_y, r1_w, r1_h: Short_Integer;
                   r2_flag: Boolean; r2_x, r2_y, r2_w, r2_h: Short_Integer;
                   VAR message: Message_Buffer;
                   VAR key, bstate, bcnt, mx, my, kbd_state: Short_Integer): Short_Integer; EXTERNAL NAME 'npg_Get_Event';
PROCEDURE Begin_Update; EXTERNAL NAME 'npg_Begin_Update';
PROCEDURE End_Update; EXTERNAL NAME 'npg_End_Update';

{ the rest }
PROCEDURE Sys_Font_Size(VAR cw, ch, bw, bh: Short_Integer); EXTERNAL NAME 'npg_Sys_Font_Size';
PROCEDURE Clear_Screen; EXTERNAL NAME 'npg_Clear_Screen';
FUNCTION Load_Resource(rsc_file: Path_Name): Boolean; EXTERNAL NAME 'npg_Load_Resource';
PROCEDURE Free_Resource; EXTERNAL NAME 'npg_Free_Resource';
PROCEDURE Find_Menu(index: Short_Integer; VAR r_menu: Menu_Ptr); EXTERNAL NAME 'npg_Find_Menu';
PROCEDURE Find_Dialog(index: Short_Integer; VAR r_dial: Dialog_Ptr); EXTERNAL NAME 'npg_Find_Dialog';
PROCEDURE Find_Alert(index: Short_Integer; VAR r_alert: Str255); EXTERNAL NAME 'npg_Find_Alert';

{ ST Pascal Plus: a VDI call by its opcode, the handle Init_Gem's workstation }
PROCEDURE VDI_Call(opcode, subop, n_intin, n_ptsin: Short_Integer; VAR control: Ctrl_Parms;
                   VAR int_in: Int_In_Parms; VAR int_out: Int_Out_Parms;
                   VAR pts_in: Pts_In_Parms; VAR pts_out: Pts_Out_Parms; translate: Boolean); EXTERNAL NAME 'npg_VDI_Call';
