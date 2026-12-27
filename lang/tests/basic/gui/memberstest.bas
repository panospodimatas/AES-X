' modules: members.frm
Option Explicit

' A13 V2: every control's Left, Top, Width, Height, Move, Tag, TabIndex, TabStop, ToolTipText, Font and Font*,
' BackColor, ForeColor, MousePointer, Parent, Container, hWnd, ZOrder and Refresh, read and set by a running
' program (run with GXRT_GUI_HIDDEN=1)

Private Sub Try(c As Object, what As String)
    On Error Resume Next
    Select Case what
    Case "width": c.Width = -1
    Case "size": c.FontSize = 0
    Case "pointer": c.MousePointer = 16
    Case "zorder": c.ZOrder 2
    Case "container": Set c.Container = c
    Case "button": Set c.Container = Members.ok
    Case "font": Set c.Font = Members
    Case "left": Debug.Print c.Left
    Case "movetimer": c.Move 1, 2
    Case "parent": Set c.Parent = Members
    Case "none": c.Wobble = 1
    End Select
    Debug.Print what; Err.Number
End Sub

Private Sub Where(c As Control)
    Debug.Print c.Name; c.Left; c.Top; c.Width; c.Height
End Sub

Sub Main()
    Dim c As Object, f As StdFont, g As New StdFont, n As Long
    Load Members
    Where Members.ok
    Where Members.lbl
    Members.ok.Left = 20
    Members.ok.Top = Members.ok.Top + 5
    Members.ok.Width = 90.6
    Members.ok.Height = "30"
    Where Members.ok
    Members.lst.Move 11
    Members.lst.Move 12, 71
    Members.lst.Move 13, , 82
    Members.lst.Move 14, 72, 83, 64
    Where Members.lst
    Members.opt(1).Move Members.opt(0).Left, Members.opt(0).Top + 30
    Where Members.opt(1)
    Members.pic.Move 101, 71, 50, 40
    Where Members.pic
    Debug.Print Members.pic.ScaleWidth; Members.pic.ScaleHeight
    Members.chk.Left = -5
    Where Members.chk
    Members.Mine

    ' Tag: a text, the form's file's until it is set
    Debug.Print "["; Members.ok.Tag; "]["; Members.txt.Tag; "]["; Members.lbl.Tag; "]"
    Members.ok.Tag = "a b"
    Members.txt.Tag = 12.5
    Members.lbl.Tag = "x"
    Members.lbl.Tag = ""
    Members.tick.Tag = "timer's"
    Debug.Print "["; Members.ok.Tag; "]["; Members.txt.Tag; "]["; Members.lbl.Tag; "]["; Members.tick.Tag; "]"
    Debug.Print TypeName(Members.ok.Tag); TypeName(Members.ok.Left); TypeName(Members.ok.FontSize); TypeName(Members.ok.TabStop)

    ' the order of Tab: the others move over
    Debug.Print Members.ok.TabIndex; Members.txt.TabIndex; Members.chk.TabIndex; Members.ok.TabStop
    n = Members.lst.TabIndex
    Members.lst.TabIndex = 0
    Debug.Print n > 0; Members.lst.TabIndex; Members.ok.TabIndex; Members.txt.TabIndex
    Members.lst.TabIndex = 1000
    Debug.Print Members.ok.TabIndex; Members.txt.TabIndex; Members.lst.TabIndex > Members.box.TabIndex
    Members.ok.TabStop = False
    Debug.Print Members.ok.TabStop

    Debug.Print Members.ok.ToolTipText; "|"; Members.lbl.ToolTipText; "|"
    Members.lbl.ToolTipText = "A label"
    Members.ok.ToolTipText = ""
    Debug.Print Members.ok.ToolTipText; "|"; Members.lbl.ToolTipText; "|"

    ' the font: by its parts, and as an object that is the control's
    Members.lbl.FontName = "Courier New"
    Members.lbl.FontSize = 12
    Members.lbl.FontBold = True
    Members.lbl.FontUnderline = True
    Members.lbl.FontStrikethru = True
    Set f = Members.lbl.Font
    Debug.Print f.Name; f.Size; f.Bold; f.Italic; f.Underline; f.Strikethrough; f.Weight; TypeName(f)
    f.Bold = False
    f.Size = 14
    Members.lbl.Font.Underline = False
    Debug.Print Members.lbl.FontBold; Members.lbl.FontSize; Members.lbl.FontUnderline
    Set Members.txt.Font = f
    f.Size = 9
    Debug.Print Members.txt.FontName; Members.txt.FontSize; Members.txt.FontItalic; Members.txt.FontStrikethru; Members.lbl.FontSize
    g.Name = "Arial"
    g.Size = 10
    g.Italic = True
    Set Members.chk.Font = g
    g.Size = 20
    Debug.Print Members.chk.Font.Name; Members.chk.Font.Size; Members.chk.Font.Italic; Members.chk.Font.Bold

    ' colours
    Members.txt.BackColor = vbYellow
    Members.txt.ForeColor = RGB(1, 2, 3)
    Members.lbl.BackColor = &H8000000F
    Members.ok.ForeColor = vbRed
    Debug.Print Members.txt.BackColor = vbYellow; Members.txt.ForeColor; Hex(Members.lbl.BackColor); Members.ok.ForeColor
    Members.pic.BackColor = vbBlue
    Debug.Print Members.pic.BackColor = vbBlue

    Debug.Print Members.ok.MousePointer
    Members.ok.MousePointer = vbHourglass
    Debug.Print Members.ok.MousePointer; Members.txt.MousePointer

    ' where it is: Parent the form, Container what holds it
    Debug.Print Members.chk.Parent Is Members; Members.chk.Container Is Members.box; Members.box.Container Is Members
    Debug.Print Members.chk.Container.Name; Members.tick.Parent Is Members
    Set Members.ok.Container = Members.box
    Set Members.chk.Container = Members
    Debug.Print Members.ok.Container.Name; Members.chk.Container Is Members; Members.ok.Left
    Debug.Print Members.ok.hWnd

    ' over and under the others
    Members.lbl.ZOrder
    Members.pic.ZOrder 1
    Members.txt.ZOrder 0
    Members.bar.ZOrder
    For Each c In Members.Controls
        If Not TypeOf c Is Timer Then c.Refresh
    Next
    Where Members.bar
    For Each c In Members.Controls
        Debug.Print c.Name; " "; TypeName(c); TypeOf c Is CheckBox; TypeOf c Is Control; TypeOf c Is Form
    Next
    Debug.Print TypeOf Members Is Form; TypeOf f Is StdFont; TypeOf Members.ok Is CommandButton

    ' what is refused
    Try Members.ok, "width"
    Try Members.ok, "size"
    Try Members.ok, "pointer"
    Try Members.ok, "zorder"
    Try Members.box, "container"
    Try Members.txt, "button"
    Try Members.txt, "font"
    Try Members.tick, "left"
    Try Members.tick, "movetimer"
    Try Members.ok, "parent"
    Try Members.ok, "none"
    Unload Members
End Sub
