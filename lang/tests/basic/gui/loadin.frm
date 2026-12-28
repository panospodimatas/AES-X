Attribute VB_Name = "Loadin"
Option Explicit

' (A13 V4) controls made while the form loads, clicked, typed in and chosen from a menu; one unloads itself

Private WithEvents box As TextBox
Private WithEvents lab As Label

Private Sub Form_Load()
    Dim i As Integer
    For i = 1 To 2
        Load cmd(i)
        cmd(i).Move 10 + 100 * i, 10
        cmd(i).Caption = "No " & i
        cmd(i).Visible = True
        Load mnuRecent(i)
        mnuRecent(i).Caption = "file " & i
        mnuRecent(i).Visible = True
    Next
    Set box = Controls.Add("VB.TextBox", "txtNew")
    box.Move 10, 60, 100, 23
    box.Visible = True
    Set lab = Controls.Add("VB.Label", "lblNew")
    lab.Move 150, 60, 100, 20
    lab.Caption = "a label"
    lab.Visible = True
End Sub

Private Sub cmd_Click(Index As Integer)
    Debug.Print "click"; Index; cmd(Index).Caption
    If Index = 1 Then Unload cmd(Index)
    Debug.Print cmd.Count; Controls.Count
End Sub

Private Sub cmd_MouseDown(Index As Integer, Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "down"; Index; Button; X; Y
End Sub

Private Sub mnuRecent_Click(Index As Integer)
    Debug.Print "recent"; Index; mnuRecent(Index).Caption
    If Index > 0 Then Unload mnuRecent(Index)
End Sub

Private Sub mnuQuit_Click()
    Debug.Print "quit"
End Sub

Private Sub box_GotFocus()
    Debug.Print "box focus"
End Sub

Private Sub box_KeyPress(KeyAscii As Integer)
    KeyAscii = Asc(UCase(Chr(KeyAscii)))
    If KeyAscii = Asc("X") Then KeyAscii = 0
End Sub

Private Sub box_KeyDown(KeyCode As Integer, Shift As Integer)
    Debug.Print "key"; KeyCode; Shift
End Sub

Private Sub box_Change()
    Debug.Print "box "; box.Text
End Sub

Private Sub lab_Click()
    Debug.Print "label click"
End Sub

Private Sub lab_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "label up"; Button; X; Y
End Sub

Private Sub Form_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    If Button = vbRightButton Then PopupMenu mnuFile
End Sub
