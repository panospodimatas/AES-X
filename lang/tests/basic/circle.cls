Attribute VB_Name = "Circle"
Option Explicit
Implements Shape

Public Radius As Double

Private Function Shape_Area() As Double
    Shape_Area = 3 * Radius * Radius
End Function

Private Property Get Shape_Name() As String
    Shape_Name = "circle"
End Property
