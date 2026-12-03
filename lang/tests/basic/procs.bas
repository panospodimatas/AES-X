' modules: util.bas
Attribute VB_Name = "Procs"
Option Explicit

' Module-level names
Private Const Greeting As String = "Hi"
Public Const Limit = 3
Private calls As Long

Public Enum Color
    Red
    Green = 5
    Blue
End Enum

Sub Main()
    Dim a As Long, b As Long, s As String, r() As Long, i As Integer
    a = 1: b = 1
    Bump a, b
    Debug.Print a; b
    Bump (a), b
    Debug.Print a; b
    Call Bump(a, b)
    Debug.Print a; b
    s = "x"
    Append s
    Append s & "!"
    Debug.Print s
    Debug.Print Hello(); Hello("Ann"); " "; Hello("Bo", 2)
    Debug.Print Factorial(10); Fib(20)
    r = Squares(4)
    For i = LBound(r) To UBound(r)
        Debug.Print r(i);
    Next
    Debug.Print Total(r)
    Debug.Print Counter(); Counter(); Counter(); calls
    Debug.Print Red; Green; Blue; Color.Blue; Limit; Procs.Limit
    Debug.Print Util.Twice(21); Twice(4); Util.Shout("hey")
    Debug.Print Greeting
End Sub

Sub Bump(x As Long, ByVal y As Long)
    x = x + 1
    y = y + 1
End Sub

Sub Append(ByRef t As String)
    t = t & "y"
End Sub

Function Hello(Optional ByVal who As String = "you", Optional times As Integer = 1) As String
    Dim k As Integer
    For k = 1 To times
        Hello = Hello & Greeting & " " & who
    Next
End Function

Function Factorial(ByVal n As Integer) As Double
    If n <= 1 Then
        Factorial = 1
    Else
        Factorial = n * Factorial(n - 1)
    End If
End Function

Function Fib(ByVal n As Long) As Long
    If n < 2 Then Fib = n: Exit Function
    Fib = Fib(n - 1) + Fib(n - 2)
End Function

Function Squares(ByVal n As Integer) As Long()
    Dim out() As Long, k As Integer
    ReDim out(1 To n)
    For k = 1 To n
        out(k) = k * k
    Next
    Squares = out
End Function

Function Total(v() As Long) As Long
    Dim k As Long
    For k = LBound(v) To UBound(v)
        Total = Total + v(k)
    Next
End Function

Function Counter() As Long
    Static n As Long
    n = n + 1
    calls = calls + 10
    Counter = n
End Function
