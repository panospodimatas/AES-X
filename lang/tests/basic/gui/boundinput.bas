' modules: shelf.frm shelfdata.bas
' only: windows
' inject: wait:1500;clickw:245,22;clickw:35,22;clickw:35,22;clickw:258,22;clickw:245,22;clickw:22,22;clickw:60,62;key:4F00;type: II;clickw:245,22;clickw:50,92;type:y;clickw:245,22;close;wait:300;wshot:t-bound.png;key:0E08;type:88;close
Option Explicit

' A13 V7: the Data control's buttons clicked: next, previous (twice: it stays at the first), last, next (EOFAction 0: it
' stays at the last), first; a title typed in and saved by the next one; letters where a number belongs: its Error, and
' it
' stays; the form closed says so again, and stays; closed with a number there it goes, and that is saved

Sub Main()
    MakeShelf "shelf.db"
    Shelf.Loud = True
    Shelf.Show
End Sub
