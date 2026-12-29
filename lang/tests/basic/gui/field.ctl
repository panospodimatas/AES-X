Option Explicit

' A user control of a label and two edits: the focus goes to them, its form hears of it as a whole

Public Event Changed()

Public Property Get Text() As String
    Text = a.Text & "," & b.Text
End Property

Public Property Let Text(ByVal s As String)
    a.Text = s
End Property

Private Sub a_Change()
    RaiseEvent Changed
End Sub

Private Sub UserControl_EnterFocus()
    Debug.Print "field enter"
End Sub

Private Sub UserControl_ExitFocus()
    Debug.Print "field exit "; Text
End Sub

Private Sub UserControl_GotFocus()
    Debug.Print "never: its edits take the focus"
End Sub

Private Sub go_Click()
    Debug.Print "go in "; Ambient.DisplayName; " "; ActiveControl.Name
End Sub
