Option Explicit

Sub Main()
    Dim a As Integer, b As Long, d As Double, f As Single, by As Byte, ok As Boolean, ll As LongLong
    a = 7: b = 2
    Debug.Print a / b; a \ b; a Mod b; a ^ 2; -2 ^ 2; 2 ^ -1
    Debug.Print CInt(2.5); CInt(3.5); CInt(-2.5); CLng(1.5); Int(-2.5); Fix(-2.5)
    d = 1 / 3
    Debug.Print d; 0.1 + 0.2; 1E+15; 123456789012345#; 1E-05
    f = 1.1
    Debug.Print f; f * 2; CDbl(f) = 1.1
    Debug.Print &H8000; &HFFFF&; &O17; Hex$(-1); Hex(255); Oct(8); Hex(-1&)
    by = 200
    Debug.Print by + 55; by \ 3; TypeTest(by)
    ok = 3 > 2
    Debug.Print ok; Not ok; True + True; 5 And 3; 5 Or 3; 5 Xor 3; Not 0
    Debug.Print (1 = 1) And (2 < 1); 1 < 2 Or 2 < 1; True Eqv False; False Imp True
    Debug.Print "10" + 5; "10" & 5; "10" < "9"; 10 < 9; "abc" = "abc"
    Debug.Print Val("  12abc"); Val("&H10"); Val("1 2 3"); CDbl("2.5") * 2; Str$(42); Str(-3)
    ll = 2147483647
    ll = ll * 4
    Debug.Print ll; Abs(-7); Sgn(-3.5); Sqr(16); Round(2.5); Round(3.14159, 2)
    Debug.Print 7 \ 2 * 2; 2 + 3 * 4; (2 + 3) * 4; 10 Mod 3 + 1; -7 Mod 3; 7.6 \ 2
    b = &H7FFFFFFF
    Debug.Print b; CStr(b) & "x"; CBool("True"); CBool(0); CByte(254.5)
End Sub

Function TypeTest(ByVal x As Byte) As String
    TypeTest = "Byte " & x
End Function
