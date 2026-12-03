Option Explicit

' VB6's library: Choose, Switch, FormatNumber and friends, StrConv, Shell,
' VarPtr, LenB, Len of a Type, the constants, Enums as types, App,
' Clipboard and Screen

Private Enum Fruit
    Apple = 1
    Pear
End Enum

Private Type Rec
    Id As Long
    Name As String * 10
    Flag As Boolean
End Type

Private Function Describe(ByVal f As Fruit) As String
    Describe = Choose(f, "apple", "pear")
End Function

Sub Main()
    Dim r As Rec, x As Long, f As Fruit, c As Collection, saved As String, pid As Double, n As Integer
    f = Pear
    Debug.Print Describe(Apple); " "; Describe(f); " "; IsNull(Choose(3, "a", "b"))
    x = 15
    Debug.Print Switch(x < 10, "small", x < 20, "medium", True, "large")
    Debug.Print FormatNumber(1234.5); " "; FormatNumber(-0.5, 1, 0); " "; FormatNumber(-3, 0, , -1); " "; FormatNumber(1234567, 0, , , 0)
    Debug.Print FormatCurrency(1234.5); " "; FormatCurrency(-2); " "; FormatPercent(0.256); " "; FormatPercent(1, 0)
    Debug.Print FormatDateTime(#11/1/2026 1:05:00 PM#, vbShortDate); " "; FormatDateTime(#11/1/2026 1:05:00 PM#, vbLongTime); " "; FormatDateTime(#11/1/2026 1:05:00 PM#, vbShortTime)
    Debug.Print StrConv("hello wide WORLD", vbProperCase); " "; StrConv("abc", vbUpperCase)
    Debug.Print Len(r); LenB(r); LenB("abc"); LenB(x)
    Debug.Print VarPtr(x) <> 0; VarPtr(r) <> 0
    Set c = New Collection
    Debug.Print ObjPtr(c) <> 0
    Debug.Print vbKeyA; vbKeyF1; vbKeyReturn; vbCtrlMask; vbRightButton; vbProperCase; vbHourglass; Hex(vbButtonFace)
#If Web Then
    ' A page's files are in the root
    Debug.Print App.EXEName; " "; App.Title; " "; App.Path = "/"; App.hInstance <> 0; App.PrevInstance
#Else
    Debug.Print App.EXEName; " "; App.Title; " "; Len(App.Path) > 3; App.hInstance <> 0; App.PrevInstance
#End If
    App.Title = "Tested"
    Debug.Print App.Title
    saved = Clipboard.GetText()
    Clipboard.SetText "from gxBasic"
    Debug.Print Clipboard.GetText; Clipboard.GetFormat(vbCFText)
    Clipboard.Clear
    Debug.Print "[" & Clipboard.GetText & "]"
    If Len(saved) > 0 Then Clipboard.SetText saved
#If Web Or GemX Then
    ' Under node there is no screen; on GemX a program without forms is not GEM's (no AES)
    Debug.Print Screen.TwipsPerPixelX > 0; Screen.Width >= 0
#Else
    Debug.Print Screen.TwipsPerPixelX > 0; Screen.Width > Screen.TwipsPerPixelX
#End If
    Screen.MousePointer = vbHourglass
    n = Screen.MousePointer
    Screen.MousePointer = vbDefault
    Debug.Print n
#If Web Then
    ' A page runs no programs: file not found
    On Error Resume Next
    pid = Shell("exit 0", vbHide)
    Debug.Print Err.Number = 53
    On Error GoTo 0
#ElseIf Linux Then
    pid = Shell("exit 0", vbHide)
    Debug.Print pid > 0
#Else
    pid = Shell("cmd /c exit 0", vbHide)
    Debug.Print pid > 0
#End If
    Beep
End Sub
