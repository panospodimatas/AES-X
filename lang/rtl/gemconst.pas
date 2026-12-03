(* gemconst.pas - ST Pascal Plus's and Personal Pascal's GEM constants (gxPascal, GemX)

  Written after a CONST of the program's own, as those compilers' programs do:
      CONST {$I GEMCONST}
      TYPE  {$I GEMTYPE}
      ...
      {$I GEMSUBS}
  or left to GEMSUBS, which includes it when it wasn't (Personal Pascal's {$I GEMSUBS.PAS}
  alone). The names are the manuals'; the values GEM's, where the manuals give none. *)

{$DEFINE NP_GEMCONST}

  { New_Window's parts }
  G_Name = $001; G_Close = $002; G_Full = $004; G_Move = $008; G_Info = $010; G_Size = $020;
  G_UpArrow = $040; G_DnArrow = $080; G_VSlide = $100; G_LArrow = $200; G_RArrow = $400;
  G_HSlide = $800;
  G_All = $FEF;

  { Get_Event's events }
  E_Keyboard = $01; E_Keybd = $01; E_Button = $02; E_MRect_1 = $04; E_MRect_2 = $08;
  E_Message = $10; E_Timer = $20;

  { messages: Message_Buffer[0] }
  MN_Selected = 10;
  WM_Redraw = 20; WM_Topped = 21; WM_Closed = 22; WM_Fulled = 23; WM_Full = 23; WM_Arrowed = 24;
  WM_HSlid = 25; WM_VSlid = 26; WM_Sized = 27; WM_Moved = 28; WM_NewTop = 29;
  AC_Open = 40; AC_Close = 41;

  { WM_Arrowed's Message_Buffer[4] }
  WA_UpPage = 0; WA_DnPage = 1; WA_UpLine = 2; WA_DnLine = 3;
  WA_LfPage = 4; WA_RtPage = 5; WA_LfLine = 6; WA_RtLine = 7;

  { Add_DItem's items }
  G_Box = 20; G_Text = 21; G_BoxText = 22; G_Image = 23; G_UserDef = 24; G_IBox = 25;
  G_Button = 26; G_BoxChar = 27; G_String = 28; G_FText = 29; G_FBoxText = 30; G_Icon = 31;
  G_Title = 32;

  { their flags }
  None = $00; Selectable = $01; Default = $02; Exit_Btn = $04; Editable = $08; Radio_Btn = $10;
  Last_Ob = $20; Touch_Exit = $40; Hide_Tree = $80; Indirect = $100;

  { their states; Text_Style's effects (the same bits) }
  Normal = $00; Selected = $01; Crossed = $02; Checked = $04; Disabled = $08; Outlined = $10;
  Shadowed = $20;
  Thickened = $01; Lightened = $02; Slanted = $04; Underlined = $08;

  { colours: the colour registers }
  White = 0; Black = 1; Red = 2; Green = 3; Blue = 4; Cyan = 5; Yellow = 6; Magenta = 7;
  L_White = 8; L_Black = 9; L_Red = 10; L_Green = 11; L_Blue = 12; L_Cyan = 13; L_Yellow = 14;
  L_Magenta = 15;

  { Set_DText's and Set_DEdit's fonts }
  System_Font = 3; Small_Font = 5;

  { Draw_Mode's modes }
  Replace_Mode = 1; Trans_Mode = 2; XOR_Mode = 3; Rev_Trans_Mode = 4;

  { Wind_Get's and Wind_Set's requests }
  WF_Kind = 1; WF_Name = 2; WF_Info = 3; WF_WorkXYWH = 4; WF_CurrXYWH = 5; WF_PrevXYWH = 6;
  WF_FullXYWH = 7; WF_HSlide = 8; WF_VSlide = 9; WF_Top = 10; WF_FirstXYWH = 11;
  WF_NextXYWH = 12; WF_NewDesk = 14; WF_HSlSize = 15; WF_VSlSize = 16;

  { a path's characters (Path_Name): GemX's paths are longer than TOS's }
  Max_Path = 255;
