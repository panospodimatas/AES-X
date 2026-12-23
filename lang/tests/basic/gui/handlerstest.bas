' modules: handlers.frm
Option Explicit

' A13 V1 with no window: Activate as a form shows (the one shown before it Deactivate), QueryUnload before Unload
' (Cancel keeps the form; UnloadMode 1, vbFormCode), Terminate as its object goes; the keys' and the mouse's
' handlers are made and wired (handlersinput.bas: a user at them).  (Load a: VB6 loads a form as its controls or
' its own properties are first used, gxBasic as its object is made -- Load first, the same in both; and no
' a.Visible after Unload a, which loads it again in VB6)

Sub Main()
    Dim a As New Handlers, b As New Handlers
    Load a
    Load b
    a.Who = "a"
    b.Who = "b"
    a.Show
    b.Show
    a.StayOpen = True
    Unload a
    Debug.Print "a kept"
    a.StayOpen = False
    Unload a
    Unload b
    Debug.Print "a let go"
    Set a = Nothing
    Debug.Print "b let go"
    Set b = Nothing
    Debug.Print "done"
End Sub
