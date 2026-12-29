' modules: desk.frm sheet.frm
' only: windows
' trace: mdi
' inject: wait:1500;clickw:40,15;wait:200;clickw:40,15;wait:300;downw:200,75;movew:240,160;upw:240,160;wait:200;type:abc;wait:200;menu:11;wait:200;menu:10;wait:200;menu:13;wait:200;downw:466,287;movew:380,220;upw:380,220;wait:200;clickw:331,45;wait:200;type:hidden;key:1C0D;wait:200;clickw:350,45;wait:200;menu:14;wait:200;key:6300,4;wait:200;clickw:525,45;wait:200;wshot:t-mdi.png;key:6100,4;wait:200;close
Option Explicit

' A13 V7: an MDI form's children with the mouse and the keys: two more made, one taken by its title, typed in, tiled and
' cascaded, one picked in the Window menu, sized by its corner, minimized (what is typed goes nowhere, Return opens it),
' maximized (the next one is too), Ctrl+F6, restored by a click, Ctrl+F4, then the MDI form closed

Sub Main()
    desk.Show
End Sub
