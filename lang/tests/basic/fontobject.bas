Option Explicit

' StdFont (A13 V2) with no form: a font of the program's own; TypeOf VB6's own kinds; a call on what an index gives

Private Function Kind(o As Object) As String
    If TypeOf o Is StdFont Then
        Kind = "font"
    ElseIf TypeOf o Is Control Or TypeOf o Is Form Or TypeOf o Is TextBox Then
        Kind = "control"
    ElseIf TypeOf o Is Collection Then
        Kind = "collection"
    End If
End Function

Sub Main()
    Dim f As New StdFont, g As StdFont, c As New Collection
    Debug.Print f.Name; f.Size; f.Bold; f.Italic; f.Underline; f.Strikethrough; f.Weight; f.Charset
    f.Name = "Arial"
    f.Size = 12
    f.Weight = 700
    f.Italic = True
    Set g = f
    g.Underline = True
    Debug.Print f.Name; f.Size; f.Bold; f.Italic; f.Underline; f.Strikethrough; f.Weight
    Debug.Print Kind(f); " "; Kind(c); " "; TypeName(f)
    c.Add New Collection, "in"
    c(1).Add "one"
    c("in").Add "zero", , 1
    c.Item(1).Add "two"
    Debug.Print c(1).Count; c(1).Item(1); c(1).Item(2); c(1).Item(3)
    On Error Resume Next
    f.Size = 0
    Debug.Print Err.Number
    Err.Clear
    f.Colour = 1
    Debug.Print Err.Number
End Sub
