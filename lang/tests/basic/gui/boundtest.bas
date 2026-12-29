' modules: shelf.frm shelfdata.bas
' not: tos
' web: files in memory
Option Explicit

' A13 V7: VB6's Data control. Its records in the controls bound to it, moved through by the program, changed, saved,
' refused; Validate, Reposition, a record added and one deleted; UpdateRecord, UpdateControls, DataChanged, Refresh,
' another Recordset

Sub Try(ByVal what As String)
    On Error Resume Next
    Select Case what
        Case "field": Shelf.title.DataField = "nothing"
        Case "source": Set Shelf.title.DataSource = Shelf.pages
        Case "validate fails": Shelf.Oops = 1: Shelf.books.Recordset.MoveLast
        Case "change fails": Shelf.Oops = 2: Shelf.books.Recordset.MoveLast
        Case "record": Shelf.books.UpdateRecord
        Case "type": Shelf.books.RecordsetType = 7
        Case "text": Shelf.pages.Text = "many": Shelf.books.Recordset.MoveNext
        Case "table": Shelf.books.RecordSource = "none": Shelf.books.Refresh
        Case "focus": Shelf.books.SetFocus
        Case "bind": Shelf.books.DataField = "title"
    End Select
    Debug.Print what; Err.Number
End Sub

Sub Main()
    Dim v As Variant, rs As Recordset
    MakeShelf "shelf.db"
    Shelf.Loud = True
    Debug.Print TypeName(Shelf.books); " "; Shelf.books.Caption; " "; Shelf.books.Connect; Shelf.books.RecordsetType; Shelf.books.EOFAction; Shelf.books.Recordset Is Nothing
    Shelf.Show
    Shelf.Tell "shown"
    Debug.Print Shelf.books.Recordset.Name; Shelf.books.Recordset.Type; Shelf.books.EditMode; Shelf.books.Database.TableDefs.Count
    Debug.Print Shelf.all.Cols; Shelf.all.Rows; Shelf.all.Cell(1, 0); " "; Shelf.all.Cell(1, 3)
    With Shelf.books.Recordset
        .MoveNext
        Shelf.Tell "next"
        .MoveLast
        Shelf.Tell "last"
        .MoveNext
        Shelf.Tell "past"
        Debug.Print .EOF
        .FindFirst "title = 'Odes'"
        Shelf.Tell "found"
        ' changed, and saved as it moves
        Shelf.title.Text = "Odes and Epodes"
        Shelf.pages.Text = "77"
        Shelf.been.Value = vbUnchecked
        Shelf.kind.ListIndex = 2
        Shelf.place.ListIndex = 1
        Shelf.got.Value = #3/4/2010#
        Debug.Print Shelf.title.DataChanged; Shelf.number.DataChanged
        .MovePrevious
        Shelf.Tell "back"
        Shelf.Table
        ' not: Save False, then Cancel, then another move
        Shelf.title.Text = "Emma, not saved"
        Shelf.Keep = 1
        .MoveNext
        Shelf.Tell "unsaved"
        Shelf.Say = -1
        .MoveNext
        Shelf.Tell "cancelled"
        Shelf.Say = vbDataActionMoveFirst
        .MoveNext
        Shelf.Tell "first instead"
        ' a new one
        .AddNew
        Shelf.Tell "new"
        Debug.Print Shelf.books.EditMode
        Shelf.title.Text = "Hymns"
        Shelf.kind.ListIndex = 1
        Shelf.books.UpdateRecord
        Shelf.Tell "added"
        Debug.Print Shelf.books.EditMode; .RecordCount; Shelf.all.Rows; Shelf.all.Cell(1, 4)
        .Delete
        .MoveFirst
        Shelf.Tell "deleted"
        Debug.Print .RecordCount
        ' the program's own Edit; what is typed goes with it
        .Edit
        !pages = 111
        Shelf.title.Text = "Emma II"
        .Update
        Shelf.Tell "edited"
        Shelf.title.Text = "never"
        Shelf.books.UpdateControls
        Shelf.Tell "as before"
        Shelf.title.DataChanged = True
        Debug.Print Shelf.title.DataChanged;
        Shelf.title.DataChanged = False
        Debug.Print Shelf.title.DataChanged
        ' a picture
        Set Shelf.cover.Picture = LoadPicture()
        .MoveNext
        Shelf.Tell "picture"
        Set v = Shelf.cover.Picture
        .MovePrevious
        Set Shelf.cover.Picture = v
        .MoveNext
        .MovePrevious
        Shelf.Tell "picture given"
    End With
    Shelf.Table
    Shelf.Loud = False
    Try "validate fails"
    Try "change fails"
    Shelf.title.Text = "Annals II"
    Shelf.books.Recordset.MoveFirst
    Shelf.Tell "goes on"
    Shelf.books.Recordset.MoveLast
    Shelf.title.Text = "Annals"
    Shelf.books.Recordset.MoveFirst
    Try "field"
    Shelf.title.DataField = "title"
    Try "source"
    Try "type"
    Try "text"
    Shelf.books.UpdateControls
    Try "focus"
    Try "bind"
    ' other records; none of them; a snapshot takes nothing
    Shelf.books.RecordSource = "SELECT * FROM books WHERE pages > 200"
    Shelf.books.RecordsetType = vbRSTypeSnapShot
    Shelf.books.Refresh
    Shelf.Tell "query"
    Shelf.title.Text = "nothing of it"
    Shelf.books.Recordset.MoveFirst
    Shelf.Tell "snapshot"
    Set rs = Shelf.books.Database.OpenRecordset("SELECT * FROM books WHERE no = 2")
    Set Shelf.books.Recordset = rs
    Shelf.Tell "given"
    Debug.Print Shelf.books.Recordset Is rs
    Shelf.books.RecordSource = "SELECT * FROM books WHERE no > 99"
    Shelf.books.RecordsetType = vbRSTypeDynaset
    Shelf.books.Refresh
    Shelf.Tell "none"
    Try "table"
    Shelf.books.RecordSource = "books"
    Shelf.books.Refresh
    ' a control unbound, one bound by the program
    Set Shelf.title.DataSource = Nothing
    Shelf.books.Recordset.MoveNext
    Shelf.Tell "unbound"
    Set Shelf.title.DataSource = Shelf.books
    Shelf.Tell "bound"
    ' the form stays as Validate says, then goes, saved
    Shelf.Loud = True
    Shelf.pages.Text = "78"
    Shelf.Say = -1
    Unload Shelf
    Shelf.Tell "stays"
    Unload Shelf
    With OpenDatabase("shelf.db").OpenRecordset("SELECT pages FROM books WHERE no = 2")
        Debug.Print !pages
    End With
    Shelf.Loud = False
    Shelf.Show              ' again: opened again
    Shelf.Tell "again"
    Unload Shelf
    Set rs = Nothing        ' (it has the database open)
    Kill "shelf.db"
End Sub
