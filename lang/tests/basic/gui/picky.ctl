Option Explicit

Private mValue As Integer

Public Property Get Value() As Integer
    Value = mValue
End Property

Public Property Let Value(ByVal v As Integer)
    If v > 10 Then Err.Raise 380, , "10 at most"
    mValue = v
End Property

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    Value = PropBag.ReadProperty("Value", 0)
End Sub

Private Sub UserControl_Terminate()
    Debug.Print "picky ends"
End Sub
