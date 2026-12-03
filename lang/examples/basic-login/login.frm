Attribute VB_Name = "Login"
Option Explicit

' gxBasic's first form. Its layout is login.nform (AESBuilder's designer), its
' code this file; with no Sub Main, the form starts the program.

Private Sub Form_Load()
    remember.Value = vbChecked
End Sub

Private Sub ok_Click()
    If Len(user.Text) = 0 Then
        MsgBox "Who are you?", vbExclamation
        Exit Sub
    End If
    MsgBox "Hello, " & user.Text & IIf(remember.Value = vbChecked, " (remembered)", ""), vbInformation
    Me.Caption = "Hello, " & user.Text
End Sub

Private Sub cancel_Click()
    Unload Me
End Sub
