VERSION 5.00
Begin VB.Form shelf
   Caption         =   "Shelf"
End
Attribute VB_Name = "Shelf"
Option Explicit

' A13 V7: a Data control and what is bound to it (boundtest.bas, boundinput.bas)

Public Loud As Boolean      ' its events are told
Public Say As Integer       ' the next Validate's Action becomes this
Public Oops As Integer      ' the next Validate (1), Change (2) fails
Public Keep As Integer      ' the next Validate saves not

Private Sub books_Validate(Action As Integer, Save As Integer)
    If Loud Then Debug.Print "  validate"; Action; Save
    If Oops = 1 Then Oops = 0: Err.Raise 1001, , "oops"
    If Say <> 0 Then
        Action = Say
        If Say < 0 Then Action = vbDataActionCancel
        Say = 0
    End If
    If Keep <> 0 Then Save = False: Keep = 0
End Sub

Private Sub books_Reposition()
    If Loud Then Debug.Print "  reposition"
End Sub

Private Sub books_Error(DataErr As Integer, Response As Integer)
    Debug.Print "  error"; DataErr; Response
    Response = vbDataErrContinue
End Sub

Private Sub title_Change()
    If Loud Then Debug.Print "  title: "; title.Text; " "; title.DataChanged
    If Oops = 2 Then Oops = 0: Err.Raise 1002, , "oops"
End Sub

Private Sub Form_Unload(Cancel As Integer)
    If Loud Then Debug.Print "  unload"
End Sub

Public Sub Tell(ByVal what As String)
    Dim s As String
    s = what & ": " & number.Caption & "|" & title.Text & "|" & pages.Text & "|" & been.Value & "|" & kind.Text & "|" & place.ListIndex
    Debug.Print s & "|" & Format$(got.Value, "yyyy-mm-dd") & "|" & cover.Picture.Width
End Sub

' What the table itself has
Public Sub Table()
    Dim rs As Recordset
    Set rs = books.Database.OpenRecordset("SELECT * FROM books ORDER BY no", dbOpenSnapshot)
    Do Until rs.EOF
        Debug.Print "  "; rs!no; " "; rs!title; " "; IIf(IsNull(rs!pages), "Null", rs!pages); " "; rs!been; " "; IIf(IsNull(rs!kind), "Null", rs!kind); " "; IIf(IsNull(rs!place), "Null", rs!place); " "; Format$(rs!got, "yyyy-mm-dd")
        rs.MoveNext
    Loop
    rs.Close
End Sub
