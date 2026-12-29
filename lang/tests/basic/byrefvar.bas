Attribute VB_Name = "Module1"
Option Explicit

' Variables of any type for a ByRef Variant parameter (A13 V6): what the procedure leaves there comes back, as in VB6

Private Type Rec
    Name As String
    N(0 To 2) As Integer
End Type

Private calls As Integer

Sub Twice(v)
    v = v & v
End Sub

Sub Up(v, Optional ByVal n = 1)
    v = v + n
End Sub

Function Grow(a, ByVal n As Long) As Long
    Dim b() As Byte, i As Long
    Grow = UBound(a) - LBound(a) + 1
    ReDim b(0 To n - 1)
    For i = 0 To Grow - 1
        b(i) = a(i) + 1
    Next
    a = b
End Function

Function Describe(v) As String
    Describe = TypeName(v)
End Function

Function Both(a, b) As Variant
    Dim t
    t = a
    a = b
    b = t
    Both = a & "/" & b
End Function

Sub Drop(o)
    Set o = Nothing
End Sub

Function Index() As Integer
    calls = calls + 1
    Index = 1
End Function

Sub Main()
    Dim s As String, i As Integer, l As Long, d As Double, b As Boolean, y() As Byte, f(0 To 2) As Long, r As Rec, c As Collection, a(1 To 3) As String, t As Date, m As Currency
    s = "ab"
    Twice s
    i = 4
    Twice i
    d = 1.5
    Up d
    l = 7
    Up l, 3
    Debug.Print s & " " & i & " " & d & " " & l
    ReDim y(0 To 1)
    y(1) = 9
    Debug.Print Grow(y, 4) & " " & UBound(y) & " " & y(1) & " " & Describe(y) & " " & Describe(f) & " " & Describe(b) & " " & Describe(t) & " " & Describe(m) & " " & Describe(s)
    a(2) = "x"
    Twice a(2)
    r.Name = "n"
    Twice r.Name
    r.N(1) = 5
    Up r.N(1), 2
    Debug.Print a(2) & " " & r.Name & " " & r.N(1)
    i = 1
    l = 2
    Debug.Print Both(i, l) & " " & i & " " & l & " " & Both(s, a(2)) & " " & s & " " & a(2)
    Set c = New Collection
    Debug.Print Describe(c);
    Drop c
    Debug.Print " " & (c Is Nothing)
    a(1) = "once"
    Twice a(Index)
    Debug.Print calls & " " & a(1)
    With r
        Twice .Name
    End With
    Debug.Print r.Name
    On Error Resume Next
    i = 30000
    Up i, 10000
    Debug.Print Err.Number & " " & i
    Err.Clear
    Twice d
    Debug.Print Err.Number & " " & d
End Sub
