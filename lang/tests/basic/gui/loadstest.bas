' modules: loads.frm hears.cls
Option Explicit

' Load and Unload of a control array's elements, their events, their order in
' menus, what they take from the first one, the errors; Controls.Add,
' Controls.Remove and WithEvents on controls (A13 V4)

Private Sub Try(what As String, ByVal i As Long)
    On Error Resume Next
    Select Case what
    Case "load"
        Load Loads.cmd(i)
    Case "unload"
        Unload Loads.cmd(i)
    Case "label"
        Unload Loads.lone
    Case "add"
        Loads.Controls.Add "VB.Nothing", "x"
    Case "name"
        Loads.Controls.Add "VB.Label", "LONE"
    Case "bad"
        Loads.Controls.Add "VB.Label", "1x"
    Case "in"
        Loads.Controls.Add "VB.Label", "inside", Loads.lone
    Case "remove"
        Loads.Controls.Remove "nobody"
    Case "design"
        Loads.Controls.Remove "lone"
    Case "object"
        Dim c As New Collection
        Dim o As Object
        Set o = c
        Unload o
    End Select
    Debug.Print what; i; Err.Number; " "; Err.Description
End Sub

Sub Main()
    Dim n As Long, i As Long, c As Object, s As String, keep As Object, f As Form
    n = Loads.Controls.Count
    Loads.Show
    Loads.More
    Debug.Print Loads.Controls.Count - n; Loads.cmd.Count; Loads.cmd.LBound; Loads.cmd.UBound
    Loads.cmd(3).Value = True
    Loads.cmd(1).Value = True
    For Each c In Loads.cmd
        s = s & c.Caption & ","
    Next
    Debug.Print s

    ' the errors
    Try "load", 3
    Try "load", 0
    Try "load", -1
    Try "unload", 1
    Try "unload", 9
    Try "label", 0
    Try "object", 0

    ' unloaded: gone from the array and from Controls, its number free again
    Set keep = Loads.cmd(3)
    Unload Loads.cmd(3)
    Debug.Print Loads.cmd.Count; Loads.cmd.UBound; Loads.Controls.Count - n
    Try "unload", 3
    On Error Resume Next
    Debug.Print keep.Caption
    Debug.Print Err.Number; Err.Description
    On Error GoTo 0
    Set keep = Nothing
    Unload Loads.cmd(4)
    Debug.Print Loads.cmd.UBound
    Load Loads.cmd(3)
    Debug.Print Loads.cmd(3).Caption; Loads.cmd(3).Top
    Loads.cmd(3).Tag = "once"
    Loads.cmd(3).Value = True
    Debug.Print Loads.cmd.Count

    ' an option button in its frame, not chosen; a list with the form's rows, not those added since
    Load Loads.opt(4)
    Debug.Print Loads.opt(4).Container.Name; Loads.opt(4).Value; Loads.opt(3).Value; Loads.opt(4).Caption
    Loads.opt(4).Value = True
    Debug.Print Loads.opt(3).Value; Loads.opt(4).Value
    Loads.lst(0).AddItem "blue"
    Load Loads.lst(1)
    Debug.Print Loads.lst(0).ListCount; Loads.lst(1).ListCount; Loads.lst(1).List(1)
    Loads.lst(1).AddItem "white"
    Loads.lst(1).ListIndex = 2
    Load Loads.txt(5)
    Loads.txt(5).Text = "five"
    Debug.Print Loads.txt(0).Text; " "; Loads.txt(5).Text; Loads.txt.UBound
    Loads.shp(0).Shape = 3
    Loads.shp(0).BorderStyle = 0
    Load Loads.shp(1)
    Debug.Print Loads.shp(1).Shape; Loads.shp(1).BorderStyle; Loads.shp(1).Width
    Load Loads.tmr(1)
    Debug.Print Loads.tmr(1).Interval; Loads.tmr(1).Enabled

    ' menu items, after the one before them
    With Loads
        Load .mnuRecent(1)
        Load .mnuRecent(3)
        Load .mnuRecent(2)
        For i = 1 To 3
            .mnuRecent(i).Caption = "file" & i
            .mnuRecent(i).Visible = True
        Next
    End With
    Debug.Print Loads.mnuRecent(0).Visible; Loads.mnuRecent(2).Visible; Loads.mnuRecent.Count
    Unload Loads.mnuRecent(2)
    Debug.Print Loads.mnuRecent.Count; Loads.mnuRecent.UBound

    ' Controls.Add, its errors, WithEvents in the form and in classes
    Loads.Extras
    Debug.Print Loads.Controls("cmdExtra").Caption
    Try "add", 0
    Try "name", 0
    Try "bad", 0
    Try "in", 0
    Try "remove", 0
    Try "design", 0
    Dim a As New Hears, b As New Hears
    a.Name = "a"
    b.Name = "b"
    b.Leave = True
    Set a.Button = Loads.cmd(1)
    Set b.Button = Loads.cmd(1)
    Loads.cmd(1).Value = True
    Loads.cmd(1).Value = True
    Set a.Button = Loads.Controls("cmdExtra")
    a.Button.Value = True
    Set keep = a                            ' (the same, late bound)
    Set keep.Button = Loads.cmd(1)
    Loads.cmd(1).Value = True
    Set keep = Nothing
    Set a = Nothing
    Loads.NoExtras
    Debug.Print Loads.Controls.Count - n

    ' a container unloads with what was made in it
    Dim p As Object
    Set p = Loads.Controls.Add("VB.PictureBox", "pic")
    Debug.Print TypeName(p); Loads.Controls.Count - n
    Set p = Loads.Controls.Add("VB.Frame", "fra2")
    Loads.Controls.Add "VB.Label", "lab2", p
    Debug.Print Loads.Controls("lab2").Container.Name; Loads.Controls.Count - n
    Loads.Controls.Remove p
    Debug.Print Loads.Controls.Count - n
    Set p = Nothing

    ' a form in a variable
    Set f = Loads
    Unload f
    Set f = Nothing
    Set Loads = Nothing
    Debug.Print "end"
End Sub
