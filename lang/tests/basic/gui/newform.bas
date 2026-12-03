' modules: login.frm
Option Explicit

' A second window of a form with New, beside the default instance

Sub Main()
    Dim f As New Login
    f.Show
    f.user.Text = "Second"
    f.ok.Value = True
    Login.Show
    Debug.Print Login.Caption; " / "; f.Caption
    Unload f
    Set f = Nothing
    Unload Login
End Sub
