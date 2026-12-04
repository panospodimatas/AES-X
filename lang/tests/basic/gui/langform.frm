Option Explicit

' A6d: a form whose .xfm words are translated, and a label Form_LanguageChange sets (what the program made in code)

Private Sub Form_LanguageChange()
    Label1.Caption = LoadResString(101)
    Debug.Print "language changed: "; App.Language
End Sub
