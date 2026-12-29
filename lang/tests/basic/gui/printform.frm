Attribute VB_Name = "PrintForm1"
Option Explicit
Private CD As New CommonDialog

' PrintForm, and ShowPrinter with AESXCL's own dialog, answered by Return and then by Escape

Private Sub Form_Load()
    Dim p As Printer
    For Each p In Printers
        If p.DeviceName = "PDF file" Then Set Printer = p
    Next
    Printer.PaperSize = vbPRPSA4
    Printer.FileName = "form.pdf"
End Sub

Private Sub Timer1_Timer()
    Timer1.Enabled = False
    PrintForm
    Debug.Print "printed "; FileLen("form.pdf") > 1000
    Kill "form.pdf"
    CD.CancelError = True
    CD.Min = 1: CD.Max = 9: CD.FromPage = 2: CD.ToPage = 5: CD.Copies = 2
    CD.Orientation = cdlLandscape
    CD.Flags = cdlPDPageNums Or cdlPDCollate Or cdlPDNoSelection
    CD.ShowPrinter
    Debug.Print Hex$(CD.Flags); CD.Copies; CD.FromPage; CD.ToPage; CD.Orientation
    Debug.Print Printer.DeviceName; Printer.Orientation; Printer.Copies; Printer.PaperSize; Printer.Width
    On Error Resume Next
    CD.ShowPrinter
    Debug.Print Err.Number = cdlCancel
    Unload Me
End Sub
