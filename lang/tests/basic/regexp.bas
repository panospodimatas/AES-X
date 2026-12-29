' RegExp (A13 V6): what VBScript's own gives, line for line (VBScript runs all but the parts between vbs-skip and vbs-end)
Option Explicit

Sub Show(re As Object, text As String)
    Dim ms As Object, m As Object, s As String, g As Variant
    Set ms = re.Execute(text)
    s = re.Pattern & " on " & text & ": " & ms.Count
    For Each m In ms
        s = s & " [" & m.FirstIndex & "," & m.Length & "," & m.Value
        For Each g In m.SubMatches
            s = s & "|" & g
        Next
        s = s & "]"
    Next
    s = Replace(Replace(s, vbCr, "\r"), vbLf, "\n")
    Debug.Print s
End Sub

Sub All(p As String, text As String)
    Dim re As Object
    Set re = New RegExp
    re.Pattern = p
    re.Global = True
    Show re, text
End Sub

Sub NoCase(p As String, text As String)
    Dim re As Object
    Set re = New RegExp
    re.Pattern = p
    re.Global = True
    re.IgnoreCase = True
    Show re, text
End Sub

Sub Lines(p As String, text As String)
    Dim re As Object
    Set re = New RegExp
    re.Pattern = p
    re.Global = True
    re.MultiLine = True
    Show re, text
End Sub

Sub Repl(p As String, text As String, by As String)
    Dim re As Object
    Set re = New RegExp
    re.Pattern = p
    re.Global = True
    Debug.Print p & " -> " & by & ": " & re.Replace(text, by)
End Sub

Sub Bad(p As String)
    Dim re As Object, b As Boolean
    Set re = New RegExp
    re.Pattern = p
    On Error Resume Next
    b = re.Test("a")
    Debug.Print p & ": " & Err.Number
    Err.Clear
End Sub

Sub Main()
    Dim re As Object, ms As Object, x As Variant
    Set re = New RegExp
    Debug.Print TypeName(re) & " [" & re.Pattern & "] " & re.Global & re.IgnoreCase & re.MultiLine
    re.Pattern = "\d+"
    Debug.Print re.Test("abc 123") & re.Test("abc")
    Show re, "10 20 30"
    Set ms = re.Execute("none")
    Debug.Print ms.Count & TypeName(ms)
    Set ms = re.Execute("1")
    Debug.Print TypeName(ms(0)) & " " & TypeName(ms(0).SubMatches) & ms(0).SubMatches.Count & " " & ms.Item(0).Value

    ' what a pattern takes
    All "a.c", "abc a" & vbLf & "c a" & vbCr & "c axc"
    All "[a-c]+", "abcdabc"
    All "[^a-c]+", "abcdefabc"
    All "[]a]+", "a]b]"
    All "[-a]+[a-]", "a-a--b"
    All "[\d\-x]+", "1-2x y"
    All "\w+", "Hello, wide_World 12 Ωμέγα"
    All "\W+", "ab, cd"
    All "\s+", "a b" & vbTab & vbCrLf & "c"
    All "\S+", " a bc "
    All "\bis\b", "this is his is"
    All "\Bis", "this is his is"
    All "a*", "baac"
    All "a+?", "aaa"
    All "a{2}", "aaaaa"
    All "a{2,}", "a aa aaaa"
    All "a{1,2}?", "aaa"
    All "a{,2}", "a{,2} aa"
    All "x{0}y", "xy"
    All "(a|ab)(c|bcd)(d*)", "abcd"
    All "(\w+) (\w+)", "one two three four"
    All "(a)|(b)", "ab"
    All "((a)|b)*", "abb"
    All "(a*)*", "b"
    All "(a*)+", "aab"
    All "(z)((a+)?(b+)?(c))*", "zaacbbbcac"
    All "(\w)\1", "aabbc"
    All "(a)|\1b", "ab b"
    All "(?:ab)+", "ababab ab"
    All "a(?=b)", "ab ac"
    All "a(?!b)", "ab ac"
    All "(?=(\w+))\1:", "abc:"
    All "\x41\u0042\103\t", "ABC" & vbTab
    All "\cA|\.|\*|\/|\\", ".*/\" & Chr(1)
    All "^a|a$", "aba"
    All "", "ab"
    All "<(\w+)[^>]*>(.*?)</\1>", "<b>bold</b> and <i x=1>it<b></i>"
    All "^(\d{1,3})\.(\d{1,3})$", "192.168"
    All "Ω.γ", "ΩμγΑ Ω☺γ"
    NoCase "abc", "ABC aBc"
    NoCase "[a-c]+", "ABCD"
    NoCase "ωμέγα", "ΩΜΈΓΑ"
    NoCase "(a)\1", "aA"
    Lines "^\w+$", "one" & vbCrLf & "two" & vbLf & "three"
    Lines "^", "a" & vbLf & "b"
    All "^\w+$", "one" & vbLf & "two"
    All "\w$", "one" & vbLf

    ' Replace
    Repl "(\w+) (\w+)", "one two", "$2 $1"
    Repl "b", "abc", "[$&$`$'$$]"
    Repl "(a)(b)?", "a", "<$1$2$3$0>"
    Repl "(a)(b)", "xaby", "$+$_"
    Repl "x*", "abc", "-"
    Repl "(a)", "aa", "$10$01"
    re.Global = False
    re.Pattern = "a"
    Debug.Print re.Replace("aaa", "b")
    re.Pattern = "é+"
    Debug.Print re.Replace("Caféé au lait", "e") & re.Execute("Caféé")(0).FirstIndex

    ' what is no pattern
    Bad "a**"
    Bad "*a"
    Bad "a|*"
    Bad "(a"
    Bad "a)"
    Bad "[a"
    Bad "[b-a]"
    Bad "[a-\d]"
    Bad "a{2,1}"
    Bad "(?<n>a)"
    Bad "a\"
    Bad "a{2}{3}"
    Bad "^*"
    Bad "(?=a)*"
    On Error Resume Next
    re.Pattern = "a"
    x = re.Execute("a")(1)
    Debug.Print Err.Number
    Err.Clear
    x = re.Execute("a")(0).SubMatches.Item(0)
    Debug.Print Err.Number
    Err.Clear
    re.NoSuch = 1
    Debug.Print Err.Number
    Err.Clear
    On Error GoTo 0

    ' long texts
    re.Pattern = "(a|b)*c"
    Debug.Print Len(re.Execute(String(20000, "a") & "c")(0).Value)
    re.Pattern = "(x+)y"
    Debug.Print re.Test(String(2000, "x")) & ""
    re.Global = True
    re.Pattern = "\d"
    Debug.Print re.Execute(String(5000, "7")).Count & " " & Len(re.Replace(String(5000, "7"), "ab"))
    ' vbs-skip
    Dim r2 As New RegExp, mc As MatchCollection, m1 As Match, sm As SubMatches, r3 As VBScript_RegExp_55.RegExp
    r2.Pattern = "(\w)(\d)"
    Set mc = r2.Execute("a1")
    Set m1 = mc(0)
    Set sm = m1.SubMatches
    Debug.Print mc.Count & m1.Value & sm(0) & sm.Item(1) & (TypeOf r2 Is RegExp)
    Set r3 = r2
    Set mc = Nothing
    Set m1 = Nothing
    Debug.Print r3.Pattern & sm(1)
    ' vbs-end
End Sub
