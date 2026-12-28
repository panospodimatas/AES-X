' VB6's financial functions (A13 V5)
Option Explicit

Function R(ByVal d As Double) As String
    R = Format(d, "0.0000000")
End Function

Sub Bad(ByVal what As String, ByVal n As Long)
    Dim d As Double, v(2) As Double
    v(0) = 1: v(1) = 2: v(2) = 3
    On Error Resume Next
    Select Case n
    Case 1: d = Pmt(0.1, 0, 1000)
    Case 2: d = IPmt(0.1, 5, 4, 1000)
    Case 3: d = IRR(v)
    Case 4: d = NPer(0.1, -1, 1000)
    Case 5: d = SLN(1, 2, 0)
    Case 6: d = DDB(100, 10, 5, 6)
    Case 7: d = NPV(-1, v)
    End Select
    Debug.Print what; Err.Number
End Sub

Sub Main()
    Dim flow(5) As Double, loan(3) As Double, mixed, i As Integer, whole As Double, part As Double
    Debug.Print R(Pmt(0.08 / 12, 10, 10000)), R(Pmt(0.08 / 12, 10, 10000, 0, 1)), R(Pmt(0, 10, 1000))
    Debug.Print R(FV(0.06 / 12, 10, -200, -500, 1)), R(FV(0.12 / 12, 12, -1000)), R(FV(0, 12, -100, -5))
    Debug.Print R(PV(0.08 / 12, 240, 500)), R(PV(0, 12, -100))
    Debug.Print R(NPer(0.12 / 12, -100, -1000, 10000, 1)), R(NPer(0.12 / 12, -100, -1000, 10000)), R(NPer(0.12 / 12, -100, -1000)), R(NPer(0, -100, 1000))
    Debug.Print R(Rate(48, -200, 8000)), R(Rate(12, -100, 1200)), R(Rate(10, -1000, 6500, , 1, 0.2))
    Debug.Print R(IPmt(0.1 / 12, 1, 36, 8000)), R(IPmt(0.1, 3, 3, 8000)), R(PPmt(0.1 / 12, 1, 24, 2000)), R(PPmt(0.08, 10, 10, 200000))
    Debug.Print R(IPmt(0.1, 1, 3, 8000, 0, 1)), R(IPmt(0.1, 2, 3, 8000, 0, 1))
    ' a loan's payments pay it back
    For i = 1 To 24
        part = part + PPmt(0.1 / 12, i, 24, 2000)
        whole = whole + PPmt(0.1 / 12, i, 24, 2000) + IPmt(0.1 / 12, i, 24, 2000) - Pmt(0.1 / 12, 24, 2000)
    Next
    Debug.Print R(part), Abs(whole) < 0.000001
    flow(0) = -70000: flow(1) = 12000: flow(2) = 15000: flow(3) = 18000: flow(4) = 21000: flow(5) = 26000
    Debug.Print R(IRR(flow)), R(IRR(flow, 0.3)), R(NPV(0.0866309480365316, flow))
    loan(0) = -10000: loan(1) = 3000: loan(2) = 4200: loan(3) = 6800
    Debug.Print R(NPV(0.1, loan))
    mixed = Array(-120000, 39000, 30000, 21000, 37000, 46000)
    Debug.Print R(MIRR(mixed, 0.1, 0.12)), R(MIRR(mixed, 0.1, 0.14))
    Debug.Print R(SLN(30000, 7500, 10)), R(SYD(30000, 7500, 10, 1)), R(SYD(30000, 7500, 10, 10))
    Debug.Print R(DDB(2400, 300, 10, 1)), R(DDB(2400, 300, 10, 2, 1.5)), R(DDB(2400, 300, 10, 10)), R(DDB(2400, 300, 3650, 1))
    Bad "no periods", 1
    Bad "period past the end", 2
    Bad "only receipts", 3
    Bad "never paid", 4
    Bad "no life", 5
    Bad "period past the life", 6
    Bad "rate -1", 7
End Sub
