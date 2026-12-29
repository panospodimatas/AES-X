Option Explicit
Option Base 1

Private grid(3, 2) As Integer
Public names() As String

Sub Main()
    Dim a(5) As Long, b(0 To 2) As String, m(1 To 2, 1 To 3) As Double
    Dim d() As Integer, e() As Integer, i As Long, j As Long, s As String

    Debug.Print LBound(a); UBound(a); LBound(b); UBound(b); UBound(m, 2)
    For i = 1 To 5
        a(i) = i * i
    Next
    b(0) = "zero": b(2) = "two"
    Debug.Print a(1); a(5); b(0); "|"; b(1); "|"; b(2)
    For i = 1 To 2
        For j = 1 To 3
            m(i, j) = i + j / 10
        Next
    Next
    Debug.Print m(2, 3); m(1, 1)

    ReDim d(3)
    d(1) = 7: d(3) = 9
    ReDim Preserve d(5)
    Debug.Print UBound(d); d(1); d(3); d(5)
    ReDim Preserve d(2)
    Debug.Print UBound(d); d(1)
    e = d
    e(1) = 100
    Debug.Print d(1); e(1)
    ReDim d(0 To 1, 0 To 1)
    d(1, 1) = 4
    Debug.Print d(1, 1); UBound(d, 1)
    Erase d
    Erase a
    Debug.Print a(5)

    grid(3, 2) = 32
    Debug.Print grid(3, 2); UBound(grid, 1)
    ReDim names(2)
    names(1) = "Ann": names(2) = "Bo"
    Debug.Print Join(names, "+")
    ReDim Preserve names(3)
    names(3) = "Cy"
    s = ""
    For i = LBound(names) To UBound(names)
        s = s & names(i)
    Next
    Debug.Print s; Len(Join(Split("a b c"), ""))
    ReDim lst(1 To 3) As String
    lst(2) = "implicit"
    Debug.Print lst(2)
    Variants
End Sub

' Arrays of Variants: copies are copies, and nothing is left of what they held (A13 V6)
Private Sub Variants()
    Dim v(3) As Variant, d() As Variant, w As Variant, x As Variant, c As New Collection, s As String
    v(1) = "text" & Len("abc")
    Set v(2) = c
    v(3) = Array("in", "side")
    v(3)(0) = "in" & 1
    w = v
    ReDim d(2)
    d(1) = w
    d(2) = v(1)
    ReDim Preserve d(4)
    v(1) = "changed"
    v(3)(1) = "changed" & 2
    Debug.Print w(1) & " " & d(1)(1) & " " & d(2) & " " & v(1) & " " & w(3)(0) & w(3)(1) & " " & v(3)(0) & v(3)(1) & " " & (w(2) Is c)
    For Each x In v(3)
        s = s & x & ","
    Next
    Erase v
    Debug.Print s & IsEmpty(v(1)) & IsEmpty(v(2)) & UBound(d)
End Sub
