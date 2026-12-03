' only: linux
Option Explicit

' Declare on Linux: functions of the C library (Lib "libc.so.6"), a String
' ByVal as its UTF-8 bytes, Err.LastDllError as errno, and the errors of a
' missing library or entry point

Private Declare PtrSafe Function getpid Lib "libc.so.6" () As Long
Private Declare PtrSafe Function strlen Lib "libc.so.6" (ByVal s As String) As LongPtr
Private Declare PtrSafe Function sys_open Lib "libc.so.6" Alias "open" (ByVal path As String, ByVal flags As Long) As Long
Private Declare PtrSafe Function toupper Lib "libc" (ByVal c As Long) As Long
Private Declare PtrSafe Function NoSuchFunction Lib "libc.so.6" () As Long
Private Declare PtrSafe Function NoLib Lib "nosuchlib" () As Long

Sub Main()
    Debug.Print getpid() > 0
    Debug.Print strlen("héllo")
    Debug.Print sys_open("/no/such/file", 0); Err.LastDllError
    On Error Resume Next
    Debug.Print toupper(97)
    Debug.Print Err.Number; Err.Description
    Err.Clear
    Debug.Print NoSuchFunction()
    Debug.Print Err.Number; Err.Description
    Err.Clear
    Debug.Print NoLib()
    Debug.Print Err.Number; Err.Description
End Sub
