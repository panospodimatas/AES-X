' locale: el-GR
Option Explicit

' The system's locale, as VB6 follows it: CStr, Print, CDbl, IsNumeric, Format, dates.
' Str$, Val and #date# literals do not follow it.

Sub Main()
    Dim x As Double, d As Date
    x = 1234.5
    Debug.Print x; CStr(x); " "; Str$(x); " "; Val("2.5"); CDbl("1.234,75"); IsNumeric("3,5"); IsNumeric("3.5x")
    Debug.Print Format(x, "#,##0.00"); " "; Format(x, "Currency"); " "; Format(-x, "Currency"); " "; Format(0.25, "Percent")
    d = #10/31/2026 2:30:15 PM#
    Debug.Print d; " | "; CStr(DateSerial(2026, 1, 5)); " | "; Format(d, "Long Date"); " | "; Format(d, "dd/mm/yyyy hh:nn")
    Debug.Print MonthName(10); " "; MonthName(10, True); " "; WeekdayName(1); " "; Format(d, "dddd d mmmm")
    Debug.Print CDate("31/10/2026") = DateSerial(2026, 10, 31); CDate("5 Οκτωβρίου 2026") = DateSerial(2026, 10, 5); Day(CDate("3/4/2026"))
    Debug.Print 0.5; -0.5; "x" & 0.5
End Sub
