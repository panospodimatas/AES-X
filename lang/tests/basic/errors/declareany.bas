' error: 6: a String goes to As Any ByVal (its bytes): ByVal s
Option Explicit
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (dst As Any, src As Any, ByVal n As Long)
Sub Main()
    Dim s As String, n As Long
    CopyMemory n, s, 4
End Sub
