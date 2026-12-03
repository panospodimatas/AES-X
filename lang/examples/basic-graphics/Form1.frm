Attribute VB_Name = "Form1"
Option Explicit

' A PictureBox the program draws on (kept, as VB6's AutoRedraw), Image's
' Picture and Stretch, Shapes and a DriveListBox. sun.png goes into the program.

Private Sub Form_Load()
    Dim i As Integer
    ' A sunburst, a filled circle, a filled box and a line of text
    For i = 0 To 11
        Picture1.Line (130, 85)-(130 + 70 * Cos(i * 3.14159 / 6), 85 + 70 * Sin(i * 3.14159 / 6)), QBColor(i + 1)
    Next
    Picture1.FillStyle = 0
    Picture1.FillColor = RGB(135, 206, 250)
    Picture1.Circle (130, 85), 25, vbBlue
    Picture1.FillStyle = 1
    Picture1.Line (10, 10)-(60, 40), vbRed, BF
    Picture1.CurrentX = 10
    Picture1.CurrentY = 145
    Picture1.Print "Click me: Line, Circle, Print"
    lblDrive.Caption = Drive1.Drive
End Sub

Private Sub Picture1_Click()
    ' One more circle, kept with the rest
    Picture1.Circle (20 + Rnd * 220, 20 + Rnd * 130), 5 + Rnd * 10, QBColor(Int(Rnd * 15))
End Sub

Private Sub Picture1_Paint()
    ' Drawn each time the box is, not kept: a frame
    Picture1.Line (0, 0)-(Picture1.ScaleWidth - 1, Picture1.ScaleHeight - 1), vbBlack, B
End Sub

Private Sub cmdShape_Click()
    Shape1.Shape = (Shape1.Shape + 1) Mod 6
    Set Image2.Picture = Image1.Picture
End Sub

Private Sub Drive1_Change()
    lblDrive.Caption = Drive1.Drive
End Sub
