' modules: errorthing.cls
Option Explicit

' An error that leaves procedures without a handler: what is local to each goes, the innermost first (an object's
' Class_Terminate then, as VB6's), and Err stays the error's

Private Type Pair
    Word As String
    Thing As errorthing
End Type

Private Sub Raise(ByVal n As Integer, ByVal text As String)
    Dim s As String, t As errorthing, v As Variant
    Set t = New errorthing
    t.Id = n
    s = text & " " & n
    v = s & "!"
    If n > 0 Then Err.Raise 1000 + n, "src " & s, "computed " & v & UCase(s)
    s = s & Mid(s, n)
End Sub

Private Function Middle(ByVal n As Integer) As String
    Dim a() As String, p As Pair, c As New Collection
    Middle = "result " & n
    ReDim a(3)
    a(2) = "element " & n
    p.Word = "word " & n
    Set p.Thing = New errorthing
    p.Thing.Id = n + 10
    c.Add "in a collection " & n
    With p.Thing
        Raise n, Middle & a(2) & Left(p.Word, 2)
    End With
End Function

Private Function Handled(ByVal n As Integer) As Variant
    On Error GoTo Oops
    Handled = Array("a" & n, Middle(n))
    Exit Function
Oops:
    ' out of the handler: this one's locals go too
    Dim again As String
    again = Err.Description & "; again"
    Err.Raise Err.Number + 1, , again
End Function

Private Sub Fails(ByVal t As errorthing)
    t.Id = t.Id \ (t.Id - t.Id)
End Sub

Sub Main()
    Dim o As Object, x As String
    On Error Resume Next
    Raise 1, "one"
    Debug.Print Err.Number; Err.Source; "|"; Err.Description
    Err.Clear
    x = "none"
    x = Middle(2)
    Debug.Print "["; x; "]"
    Debug.Print Err.Number; Err.Description
    Err.Clear
    Raise 0, "zero"
    Debug.Print Err.Number; Err.Description
    Err.Clear
    Debug.Print Handled(3)(0)
    Debug.Print Err.Number; Err.Description
    Err.Clear
    Set o = New errorthing
    o.Id = 7
    Fails o
    Debug.Print Err.Number; o.Id
    Err.Clear
    o.Refuse "a text " & o.Id
    Debug.Print Err.Number; Err.Description
End Sub
