' warning: 14: 'ok' (CommandButton) has no Validate event
' warning: 17: 'lbl' (Label) has no KeyDown event
' warning: 20: 'tick' (Timer) has no MouseDown event
' warning: 23: Form_OLEDragDrop is not called
' modules: hwform.frm
Option Explicit

' (A13) A Sub <control>_<event> or Form_<event> that nothing calls -- VB6's event, which this control or a form
' has not got in gxBasic -- is warned about, at its line in hwform.frm, and the program is still made; one that is
' wired (ok_Click, ok_KeyDown), the module's own (Form_Load, Form_Resize), or not an event (ok_Helper, other_Click)
' is not

Sub Main()
    hwform.Show
End Sub
