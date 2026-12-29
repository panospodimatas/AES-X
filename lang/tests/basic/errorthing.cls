VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "errorthing"
Option Explicit

Public Id As Long

Private Sub Class_Terminate()
    Debug.Print "gone"; Id
End Sub

Public Sub Refuse(ByVal text As String)
    Dim me2 As errorthing
    Set me2 = Me
    Err.Raise 1100, , "no: " & text
End Sub
