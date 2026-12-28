' modules: owns.frm
Option Explicit

' A13 V3: a text box's selection, MaxLength, PasswordChar, Alignment and Locked; the lists' List(i) =, ItemData,
' Selected, SelCount, NewIndex, TopIndex, Sorted; a list view's ListItems and ColumnHeaders; a tab strip's tabs
' (run with GXRT_GUI_HIDDEN=1)

Private Sub Try(what As String)
    Dim o As Object
    On Error Resume Next
    Select Case what
    Case "selstart": Owns.txt.SelStart = -1
    Case "maxlength": Owns.txt.MaxLength = -1
    Case "alignment": Owns.txt.Alignment = 3
    Case "multiline": Owns.txt.MultiLine = True
    Case "list": Owns.lst.List(9) = "x"
    Case "itemdata": Debug.Print Owns.lst.ItemData(9)
    Case "additem": Owns.lst.AddItem "x", 9
    Case "removeitem": Owns.lst.RemoveItem 9
    Case "selected": Owns.many.Selected(4) = True
    Case "sorted": Owns.srt.Sorted = False
    Case "topindex": Owns.lst.TopIndex = -1
    Case "text": Owns.pick.Text = "East"
    Case "row": Debug.Print Owns.lv.ListItems(9).Text
    Case "rowkey": Debug.Print Owns.lv.ListItems("nokey").Text
    Case "twice": Owns.lv.ListItems.Add , "k1", "again"
    Case "subitem": Owns.lv.ListItems(1).SubItems(5) = "x"
    Case "column": Debug.Print Owns.lv.ColumnHeaders(9).Text
    Case "view": Owns.lv.View = 4
    Case "select": Set Owns.lv.SelectedItem = Owns.lv.ColumnHeaders(1)
    Case "tab": Debug.Print Owns.tabs.Tabs(3).Caption
    End Select
    Debug.Print what; Err.Number; Err.Description
End Sub

Private Sub Selection(c As Object)
    Debug.Print c.SelStart; c.SelLength; "["; c.SelText; "]"
End Sub

Private Sub Items(c As Object)
    Dim i As Integer, s As String
    For i = 0 To c.ListCount - 1
        s = s & c.List(i) & "=" & c.ItemData(i) & " "
    Next
    Debug.Print c.ListCount; s
End Sub

Private Sub Rows()
    Dim li As Object, s As String
    For Each li In Owns.lv.ListItems
        s = s & li.Index & ":" & li.Text & "/" & li.SubItems(1) & "/" & li.SubItems(2) & "(" & li.Key & ") "
    Next
    Debug.Print Owns.lv.ListItems.Count; s
End Sub

Sub Main()
    Dim li As Object, gone As Object, ch As Object, t As Object, i As Integer
    Load Owns

    ' the text box
    With Owns.txt
        Selection Owns.txt
        .SelStart = 6
        .SelLength = 3
        Selection Owns.txt
        .SelText = "Wo"
        Selection Owns.txt
        .SelStart = 100
        Selection Owns.txt
        .SelText = "!"
        .SelStart = 0
        .SelLength = Len(.Text)
        Selection Owns.txt
        .Text = "αβγδ"
        .SelStart = 1
        .SelLength = 2
        Selection Owns.txt
        Debug.Print .MaxLength; .Locked; .MultiLine; "["; .PasswordChar; "]"; .Alignment
        .MaxLength = 20
        .Locked = True
        .PasswordChar = "•"
        .Alignment = vbRightJustify
        Debug.Print .MaxLength; .Locked; "["; .PasswordChar; "]"; .Alignment
    End With
    Debug.Print Owns.secret.MaxLength; Owns.secret.Locked; "["; Owns.secret.PasswordChar; "]"
    Owns.secret.PasswordChar = ""
    Debug.Print "["; Owns.secret.PasswordChar; "]"; Owns.notes.MultiLine
    Owns.notes.SelStart = 1
    Owns.notes.SelLength = 1
    Selection Owns.notes
    Owns.lbl.Alignment = vbCenter
    Debug.Print Owns.lbl.Alignment

    ' the lists
    With Owns.lst
        Debug.Print .NewIndex
        .AddItem "two"
        .ItemData(.NewIndex) = 2
        .AddItem "three"
        .ItemData(.NewIndex) = 3
        .AddItem "one", 0
        Debug.Print .NewIndex
        .ItemData(.NewIndex) = -1
        Items Owns.lst
        .List(1) = "zwei"
        .List(3) = "four"
        .RemoveItem 2
        Debug.Print .NewIndex; .SelCount; .MultiSelect; .Sorted; .Style; "["; .List(17); "]"
        Items Owns.lst
        .Selected(1) = True
        Debug.Print .ListIndex; .Selected(0); .Selected(1); .SelCount; .Text
        .Selected(1) = False
        .Text = "FOUR"
        .Text = "none"
        .TopIndex = 0           ' (where rows are higher, choosing "four" scrolled)
        Debug.Print .ListIndex; .TopIndex
        .Clear
        Debug.Print .ListCount; .NewIndex
    End With
    With Owns.srt
        .AddItem "pear"
        .ItemData(.NewIndex) = 1
        .AddItem "Apple"
        .ItemData(.NewIndex) = 2
        .AddItem "fig"
        .ItemData(.NewIndex) = 3
        Debug.Print .NewIndex; .Sorted
    End With
    Items Owns.srt
    With Owns.many
        .Selected(0) = True
        .Selected(2) = True
        .Selected(2) = True
        Debug.Print .MultiSelect; .SelCount; .Selected(0); .Selected(1); .Selected(2)
        .Selected(0) = False
    End With
    With Owns.ticks
        .Selected(1) = True
        Debug.Print .Style; .SelCount; .Selected(0); .Selected(1)
    End With
    With Owns.cbo
        .Text = "Patras"
        .SelStart = 0
        .SelLength = 3
        .SelText = "Ma"
        Debug.Print .Text; .ListIndex; .Style
        .ItemData(2) = 75
        .AddItem "Rome", 1
        Items Owns.cbo
    End With
    Owns.pick.Text = "South"
    Debug.Print Owns.pick.ListIndex; Owns.pick.Style

    ' the list view
    With Owns.lv
        Debug.Print .View; .ColumnHeaders.Count; .ListItems.Count; .SelectedItem Is Nothing
        Set ch = .ColumnHeaders.Add(, "name", "Name", 100)
        Debug.Print TypeName(ch); ch.Index; ch.Key; ch.Text; ch.Width; ch.Alignment; ch.SubItemIndex
        .ColumnHeaders.Add , , "Size", 60, 1
        .ColumnHeaders.Add 2, "kind", "Kind"
        For Each ch In .ColumnHeaders
            Debug.Print ch.Index; ch.Text; ch.Width; ch.Alignment; "["; ch.Key; "]"
        Next
        .ColumnHeaders("kind").Text = "Sort of"
        .ColumnHeaders(2).Width = 70
        Debug.Print .ColumnHeaders(2).Text; .ColumnHeaders("kind").Width

        Set li = .ListItems.Add(, "k1", "delta")
        li.SubItems(1) = "file"
        li.SubItems(2) = "40"
        li.Tag = 4.5
        Debug.Print TypeName(li); li.Index; li.Text; li.Key; li.Tag; li.SubItems(1); TypeName(li.Tag)
        Set li = .ListItems.Add(, , "Alpha")
        li.ListSubItems.Add , , "folder"
        li.ListSubItems.Add , , "10"
        Debug.Print li.ListSubItems.Count; li.ListSubItems(2).Text; li.ListSubItems(1).Index
        li.ListSubItems(2).Text = "11"
        .ListItems.Add 1, "k2", "charlie"
        .ListItems(1).SubItems(1) = "link"
        .ListItems("K2").Key = "k3"
        Rows
        .SortKey = 0
        .Sorted = True
        Rows
        Debug.Print li.Index; .ListItems("k1").Tag
        .SortOrder = 1
        Rows
        .SortKey = 1
        Rows
        .SortKey = 0
        .SortOrder = 0
        .ListItems.Add , "k4", "Bravo"
        Rows
        .Sorted = False

        Set .SelectedItem = .ListItems("k4")
        Debug.Print .SelectedItem.Text; .ListItems(2).Selected; .ListItems(1).Selected
        .ListItems(1).Selected = True
        Debug.Print .SelectedItem.Text
        Set .SelectedItem = Nothing
        Debug.Print .SelectedItem Is Nothing
        .MultiSelect = True
        .CheckBoxes = True
        .FullRowSelect = False
        .GridLines = True
        .ListItems(1).Selected = True
        .ListItems(3).Selected = True
        .ListItems(3).Checked = True
        Debug.Print .MultiSelect; .CheckBoxes; .FullRowSelect; .GridLines; .ListItems(3).Checked; .ListItems(2).Checked
        For i = 1 To .ListItems.Count
            If .ListItems(i).Selected Then Debug.Print "selected"; i
        Next
        .ListItems(2).ForeColor = vbRed
        Debug.Print Hex$(.ListItems(2).ForeColor); " "; Hex$(.ListItems(1).ForeColor)
        Debug.Print .FindItem("CHARLIE").Index; .FindItem("bra", , , 1).Index; .FindItem("bra") Is Nothing; .FindItem("file", 1).Text; .FindItem("4.5", 2).Text
        Debug.Print .GetFirstVisible.Index; .ListItems(1).EnsureVisible

        Set gone = .ListItems("k4")
        .ListItems.Remove "k4"
        On Error Resume Next
        Debug.Print gone.Text
        Debug.Print Err.Number
        On Error GoTo 0
        Rows
        .ColumnHeaders.Remove 2
        Debug.Print .ColumnHeaders.Count; .ColumnHeaders(2).Text
        .View = 0
        Debug.Print .View
    End With

    ' the tab strip
    With Owns.tabs
        Debug.Print .Tabs; .Tabs.Count; .Tabs(1).Caption; .SelectedItem.Index; .TabCaption(1)
        .Tabs(2).Key = "b"
        .Tabs("b").Caption = "Zweite"
        .Tabs("b").Tag = "tagged"
        Set .SelectedItem = .Tabs("b")
        Debug.Print .Tab; .SelectedItem.Caption; .SelectedItem.Tag; .Tabs(1).Selected
        .TabCaption(0) = "Erste"
        For Each t In .Tabs
            Debug.Print TypeName(t); t.Index; t.Caption
        Next
    End With

    Try "selstart"
    Try "maxlength"
    Try "alignment"
    Try "multiline"
    Try "list"
    Try "itemdata"
    Try "additem"
    Try "removeitem"
    Try "selected"
    Try "sorted"
    Try "topindex"
    Try "text"
    Try "row"
    Try "rowkey"
    Try "twice"
    Try "subitem"
    Try "column"
    Try "view"
    Try "select"
    Try "tab"

    Set li = Owns.lv.ListItems(1)
    Unload Owns
    Set Owns = Nothing
    On Error Resume Next
    Debug.Print li.Text
    Debug.Print Err.Number
End Sub
