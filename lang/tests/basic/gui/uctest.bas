' modules: uchost.frm meter.ctl pair.ctl
' hidden: 2000
Option Explicit

' A13 V7: user controls (.ctl), without windows: what they are made from, their properties and events, arrays, one in
' another, Controls.Add, what a form gives them, what cannot be

Private f As uchost

Sub Wrong(ByVal what As Integer)
    On Error Resume Next
    Dim o As Object
    Set o = f.Meter1
    Select Case what
        Case 1: f.Meter1.Value = 61
        Case 2: o.lblText.Caption = "x"
        Case 3: o.Nothing_ = 1
        Case 4: o.Caption = 5: o.WindowState = 1
        Case 5: Unload f.row(0)
        Case 6: f.Controls.Add "Project1.Nobody", "nobody"
        Case 7: Set o = f.Controls("Meter1"): f.Controls.Remove "Meter1"
    End Select
    Debug.Print what; Err.Number; Err.Description
End Sub

Sub Main()
    Dim m As meter, o As Object, c As Control, late As Object, bag As New PropertyBag, b() As Byte
    Set f = New uchost
    Debug.Print f.Meter1.Own
    Debug.Print TypeName(f.Meter1); TypeOf f.Meter1 Is meter; TypeOf f.Meter1 Is Control; TypeOf f.Meter1 Is Form; TypeOf f.Meter1 Is pair

    ' its properties and its events
    f.Meter1.Value = 9
    f.Hold = True
    f.Meter1.Value = 20
    f.Hold = False
    Debug.Print f.Meter1.Value
    Set m = f.Meter1
    m.Press
    m.BackColor = vbRed
    Debug.Print Hex(m.BackColor); " "; m.Save

    ' what its form gives it
    With f.Meter1
        Debug.Print .Left; .Top; .Width; .Height; .Visible; .TabIndex; .ToolTipText; " "; .Container Is f; .Parent.Caption
        .Move 20, 12, 200
        .Tag = "tagged"
        Debug.Print .Left; .Width; .Tag; " "; .Own
        .Grow 160, 64
        Debug.Print .Width; .Height
        .Visible = False
        Debug.Print .Visible; f.Meter1.Enabled
        .Visible = True
    End With
    Debug.Print m.Story

    ' an array of them
    Debug.Print f.row.Count; f.row(0).Value; f.row(2).Value; f.row(2).Caption
    f.row(2).Value = 3
    Load f.row(3)
    Debug.Print f.row(3).Story; f.row(3).Value; f.row(3).Index
    f.row(3).Value = 4
    For Each o In f.row
        Debug.Print o.Name; o.Index; o.Value; ";";
    Next
    Debug.Print
    Unload f.row(3)
    Debug.Print f.row.Count

    ' one with others in it
    Debug.Print f.pair1.Title; f.pair1.Sum
    f.pair1.Both 30
    f.pair1.Both 50
    Debug.Print f.pair1.Sum
    Set f.pair1.Friend_ = f.Meter1
    f.pair1.Choose

    ' all the form's controls
    For Each c In f.Controls
        Debug.Print c.Name; " "; TypeName(c); "; ";
    Next
    Debug.Print

    ' made as the program runs
    Set late = f.Controls.Add("Project1.Meter", "late1")
    Debug.Print late.Story; " "; late.Caption; late.Width; late.Height
    late.Value = 50
    Debug.Print f.Controls("late1").Value
    f.Controls.Remove "late1"
    On Error Resume Next
    Debug.Print late.Value
    Debug.Print late.Left
    Debug.Print Err.Number
    Err.Clear
    On Error GoTo 0
    Set late = Nothing

    Dim i As Integer
    For i = 1 To 7
        Wrong i
    Next

    ' a PropertyBag by itself
    bag.WriteProperty "Name", "A ""b"""
    bag.WriteProperty "Size", 2.5
    bag.WriteProperty "On", True
    bag.WriteProperty "Day", #3/4/2026 5:06:07 PM#
    bag.WriteProperty "Same", 7, 7
    b = bag.Contents
    Set bag = New PropertyBag
    bag.Contents = b
    Debug.Print bag.ReadProperty("name"); bag.ReadProperty("Size"); TypeName(bag.ReadProperty("On")); " "; Format(bag.ReadProperty("Day"), "yyyy-mm-dd hh:nn:ss"); " "; bag.ReadProperty("Same", "none")

    f.Show
    Debug.Print m.Story
    Set m = Nothing
    Set f = Nothing
End Sub
