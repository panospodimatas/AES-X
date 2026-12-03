VERSION 5.00
Begin VB.Form comps
   Caption         =   "Components"
End
Attribute VB_Name = "Comps"
Option Explicit

' Components (ncomp.h): a check list box, a list box by its Delphi name, a slider and a
' progress bar whose Min and Max only the .nform has (the run time sets them)

Private Sub todo_Click()
    Debug.Print "click"; todo.ListIndex
End Sub

Private Sub sizes_Click()
    Debug.Print "size"; sizes.ListIndex
End Sub

Private Sub heads_Click()
    Debug.Print "section"; heads.ClickedSection
End Sub

Private Sub grid_Click()
    Debug.Print "cell"; grid.Col; grid.Row
End Sub

Private Sub when_Change()
    Debug.Print "date "; when.Value
End Sub

Private Sub paint_Change()
    Debug.Print "colour"; paint.Selected
End Sub

Private Sub acts_Execute()
    Debug.Print "action "; acts.ActionName
End Sub

Private Sub find_Find()
    Debug.Print "find "; find.FindText
End Sub

Private Sub popCut_Click()
    Debug.Print "cut"
End Sub

Private Sub board_DrawCell()
    board.FillCell vbWhite
End Sub

Private Sub note_Change()
    Debug.Print "change "; note.Text
End Sub
