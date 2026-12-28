VERSION 5.00
Begin VB.Form keys
   Caption         =   "Keys"
End
Attribute VB_Name = "Keys"
Option Explicit

Public Ticks As Long
Public Clicks As Long

Private Sub tmr_Timer()
    Dim n As Integer
    Ticks = Ticks + 1
    n = DoEvents()              ' (does not start this one again)
End Sub

Private Sub cmdGo_Click()
    Clicks = Clicks + 1
    Debug.Print "go"; Clicks; Screen.ActiveControl.Name
End Sub

Private Sub mnuSave_Click()
    Debug.Print "save"
End Sub
