{$A-,D-}
PROGRAM StpTest;
CONST {$IGEMCONST}
      Prompt = 'Name:';
TYPE  {$IGEMTYPE}
VAR   box: Dialog_Ptr;
      menu: Menu_Ptr;
      edit, ok, cancel, check, r, t_file, t_edit, i_info, i_dlg, i_quit, i_check: Short_Integer;
      s: Str255;
      msg: Message_Buffer;
      ev, d: Short_Integer;
      done: Boolean;
      drive: Short_Integer;
{$I GEMSUBS.PAS }

FUNCTION Dgetdrv: Short_Integer; GEMDOS($19);

PROCEDURE Dialog;
BEGIN
  box := New_Dialog(6, 0, 0, 36, 9);
  r := Add_DItem(box, G_String, None, 2, 1, 30, 1, 0, 0);
  Set_DText(box, r, 'ST Pascal Plus on GemX', System_Font, TE_Left);
  edit := Add_DItem(box, G_FText, Editable, 2, 3, 30, 1, 0, D_Color(Black, Black, True, 0, White));
  Set_DEdit(box, edit, 'Name: __________', 'XXXXXXXXXX', 'Atari', System_Font, TE_Left);
  check := Add_DItem(box, G_Button, Selectable, 2, 5, 14, 1, 0, 0);
  Set_DText(box, check, 'Option', System_Font, TE_Left);
  ok := Add_DItem(box, G_Button, Selectable | Default | Exit_Btn, 20, 7, 6, 1, 0, 0);
  Set_DText(box, ok, 'OK', System_Font, TE_Center);
  cancel := Add_DItem(box, G_Button, Selectable | Exit_Btn, 28, 7, 6, 1, 0, 0);
  Set_DText(box, cancel, 'Cancel', System_Font, TE_Center);
  Center_Dialog(box);
  r := Do_Dialog(box, edit);
  End_Dialog(box);
  Get_DEdit(box, edit, s);
  WriteLn('dialog ', r = ok, ' ', s, ' option ', (Obj_State(box, check) & Selected) <> 0);
  Delete_Dialog(box);
END;

BEGIN
  IF Init_Gem >= 0 THEN BEGIN
    drive := Dgetdrv;
    WriteLn('drive ', drive);
    menu := New_Menu(10, '  About StpTest');
    t_file := Add_MTitle(menu, ' File ');
    t_edit := Add_MTitle(menu, ' Options ');
    i_dlg := Add_MItem(menu, t_file, '  Dialog...  ');
    i_info := Add_MItem(menu, t_file, '-------------');
    i_quit := Add_MItem(menu, t_file, '  Quit');
    i_check := Add_MItem(menu, t_edit, '  Checked');
    Menu_Check(menu, i_check, True);
    Draw_Menu(menu);
    WriteLn('menu ', t_file, ' ', t_edit, ' ', i_dlg, ' ', i_quit, ' ', i_check);
    done := False;
    LOOP
      ev := Get_Event(E_Message, 0, 0, 0, 0, False, 0, 0, 0, 0, False, 0, 0, 0, 0,
                      msg, d, d, d, d, d, d);
      IF msg[0] = MN_Selected THEN BEGIN
        WriteLn('selected ', msg[3], ' ', msg[4]);
        IF msg[4] = i_dlg THEN Dialog
        ELSE IF msg[4] = i_quit THEN done := True;
        Menu_Normal(menu, msg[3]);
      END;
      EXIT IF done;
    END;
    Erase_Menu(menu);
    Delete_Menu(menu);
    Exit_Gem;
  END;
END.
