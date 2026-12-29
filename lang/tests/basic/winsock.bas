Attribute VB_Name = "Module1"
Option Explicit

' Winsock (A13 V6): a server and its clients in one program, over 127.0.0.1
' modules: Peer.cls
' not: web tos

Sub WaitTill(ByVal what As Integer, a As Peer, ByVal n As Long)
    Dim t As Double
    t = Timer
    Do While Timer - t < 10
        DoEvents
        Select Case what
            Case 0: If a.ws.State = sckConnected Then Exit Do
            Case 1: If Len(a.Got) >= n Then Exit Do
            Case 2: If a.ws.State = sckClosed Then Exit Do
            Case 3: If a.Bytes >= n Then Exit Do
            Case 4: If Not a.Taken Is Nothing Then Exit Do
        End Select
    Loop
    If Timer - t >= 10 Then Debug.Print "too long: " & what & " " & a.Title
End Sub

Sub Show(a As Peer)
    Debug.Print a.Title & ": " & a.Log & " [" & a.Got & "]"
    a.Log = ""
    a.Got = ""
End Sub

Sub Main()
    Dim server As New Peer, client As New Peer, other As New Peer, i As Long, b() As Byte, port As Long
    server.Title = "server"
    server.Echo = True
    client.Title = "client"
    Debug.Print client.ws.State & " " & client.ws.Protocol & " " & client.ws.LocalPort & " [" & client.ws.RemoteHost & "] " & client.ws.RemotePort & " " & TypeName(client.ws)
    ' (127.0.0.1 alone: no firewall asks)
    server.ws.Bind 0, "127.0.0.1"
    Debug.Print server.ws.State;
    server.ws.Listen
    port = server.ws.LocalPort
    Debug.Print server.ws.State & " " & (port > 0)

    client.ws.Connect "localhost", port
    Debug.Print client.ws.State
    WaitTill 0, client, 0
    WaitTill 4, server, 0
    client.ws.SendData "h" & ChrW(233) & "llo " & ChrW(8364)
    WaitTill 1, client, 7
    Debug.Print client.ws.RemoteHostIP & " " & (client.ws.RemotePort = port) & " " & client.ws.RemoteHost & " " & (server.Taken.ws.LocalPort = port) & " " & _
                (server.Taken.ws.RemotePort = client.ws.LocalPort) & " " & client.ws.BytesReceived & " " & (client.ws.SocketHandle > 0) & " " & client.ws.LocalIP
    Show client
    Show server.Taken

    ' in many pieces: nothing lost, no character cut
    server.Taken.Echo = False
    For i = 1 To 500
        client.ws.SendData "line " & i & ChrW(945) & ChrW(8364) & vbLf
    Next
    client.ws.Close
    Debug.Print client.ws.State
    WaitTill 2, server.Taken, 0
    Debug.Print Len(server.Taken.Got) & " " & UBound(Split(server.Taken.Got, vbLf)) & " " & Split(server.Taken.Got, vbLf)(499) & " " & InStr(server.Taken.Got, ChrW(65533))
    server.Taken.Got = ""
    Show server.Taken
    Show server

    ' two megabytes there and back
    server.Raw = True
    client.Raw = True
    Set server.Taken = Nothing
    client.ws.Connect "127.0.0.1", port
    WaitTill 0, client, 0
    WaitTill 4, server, 0
    ReDim b(0 To 2097151)
    For i = 0 To UBound(b) Step 1000
        b(i) = (i \ 1000) And 255
    Next
    client.ws.SendData b
    WaitTill 3, client, 2097152
    Debug.Print client.Bytes & " " & server.Taken.Bytes
    server.Taken.ws.Close
    WaitTill 2, client, 0
    Show client

    ' refused, no such host, wrong state
    server.Refuse = True
    client.ws.Connect "127.0.0.1", port
    WaitTill 0, client, 0
    WaitTill 2, client, 0
    Show client
    server.ws.Close
    client.ws.Connect "127.0.0.1", port
    WaitTill 2, client, 0
    Show client
    client.ws.Connect "no-such-host.invalid", 80
    WaitTill 2, client, 0
    Show client
    On Error Resume Next
    client.ws.SendData "x"
    Debug.Print Err.Number & " " & Err.Description
    Err.Clear
    client.ws.Accept 12345
    Debug.Print Err.Number & " " & Err.Description
    Err.Clear
    client.ws.RemotePort = 70000
    Debug.Print Err.Number & " " & Err.Description
    Err.Clear
    client.ws.Bind 0, "127.0.0.1"
    client.ws.Listen
    client.ws.Listen
    Debug.Print Err.Number & " " & client.ws.State
    Err.Clear
    other.ws.Bind client.ws.LocalPort, "127.0.0.1"
    Debug.Print Err.Number & " " & Err.Description & " " & other.ws.State
    Err.Clear
    On Error GoTo 0
    client.ws.Close
    Datagrams
End Sub

Sub Datagrams()
    Dim a As New Peer, b As New Peer, s As String, n As Long, w As New Socket
    a.Title = "a"
    b.Title = "b"
    a.ws.Protocol = sckUDPProtocol
    b.ws.Protocol = sckUDPProtocol
    a.ws.Bind 0, "127.0.0.1"
    b.ws.Bind 0, "127.0.0.1"
    a.ws.RemoteHost = "127.0.0.1"
    a.ws.RemotePort = b.ws.LocalPort
    a.ws.SendData "one,"
    a.ws.SendData "two,"
    WaitTill 1, b, 8
    Debug.Print b.ws.State & " " & (b.ws.RemotePort = a.ws.LocalPort) & " " & b.ws.RemoteHostIP
    b.ws.SendData "back"
    WaitTill 1, a, 4
    Show a
    Show b
    w.Protocol = sckUDPProtocol
    w.Bind , "127.0.0.1"
    a.ws.RemotePort = w.LocalPort
    a.ws.SendData 123456&
    Do While w.BytesReceived = 0
        DoEvents
    Loop
    w.PeekData s, , 1
    w.GetData n
    Debug.Print n & " " & s & " " & w.BytesReceived & " " & Len(w.LocalHostName) / Len(w.LocalHostName)
End Sub
