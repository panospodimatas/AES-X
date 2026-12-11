' only: windows
Option Explicit

' Declare: functions of Windows' DLLs, with VB6's ways of passing numbers,
' Types and Strings (ANSI, copied back), Err.LastDllError, and the errors
' of a missing DLL or entry point

Private Type RECT
    Left As Long
    Top As Long
    Right As Long
    Bottom As Long
End Type

Private Declare Function MulDiv Lib "kernel32" (ByVal a As Long, ByVal b As Long, ByVal c As Long) As Long
Private Declare Function lstrlenA Lib "kernel32" (ByVal s As String) As Long
Private Declare PtrSafe Function CharUpper Lib "user32" Alias "CharUpperA" (ByVal s As String) As LongPtr
Private Declare Function SetRect Lib "user32.dll" (r As RECT, ByVal l As Long, ByVal t As Long, ByVal rr As Long, ByVal b As Long) As Boolean
Private Declare Sub SetLastError Lib "kernel32" (ByVal code As Long)
Private Declare Function IsCharAlphaA Lib "user32" (ByVal c As Byte) As Boolean
Private Declare Function QueryPerformanceFrequency Lib "kernel32" (f As Currency) As Long
Private Declare Function GetCurrentProcessId Lib "kernel32" () As Long
Private Declare Function NoSuch Lib "kernel32" Alias "NoSuchFunction" () As Long
Private Declare Function Missing Lib "nosuchlib" () As Long

Sub Main()
    Dim s As String, r As RECT, f As Currency, n As Long, p As LongPtr
    Debug.Print MulDiv(10, 20, 5); lstrlenA("hello")
    s = "hello, world"
    p = CharUpper(s)
    Debug.Print s; p <> 0
    CharUpper s
    Debug.Print SetRect(r, 1, 2, 30, 40); r.Left; r.Top; r.Right; r.Bottom
    SetLastError 1234
    Debug.Print Err.LastDllError
    Debug.Print IsCharAlphaA(Asc("a")); IsCharAlphaA(Asc("1"))
    n = QueryPerformanceFrequency(f)
    Debug.Print n <> 0; f > 0; GetCurrentProcessId() > 0
    On Error Resume Next
    Debug.Print NoSuch()
    Debug.Print Err.Number; Err.Description
    Err.Clear
    Debug.Print Missing()
    Debug.Print Err.Number; Err.Description
End Sub
