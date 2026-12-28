' CDec (A13 V5): Decimals of 28 and 29 digits in Variants
Option Explicit

Sub Try(ByVal what As String, ByVal n As Long)
    Dim v, big
    big = CDec("79228162514264337593543950335")
    On Error Resume Next
    Select Case n
    Case 1: v = big + 1
    Case 2: v = CDec(1) / CDec(0)
    Case 3: v = CDec("x")
    Case 4: v = CDec(1E+30)
    Case 5: v = CLng(big)
    Case 6: v = CCur(big)
    Case 7: v = CDec(Null)
    End Select
    Debug.Print what; Err.Number; Err.Description
End Sub

Sub Main()
    Dim a, b, c, i As Integer, s
    a = CDec("0.1"): b = CDec("0.2")
    Debug.Print a + b, a + b = CDec("0.3"), 0.1 + 0.2 = 0.3
    Debug.Print CDec(1) / 3
    Debug.Print CDec(2) / 3
    Debug.Print CDec("79228162514264337593543950335")
    Debug.Print -CDec("79228162514264337593543950335")
    Debug.Print CDec("12345678901234567890") * 987654321
    Debug.Print TypeName(a), VarType(a) = vbDecimal, IsNumeric(a), TypeName(a + 1.5), TypeName(1 / a)
    Debug.Print CDec("  -1,234.50 "), CDec("1e3"), CDec("&HFF"), CDec(True), CDec(1.1!), CDec(1 / 3)
    ' Dates stay dates
    Debug.Print TypeName(a + #1/2/2000#)
    ' To the other types: half to even
    c = CDec("2.5")
    Debug.Print CInt(c); CLng(c + 1); CDbl(c); CSng(c); CBool(c); CByte(c); CCur(CDec("1.23455")); CStr(c)
    Debug.Print CDec("7.9") \ 2; CDec("7.9") Mod 3; CDec(2) ^ 10; Abs(CDec(-2.25)); Int(CDec("-2.25"))
    ' Comparisons
    Debug.Print CDec("1.0") = 1, CDec("1.0000000000000000000000001") > 1, CDec("-0") = 0, CDec(5) < "4"
    s = CDec(0)
    For i = 1 To 10
        s = s + CDec("0.1")
    Next
    Debug.Print s, s = 1, Format(CDec("1234.5"), "#,##0.00")
    b = a                                   ' (a copy)
    a = a * 10
    Debug.Print a; b; "[" & a & "]"
    Try "overflow", 1
    Try "by zero", 2
    Try "text", 3
    Try "too big", 4
    Try "CLng", 5
    Try "CCur", 6
    Try "Null", 7
End Sub
