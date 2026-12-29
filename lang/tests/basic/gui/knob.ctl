Option Explicit

' A user control drawn on by its own code: it takes the focus itself, its keys and its mouse

Public Event Turned(ByVal By As Integer)
Private n As Integer

Private Sub UserControl_Paint()
    UserControl.Line (0, 0)-(ScaleWidth - 1, ScaleHeight - 1), vbBlue, B
End Sub

Private Sub UserControl_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "knob down at"; X; Y; Hex(UserControl.BackColor)
End Sub

Private Sub UserControl_KeyDown(KeyCode As Integer, Shift As Integer)
    If KeyCode = vbKeyUp Then n = n + 1: RaiseEvent Turned(1)
End Sub

Private Sub UserControl_KeyPress(KeyAscii As Integer)
    Debug.Print "knob key "; Chr(KeyAscii)
End Sub

Private Sub UserControl_GotFocus()
    Debug.Print "knob got it"
End Sub

Private Sub UserControl_LostFocus()
    Debug.Print "knob lost it"
End Sub

Private Sub UserControl_EnterFocus()
    Debug.Print "knob enter"
End Sub

Private Sub UserControl_ExitFocus()
    Debug.Print "knob exit"
End Sub
