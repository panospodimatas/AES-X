' modules: counter.cls node.cls
Option Explicit

' Objects: New, Set, Nothing, Is, TypeOf, properties, late binding (Object, Variant),
' As New, object fields, ByVal objects, Class_Terminate when the last reference goes

Sub Main()
    Dim a As Counter, b As Counter, o As Object, v As Variant
    Set a = New Counter
    a.Name = "a"
    a.Bump
    a.Bump 3
    Debug.Print a.Name; a.Count; a.Stride
    Set b = a
    b.Bump
    Debug.Print a.Count; a Is b; b Is Nothing
    Set b = a.Twice()
    b.Bump 2
    Debug.Print b.Name; b.Count; TypeOf b Is Counter; TypeName(b)
    Set o = b
    o.Bump
    Debug.Print o.Count; o.Name; TypeName(o)
    o.Name = "late"
    Debug.Print b.Name
    o.Bump 5
    Debug.Print o.Count
    Debug.Print o.Twice().Name
    Set v = a
    Debug.Print v.Count; IsObject(v); VarType(v)
    Set v = Nothing
    Set o = Nothing
    Set b = Nothing
    Debug.Print "b gone"
    Dim auto As New Counter
    auto.Name = "auto"
    Debug.Print auto.Count
    Dim head As Node, n As Node, i As Integer, total As Long
    For i = 1 To 3
        Set n = New Node
        n.Value = i * 10
        Set n.NextNode = head
        Set head = n
    Next
    Set n = head
    Do While Not n Is Nothing
        total = total + n.Value
        Set n = n.NextNode
    Loop
    Debug.Print total
    Demo a
    Debug.Print "end"
End Sub

Sub Demo(ByVal c As Counter)
    c.Bump 10
    Debug.Print c.Count
End Sub
