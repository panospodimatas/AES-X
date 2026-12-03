Option Explicit

Sub Main()
    Dim s As String, parts() As String, i As Long
    s = "Hello, World"
    Debug.Print Len(s); Left$(s, 5); "|"; Right(s, 5); "|"; Mid$(s, 8); "|"; Mid(s, 8, 3)
    Debug.Print InStr(s, "o"); InStr(6, s, "o"); InStr(s, "xyz"); InStrRev(s, "o"); InStr(1, s, "WORLD", vbTextCompare)
    Debug.Print UCase$(s); " "; LCase(s); " ["; Trim$("  a b  "); "]["; LTrim("  x"); "]["; RTrim("x  "); "]"
    Debug.Print Replace("a-b-c", "-", "+"); " "; Replace("a-b-c", "-", "", 3); " "; Replace("aXbxc", "x", "_", 1, -1, vbTextCompare)
    parts = Split("one,two,,three", ",")
    Debug.Print UBound(parts); LBound(parts); "["; parts(2); "] "; parts(3)
    Debug.Print Join(parts, "/"); " "; UBound(Split("")); UBound(Split("a b c")); UBound(Split("a,b,c", ",", 2))
    Debug.Print StrReverse("abc"); Chr$(65); Asc("a"); String$(3, "x"); String(2, 66); "["; Space(3); "]"
    Debug.Print StrComp("a", "b"); StrComp("b", "a"); StrComp("A", "a", vbTextCompare); StrComp("A", "a")
    s = "Καλημέρα"
    Debug.Print Len(s); Mid$(s, 2, 3); " "; UCase$(s); " "; InStr(s, "μ"); AscW("Κ"); " "; ChrW(&H3A9); Chr(233)
    s = ""
    For i = 1 To 5
        s = s & CStr(i)
    Next
    Debug.Print s; " "; Len(vbCrLf); Len(vbNullString); "a" & vbTab & "b"
    Debug.Print "say ""hi"""; " "; "x" + "y"; " "; 1 & 2; " "; True & ""
End Sub
