Attribute VB_Name = "Module1"
Option Explicit

Public gCount As Integer

Public Sub NewNote(ByVal text As String)
    Dim f As New frmNote
    gCount = gCount + 1
    f.Caption = "Note " & gCount
    f.txtNote.Text = text
    f.Show
End Sub
