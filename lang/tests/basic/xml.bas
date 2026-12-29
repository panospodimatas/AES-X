Attribute VB_Name = "Module1"
Option Explicit

' DOMDocument (A13 V6): reading, writing and changing XML, as MSXML 6 does (its own run gave these results)

Sub P(s)
    Debug.Print Replace(Replace(Replace(s & "", vbCr, "\r"), vbLf, "\n"), vbTab, "\t")
End Sub

Function Doc(s)
    Dim d
    Set d = New DOMDocument
    d.async = False
    d.setProperty "ProhibitDTD", False
    If Not d.loadXML(s) Then P "not loaded: " & d.parseError.reason
    Set Doc = d
End Function

Function E_()
    If Err.Number <> 0 Then P "error: " & Replace(Err.Description, vbCrLf, "")
    Err.Clear
End Function

Sub Main()
    Kinds
    Blanks
    Building
    Moving
    Lists
    Names
    Texts
    Faults
    Refused
End Sub

Sub Kinds()
    Dim d, n, e
    Set d = New DOMDocument
    P "[" & d.xml & "] " & d.readyState & " " & d.nodeType & " " & d.nodeName & " " & d.nodeTypeString & " " & d.hasChildNodes & (d.documentElement Is Nothing)
    Set d = Doc("<?xml version=""1.0"" encoding=""utf-8""?>" & vbCrLf & "<a  b='1' c=""x&quot;'&lt;&gt;&amp;y"">" & vbLf & _
                "  <b/> <c></c> t &lt; &gt; "" ' &#65;&#x42;<![CDATA[<z>]]><!-- hi --><?pi data ?>" & vbLf & "</a><!--end-->")
    P d.xml
    For Each n In d.childNodes
        P n.nodeType & " " & n.nodeTypeString & " " & n.nodeName & " [" & n.nodeValue & "] [" & n.xml & "] [" & n.text & "]"
    Next
    Set e = d.documentElement
    For Each n In e.childNodes
        P n.nodeType & " " & n.nodeTypeString & " " & n.nodeName & " [" & n.nodeValue & "] [" & n.xml & "] [" & n.text & "]"
    Next
    For Each n In e.attributes
        P n.nodeType & " " & n.nodeTypeString & " " & n.nodeName & " [" & n.nodeValue & "] [" & n.xml & "] [" & n.text & "]"
    Next
    P IsNull(e.nodeValue) & " " & e.tagName & " " & e.text & " " & IsNull(e.getAttribute("none")) & " " & e.getAttribute("b") & " " & TypeName(e.getAttribute("b"))
    P (e Is d.documentElement) & (e.parentNode Is d) & (e.ownerDocument Is d) & (d.ownerDocument Is Nothing) & (e.firstChild.nextSibling.previousSibling Is e.firstChild)
End Sub

Sub Blanks()
    Dim d, s, pw
    Set d = New DOMDocument
    For Each pw In Array(False, True)
        d.preserveWhiteSpace = pw
        For Each s In Array("<a><b>1</b> <c>2</c></a>", "<a> <b>1</b><c>2</c> </a>", "<a> x  y <b> 1 </b> z </a>", "<a>" & vbLf & "x" & vbCrLf & "<b/>" & vbTab & "y</a>", _
                            "<a><b> </b></a>", "<a>&#32;<b/>&#32;</a>", "<a>&#32;</a>", "<a>x<b/> <c/>y</a>", "<a><![CDATA[ ]]></a>", "<a><![CDATA[]]></a>", _
                            "<a xml:space='preserve'> <b/> x </a>", "<a xml:space='preserve'> <b xml:space='default'> <c/> </b> x </a>", "<a><!--c--> <b/></a>", _
                            "<a>x <!--c--> y</a>", "<a b='1" & vbLf & "2" & vbCrLf & "3" & vbTab & "4&#10;5'/>", "<a> </a>", "<a>" & vbLf & "</a>", "<a><?p?><?q  x y ?></a>", _
                            "<?xml version='1.0'?>" & vbLf & "<!--c--><a/>" & vbLf, "<!--c-->" & vbLf & vbLf & " <a/> <!--d-->", "<a><c>x</c> <b/> <b/> <c>y</c></a>", _
                            "<a><c>x</c> <b> </b> <c>y</c></a>", "<a><c>x</c> <b> z </b> <c>y</c></a>", "<a>x<b> <c>y</c></b></a>", "<a>x<b><c>y</c> </b>z</a>")
            d.loadXML s
            P d.xml & " [" & d.documentElement.text & "] " & d.documentElement.childNodes.length & d.childNodes.length
        Next
    Next
End Sub

Sub Building()
    Dim d, e, n, f, x
    Set d = New DOMDocument
    Set d.documentElement = d.createElement("root")
    P d.xml
    Set d.documentElement = d.createElement("root2")
    Set e = d.documentElement
    d.insertBefore d.createProcessingInstruction("xml", "version='1.0' encoding='utf-8'"), e
    P d.xml & d.firstChild.nodeName & " " & d.firstChild.nodeValue & " " & d.childNodes.length
    e.appendChild d.createTextNode("t1")
    e.appendChild d.createTextNode("t2")
    e.appendChild d.createCDATASection("cd<")
    e.appendChild d.createComment("cm")
    P e.xml & " " & e.childNodes.length & " " & e.text
    e.normalize
    P e.childNodes.length & e.firstChild.nodeValue
    Set f = d.createDocumentFragment()
    f.appendChild d.createElement("f1")
    f.appendChild d.createElement("f2")
    Set x = e.insertBefore(f, e.firstChild)
    P e.xml & " " & f.childNodes.length & " " & (x Is f)
    Set n = d.createElement("new")
    e.appendChild n
    n.setAttribute "q", 5
    n.setAttribute "r", "a<b>&""c'" & vbTab & vbLf & "."
    n.text = "x<y>&""z'" & vbCrLf & "q"
    P n.xml
    n.setAttribute "q", "six"
    n.text = ""
    P n.xml & n.childNodes.length
    n.text = "abc"
    P n.xml & n.childNodes.length & " " & e.cloneNode(False).xml & " " & e.cloneNode(True).xml & (e.cloneNode(True).parentNode Is Nothing)
    Set x = e.replaceChild(d.createElement("z"), n)
    P (x Is n) & (n.parentNode Is Nothing) & e.lastChild.xml
    Set x = d.cloneNode(True)
    P x.xml & (x.documentElement Is e)
    P d.selectNodes("//f1").length & e.firstChild.nodeTypedValue & "."
End Sub

Sub Moving()
    Dim d, d2, n, e
    Set d = Doc("<a>" & vbLf & "  <b/>" & vbLf & "  <c/>" & vbLf & "</a>")
    Set e = d.documentElement
    Set n = e.removeChild(e.firstChild)
    P d.xml
    e.appendChild n
    P d.xml
    e.insertBefore d.createElement("z"), e.firstChild
    P d.xml
    e.appendChild e.firstChild
    P d.xml
    Set d2 = Doc("<other>1<k q='7'/></other>")
    Set n = d2.documentElement.lastChild
    e.appendChild n
    P d.xml & d2.xml & (n.ownerDocument Is d) & (n.parentNode Is e)
    ' the nodes stay good when their document goes
    Set d2 = Nothing
    Set d = Nothing
    P e.xml & " " & e.ownerDocument.documentElement.nodeName & n.getAttribute("q")
    Set e = Nothing
    P n.parentNode.childNodes.length & n.nodeName
End Sub

Sub Lists()
    Dim d, e, l, n, x, i
    Set d = Doc("<a><m/><n/><m/></a>")
    Set e = d.documentElement
    Set l = e.childNodes
    P l.length & l(0).nodeName & l.item(2).nodeName & (l.item(3) Is Nothing) & (l.item(-1) Is Nothing)
    e.appendChild d.createElement("m")
    P l.length
    Set l = d.selectNodes("//m")
    e.appendChild d.createElement("m")
    P l.length & d.getElementsByTagName("m").length & d.getElementsByTagName("*").length & e.getElementsByTagName("a").length
    Do
        Set n = l.nextNode
        If n Is Nothing Then Exit Do
        i = i + 1
    Loop
    l.reset
    P i & l.nextNode.nodeName
    e.setAttribute "z", 1
    e.setAttribute "y", 2
    Set l = e.attributes
    P l.length & l.getNamedItem("z").value & l.getNamedItem("y").nodeValue & l(0).name & " " & (l.getNamedItem("no") Is Nothing)
    Set x = d.createAttribute("w")
    x.value = "ww"
    l.setNamedItem x
    Set n = l.removeNamedItem("z")
    P n.xml & e.cloneNode(False).xml
    Set n = e.getAttributeNode("y")
    P n.name & n.value & n.specified & (n.parentNode Is Nothing) & (n.ownerDocument Is d)
    n.value = "3 < 4"
    e.removeAttribute "w"
    e.removeAttribute "nope"
    e.setAttributeNode d.createAttribute("empty")
    P e.cloneNode(False).xml & (d.attributes Is Nothing)
    Set x = e.removeAttributeNode(n)
    P e.cloneNode(False).xml & x.text
End Sub

Sub Names()
    Dim d, e, n
    Set d = Doc("<p:a xmlns:p='urn:p' xmlns='urn:d' p:x='1' y='2'><b/><p:c/></p:a>")
    Set e = d.documentElement
    P e.nodeName & " " & e.baseName & " " & e.prefix & " " & e.namespaceURI
    For Each n In e.attributes
        P n.nodeName & " " & n.baseName & " [" & n.prefix & "] [" & n.namespaceURI & "] " & n.value
    Next
    For Each n In e.childNodes
        P n.nodeName & " " & n.baseName & " [" & n.prefix & "] [" & n.namespaceURI & "] " & n.xml
    Next
    P d.selectNodes("//b").length
    d.setProperty "SelectionNamespaces", "xmlns:q='urn:d' xmlns:r=""urn:p"""
    P d.selectNodes("//q:b").length & d.selectNodes("//r:c").length & d.selectNodes("//@r:x").length & d.selectNodes("//q:*").length & " " & d.getProperty("SelectionNamespaces")
    e.appendChild d.createNode(1, "s:e", "urn:s")
    e.appendChild d.createNode("element", "e", "")
    e.lastChild.setAttributeNode d.createNode(2, "s:at", "urn:s")
    e.appendChild d.createElement("plain")
    e.appendChild d.createNode(1, "same", "urn:d")
    e.lastChild.appendChild d.createNode(1, "p:same", "urn:p")
    P e.xml
    P e.lastChild.xml
    Set e = d.createElement("e")
    e.setAttribute "xmlns", "urn:x"
    e.setAttribute "xmlns:k", "urn:k"
    e.setAttribute "k:v", "1"
    P e.xml
End Sub

Sub Texts()
    Dim d, e, n, x
    Set d = Doc("<a/>")
    Set e = d.documentElement
    Set n = d.createTextNode("hello world")
    P n.length & n.data & n.substringData(2, 3) & n.substringData(9, 99)
    n.appendData "!"
    n.insertData 0, ">"
    n.deleteData 1, 2
    n.replaceData 0, 1, "<<"
    P n.data & " " & n.xml
    e.appendChild n
    Set x = n.splitText(3)
    P n.data & "|" & x.data & e.childNodes.length & (n.nextSibling Is x) & (x.previousSibling Is n) & (n.previousSibling Is Nothing)
    e.appendChild d.createComment("one")
    e.lastChild.nodeValue = "two" & vbLf & "lines"
    P e.lastChild.xml & e.lastChild.length
    e.appendChild d.createProcessingInstruction("t", "")
    P e.lastChild.xml & e.lastChild.target & "[" & e.lastChild.data & "]"
    Set d = Doc("<a>" & ChrW(233) & ChrW(8364) & "&#x1F600;<" & ChrW(945) & "/></a>")
    P AscW(d.documentElement.text) & d.documentElement.lastChild.nodeName & (d.documentElement.lastChild.nodeName = ChrW(945))
End Sub

Sub Faults()
    Dim d, s
    Set d = New DOMDocument
    d.setProperty "ProhibitDTD", False
    For Each s In Array("", "<a>", "<a></b>", "<a b=1/>", "<a b='1' b='2'/>", "<a>&foo;</a>", "text", "<a/><b/>", "<a>" & vbLf & "  <b></a>", "<a><b", "<a b='<'/>", "<1a/>", _
                        "<a>&#x;</a>", "<a>&</a>", "<p:a/>", "<a><!-- -- --></a>", "<a>]]></a>", " <?xml version='1.0'?><a/>", "<a>" & Chr(1) & "</a>", "<a><!-- x", "<a><?p x", _
                        "<a><![CDATA[x", "<a b='x", "<a b>", "<a b='1'c='2'/>", "<a></a x>", "<a></a", "<a></", "<a>&#65</a>", "<a>&lt</a>", "<a></a>x", "<a/><?xml version='1.0'?>", _
                        "<?xml?><a/>", "<?xml encoding='utf-8'?><a/>", "<!FOO><a/>", "<a><!FOO></a>", "<a><b></b>", "</a>", "<a", "<a>x", "<a:b:c/>", "<a xmlns:p=''/>", "<a><?xml x?></a>", "<?xml version='1.1'?><a/>", "<?xml version='1.0' standalone='maybe'?><a/>", "<a p:q:r='1'/>", "<xmlns:a/>", "<a xmlns:xmlns='x'/>")
        P d.loadXML(s) & " " & Hex(d.parseError.errorCode) & " " & Replace(d.parseError.reason, vbCrLf, "") & " " & d.parseError.line & " " & d.parseError.linepos & " " & _
          d.parseError.filepos & " [" & d.parseError.srcText & "]" & d.xml
    Next
    d.loadXML "<a/>"
    P Hex(d.parseError.errorCode) & "[" & d.parseError.reason & "]" & d.parseError.line & d.parseError.linepos & (d.documentElement Is Nothing)
End Sub

Sub Refused()
    Dim d, e, x
    Set d = Doc("<r><k/></r>")
    Set e = d.documentElement
    On Error Resume Next
    d.appendChild d.createElement("second")
    E_
    e.appendChild e
    E_
    e.firstChild.appendChild e
    E_
    e.removeChild d
    E_
    e.insertBefore d.createElement("q"), d.createElement("r")
    E_
    Set x = d.createElement("")
    E_
    e.nodeValue = "x"
    E_
    d.text = "x"
    E_
    e.text = "a" & Chr(1)
    E_
    P d.selectSingleNode("//none") Is Nothing
    E_
    e.childNodes.foo
    E_
    P d.xml
End Sub
