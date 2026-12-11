' only: windows
Option Explicit

' Types with String * n, fixed arrays and LongPtr go to a DLL as C lays
' them out (ANSI bytes, the arrays inside, pointer-sized), and come back

Private Type FILETIME
    Low As Long
    High As Long
End Type

Private Type WIN32_FIND_DATA
    dwFileAttributes As Long
    ftCreationTime As FILETIME
    ftLastAccessTime As FILETIME
    ftLastWriteTime As FILETIME
    nFileSizeHigh As Long
    nFileSizeLow As Long
    dwReserved0 As Long
    dwReserved1 As Long
    cFileName As String * 260
    cAlternate As String * 14
End Type

Private Type Packet
    Bytes(0 To 3) As Byte
    Tag As String * 4
    Where As LongPtr
End Type

Private Declare PtrSafe Function FindFirstFileA Lib "kernel32" (ByVal path As String, data As WIN32_FIND_DATA) As LongPtr
Private Declare PtrSafe Function FindClose Lib "kernel32" (ByVal h As LongPtr) As Long
Private Declare PtrSafe Sub CopyPacket Lib "kernel32" Alias "RtlMoveMemory" (dst As Packet, src As Packet, ByVal n As LongPtr)

Sub Main()
    Dim fd As WIN32_FIND_DATA, h As LongPtr, a As Packet, b As Packet, name As String
    Open "dlltypes.tmp" For Output As #1
    Print #1, "12345"
    Close #1
    h = FindFirstFileA("dlltypes.tmp", fd)
    Debug.Print h <> -1; Len(fd.cFileName)
    name = Left$(fd.cFileName, InStr(fd.cFileName, vbNullChar) - 1)
    Debug.Print name; fd.nFileSizeLow
    FindClose h
    Kill "dlltypes.tmp"
    a.Bytes(0) = 1: a.Bytes(3) = 4
    a.Tag = "ABCD"
    a.Where = 123456789
    CopyPacket b, a, 8
    Debug.Print b.Bytes(0); b.Bytes(3); b.Tag; b.Where
    CopyPacket b, a, LenB(b)
    Debug.Print b.Where
End Sub
