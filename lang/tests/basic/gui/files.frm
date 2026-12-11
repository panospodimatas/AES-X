Attribute VB_Name = "Files"
Option Explicit

' The folder separator (Linux, the BSDs, GemX and the web: '/', which Dir1.Path gives back)
#If Unix Or Web Then
Private Const SEP As String = "/"
#Else
Private Const SEP As String = "\"
#End If

' A folder list and a file list on a small tree under %TEMP%: Path, List with
' its negative indexes, ListCount, ListIndex, Pattern, FileName and their events

Private Sub Make(ByVal f As String)
    Dim n As Integer
    n = FreeFile
    Open f For Output As #n
    Close #n
End Sub

Private Sub Form_Load()
    Dim root As String
#If Unix Or Web Then
    root = "/tmp" & SEP & "nbfiles"
#Else
    root = Environ("TEMP") & SEP & "nbfiles"
#End If
    On Error Resume Next
    MkDir root
    MkDir root & SEP & "beta"
    MkDir root & SEP & "Alpha"
    On Error GoTo 0
    Make root & SEP & "b.TXT"
    Make root & SEP & "a.txt"
    Make root & SEP & "c.bas"

    Dir1.Path = root
    Debug.Print Dir1.Path = root; Dir1.ListCount; Mid$(Dir1.List(0), Len(root) + 2); " "; Mid$(Dir1.List(1), Len(root) + 2)
    Debug.Print Dir1.List(-1) = root; Dir1.ListIndex
    File1.Path = Dir1.List(-1)
    Debug.Print File1.ListCount; " "; File1.List(0); " "; File1.List(1); " "; File1.Pattern
    File1.Pattern = "*.bas;*.txt"
    Debug.Print File1.ListCount; " "; File1.List(0)
    File1.FileName = "C.BAS"
    Debug.Print File1.FileName; File1.ListIndex
    Dir1.Path = root & SEP & "Alpha"
    Debug.Print Mid$(Dir1.Path, Len(root) + 2); Dir1.ListCount; Dir1.List(-2) = root
    Dir1.ListIndex = -2
    On Error Resume Next
    Dir1.Path = root & SEP & "nothere"
    Debug.Print Err.Number
End Sub

Private Sub Dir1_Change()
    Debug.Print "change"
End Sub

Private Sub Dir1_Click()
    Debug.Print "click"; Dir1.ListIndex
End Sub

Private Sub File1_PathChange()
    Debug.Print "pathchange"
End Sub

Private Sub File1_PatternChange()
    Debug.Print "patternchange"
End Sub
