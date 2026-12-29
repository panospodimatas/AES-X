Attribute VB_Name = "Repaint"
Option Explicit

' (A13 V7) What Form_Paint draws goes as it draws again; what is drawn elsewhere stays, over it till then

Private at As Integer, n As Integer, clicks As Integer

Private Sub Form_Load()
    at = 10
    PSet (200, 20), vbRed
End Sub

Private Sub Form_Paint()
    n = n + 1
    lbl.Caption = CStr(n)
    If clicks = 4 Then DrawStyle = vbDash
    Line (at, 10)-(at + 8, 18), vbBlue, BF
    If clicks = 3 Then Debug.Print "in it "; What(at + 2); What(at - 28); What(100)
End Sub

Private Function What(x As Integer) As String
    Select Case Point(x, 14)
    Case vbBlue: What = "blue "
    Case vbGreen: What = "green "
    Case vbRed: What = "red "
    Case Else: What = "- "
    End Select
End Function

Private Sub Form_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Dim was As Integer
    clicks = clicks + 1
    Select Case clicks
    Case 1, 3, 4
        at = at + 30
    Case 2
        ' over what Paint drew, till it draws again
        Line (at, 10)-(at + 8, 18), vbGreen, BF
        Line (98, 10)-(108, 18), vbGreen, BF
        Debug.Print "drawn on "; What(at + 2); What(100)
    Case 5
        Cls
        Debug.Print "cleared "; What(at + 2); What(100)
    End Select
    was = n
    Refresh
    Debug.Print clicks; n - was; What(12); What(42); What(72); What(102); " "; Point(200, 20) = vbRed; lbl.Caption = CStr(n)
End Sub
