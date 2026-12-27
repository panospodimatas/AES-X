VERSION 5.00
Begin VB.Form members
   Caption         =   "Members"
End
Attribute VB_Name = "Members"
Option Explicit

' A13 V2: the members every control has (memberstest.bas)

Public Sub Mine()
    ok.Left = 12
    With txt
        .Top = 41
        .Width = .Width + 10
        .Font.Italic = True
    End With
    Debug.Print ok.Left; txt.Top; txt.Width; txt.FontItalic; ok.Parent Is Me
End Sub

' one over the other: the one clicked goes under
Private Sub opt_Click(Index As Integer)
    Debug.Print "opt"; Index
    opt(Index).ZOrder 1
End Sub
