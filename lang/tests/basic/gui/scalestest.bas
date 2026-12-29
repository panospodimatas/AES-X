' modules: scales.frm scalebox.ctl
Option Explicit

' A13 V7: places and sizes in the ScaleMode or the Scale of what a control is on

Sub Main()
    Dim s As New Scales
    s.Places
    s.Own
    s.Inner
    Unload s
End Sub
