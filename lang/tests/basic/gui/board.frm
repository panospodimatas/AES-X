Attribute VB_Name = "Board"
Option Explicit

' (A13 V3) A form's own members, most of them without Me; its drawing and a
' picture box's in coordinates of their own; PaintPicture, Point, Image

Private Sub Fails(ByVal What As String)
    Debug.Print What; Err.Number; Err.Description
    Err.Clear
End Sub

Public Sub Members()
    Dim w As Long, f As New StdFont, i As Integer
    Debug.Print Caption; " "; Name; " "; TypeName(Me); " "; Me.Name
    Caption = "Board two"
    Debug.Print Me.Caption; Len(Caption)
    Tag = "a tag"
    Debug.Print Tag; " "; Enabled; Visible; KeyPreview
    KeyPreview = True
    Enabled = False
    Debug.Print KeyPreview; Enabled
    Enabled = True

    Move 100, 120, 330, 260
    Debug.Print Left; Top; Width; Height
    w = ScaleWidth
    Width = Width + 20
    Debug.Print ScaleWidth - w; ScaleHeight <= Height    ' (X11: no frame, the window manager's)
    Left = 7
    Me.Top = 9
    Me.Move 8
    Debug.Print Left; Top; Width; Height; Left("function", 4)

    Debug.Print WindowState
    WindowState = vbMaximized
    Debug.Print WindowState
    WindowState = vbNormal
    Debug.Print Me.WindowState; MousePointer
    MousePointer = vbHourglass
    Debug.Print MousePointer; ActiveControl Is Nothing; Icon Is Nothing
    MousePointer = vbDefault
    BackColor = vbYellow
    ForeColor = RGB(1, 2, 3)
    Debug.Print Hex(BackColor); " "; Hex(ForeColor)
    f.Name = "Monaspace Neon"
    f.Size = 14
    f.Bold = True
    Set Font = f
    Debug.Print FontName; FontSize; FontBold; Font.Italic; Text1.FontBold
    FontSize = 9
    Font.Bold = False
    Debug.Print Font.Size; FontBold
    ZOrder
    Refresh
    PopupMenu mnuEdit
    PopupMenu mnuEdit, vbPopupMenuRightButton, 10, 20
    For i = 0 To Controls.Count - 1
        Debug.Print Controls(i).Name; " ";
    Next
    Debug.Print
End Sub

Public Sub Draws()
    Dim p As StdPicture
    Move 0, 0, Width - ScaleWidth + 300, Height - ScaleHeight + 200
    BackColor = vbWhite
    AutoRedraw = True
    Debug.Print AutoRedraw; ScaleMode; ScaleLeft; ScaleTop; ScaleWidth; ScaleHeight
    Line (10, 10)-(50, 40), vbRed, BF
    Debug.Print Hex(Point(20, 20)); " "; Hex(Point(60, 20)); Point(-1, 0); Point(300, 0)
    Debug.Print CurrentX; CurrentY
    Line -(100, 20)
    Line Step(5, 5)-Step(10, 10), vbBlue, B
    Debug.Print CurrentX; CurrentY; Hex(Point(105, 28)); " "; Hex(Point(110, 30))
    PSet (3, 4), vbGreen
    PSet Step(2, 0), vbGreen
    Debug.Print Hex(Point(3, 4)); " "; Hex(Point(5, 4))
    FillStyle = vbFSSolid
    FillColor = vbCyan
    Circle (150, 100), 20, vbBlack
    Debug.Print Hex(Point(150, 100)); FillStyle; CurrentX; CurrentY
    DrawWidth = 3
    DrawStyle = vbDot
    Debug.Print DrawWidth; DrawStyle; DrawMode
    DrawWidth = 1
    DrawStyle = vbSolid

    ' A mode: inverted twice is as it was
    DrawMode = vbInvert
    Line (10, 10)-(50, 40), , BF
    Debug.Print Hex(Point(20, 20));
    Line (10, 10)-(50, 40), , BF
    Debug.Print " "; Hex(Point(20, 20)); DrawMode
    DrawMode = vbCopyPen

    ' Coordinates of its own
    Scale (-1, 1)-(1, -1)
    Debug.Print ScaleMode; ScaleLeft; ScaleTop; ScaleWidth; ScaleHeight
    PSet (0, 0), vbMagenta
    Debug.Print CurrentX; CurrentY; Hex(Point(0, 0))
    ScaleMode = vbPixels
    Debug.Print Hex(Point(150, 100)); CurrentX; CurrentY; ScaleLeft; ScaleWidth
    ScaleWidth = 30
    ScaleLeft = 1
    Debug.Print ScaleMode; ScaleWidth; ScaleHeight; ScaleX(3, vbUser, vbPixels)
    Scale
    Debug.Print ScaleMode; ScaleX(1, vbInches, vbPixels); ScaleY(15, vbTwips, vbPixels); ScaleX(2540); ScaleX(1, vbInches, vbPoints)
    ScaleMode = vbTwips
    Debug.Print ScaleWidth; ScaleHeight
    ScaleMode = vbPixels

    ' Text
    Cls
    Debug.Print CurrentX; CurrentY; Hex(Point(20, 20))
    Print "Hello"; 42
    Debug.Print CurrentX; CurrentY = TextHeight("Hello"); TextWidth("Hello") > 0; TextWidth("Hello Hello") > TextWidth("Hello")
    CurrentX = 20
    Print "Hello";
    Debug.Print CurrentX = 20 + TextWidth("Hello"); TextHeight("a" & vbCrLf & "b") = 2 * TextHeight("a")
    Print

    ' The picture box, With, PaintPicture
    With Picture1
        .BackColor = vbWhite
        .Line (0, 0)-(9, 9), vbRed, BF
        .PSet (12, 0), vbBlue
        .Print "x";
        Debug.Print Hex(.Point(5, 5)); " "; Hex(.Point(12, 0)); .CurrentX > 12
        .Cls
        .Line (0, 0)-(9, 9), vbRed, BF
        .Line (10, 0)-(19, 9), vbBlue, BF
        Set p = .Image
        Debug.Print p.Width; p.Height; p.Type
    End With
    Cls
    PaintPicture p, 100, 100
    Debug.Print Hex(Point(105, 105)); " "; Hex(Point(115, 105)); " "; Hex(Point(125, 105))
    PaintPicture p, 100, 100, 20, 20, 0, 0, 20, 10
    Debug.Print Hex(Point(105, 118)); " "; Hex(Point(115, 118))
    PaintPicture p, 119, 100, -20, 10, 0, 0, 20, 10
    Debug.Print Hex(Point(105, 105)); " "; Hex(Point(115, 105))
    PaintPicture p, 100, 100, , , , , 10, 10, vbSrcInvert
    Set Picture = p
    Debug.Print Picture.Width; Hex(Point(5, 5)); " "; Hex(Point(15, 5)); Image.Width
    Set Picture = Nothing
    Debug.Print Picture.Type; Hex(Point(5, 5))
    Picture1.AutoSize = True
    Set Picture1.Picture = LoadPicture()
    Debug.Print Picture1.Width; Picture1.AutoSize
    Picture1.Scale (0, 0)-(10, 10)
    Picture1.Line (5, 5)-(10, 10), vbGreen, BF
    Debug.Print Hex(Picture1.Point(7, 7)); " "; Hex(Picture1.Point(2, 2)); Picture1.ScaleWidth; Picture1.TextWidth("a") > 0
End Sub

' What the program declares goes before the form's: a local Width, its own SetFocus
Private Function SetFocus(ByVal n As Long) As Long
    SetFocus = n * 2
End Function

Public Sub Shadows()
    Dim Width As Integer, Tag As String
    Width = 5
    Tag = "local"
    Debug.Print Width; Tag; SetFocus(4); Me.Width > 5; Me.Tag
    Debug.Print Controls("text1").Text; " "; Controls(0).Name; Controls.Count; TypeName(Controls)
End Sub

Public Sub Errors()
    On Error Resume Next
    WindowState = 3: Fails "windowstate"
    Width = -1: Fails "width"
    ScaleMode = 8: Fails "scalemode"
    ScaleWidth = 0: Fails "scalewidth"
    Scale (1, 1)-(1, 2): Fails "scale"
    DrawMode = 17: Fails "drawmode"
    DrawStyle = -1: Fails "drawstyle"
    PopupMenu Text1: Fails "popupmenu"
    PaintPicture LoadPicture(), 0, 0: Fails "paintpicture"
    Me.Nothere = 1: Fails "nothere"
    MousePointer = 50: Fails "mousepointer"
    Debug.Print Controls(99).Name: Fails "controls"
    Debug.Print Controls("none").Name: Fails "controlname"
End Sub
