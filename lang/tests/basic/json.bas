Attribute VB_Name = "Module1"
Option Explicit

' JSON (A13 V6): Parse gives Dictionary and Collection, Stringify writes them back

Sub Main()
    Reads
    Numbers
    Texts
    Writes
    Faults
    Deep
End Sub

Sub Reads()
    Dim d As Dictionary, k As Variant, x As Variant, j As New JSON
    Set d = JSON.Parse("{""name"": ""Ada"", ""born"": 1815, ""tags"": [""a"", 2, true, null, {""z"": 0.5}], ""none"": {}, ""empty"": []}")
    For Each k In d.Keys
        Debug.Print k & ": " & TypeName(d(k));
        If Not IsObject(d(k)) Then Debug.Print " " & d(k);
        Debug.Print
    Next
    For Each x In d("tags")
        Debug.Print TypeName(x) & " ";
    Next
    Debug.Print
    Debug.Print d("tags")(1) & " " & d("tags").Count & " " & d("tags")(5)("z") & " " & d("none").Count & " " & d("empty").Count
    d("tags")(5)("z") = 7
    Debug.Print JSON.Stringify(d)
    Debug.Print j.Parse(" 12 ") + 1 & " " & IsNull(j.Parse("null")) & " " & (j.Parse("true") = True) & " " & j.Parse("""x""")
    ' the last of two equal names stays, in the first one's place
    Debug.Print JSON.Stringify(JSON.Parse("{""a"":1,""b"":2,""a"":3,""A"":4}"))
End Sub

Sub Numbers()
    Dim s As Variant, v As Variant
    For Each s In Array("0", "-0", "7", "-2147483648", "2147483648", "9223372036854775807", "-9223372036854775808", "9223372036854775808", _
                        "1.0", "0.1", "-2.5e3", "1E-7", "3.141592653589793", "1e300")
        v = JSON.Parse(CStr(s))
        Debug.Print s & " " & TypeName(v) & " " & JSON.Stringify(v)
    Next
End Sub

Sub Texts()
    Dim s As String
    s = JSON.Parse("""a\""b\\c\/d\n\t\u0041\u00e9\u20ac\ud83d\ude00 " & ChrW(937) & """")
    Debug.Print Len(s) & " " & Replace(s, vbLf, "|")
    Debug.Print JSON.Stringify(s)
    Debug.Print JSON.Stringify("line" & vbCrLf & Chr(1) & Chr(8) & Chr(12) & """") & JSON.Stringify("")
End Sub

Sub Writes()
    Dim d As New Dictionary, c As New Collection, a(1 To 2, 0 To 2) As Integer, n() As Double, i As Integer, k As Integer
    For i = 1 To 2: For k = 0 To 2: a(i, k) = i * 10 + k: Next: Next
    ReDim n(1)
    n(0) = 1 / 3
    c.Add 1.5!
    c.Add CCur(12.3456)
    c.Add CDec("79228162514264337593543950335")
    c.Add CByte(200)
    c.Add 0.1!
    d.Add "when", #12/29/2026 1:02:03 PM#
    d.Add 5, Empty
    d.Add "list", c
    d.Add "grid", a
    d.Add "nums", n
    d.Add "nothing", Nothing
    d.Add "none", Array()
    d.Add "inner", New Dictionary
    Debug.Print JSON.Stringify(d)
    d.Remove "list"
    d("grid") = Array(1, Array(), Array("x"))
    Debug.Print JSON.Stringify(d, 2)
    Debug.Print Replace(JSON.Stringify(Array(1, 2), vbTab), vbTab, ">")
End Sub

Sub Faults()
    Dim s As Variant, v As Variant, f As Object
    On Error Resume Next
    For Each s In Array("", "{", "[1,]", "[1 2]", "{a:1}", "{""a"" 1}", "{""a"":1,}", "01", "1.", "-", "1e", "tru", "[1] x", """abc", """a\x""", """\u12g4""", _
                        "1e999", "[" & vbLf & "  1," & vbLf & "  }", """a" & vbTab & """")
        Err.Clear
        v = JSON.Parse(CStr(s))
        Debug.Print Err.Number & " " & Err.Description
    Next
    Err.Clear
    Debug.Print JSON.Stringify(New FileSystemObject)
    Debug.Print Err.Number & " " & Err.Description
    Err.Clear
    Set f = New Collection
    f.Add f
    Debug.Print JSON.Stringify(f)
    Debug.Print Err.Number & " " & Err.Description
    f.Remove 1
End Sub

Sub Deep()
    Dim v As Variant
    Set v = JSON.Parse(String(400, "[") & String(400, "]"))
    Debug.Print Len(JSON.Stringify(v))
    On Error Resume Next
    Set v = JSON.Parse(String(600, "["))
    Debug.Print Err.Description
End Sub
