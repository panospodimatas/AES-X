VERSION 5.00
Begin VB.Form login
   Caption         =   "Log in"
   Begin VB.CommandButton ok
      Caption         =   "Log in"
   End
End
Attribute VB_Name = "Login"
Option Explicit

' A form: its layout is login.nform (AESBuilder's designer), its code this file

Private tries As Long

Private Sub Form_Load()
    Debug.Print "load "; Me.Caption
    user.Text = "guest"
End Sub

Private Sub ok_Click()
    tries = tries + 1
    If user.Text = "" Then
        MsgBox "No user", vbExclamation
        Exit Sub
    End If
    Me.Caption = "Hello, " & user.Text
    Debug.Print "click "; tries; Me.Caption; remember.Value
End Sub

Private Sub cancel_Click()
    Unload Me
End Sub

Private Sub Form_Unload(Cancel As Integer)
    Debug.Print "unload after"; tries
End Sub
