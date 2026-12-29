' Dictionary (A13 V6): what Windows' own gives, line for line (VBScript runs all but the parts between vbs-skip and vbs-end)
' modules: dictholder.cls
Option Explicit

' vbs-skip
Private Type Entry
    Name As String
    Data As Dictionary
    Any1 As Variant
End Type

Private words As New Scripting.Dictionary
' vbs-end

Sub E(what As String)
    If Err.Number <> 0 Then
        Debug.Print what & ": error " & Err.Number
        Err.Clear
    Else
        Debug.Print what & ": no error"
    End If
End Sub

Sub Keys(d As Object, what As String)
    Dim k As Variant, s As String
    For Each k In d
        s = s & " " & TypeName(k) & ":" & k
    Next
    Debug.Print what & " " & d.Count & s
End Sub

Sub Basics()
    Dim d As Object, v As Variant, i As Integer
    Set d = New Dictionary
    Debug.Print TypeName(d) & " " & d.Count
    d.Add "one", 1
    d.Add "two", "zwei"
    d.Add 3, 3.5
    d("four") = "IV"
    d.Item("five") = 5
    Keys d, "keys"
    Debug.Print d("one") & " " & d.Item("two") & " " & d(3) & " " & d("four") & " " & d("five")
    Debug.Print d.Exists("one") & d.Exists("One") & d.Exists(3) & d.Exists("3") & d.Exists("six")
    v = d.Keys
    Debug.Print LBound(v) & " " & UBound(v) & " " & v(0) & " " & v(4)
    v = d.Items
    For i = 0 To UBound(v)
        Debug.Print i & " " & v(i)
    Next
    d.Remove "two"
    d.Key("one") = "uno"
    Keys d, "changed"
    d("uno") = d("uno") + 10
    Debug.Print d("uno")
    v = d("nothing there")
    Debug.Print TypeName(v) & " " & d.Count
    d.RemoveAll
    Keys d, "empty"
    Debug.Print UBound(d.Keys)
End Sub

Sub KeysOfAllKinds()
    Dim d As Object, o As Object, p As Object
    Set d = New Dictionary
    Set o = New Dictionary
    Set p = New Dictionary
    d(1) = "one"
    d(1.0) = "one again"
    d(CByte(1)) = "a byte"
    d("1") = "text"
    d(True) = "true"
    d(CLng(-1)) = "minus one"
    d(1.5) = "one and a half"
    d(#1/2/2003#) = "a day"
    d(CDbl(#1/2/2003#)) = "its number"
    d(100000) = "long"
    Set d(o) = o
    d(p) = "p"
    d(Null) = "null"
    Debug.Print d.Count & " " & d(1) & "," & d("1") & "," & d(-1) & "," & d(1.5) & "," & d(37623) & "," & d(100000)
    Debug.Print d(p) & " " & (d(o) Is o) & " " & d(Null)
    d.RemoveAll
    d(Empty) = "empty"
    Debug.Print d.Exists("") & d.Exists(0) & d.Exists(Null)
    Set d = New Dictionary
    d("") = "nothing"
    Debug.Print d.Exists(Empty) & d.Exists(0)
End Sub

Sub Compare()
    Dim d As Object
    Set d = New Dictionary
    Debug.Print d.CompareMode
    d.CompareMode = vbTextCompare
    d("Straße") = 1
    d("STRAßE") = 2
    d("Ωμέγα") = 3
    d("ΩΜΈΓΑ") = 4
    Keys d, "text"
    Debug.Print d("straße") & d("ωμέγα") & d.CompareMode
    On Error Resume Next
    d.CompareMode = 0
    E "CompareMode with keys"
    d.RemoveAll
    d.CompareMode = 0
    E "without"
    d("A") = 1
    d("a") = 2
    Keys d, "binary"
End Sub

Sub Errors()
    Dim d As Object, x As Variant
    Set d = New Dictionary
    On Error Resume Next
    d.Add "a", 1
    d.Add "a", 2
    E "Add twice"
    d.Remove "b"
    E "Remove"
    d.Key("b") = "c"
    E "Key"
    d.Add "c", 3
    d.Key("a") = "c"
    E "Key to one that is there"
    d.Key("a") = "b"
    E "Key"
    Keys d, "left"
    x = Array(1, 2)
    d.Add x, 1
    E "an array as a key"
    d.Item("arr") = x
    E "an array as an item"
    Debug.Print d("arr")(1)
    d.NoSuchMember
    E "no such member"
End Sub

Sub Nested()
    Dim d As Object, e2 As Object, k As Variant, j As Variant
    Set d = New Dictionary
    d.Add "fruit", New Dictionary
    d.Add "tree", New Dictionary
    d("fruit")("apple") = 3
    d("fruit")("pear") = 4
    d("fruit")("apple") = d("fruit")("apple") + 1
    d("tree").Add "oak", 100
    Set d("tree")("own") = d("fruit")
    d("tree")("own")("plum") = 7
    For Each k In d.Keys
        For Each j In d(k).Keys
            If IsObject(d(k)(j)) Then
                Debug.Print k & "." & j & " " & d(k)(j).Count
            Else
                Debug.Print k & "." & j & " " & d(k)(j)
            End If
        Next
    Next
    With d("fruit")
        .Item("fig") = 1
        Debug.Print .Count & .Exists("fig")
    End With
    Set d("tree")("own") = Nothing
    Set e2 = d("fruit")
    d.RemoveAll
    Debug.Print e2.Count
End Sub

Sub Joined()
    Dim d As Object, x As Variant
    Set d = New Dictionary
    d.Add "one", 1
    d.Add "two", "zwei"
    d.Add 3, True
    Debug.Print Join(d.Keys, ",") & " " & Join(d.Items, "/") & " " & Join(Array(1, "a", Empty, 7), "") & " " & Join(Array(), ",") & "."
    On Error Resume Next
    x = Join(Array("a", Null), ",")
    Debug.Print Err.Number & ""
    Err.Clear
    x = Join(Array("a", Array(1)), ",")
    Debug.Print Err.Number & ""
End Sub

Sub Many()
    Dim d As Object, i As Long, sum As Double, k As Variant
    Set d = New Dictionary
    For i = 1 To 4000
        d("key" & (i Mod 1000)) = i
        d(i) = i
    Next
    Debug.Print d.Count & ""
    For i = 1 To 4000
        If i Mod 3 <> 0 Then d.Remove i
    Next
    For Each k In d.Items
        sum = sum + k
    Next
    Debug.Print d.Count & " " & sum
    For i = 4001 To 6000
        d(i) = 1
    Next
    Debug.Print d.Count & " " & d("key77") & " " & d(3999) & " " & d.Exists(1000)
End Sub

' vbs-skip
Function Made() As Object
    Set Made = words
End Function

Sub VB6Ways()
    Dim d As New Dictionary, e1 As Entry, a(1 To 2) As Dictionary, v As Variant, vs(2) As Variant, h As New DictHolder, i As Integer
    Dim dictionary As Scripting.Dictionary, s As String, o As Object
    Set dictionary = New Scripting.Dictionary
    dictionary!Name = "bang"
    dictionary![two words] = 2
    dictionary!two = dictionary!Name & "!"
    Debug.Print dictionary("Name") & " " & dictionary![two words] & " " & dictionary!two & " " & dictionary.Count
    With dictionary
        !Name = "with"
        Debug.Print !Name & .Count
        Set !sub = New Dictionary
        !sub!x = 5
        !sub.Add "y", 6
        Debug.Print !sub!x + !sub("y")
    End With
    dictionary!sub.Add "z", 7
    Debug.Print dictionary!sub.Count
    d.CompareMode = TextCompare
    d("A") = 1
    d("a") = d("A") + 1
    Debug.Print d.Count & " " & d("a") & " " & (TypeOf d Is Dictionary) & (TypeOf d Is Scripting.Dictionary) & (TypeOf d Is Collection)
    ' in a Type, an array, a Variant, an array of Variants
    e1.Name = "e"
    Set e1.Data = New Dictionary
    e1.Data("k") = "in a Type"
    Set e1.Any1 = e1.Data
    e1.Any1("k2") = "through a Variant"
    Debug.Print e1.Data("k") & ", " & e1.Data("k2") & " " & e1.Data.Count
    For i = 1 To 2
        Set a(i) = New Dictionary
        a(i)("n") = i * 10
        a(i)(i) = "i"
    Next i
    Debug.Print a(1)("n") + a(2)("n") & a(2)(2)
    Set v = a(1)
    v("n") = 11
    v(1) = "one"
    Set v("o") = a(2)
    v("o")("n") = 21
    Debug.Print v("n") & v(1) & " " & a(2)!n & " " & v.Count
    Set vs(0) = v
    vs(0)("p") = "p"
    Debug.Print v("p")
    ' in an object: a public variable, a property
    Set h.D = New Dictionary
    h.D("x") = 1
    h.D!y = 2
    h.Given("z") = 3
    h.Given!w = 4
    h.AnyThing("v") = 5
    Debug.Print h.D.Count & " " & h.Given("w") & " " & h.D("v") & " " & h.Given.Count
    Set o = h
    o.D("late") = 6
    o.Given("late2") = 7
    Debug.Print o.D("late") & o.Given("late2") & h.D.Count
    ' made when first used; what a function gives
    words("one") = 1
    Made()("two") = 2
    Made.Add "three", 3
    s = ""
    For Each v In words
        s = s & v & "=" & words(v) & " "
    Next v
    Debug.Print s & VarType(words) & IsObject(words)
    ' an array in a Variant goes on as before
    v = Array(1, 2, 3)
    v(1) = 5
    v("2") = 6
    s = "0"
    v(s) = 4
    Debug.Print v(0) & v(1) & v(2)
    vs(1) = Array(1, 2)
    vs(1)(1) = 9
    Debug.Print vs(1)(0) & vs(1)(1)
    Dictionary_As_A_Name = 3
End Sub

Property Let Dictionary_As_A_Name(n As Integer)
    Debug.Print "a property of the module: " & n
End Property
' vbs-end

Sub Main()
    Basics
    KeysOfAllKinds
    Compare
    Errors
    Nested
    Joined
    Many
    ' vbs-skip
    VB6Ways
    ' vbs-end
End Sub
