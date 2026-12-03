Attribute VB_Name = "Listener"
Option Explicit

' A class with a WithEvents field
Private WithEvents t As Ticker
Public Total As Long

Public Sub Attach(ByVal source As Ticker)
    Set t = source
End Sub

Private Sub t_Tick(ByVal n As Long, Cancel As Boolean)
    Total = Total + n
End Sub
