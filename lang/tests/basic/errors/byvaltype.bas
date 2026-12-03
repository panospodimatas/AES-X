' error: 8: a Type is passed ByRef: 'p' can't be ByVal
Option Explicit
Type Pt
    X As Long
End Type
Sub Main()
End Sub
Sub Show(ByVal p As Pt)
End Sub
