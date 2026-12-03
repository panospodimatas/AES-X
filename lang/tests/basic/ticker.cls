Attribute VB_Name = "Ticker"
Option Explicit

' Events: a ByRef argument comes back from the handler
Public Event Tick(ByVal n As Long, Cancel As Boolean)
Public Event Done(ByVal message As String)

Public Sub Run(ByVal times As Long)
    Dim i As Long, halt As Boolean
    For i = 1 To times
        RaiseEvent Tick(i, halt)
        If halt Then Exit For
    Next
    RaiseEvent Done("finished at " & i)
End Sub
