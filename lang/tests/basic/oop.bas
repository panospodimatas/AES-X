' modules: shape.cls circle.cls square.cls ticker.cls listener.cls
Option Explicit

' Implements, Collection, With, Event / RaiseEvent / WithEvents

Private Type Pt
    X As Long
    Y As Long
End Type

Private WithEvents tk As Ticker

Sub Main()
    Dim shapes As New Collection, s As Shape, c As Circle, q As Square, x As Variant, total As Double
    Set c = New Circle
    c.Radius = 2
    Set q = New Square
    q.Side = 3
    shapes.Add c, "c"
    shapes.Add q
    Debug.Print shapes.Count; TypeName(shapes)
    For Each x In shapes
        Set s = x
        Debug.Print s.Name; s.Area
        total = total + s.Area
    Next
    Debug.Print total; TypeOf c Is Shape; TypeOf q Is Circle
    Set s = shapes("c")
    Debug.Print s.Name; shapes(2).Side
    shapes.Remove 1
    Debug.Print shapes.Count
    With c
        .Radius = 10
        Debug.Print .Radius; .Radius * 2
    End With
    Dim p As Pt
    With p
        .X = 1: .Y = 2
    End With
    Debug.Print p.X + p.Y
    Set tk = New Ticker
    tk.Run 5
    Dim l As New Listener, t2 As New Ticker
    l.Attach t2
    t2.Run 4
    Debug.Print l.Total
    Set tk = Nothing
    ' A member named Tabs, by its class and late bound (a tab strip's Tabs is a number and a collection)
    Dim o As Object
    Set o = c
    c.Tabs.Add 7
    o.Tabs.Add 8
    Debug.Print c.Tabs.Count; o.Tabs.Count; o.Tabs(2); c.Tabs(1)
    Set c.Tabs = Nothing
    Set o = New Circle
    Debug.Print c.Tabs.Count; o.Tabs.Count
End Sub

Private Sub tk_Tick(ByVal n As Long, Cancel As Boolean)
    Debug.Print "tick"; n
    If n = 3 Then Cancel = True
End Sub

Private Sub tk_Done(ByVal message As String)
    Debug.Print message
End Sub
