Attribute VB_Name = "Printing"
Option Explicit

' VB6's Printer (A13 V6): its settings, its page's scale, two pages of everything into a PDF file

Private Function FileText(ByVal Name As String) As String
    Dim n As Integer, b() As Byte
    n = FreeFile
    Open Name For Binary Access Read As #n
    ReDim b(LOF(n) - 1)
    Get #n, , b
    Close #n
    FileText = StrConv(b, vbUnicode)
End Function

Private Function Many(ByVal s As String, ByVal What As String) As Long
    Dim at As Long
    at = InStr(s, What)
    Do While at > 0
        Many = Many + 1
        at = InStr(at + Len(What), s, What)
    Loop
End Function

Private Sub Report(ByVal Name As String)
    Dim s As String, at As Long, n As Integer, b(3) As Byte
    s = FileText(Name)
    Debug.Print Left$(s, 8); Many(s, "/Type/Page/"); Many(s, "/Type/XObject") > 0; " "; Mid$(s, InStr(s, "/MediaBox"), 27); " "; Right$(s, 6) = "%%EOF" & vbLf
    at = CLng(Val(Mid$(s, InStrRev(s, "startxref") + 10)))
    n = FreeFile
    Open Name For Binary Access Read As #n
    Get #n, at + 1, b                           ' (by bytes: s has a letter for two of them where text is UTF-8)
    Close #n
    Debug.Print Chr$(b(0)); Chr$(b(1)); Chr$(b(2)); Chr$(b(3))
    Kill Name
End Sub

Private Sub Settings()
    Dim p As Printer
    For Each p In Printers
        If p.DeviceName = "PDF file" Then Set Printer = p
    Next
    Debug.Print Printers.Count > 0; " "; TypeName(Printers); " "; TypeName(Printer); " "; Printers(Printers.Count - 1).DeviceName
    Debug.Print Printer.DeviceName; "|"; Printer.DriverName; "|"; Printer.Port; "|"; Printer.Page; Printer.ScaleMode
    Printer.PaperSize = vbPRPSA4
    Printer.PrintQuality = 600
    Debug.Print Printer.Width; Printer.Height; Printer.Orientation; Printer.ScaleWidth = Printer.Width; Abs(Printer.ScaleHeight - Printer.Height) < 4
    Printer.Orientation = vbPRORLandscape
    Debug.Print Printer.Width; Printer.Height; Printer.Orientation
    Printer.Orientation = vbPRORPortrait
    Printer.ScaleMode = vbMillimeters
    Debug.Print Round(Printer.ScaleWidth); Round(Printer.ScaleHeight); Printer.ScaleX(1, vbInches, vbMillimeters); Printer.ScaleX(1440, vbTwips, vbInches)
    Printer.ScaleMode = vbInches
    Printer.CurrentX = 1
    Printer.CurrentY = 2
    Printer.ScaleMode = vbPoints
    Debug.Print Printer.CurrentX; Printer.CurrentY
    Printer.Scale (0, 0)-(100, 200)
    Debug.Print Printer.ScaleMode; Printer.ScaleWidth; Printer.ScaleHeight
    Printer.ScaleMode = vbTwips
    Printer.Copies = 3
    Debug.Print Printer.Copies; Printer.ColorMode; Printer.Duplex
    Printer.Copies = 1
    On Error Resume Next
    Printer.Orientation = 3
    Debug.Print Err.Number
    Err.Clear
    Printer.Cls
    Debug.Print Err.Number
    Err.Clear
    Set Printer = Nothing
    Debug.Print Err.Number
    Err.Clear
    Debug.Print Printers(9999).DeviceName
    Debug.Print Err.Number
End Sub

Private Sub Pages()
    Dim i As Long, y As Single
    Printer.FileName = "printed.pdf"
    Printer.FontName = "Arial"
    Printer.FontSize = 24
    Printer.FontBold = True
    Printer.CurrentX = 1440
    Printer.CurrentY = 1000
    Printer.Print "gxBasic prints";
    Debug.Print Printer.CurrentX > 1440 + 2000; Printer.CurrentY = 1000
    Printer.Print
    Debug.Print Printer.CurrentX = 0; Abs(Printer.CurrentY - 1000 - Printer.TextHeight("x")) < 3; Printer.TextWidth("abc") > 0
    Printer.Font.Bold = False
    Printer.Font.Size = 12
    Printer.ForeColor = vbBlue
    Printer.CurrentX = 1440
    Printer.Print "Ελληνικά, Grüße, 42 €", "a zone"
    Printer.ForeColor = vbBlack
    Printer.Line (1440, 2600)-(9000, 2600)
    Printer.DrawWidth = 20
    Printer.Line (1440, 2800)-Step(7560, 0), vbRed
    Printer.DrawWidth = 1
    For i = 0 To 4
        Printer.DrawStyle = i
        Printer.Line (1440, 3000 + i * 150)-(9000, 3000 + i * 150)
    Next
    Printer.DrawStyle = vbSolid
    Printer.DrawWidth = 8
    Printer.FillStyle = vbFSSolid
    Printer.FillColor = vbYellow
    Printer.Line (1440, 4000)-(3440, 5000), vbBlack, B
    Printer.FillColor = vbCyan
    Printer.Circle (5000, 4500), 700, vbMagenta
    Printer.Circle (7500, 4500), 700, vbBlack, -0.5, -4
    Printer.FillStyle = vbFSTransparent
    Printer.Circle (9500, 4500), 700, vbBlack, , , 0.5
    Printer.Line (1440, 5400)-(3440, 6000), RGB(0, 128, 0), BF
    Printer.PSet (4000, 5700), vbRed
    Picture1.Line (0, 0)-(40, 30), vbRed, BF
    Picture1.Circle (40, 30), 20, vbBlue
    Printer.PaintPicture Picture1.Image, 5000, 5400
    Printer.PaintPicture Picture1.Image, 7500, 5400, 3000, 1000
    Debug.Print Printer.Page
    Printer.NewPage
    Debug.Print Printer.Page; Printer.CurrentX; Printer.CurrentY; Printer.FontSize
    For i = 1 To 80
        Printer.Print "Line "; i
    Next
    Debug.Print Printer.Page
    On Error Resume Next
    Printer.Orientation = vbPRORLandscape
    Debug.Print Err.Number
    On Error GoTo 0
    Printer.EndDoc
    Debug.Print Printer.Page
    Report "printed.pdf"
    ' thrown away: no file
    Printer.FileName = "thrown.pdf"
    Printer.Print "nothing"
    Printer.NewPage
    Printer.KillDoc
    Debug.Print Printer.Page; Dir$("thrown.pdf") = ""
End Sub

Private Sub Form_Load()
    Settings
    Pages
    On Error Resume Next
    PrintForm                                   ' (it is not shown)
    Debug.Print Err.Number
    ' what was not ended is printed as the program ends
    Printer.FileName = ""
End Sub
