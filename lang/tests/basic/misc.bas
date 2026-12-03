Option Explicit

' The Mid statement, GoSub and Return, IsNumeric

Sub Main()
    Dim s As String, n As Integer
    s = "Hello World"
    Mid$(s, 7, 5) = "There"
    Debug.Print s
    Mid(s, 1) = "J"
    Debug.Print s
    Mid(s, 7) = "Wo"
    Debug.Print s
    n = 1
    GoSub Twice
    GoSub Twice
    Debug.Print n
    Debug.Print IsNumeric("12.5"); IsNumeric("abc"); IsNumeric(" 7 "); IsNumeric(""); IsNumeric(3)
    Exit Sub
Twice:
    n = n * 2
    Return
End Sub
