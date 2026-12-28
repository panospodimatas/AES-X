' warning: 9: box_Validate is not called: 'box' (TextBox) has no Validate event
Option Explicit

' (A13 V4) a WithEvents control's Sub for an event of VB6's that it has not got here: warned about; the other two
' are no such thing

Private WithEvents box As TextBox

Private Sub box_Validate(Cancel As Boolean)
End Sub

Private Sub box_Change()
End Sub

Private Sub box_Helper()
End Sub

Sub Main()
End Sub
