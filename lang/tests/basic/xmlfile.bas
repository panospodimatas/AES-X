Attribute VB_Name = "Module1"
Option Explicit

' DOMDocument's Save and Load (A13 V6): the character set is the one the XML declaration names; what it has not is
' written &#n;

Function Bytes(f As String) As String
    Dim b() As Byte, i As Long, s As String
    Open f For Binary As #1
    ReDim b(0 To LOF(1) - 1)
    Get #1, , b
    Close #1
    For i = 0 To UBound(b)
        If b(i) >= 32 And b(i) < 127 Then s = s & Chr(b(i)) Else s = s & "~" & Right("0" & Hex(b(i)), 2)
    Next
    Bytes = s
End Function

Sub Main()
    Dim d As New DOMDocument, d2 As DOMDocument, n As IXMLDOMNode, e As IXMLDOMElement, s As Variant, b() As Byte
    d.async = False
    For Each s In Array("", "encoding='utf-8'", "encoding='UTF-16'", "encoding='iso-8859-1'", "encoding=""windows-1253"" standalone='yes'", "encoding='iso-8859-7'", "encoding='us-ascii'", "encoding='koi8-r'")
        If d.loadXML("<?xml version='1.0' " & s & "?><a b='" & ChrW(945) & ChrW(8364) & "'>" & ChrW(233) & ChrW(1078) & "x" & vbLf & "</a>") Then
            d.Save "test.xml"
            Debug.Print Bytes("test.xml")
            Set d2 = New DOMDocument
            Debug.Print d2.Load("test.xml") & " " & d2.url & " " & (d2.documentElement.Text = d.documentElement.Text) & " " & (d2.xml = d.xml) & " " & Replace(d2.xml, vbCr, "")
        Else
            Debug.Print d.parseError.reason
        End If
    Next
    ' a file without a declaration, with a mark; one of another set than it says is read as it says
    Open "test.xml" For Output As #1
    Print #1, ChrW(&HFEFF) & "<r><k n='1'/>" & ChrW(233) & "</r>";
    Close #1
    Debug.Print d.Load("test.xml") & " " & Replace(d.xml, vbCr, "") & " " & d.documentElement.childNodes.length
    Set e = d.selectSingleNode("//k")
    Set n = e
    Debug.Print n.nodeName & e.getAttribute("n") & TypeName(n) & " " & (TypeOf n Is IXMLDOMElement) & (TypeOf n Is IXMLDOMNode) & (TypeOf n Is IXMLDOMText) & (TypeOf n.nextSibling Is IXMLDOMText)
    b = StrConv("<z>1</z>", vbFromUnicode)
    Debug.Print d.Load(b) & d.documentElement.Text & " " & d.Load(d2) & d.documentElement.nodeName
    d.Save d2
    Debug.Print d2.documentElement.nodeName
    Open "test.xml" For Output As #1
    Print #1, "<?xml version='1.0' encoding='no-such'?><a/>";
    Close #1
    Debug.Print d.Load("test.xml") & " " & Replace(d.parseError.reason, vbCrLf, "")
    Debug.Print d.Load("nothere.xml") & " " & Hex(d.parseError.errorCode) & " " & (d.documentElement Is Nothing)
    Kill "test.xml"
    On Error Resume Next
    d.Save "nofolder/x/test.xml"
    Debug.Print Err.Number & " " & Err.Description
    Err.Clear
    Set e = d2
    Debug.Print Err.Number & " " & Err.Description
    Err.Clear
    d2.documentElement.appendChild d2.documentElement.Attributes
    Debug.Print Err.Number & " " & Err.Description
    Err.Clear
    d2.documentElement.appendChild Nothing
    Debug.Print Err.Number & " " & Err.Description
    ' a heavy one: 20000 elements, their text changed in place
    Dim i As Long, r As IXMLDOMElement
    d.loadXML "<r/>"
    Set r = d.documentElement
    For i = 1 To 20000
        Set e = d.createElement("i")
        e.setAttribute "n", i
        e.Text = "t" & i
        r.appendChild e
    Next
    Debug.Print r.childNodes.length & " " & d.selectNodes("//i[@n mod 1000 = 0]").length & " " & d.selectSingleNode("//i[. = 't19999']").Attributes(0).Text & " " & Len(d.xml)
    For i = 1 To 100000
        e.Text = "value " & i
    Next
    Debug.Print e.xml
End Sub
