Option Explicit

' On Error GoTo, Resume, Resume Next, Resume label, the Err object, errors from a callee

Sub Main()
    Dim r As Long
    r = SafeDiv(10, 2)
    Debug.Print r
    r = SafeDiv(1, 0)
    Debug.Print r
    Debug.Print Skipping()
    Debug.Print Retry()
    Debug.Print Outer()
    On Error Resume Next
    Err.Raise 1001, "Main", "custom"
    Debug.Print Err.Number; Err.Description; " "; Err.Source
    Err.Clear
    Debug.Print Err.Number; "["; Err.Description; "]"
    Error 9
    Debug.Print Err; Error$(11)
    On Error GoTo 0
    Debug.Print Err.Number
End Sub

Function SafeDiv(ByVal a As Long, ByVal b As Long) As Long
    On Error GoTo Failed
    SafeDiv = a \ b
    Exit Function
Failed:
    Debug.Print "error"; Err.Number; Err.Description
    SafeDiv = -1
End Function

Function Skipping() As String
    Dim a(2) As Integer, s As String
    On Error Resume Next
    s = "a"
    a(5) = 1
    s = s & "b"
    s = s & CStr(Err.Number)
    Skipping = s
End Function

Function Retry() As Long
    Dim tries As Long, d As Long
    On Error GoTo Again
    d = 0
    Retry = 100 \ d
    Exit Function
Again:
    tries = tries + 1
    d = 4
    Resume
End Function

Function Outer() As String
    On Error GoTo Caught
    Inner
    Outer = "not here"
    Exit Function
Caught:
    Outer = "caught " & Err.Number & " " & Err.Description
    Resume Done
Done:
    Outer = Outer & "!"
End Function

Sub Inner()
    Err.Raise vbObjectError + 513, , "from Inner"
End Sub
