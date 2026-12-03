VERSION 1.0 CLASS
BEGIN
  MultiUse = -1  'True
END
Attribute VB_Name = "Counter"
Option Explicit

' A class: private state, a public field, properties, methods, Initialize and Terminate

Private mCount As Long
Private mName As String
Public Stride As Long

Private Sub Class_Initialize()
    Stride = 1
    Debug.Print "init"
End Sub

Private Sub Class_Terminate()
    Debug.Print "bye "; mName
End Sub

Public Property Get Name() As String
    Name = mName
End Property

Public Property Let Name(ByVal value As String)
    mName = value
End Property

Public Property Get Count() As Long
    Count = mCount
End Property

Public Sub Bump(Optional ByVal times As Long = 1)
    mCount = mCount + Stride * times
End Sub

Public Function Twice() As Counter
    Dim c As Counter
    Set c = New Counter
    c.Name = mName & "2"
    c.Stride = Stride * 2
    Set Twice = c
End Function
