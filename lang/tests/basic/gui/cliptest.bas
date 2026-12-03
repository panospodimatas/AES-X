' modules: clipform.frm
Option Explicit

' A6c: VB6's Clipboard -- its text, and a Picture put on it (SetData) and taken back (GetData), GetFormat, Clear

Sub Main()
    Dim p As Object
    Load ClipForm
    Clipboard.Clear
    Clipboard.SetText "gxBasic's clipboard"
    Debug.Print "text: "; Clipboard.GetText(); " "; Clipboard.GetFormat(vbCFText); " "; Clipboard.GetFormat(vbCFBitmap)
    Clipboard.Clear
    Clipboard.SetData ClipForm.Image1.Picture
    Debug.Print "picture: "; Clipboard.GetFormat(vbCFBitmap); " "; Clipboard.GetFormat(vbCFText)
    Set p = Clipboard.GetData(vbCFBitmap)
    Debug.Print "pasted: "; p.Width = ClipForm.Image1.Picture.Width; " "; p.Height = ClipForm.Image1.Picture.Height; " "; p.Width > 0
    Clipboard.Clear
    Debug.Print "cleared: "; Clipboard.GetFormat(vbCFBitmap); " "; Clipboard.GetFormat(vbCFText)
    Unload ClipForm
End Sub