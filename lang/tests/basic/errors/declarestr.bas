' error: 3: a Declare takes a String ByVal (its bytes go to the DLL and come back)
Option Explicit
Private Declare Function lstrlenA Lib "kernel32" (s As String) As Long
Sub Main()
End Sub
