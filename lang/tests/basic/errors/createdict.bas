' error: 5: CreateObject makes COM objects, which gxBasic has not: use New Dictionary, a class of its own
Option Explicit
Sub Main()
    Dim o As Object
    Set o = CreateObject("Scripting.Dictionary")
End Sub
