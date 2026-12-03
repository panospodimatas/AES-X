Attribute VB_Name = "Form1"
Option Explicit

' VB6's file browser: the drive list sets the folder list's Path, the folder
' list the file list's. A double click opens a folder.

Private Sub Form_Load()
    lblFile.Caption = Dir1.Path
End Sub

Private Sub Drive1_Change()
    On Error GoTo notready
    Dir1.Path = Drive1.Drive
    Exit Sub
notready:
    MsgBox "The drive is not ready.", vbExclamation
    Drive1.Drive = Dir1.Path
End Sub

Private Sub Dir1_Change()
    File1.Path = Dir1.Path
    lblFile.Caption = Dir1.Path
End Sub

Private Sub cboPattern_Click()
    File1.Pattern = cboPattern.Text
End Sub

Private Sub File1_Click()
    Dim folder As String
    folder = File1.Path
    If Right$(folder, 1) <> "\" Then folder = folder & "\"
    lblFile.Caption = folder & File1.FileName
End Sub

Private Sub File1_DblClick()
    MsgBox lblFile.Caption & vbCrLf & FileLen(lblFile.Caption) & " bytes", vbInformation
End Sub
