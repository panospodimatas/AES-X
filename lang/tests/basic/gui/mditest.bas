' modules: desk.frm sheet.frm
' hidden: 300
Option Explicit

' A13 V7: an MDI form and its children, without windows: the MDI form shows with its first child, ActiveForm, the order
' the forms go in, one that stays, what cannot be

Sub Names()
    Dim f As Form
    For Each f In Forms
        Debug.Print f.Caption; IIf(TypeOf f Is MDIForm, " MDI ", " "); f.MDIChild; "; ";
    Next
    Debug.Print
End Sub

Sub Wrong(ByVal what As Integer)
    On Error Resume Next
    Dim s As New sheet
    Select Case what
        Case 1: desk.Show vbModal
        Case 2: s.Show vbModal
        Case 3: s.MDIChild = False
        Case 4: desk.Arrange 9
        Case 5: s.Arrange vbCascade
    End Select
    Debug.Print "error"; Err.Number; " "; Err.Description
End Sub

Sub Main()
    Dim a As sheet, b As sheet
    Set a = New sheet
    a.Caption = "First"
    Debug.Print "before "; Forms.Count
    a.Show
    Names
    Debug.Print "active "; desk.ActiveForm.Caption; " / "; Screen.ActiveForm.Caption; " / "; desk.Tag
    Set b = New sheet
    b.Caption = "Second"
    Load b
    Debug.Print "loaded, visible "; b.Visible
    Unload b
    desk.AutoShowChildren = False
    Set b = New sheet
    b.Caption = "Third"
    Load b
    Debug.Print "loaded, visible "; b.Visible; " "; desk.AutoShowChildren
    b.Show
    a.SetFocus
    Debug.Print "active "; desk.ActiveForm.Caption
    desk.ActiveForm.note.Text = "typed"
    desk.Arrange vbTileVertical
    Debug.Print "list "; desk.mnuWindow.WindowList; " "; desk.mnuFile.WindowList
    Wrong 1
    Wrong 2
    Wrong 3
    Wrong 4
    Wrong 5
    b.keep.Value = vbChecked
    Unload desk
    Debug.Print "stays "; desk.Visible; " "; a.Visible
    Names
    b.keep.Value = vbUnchecked
    Unload desk
    Debug.Print "gone "; Forms.Count; " "; a.Visible
End Sub
