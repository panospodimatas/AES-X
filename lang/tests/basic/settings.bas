' GetSetting, SaveSetting, DeleteSetting, GetAllSettings (A13 V5): the registry on Windows, an .ini file elsewhere
Option Explicit
Const APP_NAME = "gxBasic settings test"

Sub Show(ByVal section As String)
    Dim v, i As Long
    v = GetAllSettings(APP_NAME, section)
    If IsEmpty(v) Then
        Debug.Print section; ": none"
        Exit Sub
    End If
    Debug.Print section; UBound(v, 1); UBound(v, 2);
    For i = 0 To UBound(v, 1)
        Debug.Print " "; v(i, 0); "="; v(i, 1);
    Next
    Debug.Print
End Sub

Sub Try(ByVal n As Long)
    On Error Resume Next
    Select Case n
    Case 1: DeleteSetting APP_NAME, "Window", "Nothing like it"
    Case 2: DeleteSetting APP_NAME, "No section"
    Case 3: DeleteSetting APP_NAME, ""
    Case 4: DeleteSetting APP_NAME, "Window", ""
    Case 5: DeleteSetting APP_NAME
    Case 6: SaveSetting "", "a", "b", "c"
    Case 7: SaveSetting APP_NAME, "", "b", "c"
    End Select
    Debug.Print n; Err.Number
End Sub

Sub Main()
    Dim i As Integer
    On Error Resume Next
    DeleteSetting APP_NAME                  ' (a run that stopped half way)
    On Error GoTo 0
    Debug.Print "["; GetSetting(APP_NAME, "Window", "Left"); "]"; GetSetting(APP_NAME, "Window", "Left", 25)
    SaveSetting APP_NAME, "Window", "Left", 100
    SaveSetting APP_NAME, "Window", "Top", "50"
    SaveSetting APP_NAME, "Window", "LEFT", 120     ' (names go without case)
    SaveSetting APP_NAME, "Recent [1]", "File=1", "C:\dir\Καλημέρα.txt" & vbCrLf & " =x"
    SaveSetting APP_NAME, "Recent [1]", "; note", ""
    Debug.Print GetSetting(APP_NAME, "window", "left", 25) + 1; "["; GetSetting(APP_NAME, "Recent [1]", "File=1") = "C:\dir\Καλημέρα.txt" & vbCrLf & " =x"; "]["; GetSetting(APP_NAME, "Recent [1]", "; note", "?"); "]"
    Show "Window"
    Show "Nothing"
    Debug.Print UBound(GetAllSettings(APP_NAME, "Recent [1]"), 1)
    For i = 1 To 4: Try i: Next
    DeleteSetting APP_NAME, "Window", "Top"
    Show "Window"
    DeleteSetting APP_NAME, "Window"
    Show "Window"
    Debug.Print GetSetting(APP_NAME, "Window", "Left", "gone")
    DeleteSetting APP_NAME
    For i = 5 To 7: Try i: Next
End Sub
