Attribute VB_Name = "Module1"
' only: windows
Option Explicit

Private Declare Function CharUpper Lib "user32" Alias "CharUpperA" (ByVal s As String) As Long

Public Sub Greet(ByVal who As String)
    Debug.Print "Hello, "; who
End Sub

Public Function Shout(ByVal s As String) As String
    CharUpper s
    Shout = s & "!"
End Function
