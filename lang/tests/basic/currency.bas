Option Explicit

' Currency: four decimals, rounded half to even; Currency with whole numbers stays Currency

Sub Main()
    Dim c As Currency, d As Currency, n As Long, v As Variant, i As Integer
    c = 1.23456
    Debug.Print c; CStr(c); TypeName(c)
    d = 0.1
    Debug.Print c + d; c * 3; c * d; c / 2; CCur(2.5) * CCur(2.5)
    n = c * 10
    Debug.Print n; CLng(CCur(2.5)); CLng(CCur(3.5)); Format(c, "0.00")
    c = 123456789.1234@
    Debug.Print c
    v = CCur(10.5)
    Debug.Print TypeName(v); v * 2; TypeName(v * 2)
    c = 0
    For i = 1 To 10
        c = c + 0.1
    Next
    Debug.Print c = 1; c
End Sub
