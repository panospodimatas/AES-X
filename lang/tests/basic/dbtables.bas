' DAO (A13 V6): TableDef, Field and Index made and deleted, Seek and Find, chunks, GetRows, the errors of SQL
' (compared with Windows' own DAO)
' not: tos
' web: files in memory
Option Explicit
Dim db As Database, rs As Recordset, td As TableDef, ix As Index, f As Field, q As QueryDef
Sub Say(s)
    If Err.Number <> 0 Then Debug.Print s & " ERR " & Err.Number Else Debug.Print s
    Err.Clear
End Sub
Function Show(v)
    If IsNull(v) Then Show = "Null" Else Show = VarType(v) & ":" & v
End Function
Sub State(s)
    Debug.Print s & " bof=" & rs.BOF & " eof=" & rs.EOF & " n=" & rs.RecordCount & " nomatch=" & rs.NoMatch
End Sub
Sub Main()
    Dim i, b, x, bm
    On Error Resume Next
    Kill "t2.mdb": Err.Clear
    Set db = CreateDatabase("t2.mdb", dbLangGeneral): Say "db"
    Set td = db.CreateTableDef("books"): Say "tabledef " & td.Name
    Set f = td.CreateField("no", dbLong): f.Attributes = dbAutoIncrField
    td.Fields.Append f: Say "counter"
    td.Fields.Append td.CreateField("title", dbText, 40): Say "title"
    td.Fields.Append td.CreateField("price", dbCurrency)
    td.Fields.Append td.CreateField("pic", dbLongBinary)
    td.Fields.Append td.CreateField("notes", dbMemo)
    Set f = td.CreateField("qty", dbInteger): f.DefaultValue = "5": f.Required = True
    td.Fields.Append f: Say "qty"
    Set ix = td.CreateIndex("PrimaryKey"): ix.Primary = True: ix.Unique = True
    ix.Fields.Append ix.CreateField("no")
    td.Indexes.Append ix: Say "primary"
    Set ix = td.CreateIndex("bytitle"): ix.Unique = True
    ix.Fields.Append ix.CreateField("title")
    td.Indexes.Append ix: Say "bytitle"
    db.TableDefs.Append td: Say "table made"
    db.TableDefs.Append td: Say "table twice"
    Debug.Print td.Fields.Count & " " & td.Indexes.Count
    For Each f In db.TableDefs("books").Fields
        Debug.Print f.Name & " " & f.Type & " " & f.Size & " [" & f.DefaultValue & "] " & f.Required
    Next
    For Each ix In db.TableDefs("books").Indexes
        Debug.Print ix.Name & " " & ix.Primary & " " & ix.Unique & " " & ix.Fields.Count & " " & ix.Fields(0).Name
    Next
    Debug.Print db.TableDefs("none").Name: Say "no table"

    Set rs = db.OpenRecordset("books"): Say "open " & rs.Type
    For i = 1 To 5
        rs.AddNew
        rs("title") = "Book " & Chr(64 + i): rs("price") = i * 1.5
        rs.Update: Say "add " & i
    Next
    rs.AddNew: rs("title") = "book a": rs.Update: Say "the same title"
    rs.CancelUpdate: Err.Clear
    Debug.Print rs.RecordCount & " " & rs.Updatable & " " & rs.Name
    rs.MoveFirst
    rs.Seek "=", 3: Say "seek without index"
    rs.Index = "PrimaryKey": Say "index " & rs.Index
    rs.Seek "=", 3: Say "seek 3": Debug.Print rs.NoMatch & " " & rs("title").Value & " " & Show(rs("qty").Value)
    rs.Seek "=", 9: Say "seek 9": Debug.Print rs.NoMatch
    rs.Seek ">", 3: Debug.Print rs.NoMatch & " " & rs("title").Value
    rs.Seek ">=", 3: Debug.Print rs.NoMatch & " " & rs("title").Value
    rs.Seek "<", 3: Debug.Print rs.NoMatch & " " & rs("title").Value
    rs.Seek "<=", 9: Debug.Print rs.NoMatch & " " & rs("title").Value
    rs.Index = "bytitle": Say "index " & rs.Index
    rs.Seek "=", "BOOK B": Debug.Print rs.NoMatch & " " & rs("no").Value
    rs.MoveNext: Debug.Print rs("title").Value
    rs.Index = "nothing": Say "no such index"
    rs.FindFirst "no = 2": Say "find on a table"
    rs.Close

    Set rs = db.OpenRecordset("books", dbOpenDynaset): Say "dynaset"
    rs.FindFirst "price > 3 AND title LIKE 'Book*'": State "find": Debug.Print rs("title").Value
    rs.FindNext "price > 3": State "next": Debug.Print rs("title").Value
    rs.FindLast "price > 3": State "last": Debug.Print rs("title").Value
    rs.FindPrevious "price < 3": State "previous": Debug.Print rs("title").Value
    rs.FindFirst "price > 100": State "none": Debug.Print rs("title").Value
    rs.FindFirst "price >": Say "bad criteria"
    rs.FindFirst "prize = 1": Say "unknown name"
    rs.FindFirst "title = 'Book C'"
    Debug.Print rs!title & " " & rs.Fields!price & " " & rs.Fields("no") & " " & rs(1).Name
    bm = rs.Bookmark
    rs.MoveFirst
    rs.Bookmark = bm: Say "bookmark " & rs("title").Value
    rs.Edit: rs("notes") = "": rs.AppendIt: Say "no such member"
    rs.CancelUpdate
    rs.Edit: rs("notes") = "ab"
    rs("notes").AppendChunk "cdef": Say "append"
    rs.Update: Say "update"
    Debug.Print rs("notes").FieldSize & " " & rs("notes").GetChunk(1, 3) & " " & rs("notes").Value
    rs.Edit: rs("qty") = Null: rs.Update: Say "null in required"
    rs.CancelUpdate: Err.Clear
    rs.Edit: rs("no") = 77: Say "set the counter": rs.CancelUpdate: Err.Clear
    rs.Delete: Say "delete": Debug.Print rs("title").Value: Say "read deleted"
    rs.MoveNext: Debug.Print rs("title").Value
    rs.MoveLast: rs.MoveNext: rs.Delete: Say "delete at eof"
    rs.Close

    Set rs = db.OpenRecordset("SELECT title, price * 2 AS twice FROM books ORDER BY no DESC", dbOpenSnapshot): Say "snapshot"
    Debug.Print rs.Fields.Count & " " & rs(1).Name & " " & rs(1).Value & " " & rs.Updatable
    rs.Edit: Say "edit a snapshot"
    rs.AddNew: Say "add to a snapshot"
    x = rs.GetRows(2): Say "getrows " & UBound(x, 1) & " " & UBound(x, 2) & " " & x(0, 0) & " " & x(0, 1)
    Debug.Print rs(0).Value
    rs.Close
    Set rs = db.OpenRecordset("SELECT * FROM books", dbOpenForwardOnly): Say "forward"
    rs.MoveNext: Say "next": rs.MovePrevious: Say "previous": rs.MoveFirst: Say "first": rs.MoveLast: Say "last"
    rs.Close

    Set td = db.TableDefs("books")
    td.Fields.Append td.CreateField("isbn", dbText, 13): Say "add a field " & td.Fields.Count
    td.Fields.Append td.CreateField("isbn", dbText, 13): Say "again"
    td.Fields.Delete "isbn": Say "delete it " & td.Fields.Count
    td.Fields.Delete "isbn": Say "again"
    td.Indexes.Delete "bytitle": Say "delete index " & td.Indexes.Count
    Debug.Print td.RecordCount & " " & td.Name
    db.TableDefs.Delete "books": Say "delete table"
    Set rs = db.OpenRecordset("books"): Say "open it"
    Debug.Print DBEngine.Errors.Count & " " & DBEngine.Errors(0).Number
    db.Execute "CREATE TABLE a (id COUNTER PRIMARY KEY, x TEXT(5) NOT NULL, y LONG)": Say "a"
    db.Execute "CREATE TABLE a (id LONG)": Say "a again"
    db.Execute "CREATE INDEX iy ON a (y)": Say "index"
    db.Execute "INSERT INTO a (x, y) VALUES ('one', 1)", dbFailOnError: Say "insert " & db.RecordsAffected
    db.Execute "INSERT INTO a (x, z) VALUES ('one', 1)", dbFailOnError: Say "insert z"
    db.Execute "INSERT INTO b (x) VALUES ('one')", dbFailOnError: Say "insert b"
    db.Execute "INSERT INTO a (id, x) VALUES (1, 'two')", dbFailOnError: Say "insert the same id"
    db.Execute "INSERT INTO a (y) VALUES (1)", dbFailOnError: Say "insert without x"
    db.Execute "UPDATE a SET y = 2 WHERE", dbFailOnError: Say "bad update"
    db.Execute "UPDATE a SET y = zz", dbFailOnError: Say "unknown name"
    db.Execute "DELETE FROM a", dbFailOnError: Say "delete " & db.RecordsAffected
    db.Execute "SELECT * FROM a": Say "execute select"
    db.Execute "DROP TABLE a": Say "drop"
    db.Execute "DROP TABLE a": Say "drop again"
    db.Execute "": Say "nothing"
    db.Close: Say "close"
    db.Close: Say "close again"
    Kill "t2.mdb"
End Sub
