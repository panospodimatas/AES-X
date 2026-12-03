Attribute VB_Name = "Util"
Option Explicit

Public Function Twice(ByVal n As Long) As Long
    Twice = n * 2
End Function

Public Function Shout(ByVal s As String) As String
    Shout = UCase$(s) & "!"
End Function
