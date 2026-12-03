Option Explicit

' Open, Print #, Write #, Input #, Line Input #, EOF, Append, Binary Get and Put, Kill, Dir

Sub Main()
    Dim f As Integer, path As String, ln As String, a As Long, s As String, b As Boolean, d As Date, x As Double
    Dim bytes(1 To 5) As Byte, n As Long, t As String
    path = Environ$("TEMP") & "\gxbasic_files_test.txt"
    f = FreeFile
    Open path For Output As #f
    Print #f, "first line"
    Print #f, "x"; 1; 2, "z"
    Write #f, "quoted, text", 42, True, #1/2/2026#, 2.5
    Close #f
    Open path For Append As #f
    Print #f, "appended"
    Close f

    Open path For Input As #1
    Line Input #1, ln
    Debug.Print "["; ln; "]"
    Line Input #1, ln
    Debug.Print "["; ln; "]"
    Input #1, s, a, b, d, x
    Debug.Print s; "|"; a; b; " "; d; x
    Line Input #1, ln
    Debug.Print ln; EOF(1)
    Close #1
    Debug.Print FileLen(path); FreeFile

    Open path For Binary As #2
    Get #2, 1, bytes
    s = ""
    For n = 1 To 5: s = s & Chr$(bytes(n)): Next
    Debug.Print s; LOF(2)
    s = "FIRST"
    Put #2, 1, s
    t = Space$(5)
    Get #2, 1, t
    Debug.Print t; Seek(2)
    Close #2

    Debug.Print Dir(path) = "gxbasic_files_test.txt"
    Kill path
    Debug.Print Dir(path) = ""
End Sub
