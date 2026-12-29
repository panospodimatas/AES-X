Attribute VB_Name = "Module1"
Option Explicit

' XMLHTTP (A13 V6). The server is this program too, started again with an argument: a Winsock's
' modules: HttpServer.cls HttpTalk.cls
' not: web tos

Const PORTFILE = "http-port.txt"

Private base As String

Sub Main()
    Dim t As Double, s As String
    If Command$ = "serve" Then
        Serve
        Exit Sub
    End If
    If Dir$(PORTFILE) <> "" Then Kill PORTFILE
    Shell """" & App.Path & "/" & App.EXEName & """ serve", vbHide
    t = Timer
    Do While s = "" And Timer - t < 20
        DoEvents
        If Dir$(PORTFILE) <> "" Then
            If FileLen(PORTFILE) > 2 Then
                Open PORTFILE For Input As #1
                Line Input #1, s
                Close #1
            End If
        End If
    Loop
    base = "http://127.0.0.1:" & s
    Client
    Kill PORTFILE
End Sub

Sub Serve()
    Dim s As New HttpServer, t As Double
    s.Start
    Open PORTFILE For Output As #1
    Print #1, CStr(s.ws.LocalPort)
    Close #1
    t = Timer
    Do Until s.Quit And s.Busy = 0 Or Timer - t > 60
        DoEvents
    Loop
End Sub

Function Asked(h, ByVal method As String, ByVal path As String, Optional body)
    h.Open method, base & path, False
    If IsMissing(body) Then h.Send Else h.Send body
    Asked = h.Status & " " & h.StatusText & " [" & Replace(h.ResponseText, vbCrLf, "|") & "]"
End Function

Sub Client()
    Dim h As New XMLHTTP, w As New WinHttpRequest, d As DOMDocument, b() As Byte, i As Integer, s As String, v
    Debug.Print h.ReadyState & " " & TypeName(h)
    Debug.Print Asked(h, "GET", "/hello") & " " & h.ReadyState & " " & h.GetResponseHeader("content-type") & " [" & h.GetResponseHeader("none") & "]"
    Debug.Print Replace(h.GetAllResponseHeaders, vbCrLf, "|")
    Debug.Print Asked(h, "GET", "/echo/a b?q=" & ChrW(233) & "#there")
    h.Open "post", base & "/echo", False
    h.SetRequestHeader "Content-Type", "text/plain"
    h.SetRequestHeader "X-One", "1"
    h.Send "h" & ChrW(233) & "llo"
    Debug.Print Replace(h.ResponseText, vbCrLf, "|")
    ReDim b(0 To 2)
    b(1) = 200
    b(2) = 10
    Debug.Print Asked(h, "PUT", "/hex", b)
    Debug.Print Asked(h, "GET", "/chunked")
    Debug.Print Asked(h, "GET", "/redirect") & " " & Asked(h, "GET", "/missing")
    Debug.Print Asked(h, "POST", "/redirect", "lost") & " " & Asked(h, "POST", "/redirect307", "kept")
    Debug.Print Asked(h, "HEAD", "/hello") & " " & h.GetResponseHeader("Content-Length") & " " & Asked(h, "GET", "/nothing") & " " & TypeName(h.ResponseBody)
    Debug.Print Asked(h, "GET", "/greek")
    b = h.ResponseBody
    For i = 0 To UBound(b)
        s = s & Hex$(b(i)) & " "
    Next
    Debug.Print s
    Debug.Print Asked(h, "GET", "/cookie") & Asked(h, "GET", "/echo")
    Debug.Print Asked(h, "GET", "/secret")
    h.Open "GET", base & "/secret", False, "joe", "pass word"
    h.Send
    Debug.Print h.Status & h.ResponseText
    Debug.Print Asked(h, "GET", "/xml")
    Set d = h.ResponseXML
    Debug.Print d.documentElement.getAttribute("n") & d.documentElement.Text
    Set d = New DOMDocument
    d.async = False
    Debug.Print d.Load(base & "/xml") & " " & d.selectSingleNode("//c").Text & " " & d.Load(base & "/missing") & " " & d.parseError.reason
    d.loadXML "<ask><this/></ask>"
    h.Open "POST", base & "/echo"
    h.Send d
    Debug.Print Replace(h.ResponseText, vbCrLf, "|")
    Debug.Print Len(Asked(h, "GET", "/big"))

    w.Option(WinHttpRequestOption_EnableRedirects) = False
    w.Option(WinHttpRequestOption_UserAgentString) = "me"
    Debug.Print Asked(w, "GET", "/redirect") & w.GetResponseHeader("Location")
    Debug.Print Asked(w, "GET", "/agent") & w.WaitForResponse(5)

    On Error Resume Next
    Set h = New XMLHTTP
    h.Send
    Say
    v = h.Status
    Say
    h.Open "GET", "ftp://127.0.0.1/"
    Say
    h.Open "GET", "http://127.0.0.1:99999/"
    Say
    h.Open "GET", base & "/hello"
    h.SetRequestHeader "Bad Name", "x"
    Say
    h.SetRequestHeader "X", "a" & vbCrLf & "Y: b"
    Say
    v = h.Status
    Say
    For Each v In Array("/loop", "/junk", "/cut", "/drop")
        h.Open "GET", base & v
        h.Send
        Say
    Next
    h.Open "GET", "http://no-such-host.invalid/"
    h.Send
    Say
    h.SetTimeouts 0, 1000, 1000, 300
    h.Open "GET", base & "/slow"
    h.Send
    Say
    w.Option(WinHttpRequestOption_SslErrorIgnoreFlags) = 13056
    Say
    h.Open "GET", base & "/quit"
    h.Send
    Say
    Debug.Print h.Status
    h.Open "GET", "http://127.0.0.1:1/"
    h.SetTimeouts 0, 5000, 5000, 5000
    h.Send
    Say
End Sub

Sub Say()
    Debug.Print Err.Number & " " & Err.Description
    Err.Clear
End Sub
