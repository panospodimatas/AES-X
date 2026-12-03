' runtime: custom failure
Option Explicit
Sub Main()
    Err.Raise 1001, , "custom failure"
End Sub
