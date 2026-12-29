Option Explicit

' A13 V7: a user control: a bar with a caption, its properties, its events, what is its own (UserControl) and what its
' form gives it

Public Event Changed(ByVal Was As Integer, Cancel As Boolean)
Public Event Click()

Private mValue As Integer
Private mMax As Integer
Private Width2 As Integer
Private log As String

Public Property Get Value() As Integer
    Value = mValue
End Property

Public Property Let Value(ByVal v As Integer)
    Dim stay As Boolean, was As Integer
    If v < 0 Or v > mMax Then Err.Raise 380, , "Value is 0 to Max"
    If v = mValue Then Exit Property
    was = mValue
    mValue = v
    RaiseEvent Changed(was, stay)
    If stay Then mValue = was
    lblText.Caption = mCaption() & " " & mValue
    PropertyChanged "Value"
End Property

Public Property Get Max() As Integer
    Max = mMax
End Property

Public Property Let Max(ByVal v As Integer)
    mMax = v
    PropertyChanged "Max"
End Property

Private Function mCaption() As String
    mCaption = IIf(lblText.Tag = "", "Meter", lblText.Tag)
End Function

Public Property Get Caption() As String
    Caption = mCaption()
End Property

Public Property Let Caption(ByVal s As String)
    lblText.Tag = s
    lblText.Caption = s & " " & mValue
End Property

' (its own BackColor, handed on)
Public Property Get BackColor() As Long
    BackColor = UserControl.BackColor
End Property

Public Property Let BackColor(ByVal c As Long)
    UserControl.BackColor = c
End Property

Public Sub Press()
    RaiseEvent Click
End Sub

Public Function Story() As String
    Story = log
End Function

Public Function Own() As String
    Own = Name & "/" & UserControl.Name & " " & Ambient.DisplayName & " " & Ambient.UserMode & " " & Extender.Name & " on " & Parent.Name & " " & ScaleWidth & "x" & ScaleHeight & _
        " bar " & bar.Left & "+" & bar.Width & " " & Controls.Count
End Function

Public Sub Grow(ByVal w As Long, ByVal h As Long)
    UserControl.Size w, h
End Sub

Public Function Save() As String
    Dim b As New PropertyBag, all() As Byte
    UserControl_WriteProperties b
    all = b.Contents
    Save = Replace(StrConv(all, vbUnicode), vbCrLf, ";")
End Function

Private Sub UserControl_Initialize()
    mMax = 100
    log = "Init"
End Sub

Private Sub UserControl_InitProperties()
    log = log & " InitProps"
    Caption = Extender.Name
End Sub

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    log = log & " Read"
    mMax = PropBag.ReadProperty("Max", 100)
    mValue = PropBag.ReadProperty("Value", 0)
    Caption = PropBag.ReadProperty("Caption", "none")
End Sub

Private Sub UserControl_WriteProperties(PropBag As PropertyBag)
    PropBag.WriteProperty "Max", mMax, 100
    PropBag.WriteProperty "Value", mValue, 0
    PropBag.WriteProperty "Caption", mCaption(), "none"
End Sub

Private Sub UserControl_Resize()
    log = log & " Resize"
    bar.Move 4, 24, ScaleWidth - 8, ScaleHeight - 28
End Sub

Private Sub UserControl_Show()
    log = log & " Show"
End Sub

Private Sub UserControl_Hide()
    Debug.Print Ambient.DisplayName; " hides"
End Sub

Private Sub UserControl_Terminate()
    Debug.Print "a meter ends at"; mValue
End Sub
