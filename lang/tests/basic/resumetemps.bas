' Statements that fail under On Error Resume Next leave no strings behind (NBRT_LEAKS)
Sub Main()
    Dim root As String, i As Integer
    root = "C:\nb<bad>"
    On Error Resume Next
    For i = 1 To 3
        MkDir root & "\" & CStr(i)
        Debug.Print Err.Number > 0;
        Err.Clear
    Next
    Kill root & "\x"
    Debug.Print Err.Number > 0
End Sub
