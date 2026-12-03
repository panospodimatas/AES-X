(* gemtype.pas - ST Pascal Plus's and Personal Pascal's GEM types (gxPascal, GemX)

  Written after a TYPE of the program's own (TYPE {$I GEMTYPE}), after gemconst.pas; or left
  to GEMSUBS, which includes it when it wasn't. A tree (Dialog_Ptr, Menu_Ptr) is GemX's
  OBJECT array, the program's to pass on, not to look into. *)

{$DEFINE NP_GEMTYPE}

{$IFNDEF NP_STR255}
{$DEFINE NP_STR255}
  Str255 = STRING[255];
{$ENDIF}
  Path_Name = STRING[Max_Path];
  Window_Title = STRING[80];

  Dialog_Ptr = Pointer;
  Menu_Ptr = Pointer;
  Tree_Index = Short_Integer;

  TE_Just = (TE_Left, TE_Right, TE_Center);
  Color_Reg = Short_Integer;
  Mouse_Type = (M_Arrow, M_Text_Curs, M_Bee, M_Point_Hand, M_Flat_Hand, M_Thin_Cross,
                M_Thick_Cross, M_Outln_Cross);

  Mouse_Form = RECORD
    hot_x, hot_y: Short_Integer;
    res: Short_Integer;
    mask_color, data_color: Short_Integer;
    mask, data: ARRAY [0..15] OF Short_Integer;
  END;

  Message_Buffer = ARRAY [0..15] OF Short_Integer;

  { VDI_Call's parameter arrays }
  Ctrl_Parms = ARRAY [0..11] OF Short_Integer;
  Int_In_Parms = ARRAY [0..127] OF Short_Integer;
  Int_Out_Parms = ARRAY [0..127] OF Short_Integer;
  Pts_In_Parms = ARRAY [0..127] OF Short_Integer;
  Pts_Out_Parms = ARRAY [0..127] OF Short_Integer;
