' modules: onerrorthing.cls
Option Explicit

' What a procedure with On Error gave its locals, its ByVal arguments and its result is there after the error
' (setjmp's registers are not)

Sub Main()
    Dim t As onerrorthing, u As onerrorthing
    Locals
    Set t = New onerrorthing
    t.Id = 11
    Params 1, t, 1.5, "text"
    Debug.Print t.Id
    Set u = Made(21)
    Debug.Print u.Id
End Sub

Sub Fail(ByVal n As Long)
    If n > 0 Then Err.Raise 1000 + n, , "no"
End Sub

Sub Locals()
    Dim o As onerrorthing, a() As Long, v As Variant, i As Long
    Set o = New onerrorthing
    o.Id = 1
    ReDim a(1)
    a(1) = 5
    v = "before"
    Debug.Print o.Id; a(1); v
    On Error GoTo Oops
    Set o = New onerrorthing
    o.Id = 2
    ReDim a(3)
    a(3) = 7
    v = "inside"
    i = 9
    Fail 3
    Set o = Nothing
    Exit Sub
Oops:
    Debug.Print Err.Description
    Debug.Print o.Id; UBound(a); a(3); v; i
End Sub

Sub Params(ByVal n As Long, ByVal t As onerrorthing, ByVal d As Double, ByVal s As String)
    On Error GoTo Oops
    n = n + 1
    Set t = New onerrorthing
    t.Id = 12
    d = d * 2
    s = s & "!"
    Fail n
    Exit Sub
Oops:
    Debug.Print n; t.Id; d; s
End Sub

Function Made(ByVal n As Long) As onerrorthing
    On Error GoTo Oops
    Set Made = New onerrorthing
    Made.Id = n
    Fail n
    Exit Function
Oops:
    Debug.Print "made"; Made.Id
End Function
