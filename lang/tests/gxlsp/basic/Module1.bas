Attribute VB_Name = "Module1"
Option Explicit

Public Function Greeting(ByVal Who As String, Optional Polite As Boolean) As String
    Greeting = IIf(Polite, "Good day, ", "Hi, ") & Who
End Function

Sub Main()
    Dim Message As String
    Message = Greeting("World", True)
    Debug.Print Message
    Debug.Print Mid(Message, 1, 4)
End Sub
