' runtime: Run-time error '62'
Option Explicit
Sub Main()
    Dim p As String, s As String
    p = Environ$("TEMP") & "\gxbasic_empty.txt"
    Open p For Output As #1
    Close #1
    Open p For Input As #1
    Line Input #1, s
End Sub
