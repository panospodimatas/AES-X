' modules: scrolls.frm
Option Explicit

' A13 V7: HScrollBar and VScrollBar as real scroll bars -- their numbers Integers, Min above Max, what they refuse,
' Change as Value is set; Slider apart from them; Line with its ends, its pen, moved as a control
' (run with GXRT_GUI_HIDDEN=1)

Private Sub Try(what As String)
    On Error Resume Next
    Select Case what
    Case "value": Scrolls.across.Value = 101
    Case "below": Scrolls.across.Value = -1
    Case "reversed": Scrolls.upright.Value = 101
    Case "large": Scrolls.across.LargeChange = 0
    Case "small": Scrolls.across.SmallChange = -1
    Case "max": Scrolls.across.Max = 40000
    Case "width": Scrolls.slant.BorderWidth = 0
    Case "style": Scrolls.slant.BorderStyle = 7
    Case "focus": Scrolls.slant.SetFocus
    End Select
    Debug.Print what; Err.Number
End Sub

Private Sub Ends(l As Object)
    Debug.Print l.Name; l.X1; l.Y1; l.X2; l.Y2; "in"; l.Left; l.Top; l.Width; l.Height
End Sub

Sub Main()
    Dim v As Variant, h As HScrollBar, u As VScrollBar, ln As Object, n As Integer
    Load Scrolls
    Debug.Print TypeName(Scrolls.across); " "; TypeName(Scrolls.upright); " "; TypeName(Scrolls.vol); " "; TypeName(Scrolls.slant)
    Debug.Print Scrolls.across.Min; Scrolls.across.Max; Scrolls.across.SmallChange; Scrolls.across.LargeChange; Scrolls.across.Value
    Debug.Print Scrolls.upright.Min; Scrolls.upright.Max; Scrolls.upright.SmallChange; Scrolls.upright.LargeChange; Scrolls.upright.Value
    Debug.Print Scrolls.upright.Left; Scrolls.upright.Top; Scrolls.upright.Width; Scrolls.upright.Height
    v = Scrolls.across.Value
    Debug.Print TypeName(v); " "; TypeName(Scrolls.across.Max); " "; TypeName(Scrolls.across.LargeChange)

    Scrolls.across.Value = 30           ' (as it was: no Change)
    Scrolls.across.Value = 44.5         ' (to the even one)
    Scrolls.across.Value = 100
    Scrolls.upright.Value = 100
    Scrolls.upright.Value = 0
    Scrolls.upright.Value = 25
    Try "value"
    Try "below"
    Try "reversed"
    Try "large"
    Try "small"
    Try "max"
    Debug.Print Scrolls.across.Value; Scrolls.upright.Value; Scrolls.across.Max

    ' turned round and back
    Scrolls.across.Min = 200
    Debug.Print Scrolls.across.Min; Scrolls.across.Max; Scrolls.across.Value
    Scrolls.across.Max = 300
    Debug.Print Scrolls.across.Min; Scrolls.across.Max; Scrolls.across.Value
    Scrolls.across.Min = -50
    Scrolls.across.Max = 50
    Debug.Print Scrolls.across.Min; Scrolls.across.Max; Scrolls.across.Value

    ' made as the program runs: VB6's numbers
    Set h = Scrolls.Controls.Add("VB.HScrollBar", "more")
    Set u = Scrolls.Controls.Add("VB.VScrollBar", "down")
    Debug.Print TypeName(h); h.Min; h.Max; h.SmallChange; h.LargeChange; h.Value; h.Width > h.Height
    Debug.Print TypeName(u); u.Min; u.Max; u.Width < u.Height
    u.Value = 32767
    Debug.Print u.Value

    ' lines
    Ends Scrolls.slant
    Ends Scrolls.dashes
    Ends Scrolls.flat
    Debug.Print Scrolls.slant.BorderWidth; Hex$(Scrolls.slant.BorderColor); Scrolls.slant.BorderStyle; Scrolls.dashes.BorderStyle
    Scrolls.slant.BorderWidth = 7
    Ends Scrolls.slant
    Scrolls.slant.X1 = 300
    Ends Scrolls.slant
    Scrolls.slant.Move 10, 20
    Ends Scrolls.slant
    Scrolls.flat.Y2 = 100
    Scrolls.flat.BorderColor = vbGreen
    Scrolls.flat.Visible = False
    Ends Scrolls.flat
    Debug.Print Hex$(Scrolls.flat.BorderColor); Scrolls.flat.Visible
    Try "width"
    Try "style"
    Try "focus"
    Set ln = Scrolls.Controls.Add("VB.Line", "drawn")
    ln.X1 = -5
    ln.Y1 = 60
    ln.X2 = 15
    ln.Y2 = 60
    Ends ln
    For Each v In Scrolls.Controls
        If TypeOf v Is Line Then n = n + 1
    Next
    Debug.Print TypeName(ln); n
    Unload Scrolls
End Sub
