Option Explicit

' Date literals, parts, arithmetic, DateAdd/DateDiff/DatePart, names, conversions

Sub Main()
    Dim d As Date, e As Date
    d = #10/31/2026 2:30:15 PM#
    Debug.Print d
    Debug.Print Year(d); Month(d); Day(d); Hour(d); Minute(d); Second(d); Weekday(d)
    e = DateSerial(2026, 12, 25)
    Debug.Print e; " "; e - DateValue("10/31/2026"); DateDiff("d", d, e); DateDiff("m", d, e)
    Debug.Print DateAdd("m", 1, #1/31/2026#); " "; DateAdd("d", -1, #3/1/2024#); " "; DateAdd("yyyy", 1, #2/29/2024#)
    Debug.Print DateSerial(2026, 13, 1); " "; DateSerial(2026, 3, 0); " "; TimeSerial(14, 75, 0)
    Debug.Print MonthName(2); " "; MonthName(2, True); " "; WeekdayName(1); " "; WeekdayName(Weekday(e))
    Debug.Print CDate("2026-01-02") + 1; " "; IsDate("31 Oct 2026"); IsDate("hello"); " "; DatePart("q", d); DatePart("y", e)
    Debug.Print CDbl(#1/1/1900#); CDbl(#12/30/1899 6:00 AM#); " "; #12/29/1899 6:00 AM#
    Debug.Print d > e; d < e; Format(d, "yyyy-mm-dd hh:nn:ss"); " "; Format(d, "dddd, mmmm d, yyyy")
    Debug.Print DateDiff("h", #1/1/2026 10:59 PM#, #1/2/2026 1:00 AM#); DateDiff("yyyy", #12/31/2025#, #1/1/2026#); DateDiff("ww", #10/30/2026#, #11/2/2026#)
End Sub
