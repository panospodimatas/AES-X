' modules: comps.frm
Option Explicit

' The components' members through their descriptors and run time (ncomprt.c), and design
' properties nformc's code does not set; containers: a panel, a group box, a scroll box
' (a control in it reached through its panel) (run with NBRT_GUI_HIDDEN=1)

Sub Main()
    Comps.Show
    Debug.Print Comps.volume.Min; Comps.volume.Max; Comps.volume.Value
    Comps.volume.Value = 12.5
    Debug.Print Comps.volume.Value
    Comps.done.Value = 25
    Debug.Print Comps.done.Min; Comps.done.Max; Comps.done.Value
    Debug.Print Comps.todo.ListCount; Comps.todo.List(1); Comps.plain.List(0)
    Comps.todo.AddItem "Eggs"
    Comps.todo.ListIndex = 2
    Debug.Print Comps.todo.Text; Comps.todo.ListCount
    Comps.todo.RemoveItem 0
    Debug.Print Comps.todo.ListCount
    Comps.note.Text = "hello"
    Comps.note.Locked = True
    Debug.Print Comps.opts.Caption; Comps.top.Visible; Comps.deep.Text; Comps.status.Caption
    Comps.opts.Caption = "Choices"
    Comps.top.Visible = False
    Comps.fast.Value = vbChecked
    Debug.Print Comps.opts.Caption; Comps.top.Visible; Comps.fast.Value
    Debug.Print Comps.who.Text; Comps.who.LabelCaption; Comps.bar.SimpleText; Comps.framed.Caption; Comps.ok.Caption; Comps.tools.Visible
    Comps.who.LabelCaption = "Who:"
    Comps.bar.SimpleText = "Done"
    Debug.Print Comps.who.LabelCaption; Comps.bar.SimpleText
    Debug.Print Comps.sizes.ListIndex; Comps.sizes.List(0); Comps.sizes.ListCount; Comps.sizes.Caption
    Comps.sizes.ListIndex = 0
    Debug.Print Comps.book.Tab; Comps.book.Tabs; Comps.second.Text
    Comps.book.Tab = 1
    Debug.Print Comps.book.Tab
    Debug.Print Comps.heads.SectionCount; Comps.heads.SectionText(1); Comps.heads.ClickedSection; Comps.line.Shape; Comps.line.Style
    Comps.heads.AddSection "Kind"
    Comps.line.Shape = "frame"
    Debug.Print Comps.heads.SectionCount; Comps.line.Shape
    Comps.grid.SetCell 1, 2, "B2"
    Debug.Print Comps.grid.Cols; Comps.grid.Rows; Comps.grid.FixedRows; Comps.grid.Cell(1, 2); Comps.grid.Col; Comps.grid.Row
    Comps.grid.Row = 3
    Debug.Print Comps.props.Count; Comps.props.Key(1); Comps.props.Value("Name")
    Comps.props.SetValue "Name", "Bo"
    Comps.props.InsertRow "Kind", "file"
    Debug.Print Comps.props.Value("Name"); Comps.props.Count; Comps.props.Key(2)
    Debug.Print Comps.cal.Value; Comps.cal.DayOfWeek; Comps.cal.StartOfWeek
    Comps.cal.Month = 2
    Debug.Print Comps.cal.Value; Comps.cal.Day
    Debug.Print Comps.when.Value; Comps.when.Time; Comps.when.Hour; Comps.when.Kind
    Comps.when.Year = 2025
    Comps.when.Minute = 45
    Debug.Print Comps.when.Value; Comps.when.Time
    Debug.Print Comps.paint.ListCount; Comps.paint.Style; Comps.paint.Selected; Comps.paint.ListIndex; Comps.paint.List(20)
    Comps.paint.Selected = vbYellow
    Comps.paint.AddColor RGB(1, 2, 3), "Deep"
    Debug.Print Comps.paint.ListIndex; Comps.paint.ListCount; Comps.paint.Colors(21)
    Debug.Print Comps.find.FindText; Comps.find.MatchCase; Comps.swap.ReplaceText; Comps.swap.ReplaceAll
    Comps.find.FindText = "pin"
    Debug.Print Comps.find.FindText; Comps.open.DialogTitle; Comps.open.FilterIndex; Comps.font.FontName; Comps.font.FontSize; Comps.font.FontBold; Comps.pick.Color
    Debug.Print Comps.icons.Count; Comps.icons.FileName(1); Comps.icons.Add("star.png"); Comps.icons.Count
    If Comps.acts.Execute("Load") Then Debug.Print "ran"; Comps.acts.Count; Comps.acts.Action(0)
    Comps.acts.SetEnabled "Save", False
    Debug.Print Comps.acts.IsEnabled("Save"); Comps.acts.Execute("Save")
    Debug.Print Comps.strip.TabCount; Comps.strip.TabText(1); Comps.phone.Text; Comps.phone.ClipText; Comps.phone.IsComplete
    Comps.strip.SelectedTab = 1
    Comps.phone.Text = "12"
    Debug.Print Comps.strip.SelectedTab; Comps.phone.IsComplete; Comps.phone.Mask
    Debug.Print Comps.board.Cols; Comps.board.CellWidth; Comps.tree.Count; Comps.tree.NodeText(1); Comps.tree.Parent(3)
    Comps.tree.SelectedIndex = 2
    Debug.Print Comps.tree.SelectedPath; Comps.tree.Add(3, "Walnut"); Comps.tree.Count
    Comps.rich.SelBold = True
    Comps.rich.AddText " more"
    Debug.Print Comps.rich.Text
    Comps.popAll.Enabled = False
    Debug.Print Comps.pop.Count; Comps.popCut.Caption; Comps.popAll.Enabled
    Comps.righty.Text = "Right"
    Debug.Print Comps.split.Position; Comps.lefty.Text; Comps.righty.Text
    Comps.split.Position = 120
    Debug.Print Comps.split.Position
    Debug.Print TypeName(Comps.volume.Value); TypeName(Comps.todo.ListCount)
    Unload Comps
End Sub
