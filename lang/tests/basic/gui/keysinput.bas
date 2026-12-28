' modules: keys.frm
' only: windows
' inject: wait:4000
Option Explicit

' A13 V5 shown: SendKeys types into the program's own form (with a test's script; else into the window with the keys)

Sub Main()
    Dim n As Integer
    Keys.Show
    n = DoEvents
    Debug.Print Screen.ActiveForm.Caption; Screen.ActiveControl.Name
    SendKeys "Hello{!} 1{+}1 Ωé", True
    Debug.Print Keys.txtOne.Text
    SendKeys "{LEFT 2}{BS}-{DEL}", True
    Debug.Print Keys.txtOne.Text
    SendKeys "{TAB}abc+d+(ef)g", True
    Debug.Print Keys.txtTwo.Text; Screen.ActiveControl.Name
    SendKeys "+{HOME}x{ENTER}", True
    Debug.Print Keys.txtTwo.Text
    SendKeys "^s", True
    SendKeys "%g", True
    SendKeys "{TAB}+{TAB}~", True
    Debug.Print Keys.Clicks
    ' not waited for: typed as the program next waits
    Keys.txtOne.SetFocus
    Keys.txtOne.Text = ""
    SendKeys "later"
    Debug.Print "["; Keys.txtOne.Text; "]";
    n = DoEvents
    Debug.Print "["; Keys.txtOne.Text; "]"
    On Error Resume Next
    SendKeys "{NOKEY}"
    Debug.Print Err.Number;
    Err.Clear
    SendKeys "(a"
    Debug.Print Err.Number
    Err.Clear
    AppActivate "Keys"
    Debug.Print Err.Number
    AppActivate "no window with this title"
    Debug.Print Err.Number
    Unload Keys
End Sub
