Attribute VB_Name = "Scales"
Option Explicit

' (A13 V7) What is on a form, a picture box or a user control with a ScaleMode or a Scale of its own is placed and
' sized in it, and its mouse events' X and Y are in it

Private WithEvents also As PictureBox

Private Sub At(what As String, c As Control)
    Debug.Print what; c.Left; c.Top; c.Width; c.Height
End Sub

Public Sub Places()
    At "pixels", cmd
    Debug.Print TypeName(cmd.Left); ln.X1; ln.Y1; ln.X2; ln.Y2
    ScaleMode = vbTwips
    At "twips", cmd
    Debug.Print TypeName(cmd.Left); ln.X1; ln.Y1; ln.X2; ln.Y2
    At "a user control", box
    At "in a frame", cmdIn
    cmdIn.Left = 12
    cmd.Move 150, 300
    cmd.Width = 1500
    ln.X2 = 3000
    ln.Y1 = ln.Y1 - 150
    ScaleMode = vbInches
    cmd.Left = cmd.Left + 0.5
    Debug.Print Format(cmd.Left, "0.0000"); " "; cmd.Height
    ScaleMode = vbCharacters
    At "characters", cmd
    ScaleMode = vbPixels
    At "pixels", cmd
    Debug.Print cmdIn.Left; ln.X1; ln.Y1; ln.X2; ln.Y2
End Sub

Public Sub Own()
    ' x from 0 to 100, y from 0 at the bottom to 100
    Scale (0, 100)-(100, 0)
    cmd.Move 25, 50, 25, 10
    At "its own", cmd
    ln.Y1 = 0
    Debug.Print ln.X1; ln.Y1
    Me.Line (cmd.Left, cmd.Top)-(cmd.Left + cmd.Width, cmd.Top - cmd.Height), vbRed, BF
    Scale
    At "pixels", cmd
    Debug.Print ln.X1; ln.Y1; Hex(Point(101, 151)); " "; Point(99, 149) = Point(2, 2)
    On Error Resume Next
    ScaleMode = vbInches
    cmd.Width = -1
    Debug.Print Err.Number;
    Err.Clear
    cmd.Left = 1000
    Debug.Print Err.Number; cmd.Left = 100 / 96
    ScaleMode = vbPixels
End Sub

Public Sub Inner()
    box.Inside
End Sub

Public Sub Listen()
    Set also = pic
    ScaleMode = vbTwips
    pic.Scale (0, 0)-(1, 1)
    Me.Show
End Sub

Private Sub Form_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "form"; Button; X; Y
    PSet (X, Y), vbRed
    Debug.Print Hex(Point(X, Y))
    ScaleMode = vbInches
End Sub

Private Sub Form_MouseUp(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "form up"; X; Y
End Sub

Private Sub pic_MouseDown(Button As Integer, Shift As Integer, ByVal X As Single, ByVal Y As Single)
    Debug.Print "pic"; X; Y
End Sub

Private Sub also_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "also"; X; Y
End Sub

Private Sub cmd_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "a button's: pixels"; X; Y
End Sub
