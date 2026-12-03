' stderr: gxrt: 1 strings and arrays not released
' A Static string outlives the program's end: the leak count must see it
Option Explicit
Sub Main()
    Keep 1
End Sub
Sub Keep(ByVal n As Long)
    Static s As String
    s = "kept" & n
End Sub
