Attribute VB_Name = "Square"
Option Explicit
Implements Shape

Public Side As Double

Private Function Shape_Area() As Double
    Shape_Area = Side * Side
End Function

Private Property Get Shape_Name() As String
    Shape_Name = "square"
End Property
