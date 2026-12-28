Attribute VB_Name = "Disc"
Option Explicit

Public Radius As Double
Private mName As String

Public Function Area() As Double
    Area = 3 * Radius * Radius
End Function

Public Sub Grow(ByVal by_ As Double, Optional ByVal times As Integer = 1)
    Radius = Radius + by_ * times
End Sub

Public Property Get Name() As String
    Name = mName
End Property

Public Property Let Name(ByVal s As String)
    mName = "<" & s & ">"
End Property
