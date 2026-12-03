{$MODE PERSONAL}
PROGRAM PPGem;
{ Personal Pascal's GEMSUBS: an alert, a window drawn relative to its work area, its close box }
{$I GEMSUBS.PAS}
VAR
  title: Window_Title;
  w, x, y, ww, hh, ev, key, bs, bc, mx, my, ks, b, redraws: Short_Integer;
  msg: Message_Buffer;
  done: Boolean;
BEGIN
  IF Init_Gem >= 0 THEN BEGIN
    b := Do_Alert('[1][Personal Pascal|on GemX][ OK ]', 1);
    WriteLn('alert ', b);
    title := ' Personal Pascal ';
    w := New_Window(G_Name | G_Close | G_Move, title, 0, 0, 0, 0);
    WriteLn('window ', w > 0);
    Open_Window(w, 100, 100, 400, 250);
    Work_Rect(w, x, y, ww, hh);
    WriteLn('work ', ww > 300, ' ', hh > 150);
    done := False;
    redraws := 0;
    REPEAT
      ev := Get_Event(E_Message, 0, 0, 0, 0, False, 0, 0, 0, 0, False, 0, 0, 0, 0,
                      msg, key, bs, bc, mx, my, ks);
      IF (ev & E_Message) <> 0 THEN
        CASE msg[0] OF
          WM_Redraw: BEGIN
            Begin_Update;
            Hide_Mouse;
            Set_Window(w);
            Work_Rect(w, x, y, ww, hh);
            Set_Clip(x, y, ww, hh);
            Paint_Color(White);
            Paint_Rect(0, 0, ww, hh);
            Text_Color(Black);
            Draw_String(20, 30, 'Hello from GEMSUBS');
            Line_Color(Red);
            Frame_Oval(200, 120, 80, 50);
            Show_Mouse;
            End_Update;
            redraws := redraws + 1;
          END;
          WM_Closed: done := True;
          OTHERWISE ;
        END;
    UNTIL done;
    WriteLn('redrawn ', redraws > 0, ', closed');
    Close_Window(w);
    Delete_Window(w);
    Exit_Gem;
  END;
END.
