VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "onerrorthing"
Option Explicit

Public Id As Long

Private Sub Class_Terminate()
    Debug.Print "gone"; Id
End Sub
