VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Peer"
Option Explicit

' winsock.bas's: one Winsock, what happens to it written down

Public WithEvents ws As Winsock
Public Title As String
Public Log As String
Public Got As String
Public Echo As Boolean
Public Taken As Peer
Public Refuse As Boolean
Public Bytes As Long
Public Raw As Boolean

Private Sub Class_Initialize()
    Set ws = New Winsock
End Sub

Private Sub ws_Connect()
    Log = Log & "Connect " & ws.State & ";"
End Sub

Private Sub ws_ConnectionRequest(ByVal requestID As Long)
    Log = Log & "Request;"
    If Refuse Then Exit Sub
    Set Taken = New Peer
    Taken.Title = "accepted"
    Taken.Echo = Echo
    Taken.Raw = Raw
    Taken.ws.Accept requestID
    Log = Log & "accepted " & Taken.ws.State & " " & Taken.ws.RemoteHostIP & ";"
End Sub

Private Sub ws_DataArrival(ByVal bytesTotal As Long)
    Dim s As String, b() As Byte
    If Raw Then
        ws.GetData b
        Bytes = Bytes + UBound(b) + 1
        If Echo Then ws.SendData b
        Exit Sub
    End If
    ws.PeekData s
    If Len(s) = 0 And bytesTotal > 3 Then Log = Log & "nothing?;"
    ws.GetData s, vbString
    Got = Got & s
    If Echo Then ws.SendData UCase(s)
End Sub

Private Sub ws_Close()
    Log = Log & "Close " & ws.State & ";"
    ws.Close
End Sub

Private Sub ws_Error(ByVal Number As Integer, Description As String, ByVal Scode As Long, ByVal Source As String, ByVal HelpFile As String, ByVal HelpContext As Long, CancelDisplay As Boolean)
    Log = Log & "Error " & Number & " " & Description & " " & Scode & " " & ws.State & ";"
    ws.Close
End Sub
