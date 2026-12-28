Attribute VB_Name = "Loads"
Option Explicit

' Controls made while the program runs (A13 V4): elements of control arrays
' (Load, Unload), Controls.Add with WithEvents

Private WithEvents extra As CommandButton
Private WithEvents box As VB.TextBox
Private WithEvents tick As Timer

Private Sub cmd_Click(Index As Integer)
    Debug.Print "click"; Index; cmd(Index).Caption
    ' One that unloads itself in its own event
    If cmd(Index).Tag = "once" Then Unload cmd(Index)
End Sub

Private Sub opt_Click(Index As Integer)
    Debug.Print "option"; Index
End Sub

Private Sub txt_Change(Index As Integer)
    Debug.Print "change"; Index; txt(Index).Text
End Sub

Private Sub lst_Click(Index As Integer)
    Debug.Print "list"; Index; " "; lst(Index).Text
End Sub

Private Sub mnuRecent_Click(Index As Integer)
    Debug.Print "recent"; Index; mnuRecent(Index).Caption
End Sub

Private Sub extra_Click()
    Debug.Print "extra click "; extra.Caption
End Sub

Private Sub box_Change()
    Debug.Print "box change "; box.Text
End Sub

Private Sub box_KeyPress(KeyAscii As Integer)
    KeyAscii = 0
End Sub

Private Sub tick_Timer()
    Debug.Print "tick"
End Sub

Public Sub More()
    Dim i As Integer
    For i = 2 To 4
        Load cmd(i)
        cmd(i).Caption = "Button" & i
        cmd(i).Top = 10 + 30 * i
        Debug.Print cmd(i).Visible; cmd(i).Left; cmd(i).Width; cmd(i).ToolTipText; cmd(i).Index
        cmd(i).Visible = True
    Next
End Sub

Public Sub Extras()
    Set extra = Controls.Add("VB.CommandButton", "cmdExtra")
    extra.Caption = "Extra"
    extra.Move 5, 6, 70, 20
    Debug.Print extra.Visible; extra.Name; " "; TypeName(extra); extra.Left; extra.Top; extra.Width; extra.Height
    extra.Visible = True
    extra.Value = True
    Set box = Me.Controls.Add("VB.TextBox", "txtExtra", fra)
    box.Text = "abc"
    Debug.Print box.Container.Name; " "; Controls("txtExtra").Text
    Set tick = Controls.Add("VB.Timer", "tmrExtra")
    Debug.Print tick.Interval; TypeName(tick)
End Sub

Public Sub NoExtras()
    Controls.Remove "cmdExtra"
    On Error Resume Next
    Debug.Print extra.Caption
    Debug.Print Err.Number; Err.Description
    Err.Clear
    Set extra = Nothing
    Controls.Remove box
    Controls.Remove "txtExtra"
    Debug.Print Err.Number
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Debug.Print "unload"; Controls.Count
End Sub

Private Sub Form_Terminate()
    Debug.Print "terminate"
End Sub
