Option Explicit

' User-defined types: members, nesting, fixed and dynamic arrays inside, copies

Private Type Point
    X As Long
    Y As Long
End Type

Public Type Person
    Name As String
    Age As Integer
    Tags() As String
    Scores(1 To 3) As Double
    Home As Point
End Type

Sub Main()
    Dim p As Person, q As Person, pts(2) As Point, i As Integer, ppl() As Person
    p.Name = "Ann"
    p.Age = 30
    p.Home.X = 3: p.Home.Y = 4
    p.Scores(2) = 9.5
    p.Tags = Split("red,blue", ",")
    q = p
    q.Name = "Bo"
    q.Tags(0) = "green"
    q.Scores(2) = 1
    Debug.Print p.Name; " "; q.Name; " "; p.Tags(0); " "; q.Tags(0); p.Scores(2); q.Scores(2); p.Home.X * p.Home.Y; q.Age
    For i = 0 To 2
        pts(i).X = i: pts(i).Y = i * i
    Next
    Debug.Print Dist2(pts(2)); Dist2(MakePoint(6, 8))
    Grow p
    Debug.Print p.Age; UBound(p.Tags)
    ReDim ppl(1 To 2)
    ppl(1) = p
    ppl(2).Name = "Cy"
    ReDim Preserve ppl(1 To 3)
    ppl(3).Scores(1) = 7
    Debug.Print ppl(1).Name; ppl(2).Name; ppl(1).Tags(1); ppl(3).Scores(1); UBound(ppl(3).Scores)
End Sub

Function MakePoint(ByVal x As Long, ByVal y As Long) As Point
    MakePoint.X = x
    MakePoint.Y = y
End Function

Function Dist2(pt As Point) As Long
    Dist2 = pt.X * pt.X + pt.Y * pt.Y
End Function

Sub Grow(who As Person)
    who.Age = who.Age + 1
    who.Tags = Split("a b c")
End Sub
