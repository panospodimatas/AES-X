VERSION 5.00
Begin VB.Form owns
   Caption         =   "Controls"
End
Attribute VB_Name = "Owns"
Option Explicit

' A13 V3: each control's own members (ownstest.bas)

Private Sub txt_Change()
    Debug.Print "txt changed: "; txt.Text
End Sub

Private Sub lst_Click()
    Debug.Print "lst click"; lst.ListIndex
End Sub

Private Sub many_Click()
    Debug.Print "many click"; many.SelCount
End Sub

Private Sub tabs_Click()
    Debug.Print "tabs click"; tabs.Tab
End Sub
