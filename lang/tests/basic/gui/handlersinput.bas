' modules: handlers.frm
' only: windows
' inject: wait:1500;clickw:60,40;clickw:30,90;type:a;key:3C00;key:4B00;clickw:160,92;clickw:165,22;clickw:290,60;clickw:250,125;downw:16,127;movew:50,127;movew:90,127;upw:90,127;clickw:40,175;clickw:212,160;wait:300;close
Option Explicit

' A13 V1 shown, the AES's test script (spike\aes_win.c's AESW_INJECT) its user: the mouse on a picture box, an edit,
' a label, a button, the form where it has no control and a check box of an array (VB6's order: MouseDown, MouseUp,
' Click); keys with KeyPreview (the form's handler first): a letter, F2 taken back in KeyDown, an arrow (no
' KeyPress); a page control's tab (TabStrip's Click); closing the window (QueryUnload's UnloadMode 0)

Sub Main()
    Handlers.Who = "user"
    Handlers.Show
End Sub
