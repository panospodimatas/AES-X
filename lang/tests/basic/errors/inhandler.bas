' runtime: done
' An error inside a handler is not caught again: it ends the program
Option Explicit
Sub Main()
    Dim s As String
    On Error GoTo Fail
    s = "a" & CStr(1)
    Err.Raise 5
    Exit Sub
Fail:
    s = s & "b"
    Debug.Print s
    Err.Raise 1, , "done"
End Sub
