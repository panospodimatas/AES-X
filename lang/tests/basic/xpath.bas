Attribute VB_Name = "Module1"
Option Explicit

' selectNodes and selectSingleNode (A13 V6): XPath 1.0, as MSXML 6 does

Dim d

Sub X(e)
    Dim l, n, s
    On Error Resume Next
    Set l = d.selectNodes(e)
    If Err.Number <> 0 Then
        Debug.Print e & " => refused"
        Err.Clear
        Exit Sub
    End If
    For Each n In l
        If n.nodeType = 1 Then
            s = s & " " & n.nodeName & "#" & n.getAttribute("id")
        ElseIf n.nodeType = 2 Then
            s = s & " @" & n.nodeName & "=" & n.nodeValue
        ElseIf n.nodeType = 9 Then
            s = s & " /"
        Else
            s = s & " [" & n.nodeValue & "]"
        End If
    Next
    Debug.Print e & " =>" & s
End Sub

' What gives no nodes, asked through a predicate: does it hold?
Sub Y(e)
    Dim l
    On Error Resume Next
    Set l = d.selectNodes("/shop[" & e & "]")
    If Err.Number <> 0 Then
        Debug.Print e & " => refused"
        Err.Clear
        Exit Sub
    End If
    Debug.Print e & " => " & (l.length = 1)
End Sub

Sub Main()
    Dim s
    Set d = New DOMDocument
    d.async = False
    d.loadXML "<?go now?><shop id='0' xml:lang='en-GB'><!--c1--><part id='1' price='10'>bolt</part><part id='2' price='2.5' old='y'>nut</part>" & _
              "<box id='3'><part id='4' price='7'>pin</part><box id='5'><part id='6' price='-1'>a <b id='7'>big</b> one</part><!--c2--></box></box>" & _
              "<part id='8'/><p:part id='9' xmlns:p='urn:p' p:k='v'>far</p:part><text id='10'> 12 </text><text id='11'>x<![CDATA[<y>]]></text></shop>"
    If d.parseError.errorCode <> 0 Then Debug.Print d.parseError.reason
    d.setProperty "SelectionNamespaces", "xmlns:q='urn:p'"
    For Each s In Array("/", "/*", "/shop/part", "part", "//part", "shop//part", "//box/part", "//box//part", "//part[1]", "(//part)[1]", "(//part)[last()]", "//part[last()]", _
                        "/shop/*[2]", "/shop/*[position()=2]", "/shop/*[position()<3]", "//part[@price]", "//part[@price='10']", "//part[@price>2]", "//part[not(@price)]", _
                        "//part[@old and @price<5]", "//part[@old or @price=7]", "//@price", "//@*", "//part/@id", "//part[@price>5]/@id", "//@id[.>8]", "//text()", "//comment()", _
                        "//processing-instruction()", "//processing-instruction('go')", "//processing-instruction('stay')", "//node()[self::comment()]", "//b/..", "//b/../..", "//b/ancestor::*", _
                        "//b/ancestor::box[1]", "//b/ancestor-or-self::*[2]", "//b/ancestor::node()", "//part[@id=4]/following::*", "//part[@id=8]/preceding::*", "//part[@id=8]/preceding::*[1]", _
                        "//part[@id=8]/preceding-sibling::*", "//part[@id=8]/preceding-sibling::*[1]", "//part[@id=2]/following-sibling::part", "//box/descendant::part", "//box/descendant-or-self::box", _
                        "//part|//box", "//box|//part|//box", "//b|/shop|//part[1]", "//part[.='nut']", "//part[text()='nut']", "//part[contains(.,'i')]", "//part[starts-with(.,'b')]", _
                        "//*[string-length(name())=3]", "//*[local-name()='part']", "//q:part", "//q:*", "//*[namespace-uri()='urn:p']", "//@q:k", "//z:part", "//part[b]", "//part[b/@id=7]", _
                        "//box[part]", "//box[part/@price>5]", "//box[count(part)=1]", "//*[@id=//box/@id]", "//part[@price=//part[2]/@price]", "/shop/box/box/part/b/text()", "./shop", "././/b", "/shop/.", _
                        "//part[@id mod 2=0]", "//part[position() mod 2=1]", "//*[@id=3+4]", "//*[@id=2*4]", "//*[@id=8 div 2]", "//*[@id=-(-6)]", "//*[@id!=3 and @id<6]", "child::shop/child::part", _
                        "/descendant::part[3]", "//part[lang('en')]", "//part[lang('fr')]", "/shop/part[2]/@old/..", "//@old/parent::part", "/*/*/*", "//part[position()=last()-1]", "//box/*[last()]", _
                        "//part[string(@price)='7']", "//part[number(@price)>6]", "//part[@price][2]", "//*[*]", "//*[not(*)][3]", "//*[self::part or self::box][@id>4]", "id('1')", "//div", "//mod", _
                        "/shop/text[. = 12]", "//part[normalize-space(.)='a big one']", " // part [ @id = 1 ] ", "//part[@price = 10 or not(@price)]", "//part[boolean(@old)]", "//*[.='']", _
                        "//", "part[", "//part[]", "//part)", "count(//part)", "1+1", "'x'", "//part[foo()]", "//part[contains(.)]", "bad::part", "//part[@]", "$v", "//*[1 = ]", "/shop/part[2.0]", "//part[1.5]")
        X s
    Next
    For Each s In Array("count(//part)=6", "count(//part)=5", "sum(//part/@price)=18.5", "string(//part)='bolt'", "string(1.50)='1.5'", "string(100)='100'", "string(1 div 0)='Infinity'", _
                        "string(-1 div 0)='-Infinity'", "string(number('x'))='NaN'", "string(-0)='0'", "string(1 div 3)='0.3333333333333333'", "string(0.1+0.2)='0.30000000000000004'", "string(-0.00001)='-0.00001'", "string(1000000000000)='1000000000000'", "string(true())='true'", _
                        "concat('a','b',1)='ab1'", "substring('12345',2,3)='234'", "substring('12345',2)='2345'", "substring('12345',1.5,2.6)='234'", "substring('12345',0,3)='12'", _
                        "substring('12345',0 div 0,3)=''", "substring('12345',-42,1 div 0)='12345'", "substring-before('1999/04','/')='1999'", "substring-after('1999/04','/')='04'", "substring-after('x','/')=''", _
                        "translate('bar','abc','ABC')='BAr'", "translate('--aaa--','abc-','ABC')='AAA'", "normalize-space('  a  b ')='a b'", "string-length('abc')=3", "string-length()>0", "floor(-1.5)=-2", _
                        "ceiling(-1.5)=-1", "round(2.5)=3", "round(-2.5)=-2", "5 mod 2=1", "5 mod -2=1", "-5 mod 2=-1", "1.5 mod 0.5=0", "'1'=1", "'a'='a'", "'a'<'b'", "true()='x'", "false()=''", _
                        "1<2 and 2<3", "1>2 or 2>1", "not(1=1)", "3-1=2", "3 -1=2", "2*3+4=10", "2+3*4=14", "(2+3)*4=20", "10 div 4=2.5", "//part='nut'", "//part!='nut'", "//part>5", "//@price>9", "//@price<0", _
                        "//box=//part", "//none=//part", "//none=''", "boolean('')", "boolean('0')", "boolean(0)", "name(//b)='b'", "local-name(/*)='shop'", "name()='shop'", "namespace-uri(//q:part)='urn:p'", _
                        "position()=1", "last()=1", "number('  12 ')=12", "number('1e3')=1000", "number('-.5')=-0.5", "number('+5')=5", "number('')=0", "number(true())=1", "contains('abc','')", "starts-with('abc','')")
        Y s
    Next
End Sub
