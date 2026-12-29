Option Explicit

Private Sub Meter1_Click()
    Err.Raise 5
End Sub

Private Sub Meter1_Changed(ByVal Was As Integer, Cancel As Boolean)
    Err.Raise 6
End Sub

Private Sub Form_Terminate()
    Debug.Print "form gone"
End Sub
