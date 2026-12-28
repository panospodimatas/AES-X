' modules: keys.frm
Option Explicit

' A13 V5, no window shown: Screen's ActiveForm, ActiveControl and Fonts, DoEvents with a timer, SavePicture,
' LoadResPicture, InputBox's place, AppActivate, settings of a form's program

Function Sorted() As Boolean
    Dim i As Integer
    Sorted = True
    For i = 1 To Screen.FontCount - 1
        If StrComp(Screen.Fonts(i - 1), Screen.Fonts(i), vbTextCompare) >= 0 Then Sorted = False
    Next
End Function

' A picture of 3 x 2 pixels, 24 bits each
Sub MakePicture(ByVal path As String)
    Dim hexes As String, b As Byte, i As Integer, n As Integer
    hexes = "424D4E0000000000000036000000280000000300000002000000010018000000000018000000000000000000000000000000" & _
            "00000000" & "0000FF00FF00FF0000000000" & "102030405060FFFFFF000000"
    n = FreeFile
    Open path For Binary As #n
    For i = 1 To Len(hexes) Step 2
        b = CByte("&H" & Mid(hexes, i, 2))
        Put #n, , b
    Next
    Close #n
End Sub

Sub Pictures()
    Dim p, q, folder As String
    folder = App.Path & "/res"
    On Error Resume Next
    MkDir folder
    Err.Clear
    MakePicture folder & "/made.bmp"
    Set p = LoadPicture(folder & "/made.bmp")
    Debug.Print Err.Number; p.Width; p.Height
    SavePicture p, folder & "/101.bmp"
    SavePicture p, folder & "/sun.png"
    Debug.Print Err.Number; FileLen(folder & "/101.bmp") = 54 + ((p.Width * 3 + 3) \ 4) * 4 * p.Height
    Set q = LoadPicture(folder & "/101.bmp")
    Debug.Print q.Width = p.Width; q.Height = p.Height; Err.Number
    Set q = LoadPicture(folder & "/sun.png")
    Debug.Print q.Width = p.Width; q.Height = p.Height; Err.Number
    Set q = LoadResPicture(101, vbResBitmap)
    Debug.Print q.Width = p.Width; Err.Number
    Set Keys.picSun.Picture = q
    SavePicture Keys.picSun.Picture, folder & "/again.bmp"
    Debug.Print Err.Number; FileLen(folder & "/again.bmp") = FileLen(folder & "/101.bmp")
    Set q = LoadResPicture("none", vbResIcon)
    Debug.Print Err.Number
    Err.Clear
    SavePicture LoadPicture(), folder & "/none.bmp"
    Debug.Print Err.Number
    Err.Clear
    SavePicture Nothing, folder & "/none.bmp"
    Debug.Print Err.Number
    Kill folder & "/made.bmp"
    Kill folder & "/101.bmp"
    Kill folder & "/again.bmp"
    Kill folder & "/sun.png"
    RmDir folder
End Sub

Sub Main()
    Dim t As Single, other As New Keys, n As Integer
    Debug.Print Screen.ActiveForm Is Nothing; Screen.ActiveControl Is Nothing; DoEvents()
    Keys.Show
    Debug.Print Screen.ActiveForm Is Keys; Screen.ActiveForm.Caption; DoEvents()
    other.Caption = "Another"
    other.Show
    Debug.Print Screen.ActiveForm.Caption; DoEvents()
    Screen.ActiveForm.Caption = "Changed"
    Debug.Print other.Caption
    Unload other
    Debug.Print Screen.ActiveForm.Caption; Forms.Count
    Debug.Print Screen.FontCount > 0; Len(Screen.Fonts(0)) > 0; Sorted()
    On Error Resume Next
    Debug.Print Screen.Fonts(Screen.FontCount)
    Debug.Print Err.Number
    On Error GoTo 0
    ' a loop that waits: its timer ticks in DoEvents
    Keys.tmr.Enabled = True
    t = Timer
    Do While Keys.Ticks < 3 And Timer - t < 10
        n = DoEvents
    Loop
    Keys.tmr.Enabled = False
    Debug.Print Keys.Ticks; n
    Debug.Print InputBox("Name?", "Ask", "Ann", 100, 50); InputBox("Name?", , "Bob", , , "a.hlp", 5); MsgBox("Yes?", vbYesNo, "Ask", "a.hlp", 5)
    Pictures
    Unload Keys
    Debug.Print DoEvents()
End Sub
