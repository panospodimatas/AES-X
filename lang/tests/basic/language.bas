' More of VB6's language (A13 V5): On n GoTo and GoSub, LSet and RSet, byte strings, Filter, Partition, error values,
' CallByName, Format's week arguments, Err's parts, Erl
' modules: disc.cls
Option Explicit

Private Type Pair
    a As Integer
    b As Integer
    s As String * 2
End Type

Private Type Whole
    n As Long
    t As String * 2
End Type

Sub Jump(ByVal n As Double)
    Dim s As String
    On n GoTo One, Two, Three
    s = "none"
    GoTo Done
One:
    s = "one": GoTo Done
Two:
    s = "two": GoTo Done
Three:
    s = "three"
Done:
    Debug.Print n; s
End Sub

Function Subs(ByVal n As Integer) As String
    Dim s As String
    On n GoSub First, Second
    Subs = s & "|"
    Exit Function
First:
    s = s & "first": Return
Second:
    s = s & "second": Return
End Function

Sub Strings()
    Dim s As String, f As String * 5, a As Pair, w As Whole, v, i As Long, t As String
    s = "12345678"
    LSet s = "abc": Debug.Print "[" & s & "]"
    RSet s = "abc": Debug.Print "[" & s & "]"
    LSet s = "too long to go in": Debug.Print "[" & s & "]"
    RSet f = "xy": Debug.Print "[" & f & "]"
    v = "....": RSet v = "Ω": Debug.Print "[" & v & "]"
    a.a = 1: a.b = 2: a.s = "hi"
    LSet w = a
    Debug.Print w.n; w.t
    w.n = &H50004: LSet a = w
    Debug.Print a.a; a.b; a.s
    Debug.Print LeftB("Hello", 4); "|"; RightB$("Hello", 4); "|"; MidB("Hello", 3, 4); "|"; MidB("Hello", 7)
    Debug.Print LenB("Hello"); AscB("A"); Len(ChrB(65)); InStrB("Hello", "l"); InStrB(6, "Hello", "l"); InStrB(1, "Hello", "L", vbTextCompare); InStrB("Hello", "z")
    Debug.Print LeftB("AB", 3) = "AB", LeftB("AB", 1) = "A", RightB("AB", 1) = "", AscW(MidB("AB", 2, 2)) = &H4200
    v = Filter(Array("apple", "Banana", "cherry", "date"), "a")
    Debug.Print UBound(v); Join(v)
    Debug.Print Join(Filter(Split("one two three four"), "o", False)); "|"; Join(Filter(Split("one TWO"), "two", , vbTextCompare)); UBound(Filter(Split("a b"), "x"))
    For i = -5 To 105 Step 22
        t = t & "[" & Partition(i, 0, 99, 10) & "]"
    Next
    Debug.Print t
    Debug.Print Partition(267, 0, 1000, 20) & "|" & Partition(3, 1, 5, 3) & "|" & Partition(5, 1, 5, 3); IsNull(Partition(Null, 0, 9, 2))
End Sub

Function Div(ByVal a As Double, ByVal b As Double) As Variant
    If b = 0 Then Div = CVErr(2007) Else Div = a / b
End Function

Sub Values()
    Dim v, x As Double
    v = Div(1, 0)
    Debug.Print IsError(v); IsError(Div(1, 2)); IsError(5); TypeName(v); VarType(v) = vbError; CStr(v); v = CVErr(2007); v = CVErr(2008)
    On Error Resume Next
    x = v
    Debug.Print Err.Number; Err.Description
    Err.Clear
    v = v + 1
    Debug.Print Err.Number
    Err.Clear
    v = CVErr(70000)
    Debug.Print Err.Number
End Sub

Sub Objects()
    Dim c As New Disc, o As Object, r
    CallByName c, "Radius", vbLet, 2
    CallByName c, "Name", vbLet, "round"
    CallByName c, "Grow", vbMethod, 0.5, 2
    Set o = c
    Debug.Print CallByName(o, "radius", vbGet); Format(CallByName(c, "Area", vbMethod), "0.000"); CallByName(o, "Name", vbGet)
    On Error Resume Next
    CallByName c, "Nothing_like_it", vbMethod
    Debug.Print Err.Number
    Err.Clear
    CallByName c, "Radius", 3
    Debug.Print Err.Number
    Err.Clear
    Set o = Nothing
    CallByName o, "Radius", vbGet
    Debug.Print Err.Number
End Sub

Sub Errors()
    Dim n As Long
    On Error GoTo Handler
10  n = 1
20  n = n / 0
30  Err.Raise 1000, "Me", "Mine", "me.hlp", 7
    Debug.Print "after"; n
    Err.Clear
    Debug.Print Erl; Err.HelpContext; "[" & Err.HelpFile & "]"
    Err.Number = 13
    Err.Description = "set"
    Err.Source = "here"
    Debug.Print Err; Err.Description; Err.Source
    Err = 5
    Debug.Print Err.Number
    Err.Clear
    On Error GoTo 0
    Exit Sub
Handler:
    n = n + 1
    Debug.Print Erl; Err.Number; Err.Description; "|"; Err.Source; "|"; Err.HelpFile; Err.HelpContext
    Resume Next
End Sub

Sub Again()
    ' On Error GoTo -1: the error is over, the next one goes to the handler that is on
    Dim n As Integer
    On Error GoTo First
    Err.Raise 5
    Exit Sub
First:
    Debug.Print "first"; Err.Number;
    On Error GoTo -1
    Debug.Print Err.Number
    On Error GoTo Second
    Err.Raise 6
    Exit Sub
Second:
    Debug.Print "second"; Err.Number
End Sub

Sub Dates()
    Dim d As Date
    d = #1/3/2021#
    Debug.Print Format(d, "w ww"); "|"; Format(d, "w ww", vbMonday); "|"; Format(d, "w ww", vbMonday, vbFirstFourDays); "|"; Format(d, "ww", , vbFirstFullWeek); "|"; Format(1.5, "0.00", vbMonday)
    If d = 0 Then
        Date = d                            ' (the system's clock: not here)
        Time = #1:00:00 PM#
    End If
    On Error Resume Next
    Date = "no date"
    Debug.Print Err.Number
    Err.Clear
    Debug.Print Format(d, "w", 9)
    Debug.Print Err.Number
    Err.Clear
    Debug.Print DatePart("ww", #12/31/2018#, vbMonday, vbFirstFourDays); DatePart("ww", #12/31/2018#); DatePart("ww", #1/1/2016#, vbMonday, vbFirstFourDays); DatePart("ww", #1/1/2022#, , vbFirstFullWeek)
End Sub

Sub Main()
    Dim i As Integer, rate As Double, fv As Double
    For i = 0 To 4: Jump i: Next
    Jump 1.6
    Debug.Print Subs(0); Subs(1); Subs(2); Subs(3)
    On Error Resume Next
    Jump -1
    Debug.Print Err.Number
    Err.Clear
    Jump 256
    Debug.Print Err.Number
    On Error GoTo 0
    Strings
    Values
    Objects
    Errors
    Again
    Dates
    ' the program's own names go before the new functions'
    rate = 2: fv = 3
    Debug.Print rate * fv
End Sub
