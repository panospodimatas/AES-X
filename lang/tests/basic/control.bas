Option Explicit

Sub Main()
    Dim i As Integer, j As Integer, n As Long, s As String

    ' If, ElseIf, Else and the one-line forms
    For i = 1 To 4
        If i = 1 Then
            Debug.Print "one";
        ElseIf i = 2 Then
            Debug.Print "two";
        Else
            Debug.Print "many";
        End If
        If i Mod 2 = 0 Then Debug.Print " even" Else Debug.Print " odd": Debug.Print "-";
    Next i
    Debug.Print

    ' Select Case: values, lists, ranges, Is, strings
    For i = 0 To 12 Step 3
        Select Case i
        Case 0
            s = "zero"
        Case 1, 2, 3
            s = "small"
        Case 4 To 8
            s = "medium"
        Case Is > 10
            s = "big"
        Case Else
            s = "other"
        End Select
        Debug.Print s; " ";
    Next
    Debug.Print
    s = "Pear"
    Select Case LCase(s)
    Case "apple", "pear"
        Debug.Print "fruit"
    Case Else
        Debug.Print "?"
    End Select

    ' Loops
    n = 0
    Do While n < 3
        n = n + 1
    Loop
    Do
        n = n + 10
    Loop Until n > 30
    Do Until n = 0
        n = n \ 2
    Loop
    While i > 0
        i = i - 5
    Wend
    Debug.Print n; i

    ' Steps, nesting, Next with two counters
    For i = 10 To 1 Step -4
        Debug.Print i;
    Next
    For i = 1 To 2
        For j = 1 To 2
            Debug.Print i * 10 + j;
    Next j, i
    Debug.Print i; j

    ' Exit For, Exit Do, GoTo
    For i = 1 To 100
        If i = 4 Then Exit For
    Next
    Do
        n = n + 1
        If n >= 7 Then Exit Do
    Loop
    Debug.Print i; n
    i = 0
again:
    i = i + 1
    If i < 3 Then GoTo again
    GoTo 100
    Debug.Print "skipped"
100 Debug.Print "done"; i
    Dim d As Double
    For d = 0 To 1 Step 0.25
        Debug.Print d;
    Next
    Debug.Print
End Sub
