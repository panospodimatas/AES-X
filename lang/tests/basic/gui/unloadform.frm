Option Explicit

Private Sub Form_Load()
    Debug.Print "load"
    Unload Me
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Debug.Print "unload"
End Sub
