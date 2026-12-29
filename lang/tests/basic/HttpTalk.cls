VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "HttpTalk"
Option Explicit

' http.bas's server: one connection, one request

Public WithEvents ws As New Winsock
Public Owner As HttpServer
Private asked As String
Private raw() As Byte
Private count As Long

Private Sub ws_Close()
    Finish
End Sub

Private Sub Finish()
    If Owner Is Nothing Then Exit Sub
    ws.Close
    Owner.Busy = Owner.Busy - 1
    Set Owner = Nothing
End Sub

Private Function Header(ByVal name As String) As String
    Dim l
    For Each l In Split(asked, vbCrLf)
        If LCase$(Left$(l, Len(name) + 1)) = LCase$(name) & ":" Then Header = Trim$(Mid$(l, Len(name) + 2))
    Next
End Function

Private Sub ws_DataArrival(ByVal bytesTotal As Long)
    Dim b() As Byte, i As Long, at As Long
    ws.GetData b
    ReDim Preserve raw(0 To count + UBound(b))
    For i = 0 To UBound(b)
        raw(count + i) = b(i)
    Next
    count = count + UBound(b) + 1
    For i = 3 To count - 1
        If raw(i) = 10 And raw(i - 1) = 13 And raw(i - 2) = 10 And raw(i - 3) = 13 Then
            at = i + 1
            Exit For
        End If
    Next
    If at = 0 Then Exit Sub
    asked = ""
    For i = 0 To at - 1
        asked = asked & Chr$(raw(i))
    Next
    If count - at < Val(Header("Content-Length")) Then Exit Sub
    Answer at
End Sub

Private Sub Reply(ByVal status As String, ByVal head As String, ByVal body As String)
    ws.SendData "HTTP/1.1 " & status & vbCrLf & head
    ' (the length in bytes: what goes out is UTF-8)
    ws.SendData "Content-Length: " & Utf8Length(body) & vbCrLf & vbCrLf & IIf(Left$(asked, 5) = "HEAD ", "", body)
End Sub

Private Function Utf8Length(ByVal s As String) As Long
    Dim i As Long, c As Long
    For i = 1 To Len(s)
        c = AscW(Mid$(s, i, 1)) And &HFFFF&
        Utf8Length = Utf8Length + IIf(c < &H80, 1, IIf(c < &H800, 2, 3))
    Next
End Function

Private Sub Answer(ByVal at As Long)
    Dim path As String, body As String, i As Long, h As Variant, s As String
    path = Split(Split(asked, " ")(1), "?")(0)
    For i = at To count - 1
        body = body & IIf(path = "/hex", Hex$(raw(i)) & " ", Chr$(raw(i)))
    Next
    Select Case path
        Case "/hello"
            Reply "200 Fine", "Content-Type: text/plain" & vbCrLf & "X-Two:   a  b  " & vbCrLf & "X-Two: c" & vbCrLf, "Hello, world"
        Case "/echo", "/echo/a%20b", "/hex"
            s = Split(asked, " HTTP/")(0)
            For Each h In Array("Accept", "Content-Type", "Content-Length", "X-One", "Cookie")
                If Header(h) <> "" Then s = s & vbCrLf & h & ": " & Header(h)
            Next
            Reply "200 OK", "Content-Type: text/plain; charset=utf-8" & vbCrLf, s & vbCrLf & body
        Case "/agent"
            Reply "200 OK", "", Header("User-Agent")
        Case "/chunked"
            ws.SendData "HTTP/1.1 200 OK" & vbCrLf & "Transfer-Encoding: chunked" & vbCrLf & vbCrLf & "4" & vbCrLf & "one " & vbCrLf & "00A;x=y" & vbCrLf & "two three!" & vbCrLf
            ws.SendData "0" & vbCrLf & "X-Late: 1" & vbCrLf & vbCrLf
        Case "/redirect"
            Reply "302 Found", "Location: /echo?from" & vbCrLf, "go on"
        Case "/redirect307"
            Reply "307 Temporary Redirect", "Location: echo?from#x" & vbCrLf, ""
        Case "/loop"
            Reply "301 Moved", "Location: /loop" & vbCrLf, ""
        Case "/nothing"
            ws.SendData "HTTP/1.1 204 Nothing" & vbCrLf & vbCrLf
        Case "/greek"
            Dim g() As Byte
            ws.SendData "HTTP/1.0 200 OK" & vbCrLf & "Content-Type: text/plain; charset=""ISO-8859-7""" & vbCrLf & vbCrLf
            ReDim g(0 To 3)
            g(0) = &HC3
            g(1) = &HE5
            g(2) = &HE9
            g(3) = &HDC
            ws.SendData g
        Case "/cookie"
            Reply "200 OK", "Set-Cookie: a=1; Path=/" & vbCrLf & "Set-Cookie: b=2; Path=/other" & vbCrLf & "Set-Cookie: c=3; HttpOnly" & vbCrLf & _
                  "Set-Cookie: d=4; Max-Age=0" & vbCrLf & "Set-Cookie: e=5; Expires=Wed, 21 Oct 2015 07:28:00 GMT" & vbCrLf & "Set-Cookie: f=6; Secure" & vbCrLf & _
                  "Set-Cookie: g=7; Domain=example.com" & vbCrLf, "set"
        Case "/secret"
            If Header("Authorization") = "Basic am9lOnBhc3Mgd29yZA==" Then
                Reply "200 OK", "", "come in"
            Else
                Reply "401 Who", "WWW-Authenticate: Basic realm=""x""" & vbCrLf, "no: " & Header("Authorization")
            End If
        Case "/xml"
            Reply "200 OK", "Content-Type: text/xml" & vbCrLf, "<r n='1'><c>" & ChrW$(233) & "</c></r>"
        Case "/big"
            Reply "200 OK", "", String$(300000, "x")
        Case "/junk"
            ws.SendData "this is no HTTP" & vbCrLf & vbCrLf
        Case "/cut"
            ws.SendData "HTTP/1.1 200 OK" & vbCrLf & "Content-Length: 100" & vbCrLf & vbCrLf & "short"
        Case "/drop"
        Case "/slow"
            Exit Sub
        Case "/quit"
            Owner.Quit = True
            Reply "200 OK", "", "bye"
        Case Else
            Reply "404 Not Found", "", "no " & path
    End Select
    Finish
End Sub
