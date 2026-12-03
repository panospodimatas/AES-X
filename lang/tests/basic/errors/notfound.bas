' runtime: Run-time error '53'
Option Explicit
Sub Main()
    Open Environ$("TEMP") & "\no_such_file_gxbasic.txt" For Input As #1
End Sub
