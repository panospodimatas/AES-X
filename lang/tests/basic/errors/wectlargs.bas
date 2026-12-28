' error: 8: box_KeyPress takes (KeyAscii As Integer)
Option Explicit

' (A13 V4) the handlers of a WithEvents control have its events' parameters, as a form's own have

Private WithEvents box As TextBox

Private Sub box_KeyPress()
End Sub

Sub Main()
End Sub
