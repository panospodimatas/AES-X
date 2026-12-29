' What one expression does, it does from left to right: on every C compiler (Atari's GCC takes a call's arguments from
' the right)
Option Explicit

Private n As Long
Private log_ As String

Private Function Nxt() As Long
    n = n + 1
    Nxt = n
End Function

Private Function S(ByVal x As String) As String
    log_ = log_ & x
    S = x & Len(log_)
End Function

Private Function V(ByVal x As Variant) As Variant
    n = n + 1
    V = x & n
End Function

Private Function Bump(ByRef x As Long) As Long
    x = x * 10
    Bump = x
End Function

Private Function Grow(ByRef a() As String) As String
    ReDim Preserve a(UBound(a) + 50)
    Grow = "grown " & UBound(a)
End Function

Private Sub Three(ByVal a As Long, ByVal b As Variant, ByVal c As String)
    Debug.Print a & " " & b & " " & c
End Sub

Private Function Many(ParamArray p() As Variant) As String
    Many = Join(Array(p(0), p(1), p(2)), "/")
End Function

Sub Main()
    Dim a(30) As Long, x As Long, c As New Collection, o As Object, st() As String, var As Variant, d As Double, b As Boolean
    Debug.Print S("a") & S("b") & S("c") & " " & log_
    Debug.Print Nxt() - Nxt() * Nxt() & " " & Nxt() \ Nxt() & " " & Nxt() / Nxt()
    Debug.Print Nxt() Mod 5 + Nxt() * 100
    Three Nxt(), Nxt(), S("d")
    Three CLng(S("1")), Nxt() & "", Mid$("abcdefghijklmnopqrstuvwxyz", Nxt(), Nxt() - 10)
    Debug.Print Many(Nxt(), S("e"), V("v"))
    ' a value goes to its place after it is known
    n = 0
    a(Nxt()) = Nxt()
    Debug.Print a(1) & a(2) & " " & n
    x = 3
    Debug.Print x + Bump(x) & " " & x
    x = 3
    Debug.Print x & Bump(x) & x
    x = 3
    Debug.Print Bump(x) - x
    ' comparing, joining, Variants
    log_ = ""
    b = S("x") < S("y")
    Debug.Print b & log_ & (Nxt() < Nxt()) & (V("p") < V("q")) & (V(1) + V(2)) & V("a") & V("b")
    d = Nxt() ^ 2 - Nxt()
    Debug.Print d & " " & IIf(Nxt() > 0, Nxt(), Nxt()) & " " & Nxt()
    ' an object's members
    Set o = c
    c.Add S("first"), S("k")
    o.Add S("second"), S("m")
    Debug.Print c(1) & o(2) & o.Count & " " & log_
    o.Add "third"
    Debug.Print o.Count & o.Count + Nxt() & " " & o.Item(Nxt() - n + 1)
    ' Replace and Format with calls inside, an array that grows while its element waits
    Debug.Print Replace(S("aXb"), "X", S("-")) & " " & Format$(Nxt(), "000") & Format$(Nxt(), "000")
    ReDim st(2)
    st(1) = Grow(st)
    Debug.Print st(1) & " " & UBound(st)
    var = Array(Nxt() - n, S("in"), S("side"))
    Debug.Print var(0) & var(1) & var(2)
End Sub
