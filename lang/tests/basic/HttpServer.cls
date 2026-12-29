VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "HttpServer"
Option Explicit

' http.bas's server: an HttpTalk for each connection

Public WithEvents ws As New Winsock
Public Quit As Boolean
Public Busy As Integer
Private talks As New Collection

Public Sub Start()
    ws.Bind 0, "127.0.0.1"
    ws.Listen
End Sub

Private Sub ws_ConnectionRequest(ByVal requestID As Long)
    Dim t As New HttpTalk
    Set t.Owner = Me
    Busy = Busy + 1
    t.ws.Accept requestID
    talks.Add t
End Sub
