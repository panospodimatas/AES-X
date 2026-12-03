' modules: login.frm
Option Explicit

' Forms from code: the default instance, controls as objects, handlers, Value = True
' presses a button, MsgBox and InputBox, Unload (run with GXRT_GUI_HIDDEN=1)

Sub Main()
    Login.Show
    Debug.Print Login.user.Text; Login.Visible
    Login.user.Text = ""
    Login.ok.Value = True
    Login.user.Text = "Ann"
    Login.remember.Value = vbChecked
    Login.ok.Value = True
    Debug.Print Login.ok.Caption; Login.ok.Enabled
    Login.ok.Enabled = False
    Debug.Print Login.ok.Enabled
    Debug.Print MsgBox("Sure?", vbYesNo); InputBox("Name?", , "Bo")
    Login.cancel.Value = True
    Debug.Print Login.Visible
End Sub
