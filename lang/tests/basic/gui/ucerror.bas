' modules: ucbad.frm ucgood.frm meter.ctl picky.ctl
' hidden: 300
Option Explicit

' A13 V7: errors in a user control's code and in its form's handlers go on to who asked, and nothing stays behind

Private Sub Bad()
    On Error Resume Next
    ucbad.Show
    Debug.Print "shown: "; Err.Number; Err.Description
End Sub

Private Sub Good()
    Dim f As New ucgood
    On Error Resume Next
    f.Show
    f.Meter1.Value = 200
    Debug.Print "set: "; Err.Number; f.Meter1.Value
    Err.Clear
    f.Meter1.Press
    Debug.Print "pressed: "; Err.Number
    Err.Clear
    f.Meter1.Value = 7
    Debug.Print "changed: "; Err.Number
    Err.Clear
    f.Controls.Remove "Meter1"
    Debug.Print "removed: "; Err.Number
    Unload f
End Sub

Sub Main()
    Bad
    Good
    Debug.Print Forms.Count
    Debug.Print "one still shown at the program's end"
    ucgood.Show
End Sub
