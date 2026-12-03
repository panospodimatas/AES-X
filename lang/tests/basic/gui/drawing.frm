Attribute VB_Name = "Drawing"
Option Explicit

' A picture box's drawing (Line, PSet, Circle, Print, Cls and where they leave
' CurrentX, CurrentY), Image's Picture and Stretch, LoadPicture, a shape's
' properties and a drive list's Drive

Private Sub Form_Load()
    Debug.Print Picture1.ScaleWidth; Picture1.ScaleHeight; Picture1.ScaleMode
    Debug.Print Hex(Picture1.ForeColor); " "; Hex(Picture1.BackColor)
    Picture1.Line (10, 10)-(50, 40), vbRed, BF
    Picture1.Line -(100, 20)
    Debug.Print Picture1.CurrentX; Picture1.CurrentY
    Picture1.Line Step(5, 5)-Step(10, 10), , B
    Debug.Print Picture1.CurrentX; Picture1.CurrentY
    Picture1.PSet (3, 4), RGB(0, 255, 0)
    Picture1.FillStyle = 0
    Picture1.FillColor = QBColor(14)
    Picture1.Circle (100, 50), 20, QBColor(9)
    Picture1.Circle (100, 50), 30, , -0.5, 2, 0.5
    Debug.Print Picture1.CurrentX; Picture1.CurrentY
    Picture1.CurrentX = 0: Picture1.CurrentY = 0
    Picture1.Print "Hello";
    Debug.Print Picture1.CurrentX > 0; Picture1.CurrentY
    Picture1.Print " world"; 42
    Debug.Print Picture1.CurrentX; Picture1.CurrentY > 0
    Picture1.Cls
    Debug.Print Picture1.CurrentX; Picture1.CurrentY

    Debug.Print Image1.Picture.Width; Image1.Picture.Height; Image1.Stretch; Image2.Stretch; Image2.Picture.Type
    Set Image2.Picture = Image1.Picture
    Debug.Print Image2.Picture.Width
    Image2.Picture = LoadPicture()
    Debug.Print Image2.Picture.Type; TypeName(LoadPicture())
    On Error Resume Next
    Picture1.Picture = LoadPicture("nothere.png")
    Debug.Print Err.Number
    Err.Clear

    Debug.Print Shape1.Shape; Hex(Shape1.FillColor); Shape1.FillStyle; Shape1.BorderWidth
    Shape1.Shape = 3
    Shape1.FillStyle = 1
    Debug.Print Shape1.Shape; Shape1.FillStyle
    Shape1.Shape = 9
    Debug.Print Err.Number; Shape1.Shape
    Err.Clear

#If Linux Or Web Then
    Debug.Print Drive1.ListCount > 0; Left$(CurDir$, Len(Drive1.Drive)) = Drive1.Drive
#Else
    Debug.Print Drive1.ListCount > 0; Left$(Drive1.Drive, 2) = LCase$(Left$(CurDir$, 2))
#End If
    Drive1.Drive = Left$(CurDir$, 1)
    Drive1.Drive = "?"
    Debug.Print Err.Number
End Sub

Private Sub Drive1_Change()
    Debug.Print "never: the drive stays"
End Sub

Private Sub Picture1_Paint()
    Picture1.Line (0, 0)-(10, 10)
End Sub
