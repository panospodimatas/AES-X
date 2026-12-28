Option Explicit

' A class that hears a control: a form's own, and one that takes it away in its event

Public WithEvents Button As CommandButton
Public Name As String
Public Leave As Boolean

Private Sub Button_Click()
    Debug.Print Name; " hears "; Button.Caption
    If Leave Then Set Button = Nothing
End Sub
