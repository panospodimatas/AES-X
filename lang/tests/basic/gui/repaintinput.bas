' modules: repaint.frm
' only: windows
' inject: wait:1200;clickw:150,100;wait:300;clickw:150,100;wait:300;clickw:150,100;wait:300;clickw:150,100;wait:300;clickw:150,100;wait:300;close
Option Explicit

' Form_Paint drawing again each time the form does, shown: nothing of it is left from the time before

Sub Main()
    Repaint.Show
End Sub
