' modules: langform.frm
Option Explicit

' A6d: languages -- a pack folder as GemX's apps keep theirs (strings.msg, po\de.po; written here), words by id
' (LoadResString: a name or a number), App.Language changed while it runs, a form's .xfm words translated and its
' Form_LanguageChange (German from GemX Notepad's pack: GTK 3's and Geany's translators)

#If Unix Or Web Then
Private Const SEP As String = "/"
#Else
Private Const SEP As String = "\"
#End If

Sub Main()
    Dim pack As String
    pack = App.Path & SEP & "pack"
    On Error Resume Next
    MkDir pack
    MkDir pack & SEP & "po"
    On Error GoTo 0
    Open pack & SEP & "strings.msg" For Output As #1
    Print #1, "/* English */"
    Print #1, "TXT_FILE    File"
    Print #1, "101         View"
    Close #1
    Open pack & SEP & "po" & SEP & "de.po" For Output As #1
    Print #1, "msgid ""TXT_FILE"""
    Print #1, "msgstr ""Datei"""
    Print #1, ""
    Print #1, "msgid ""101"""
    Print #1, "msgstr ""Ansicht"""
    Print #1, ""
    Print #1, "msgid ""LangForm.Button1.Caption"""
    Print #1, "msgstr ""Bearbeiten"""
    Close #1
    App.Language = "en"
    Debug.Print "read: "; App.LoadLanguagePack(pack)
    Debug.Print "en: "; LoadResString("TXT_FILE"); ", "; LoadResString(101); ", "; LoadResString("TXT_NONE"); ", "; App.Language
    Load LangForm
    Debug.Print "form: "; LangForm.Button1.Caption
    App.Language = "de"
    Debug.Print "de: "; LoadResString("TXT_FILE"); ", "; LoadResString(101); ", "; App.Language
    Debug.Print "form: "; LangForm.Button1.Caption; ", "; LangForm.Label1.Caption
    App.Language = "en"
    Debug.Print "form: "; LangForm.Button1.Caption; ", "; LangForm.Label1.Caption
    Unload LangForm
End Sub
