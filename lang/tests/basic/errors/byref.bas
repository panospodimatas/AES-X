' error: 6: ByRef argument type mismatch
Option Explicit

Sub Main()
    Dim i As Integer
    Twice i
End Sub

Sub Twice(n As Long)
    n = n * 2
End Sub
