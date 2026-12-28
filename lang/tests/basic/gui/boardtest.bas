' modules: board.frm
Option Explicit

' (A13 V3) A form's own members and its drawing

Sub Main()
    Dim b As New Board
    b.Members
    b.Draws
    b.Shadows
    b.Errors
    b.Line (0, 0)-(5, 5), vbRed, BF
    Debug.Print Hex(b.Point(2, 2))
    Unload b
    Set b = Nothing
    Board.Caption = "the default one"
    Debug.Print Board.Caption; Board.Left
    Unload Board
    Set Board = Nothing
    Debug.Print Board.Caption
    Unload Board
End Sub
