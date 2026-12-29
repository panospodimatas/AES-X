Option Explicit

Public Made As Integer

Public Sub NewSheet()
    Dim s As New sheet
    Made = Made + 1
    s.Caption = "Sheet " & Made
    s.note.Text = "note " & Made
    s.Show
End Sub

Private Sub cmdNew_Click()
    NewSheet
End Sub

Private Sub mnuNew_Click()
    NewSheet
End Sub

Private Sub mnuCascade_Click()
    Arrange vbCascade
    Debug.Print "cascade"
End Sub

Private Sub mnuTile_Click()
    desk.Arrange vbTileHorizontal
    Debug.Print "tile"
End Sub

Private Sub mnuExit_Click()
    Unload Me
End Sub

Private Sub MDIForm_Load()
    Debug.Print "desk load"
    desk.Tag = "found by its name"
    NewSheet
    Debug.Print "desk loaded, visible "; Visible
End Sub

Private Sub MDIForm_QueryUnload(Cancel As Integer, UnloadMode As Integer)
    Debug.Print "desk query"; UnloadMode
End Sub

Private Sub MDIForm_Unload(Cancel As Integer)
    Debug.Print "desk unload, sheets "; Forms.Count - 1
End Sub
