' modules: uckeys.frm field.ctl knob.ctl
' only: windows
' inject: wait:1200;key:0F09;wait:200;type:hi;wait:200;key:0F09;wait:200;key:0F09;wait:200;key:0F09;wait:300;type:z;wait:200;key:4800;wait:200;clickw:30,140;wait:200;clickw:110,140;wait:200;clickw:190,140;wait:200;wshot:t-uc.png;clickw:70,92;wait:300;clickw:135,178;wait:300
Option Explicit

' A13 V7: user controls with the keys and the mouse: Tab into one with edits (EnterFocus, the form's GotFocus), through
' it and out (ExitFocus, LostFocus) into one that takes the focus itself, its keys and its mouse, a click back

Sub Main()
    uckeys.Show
End Sub
