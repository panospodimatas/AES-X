Attribute VB_Name = "Arrays"
Option Explicit

' A control array (opt(0) to opt(2), one handler with Index), Form_Resize, an
' edit's Change, KeyPress, GotFocus and LostFocus, a list box's DblClick

Private Sub Form_Load()
    Debug.Print "load"; opt.Count; opt.LBound; opt.UBound; opt(2).Caption; opt(1).Index
End Sub

Private Sub Form_Resize()
    Debug.Print "resize"
End Sub

Private Sub opt_Click(Index As Integer)
    Debug.Print "click"; Index; opt(Index).Caption
End Sub

Private Sub txt_Change()
    Debug.Print "change "; txt.Text
End Sub

Private Sub txt_KeyPress(KeyAscii As Integer)
    ' No x; capitals for the rest
    If KeyAscii = 120 Then
        KeyAscii = 0
    ElseIf KeyAscii >= 97 And KeyAscii <= 122 Then
        KeyAscii = KeyAscii - 32
    End If
End Sub

Private Sub txt_GotFocus()
    Debug.Print "got focus"
End Sub

Private Sub txt_LostFocus()
    Debug.Print "lost focus"
End Sub

Private Sub lst_DblClick()
    Debug.Print "dbl "; lst.Text
End Sub
