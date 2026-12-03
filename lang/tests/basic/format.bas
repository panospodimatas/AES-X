Option Explicit

' Format: number patterns and sections, named formats, strings, dates

Sub Main()
    Debug.Print Format(1234.5678, "#,##0.00"); " "; Format(0.5, "0.00"); " "; Format(0.5, "#.##"); " "; Format(5, "#.##")
    Debug.Print Format(2.5, "0"); " "; Format(1.005, "0.00"); " "; Format(-3.14159, "0.000"); " "; Format(42, "00000")
    Debug.Print Format(0.256, "0.0%"); " "; Format(1234567, "0.00E+00"); " "; Format(0.00012, "0.0E-00")
    Debug.Print Format(-5, "0;(0)"); " "; Format(0, "0;(0);zero"); " "; Format(7, "0;(0);zero")
    Debug.Print Format(1234.5, "Currency"); " "; Format(-1234.5, "Currency"); " "; Format(3, "Fixed"); " "; Format(1234567.891, "Standard"); " "; Format(0.4567, "Percent")
    Debug.Print Format(1, "Yes/No"); " "; Format(0, "On/Off"); " "; Format(True); " "; Format(12.5); " "; Format("abc")
    Debug.Print Format("hello", ">"); " "; Format("HeLLo", "<"); " "; Format("abc", "@@@@@"); "|"; Format("abc", "!@@@@@"); "|"; Format("5551234", "@@@-@@@@")
    Debug.Print Format(#3/4/2026 9:05:07 AM#, "m/d/yy h:n:s AM/PM"); " "; Format(#3/4/2026#, "Long Date"); " "; Format(#3/4/2026#, "Medium Date"); " "; Format(#3/4/2026 1:45 PM#, "Short Time")
    Debug.Print Format("123.456", "0.0"); " "; Format(123456789, "#,##0"); " "; Format(0, "#,##0.00"); " "; Format(12, "\$0.00"); " "; Format$(7, "000")
End Sub
