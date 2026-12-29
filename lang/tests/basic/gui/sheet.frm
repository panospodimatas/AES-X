Option Explicit

Private Sub Form_Activate()
    Debug.Print "  "; Caption; " active"
End Sub

Private Sub Form_Deactivate()
    Debug.Print "  "; Caption; " not active"
End Sub

Private Sub Form_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    Debug.Print "  "; Caption; " query"; UnloadMode
    Cancel = keep.Value = vbChecked
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Debug.Print "  "; Caption; " unload"
End Sub

Private Sub note_Change()
    Debug.Print "  "; Caption; ": "; note.Text
End Sub
