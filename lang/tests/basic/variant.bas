' No Option Explicit: undeclared names are Variants
' Variants: Empty, Null, VB6's promotions, strings and numbers, arrays in Variants,
' For Each, ParamArray, Optional and IsMissing, a Variant For counter

Sub Main()
    Dim v, w As Variant, n As Integer, a() As Long, i As Long, s As String
    Debug.Print IsEmpty(v); VarType(v); TypeName(v); "["; v; "]"
    v = 5
    Debug.Print VarType(v); TypeName(v); v + 1; v & "x"
    v = 32767
    v = v + 1
    Debug.Print TypeName(v); v
    v = "12"
    Debug.Print v + 3; v & 3; TypeName(v + 3)
    w = "a"
    Debug.Print v + w; IsNull(Null); Null + 1; "|"; Null & "z"
    v = Null
    If v = 1 Then Debug.Print "no" Else Debug.Print "Null is not true"
    v = 2.5
    n = v
    Debug.Print n; CInt(v); TypeName(v); VarType(v)
    v = True
    Debug.Print v; TypeName(v); v + 1
    v = #1/2/2026#
    Debug.Print TypeName(v); v + 1
    v = Array(1, "two", 3.5)
    Debug.Print IsArray(v); UBound(v); v(1); TypeName(v); v(0) + v(2)
    v(1) = "TWO"
    For Each w In v
        Debug.Print w;
    Next
    Debug.Print
    ReDim a(2)
    a(0) = 10: a(1) = 20: a(2) = 30
    v = a
    a(0) = 99
    Debug.Print v(0); TypeName(v)
    For Each i In a: Debug.Print i;: Next
    Debug.Print
    Debug.Print Total(1, 2, 3); Total(); Describe(); Describe(7)
    undeclared = 3
    undeclared = undeclared * 2
    v = 1: w = "a"
    Debug.Print undeclared; v < w; "b" > "a"
    v = 10: w = 4
    Debug.Print v / w; v \ w; v Mod w; v ^ 2; -v; Not v
    For v = 1 To 3: s = s & v: Next
    Debug.Print s; v; TypeName(v)
End Sub

Function Total(ParamArray items() As Variant) As Long
    Dim x
    For Each x In items
        Total = Total + x
    Next
End Function

Function Describe(Optional x As Variant) As String
    If IsMissing(x) Then Describe = "missing" Else Describe = "got " & x
End Function
