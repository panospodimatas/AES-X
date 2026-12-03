Attribute VB_Name = "Hello"
Option Explicit

' The first program
Sub Main()
    Debug.Print "Hello, world"
    Dim i As Integer
    For i = 1 To 3
        Debug.Print i;
    Next
    Debug.Print
    Debug.Print "Sum"; 1 + 2, "tab"
    Debug.Print -5; 0.5; -0.25; CStr(0.5) & "!"
End Sub
