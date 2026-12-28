' error: 5: CreateObject makes COM objects, which gxBasic has not: use a class (New), or a Declare
Option Explicit
Sub Main()
    Dim o As Object
    Set o = CreateObject("Excel.Application")
End Sub
