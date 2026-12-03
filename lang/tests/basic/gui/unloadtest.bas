' modules: unloadform.frm
Option Explicit

' Unload Me in Form_Load: the Show that loaded the form shows nothing, and with no form left the program ends (VB6's)

Sub Main()
    UnloadForm.Show
    Debug.Print "shown: "; UnloadForm.Visible
End Sub
