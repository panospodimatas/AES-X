' error: 13: LSet copies Types of numbers, Strings * n and fixed arrays of numbers (not of Strings, Variants or objects)
Option Explicit
Private Type A
    n As Long
End Type
Private Type B
    s As String
End Type
Sub Main()
    Dim x As A, y As B
    x.n = 1
    y.s = "a"
    LSet x = y
End Sub
