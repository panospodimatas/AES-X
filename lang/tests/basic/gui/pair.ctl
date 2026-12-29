Option Explicit

' A user control with two of another in it, a timer and a menu of its own; no ReadProperties: its properties are set by
' their names

Public Event Ticked(ByVal Times As Long)
Private n As Long
Private mTitle As String

Public Property Let Title(ByVal s As String)
    mTitle = s
    lblTitle.Caption = s
End Property

Public Property Get Title() As String
    Title = mTitle
End Property

Public Property Get Sum() As Long
    Sum = left1.Value + right1.Value
End Property

Public Property Set Friend_(ByVal o As Object)
    Debug.Print "friend "; o.Name
End Property

Public Sub Both(ByVal v As Integer)
    left1.Value = v
    right1.Value = v
End Sub

Private Sub left1_Changed(ByVal Was As Integer, Cancel As Boolean)
    Debug.Print "  left was"; Was; left1.Container Is Me
End Sub

Private Sub right1_Changed(ByVal Was As Integer, Cancel As Boolean)
    If right1.Value > 40 Then Cancel = True
End Sub

Private Sub tick_Timer()
    n = n + 1
    If n = 2 Then tick.Enabled = False
    RaiseEvent Ticked(n)
End Sub

Private Sub mnuOne_Click()
    Debug.Print "one of "; mTitle
End Sub

Public Sub Choose()
    mnuOne_Click
End Sub
