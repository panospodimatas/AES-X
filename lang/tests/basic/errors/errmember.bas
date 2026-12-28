' error: 3: Err has Number, Description, Source, HelpFile, HelpContext, LastDllError, Raise and Clear (not Err.Text)
Sub Main()
    Err.Text = "a"
End Sub
