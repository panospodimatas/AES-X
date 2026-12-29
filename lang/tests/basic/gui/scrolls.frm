VERSION 5.00
Begin VB.Form scrolls
   Caption         =   "Scroll bars"
End
Attribute VB_Name = "Scrolls"
Option Explicit

' A13 V7: VB6's scroll bars and lines (scrollstest.bas, scrollsinput.bas)

Private Sub across_Change()
    Debug.Print "across changed:"; across.Value
End Sub

Private Sub across_Scroll()
    Debug.Print "across scrolls"
End Sub

Private Sub upright_Change()
    Debug.Print "upright changed:"; upright.Value
End Sub

Private Sub upright_Scroll()
    Debug.Print "upright scrolls:"; upright.Value
End Sub

Private Sub vol_Change()
    Debug.Print "vol changed:"; vol.Value
End Sub

Private Sub under_Click()
    Debug.Print "under clicked"
End Sub
