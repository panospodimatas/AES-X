' only: windows
Option Explicit
DefLng I-N

' What real VB6 programs use: #If, [names], comments that go on with " _",
' DefInt and friends, named arguments, Like, String * n, Get and Put of
' Types, ReDim of a member, As Any, ByVal in a call, AddressOf

#Const Verbose = 1
#If Win16 Then
    This line is not compiled at all: 'x
#ElseIf VBA7 And Verbose >= 1 Then
Private Const Mode As String = "VBA7 verbose"
#Else
Private Const Mode As String = "other"
#End If

Private Type Rec
    Name As String * 8
    Age As Integer
    Note As String
    Step As Byte
End Type

Private Type Holder
    Data() As Byte
End Type

Private Type POINTL
    x As Long
    y As Long
End Type

Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (dst As Any, src As Any, ByVal n As Long)
Private Declare Function lstrcpyA Lib "kernel32" (ByVal dst As Any, ByVal src As Any) As Long
Private Declare Function CallWindowProcA Lib "user32" (ByVal proc As LongPtr, ByVal hwnd As LongPtr, ByVal msg As Long, ByVal wp As LongPtr, ByVal lp As LongPtr) As LongPtr

Private Function Area(ByVal w As Long, Optional ByVal h As Long = 1, Optional ByVal unit As String = "m") As String
    Area = CStr(w * h) & unit
End Function

Private Function Callback(ByVal hwnd As LongPtr, ByVal msg As Long, ByVal wp As LongPtr, ByVal lp As LongPtr) As LongPtr
    Callback = msg * 100 + wp + lp
End Function

Sub Main()
    Dim r As Rec, r2 As Rec, h As Holder, fixed As String * 5, p As POINTL, q As POINTL
    Dim n, [Dim] As Long, buf As String, k As Long
    Debug.Print Mode
    ' a comment that goes on _
      on this line too
    n = 7 ' DefLng: n is a Long
    Debug.Print TypeName(n)
    [Dim] = 3
    Debug.Print [Dim]
    Debug.Print Area(3, unit:="cm"); Area(h:=4, w:=2); Area(5)
    Debug.Print "abc" Like "a?c"; "abc" Like "a*"; "a1" Like "a#"; "b" Like "[a-c]"; "x" Like "[!a-c]"; "ABC" Like "abc"
    Debug.Print Len(fixed); Asc(fixed) = 0
    fixed = "hi"
    Debug.Print "[" & fixed & "]"
    fixed = "longer than five"
    Debug.Print "[" & fixed & "]"
    r.Name = "Ann"
    r.Age = 42
    r.Note = "likes BASIC"
    r.Step = 9
    Debug.Print "[" & r.Name & "]"; r.Age; r.Note; r.Step
    Open "vb6lang.dat" For Random As #1 Len = 40
    Put #1, 2, r
    Get #1, 2, r2
    Close #1
    Kill "vb6lang.dat"
    Debug.Print "[" & r2.Name & "]"; r2.Age; r2.Note; r2.Step
    With h
        ReDim .Data(1 To 3)
    End With
    ReDim Preserve h.Data(1 To 5)
    Debug.Print LBound(h.Data); UBound(h.Data)
    p.x = 10: p.y = 20
    CopyMemory q, p, 8
    Debug.Print q.x; q.y
    CopyMemory k, ByVal 0&, 0
    Debug.Print k; "copied nothing"
    buf = String(10, "*")
    Debug.Print lstrcpyA(buf, "copied") <> 0; Left(buf, 6)
    Debug.Print CallWindowProcA(AddressOf Callback, 0, 3, 20, 1)
End Sub
