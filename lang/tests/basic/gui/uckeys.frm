Option Explicit

Private Sub first_GotFocus()
    Debug.Print "first got it, "; ActiveControl.Name
End Sub

Private Sub Field1_GotFocus()
    Debug.Print "Field1 got it, "; ActiveControl.Name
End Sub

Private Sub Field1_LostFocus()
    Debug.Print "Field1 lost it"
End Sub

Private Sub Field1_Changed()
    Debug.Print "changed: "; Field1.Text
End Sub

Private Sub Knob1_Turned(ByVal By As Integer)
    Debug.Print "turned"; By
End Sub

Private Sub Knob1_GotFocus()
    Debug.Print "Knob1 has it, "; ActiveControl.Name
End Sub

'  (a press on a picture box or a shape changes nothing of theirs; what Paint draws asks for no Paint)
Private Sub pic_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "pic"; Button; Hex(pic.BackColor)
End Sub

Private Sub pic_Paint()
    pic.Line (2, 2)-(20, 20), vbRed, B
End Sub

Private Sub oval_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "oval"; Button; oval.Shape
End Sub

Private Sub done_Click()
    Debug.Print "done"
    Field1.SetFocus
    Debug.Print ActiveControl.Name
    Unload Me
End Sub
