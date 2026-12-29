Option Explicit

' Select Case on a Variant that nothing else keeps: a function's string, an array's element, an object's member

Private Function Name(ByVal i As Long) As Variant
    Name = "name" & CStr(i)
End Function

Private Function Pick(ByVal v As Variant) As String
    Dim c As New Collection, d As New Dictionary, s As String
    c.Add "in " & v, "k"
    d.Add "k", "of " & v
    Select Case Name(v)
    Case "name1": s = "one"
    Case "name2", "name3": s = "two or three"
    Case "name4" To "name6"
        s = "four to six"
        If v = 5 Then Pick = "five!": Exit Function
    Case Else: s = "none"
    End Select
    Select Case c("k")
    Case "in 1": s = s & ", in 1"
    Case Is > "in 3": s = s & ", over"
    End Select
    Select Case d("k") & ""
    Case "of 1": s = s & ", of 1"
    End Select
    Select Case d("k")
    Case "of 1", "of 2": s = s & ", 1 or 2"
    Case Else: s = s & ", else"
    End Select
    Select Case v
    Case 2.5: s = s & ", 2.5"
    Case Empty: s = s & ", empty"
    Case 1 To 9: s = s & ", number"
    End Select
    Pick = s
End Function

Sub Main()
    Dim i As Long, r As New RegExp
    For i = 1 To 6
        Debug.Print Pick(i)
    Next
    Debug.Print Pick(2.5)
    r.Pattern = "b+"
    Select Case r.Execute("abbbc")(0).Value
    Case "bbb": Debug.Print "a match"
    Case Else: Debug.Print "no match"
    End Select
End Sub
