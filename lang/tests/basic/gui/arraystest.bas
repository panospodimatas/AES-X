' modules: arrays.frm
Option Explicit

' Elements of a control array as objects; Value = True is the element's Click

Sub Main()
    Dim o As Object, c As Object, n As Long
    Arrays.Show
    Arrays.opt(1).Value = True
    Arrays.txt.Text = "xyz"
    Set o = Arrays.opt(0)
    Debug.Print Arrays.opt(1).Value; o.Value; o.Index; o.Name
    For Each c In Arrays.opt
        n = n + c.Index
    Next
    Debug.Print n; Forms.Count; Forms(1).Caption
    n = 0
    For Each c In Arrays.Controls
        n = n + 1
    Next
    Debug.Print n > 3
    Dim cd As New CommonDialog
    cd.Filter = "Text (*.txt)|*.txt|All|*.*"
    cd.FilterIndex = 2
    cd.FileName = "a.txt"
    cd.CancelError = True
    cd.Flags = cdlOFNFileMustExist Or cdlOFNHideReadOnly
    Debug.Print cd.Filter; " "; cd.FilterIndex; cd.FileName; cd.CancelError; cd.Flags; TypeOf cd Is CommonDialog
    Unload Arrays
End Sub
