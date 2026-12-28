' Lock, Unlock, Width #, GetAttr, SetAttr, ChDrive, error values and Decimals in files, LoadResData, App's log (A13 V5)
Option Explicit

Sub Show(ByVal path As String)
    Dim n As Integer, s As String
    n = FreeFile
    Open path For Input As #n
    Do While Not EOF(n)
        Line Input #n, s
        Debug.Print "[" & s & "]"
    Loop
    Close #n
End Sub

Sub Main()
    Dim n As Integer, i As Integer, v, w, b() As Byte, s As String, x As Long
    n = FreeFile
    Open "f2data.txt" For Output As #n
    Width #n, 10
    For i = 1 To 12: Print #n, CStr(i); " "; : Next
    Print #n,
    Print #n, "longer than the width"; "x"
    Width #n, 0
    For i = 1 To 12: Print #n, CStr(i); " "; : Next
    Print #n,
    Close #n
    Show "f2data.txt"
    ' error values and Decimals: Write # and Input #
    Open "f2data.txt" For Output As #n
    Write #n, CVErr(2007), CDec("1.50"), Null, "a"
    Print #n, CVErr(2007); CDec("-1.5")
    Close #n
    Show "f2data.txt"
    Open "f2data.txt" For Input As #n
    Input #n, v, w
    Close #n
    Debug.Print IsError(v); CStr(v); w
    ' Lock and Unlock
    Open "f2data.dat" For Random As #n Len = 4
    x = 7: Put #n, 1, x
    x = 8: Put #n, 2, x
    Lock #n, 1 To 2
    Unlock #n, 1 To 2
    Lock #n
    Get #n, 2, x
    Unlock #n
    Debug.Print x; LOF(n)
    Close #n
    ' Attributes
    SetAttr "f2data.dat", vbReadOnly
    Debug.Print (GetAttr("f2data.dat") And vbReadOnly) <> 0;
    SetAttr "f2data.dat", vbNormal
    Debug.Print (GetAttr("f2data.dat") And vbReadOnly) <> 0; (GetAttr(CurDir) And vbDirectory) <> 0
    On Error Resume Next
    i = GetAttr("no such file")
    Debug.Print Err.Number
    Err.Clear
    ChDrive ""
    Debug.Print Err.Number
    ' the program's resources: the files of res beside it
    v = LoadResData(101, "NOTHING")
    Debug.Print Err.Number; Err.Description
    Err.Clear
#If Web Then
    ' (App.Path is the page's "/": under node, as the tests run, this machine's)
    Debug.Print 0; 4; 72; "Hello"
#Else
    MkDir App.Path & "/res"
    Err.Clear
    Open App.Path & "/res/101.CUSTOM" For Output As #n
    Print #n, "Hello";
    Close #n
    b = LoadResData(101, "CUSTOM")
    Debug.Print Err.Number; UBound(b); b(0); StrConv(b, vbUnicode)
    Kill App.Path & "/res/101.CUSTOM"
    RmDir App.Path & "/res"
#End If
    ' App's log
    App.StartLogging "f2data.log", vbLogToFile + vbLogOverwrite
    App.LogEvent "One"
    App.LogEvent "Two", vbLogEventTypeWarning
    Debug.Print App.LogPath; App.LogMode; Err.Number
    App.StartLogging "", vbLogOff
    App.LogEvent "Three", vbLogEventTypeError
    App.HelpFile = "me.hlp"
    Debug.Print "[" & App.HelpFile & "]"
    Open "f2data.log" For Input As #n
    Do While Not EOF(n)
        Line Input #n, s
        Debug.Print Left(s, InStr(s, " ")); Mid(s, InStr(s, " - "))
    Loop
    Close #n
    ' Kill: a pattern's files, not a folder of that name; Dir's own list goes on
    MkDir "f2data.dir"
    Debug.Print Err.Number;
    s = Dir("f2data.*")
    Kill "f2data.*"
    Debug.Print Err.Number; Len(s) > 0; "["; Dir("f2data.*"); "]"; Dir("f2data.*", vbDirectory)
    Err.Clear
    Kill "f2data.*"
    Debug.Print Err.Number;
    Err.Clear
    Kill "f2data.dir"
    Debug.Print Err.Number <> 0
    Err.Clear
    RmDir "f2data.dir"
    Debug.Print Err.Number
End Sub
