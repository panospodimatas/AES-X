Option Explicit

Public Hold As Boolean

Private Sub Form_Load()
    Debug.Print "load: "; Meter1.Value; Meter1.Caption; " "; Meter1.Story
End Sub

Private Sub Meter1_Changed(ByVal Was As Integer, Cancel As Boolean)
    Debug.Print "Meter1:"; Was; "->"; Meter1.Value
    Cancel = Hold
End Sub

Private Sub Meter1_Click()
    Debug.Print "Meter1 clicked"
End Sub

Private Sub row_Changed(Index As Integer, ByVal Was As Integer, Cancel As Boolean)
    Debug.Print "row"; Index; ":"; Was; "->"; row(Index).Value
End Sub

Private Sub pair1_Ticked(ByVal Times As Long)
    Debug.Print "tick"; Times; tick.Enabled
    If Times = 2 Then Unload Me
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Debug.Print "unload"
End Sub
