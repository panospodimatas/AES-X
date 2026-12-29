Option Explicit

' (A13 V7) A user control whose own controls are placed in points

Private Sub UserControl_Initialize()
    ScaleMode = vbPoints
End Sub

Public Sub Inside()
    Debug.Print "inside"; cmdOk.Left; cmdOk.Top; cmdOk.Width; cmdOk.Height; ScaleWidth; ScaleHeight
    cmdOk.Move 3, 6, ScaleWidth - 6
    ScaleMode = vbPixels
    Debug.Print "inside"; cmdOk.Left; cmdOk.Top; cmdOk.Width; cmdOk.Height; ScaleWidth; ScaleHeight
    ScaleMode = vbPoints
End Sub

Private Sub UserControl_MouseDown(Button As Integer, Shift As Integer, X As Single, Y As Single)
    Debug.Print "box"; X; Y
End Sub
