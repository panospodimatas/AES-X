' error: 8: 'Z' is not a member of Pt
Option Explicit
Type Pt
    X As Long
End Type
Sub Main()
    Dim p As Pt
    p.Z = 1
End Sub
