' DAO (A13 V6): a Recordset's rows: AddNew, Edit, Update, the moves, types and errors, transactions, QueryDef's parameters
' (compared with Windows' own DAO)
' not: tos
' web: files in memory
Option Explicit
Dim db As Database, rs As Recordset

Sub Say(ByVal t As String)
    If Err.Number <> 0 Then
        Debug.Print t & " ERR " & Err.Number
        Err.Clear
    Else
        Debug.Print t
    End If
End Sub

Function Show(v As Variant) As String
    If IsNull(v) Then
        Show = "Null"
    Else
        Show = VarType(v) & ":" & v
    End If
End Function

Sub State(ByVal t As String)
    Say t & " bof=" & rs.BOF & " eof=" & rs.EOF & " n=" & rs.RecordCount & " at=" & rs.AbsolutePosition & " mode=" & rs.EditMode
End Sub

Sub Main()
    Dim i As Long, x As Variant, f As Object, b As Variant, c As Object, g As Variant, q As Object
    On Error Resume Next
    Kill "t.mdb": Err.Clear
    Set db = CreateDatabase("t.mdb", dbLangGeneral)
    db.Execute "CREATE TABLE p (id COUNTER PRIMARY KEY, name TEXT(10) NOT NULL, age LONG, born DATETIME, paid BIT, sum1 CURRENCY, b BYTE, s SHORT, d DOUBLE, m MEMO)"
    Say "created"
    Set rs = db.OpenRecordset("p", dbOpenDynaset)
    Debug.Print rs.Type & " " & rs.Updatable & " " & rs.Name & " " & rs.Fields.Count
    For Each f In rs.Fields
        Debug.Print f.Name & " type " & f.Type & " size " & f.Size & " required " & f.Required & " counter " & (f.Attributes And 16) & " pos " & f.OrdinalPosition
    Next
    State "empty"
    rs.MoveFirst: Say "movefirst empty"
    rs.MoveNext: Say "movenext empty"
    rs.MovePrevious: Say "moveprevious empty"
    x = rs("name").Value: Say "read empty"
    rs("name") = "x": Say "assign without edit empty"
    rs.AddNew: Say "addnew"
    Debug.Print Show(rs("id").Value) & " " & Show(rs("name").Value) & " " & Show(rs("paid").Value) & " " & Show(rs("age").Value) & " " & rs.EditMode
    rs("name") = "Ann": rs("age") = 30: rs("born") = #1/2/1990 3:04:05 PM#: rs("paid") = True: rs("sum1") = 12.5: rs("b") = 200: rs("s") = -5: rs("d") = 1.25: rs("m") = "A memo"
    rs.Update: Say "update"
    x = rs("name").Value: Say "read after first add"
    rs.Bookmark = rs.LastModified: Say "to lastmodified " & rs("name").Value
    For Each f In rs.Fields
        Debug.Print f.Name & "=" & Show(f.Value)
    Next
    For i = 1 To 5
        rs.AddNew: rs("name") = "N" & i: rs("age") = 40 + i: rs("sum1") = i / 4: rs.Update
    Next
    Say "added, at " & rs("name").Value & " of " & rs.RecordCount
    rs.AddNew: rs("age") = 1: rs.Update: Say "no name": Debug.Print rs.EditMode
    rs.CancelUpdate: Say "cancel": Debug.Print rs.EditMode
    rs.CancelUpdate: Say "cancel again"
    rs.AddNew: rs("name") = "12345678901": Say "too long"
    rs("age") = "abc": Say "text to number"
    rs("age") = "17": Say "digits to number " & Show(rs("age").Value)
    rs("age") = 2.5: Say "2.5 to long " & Show(rs("age").Value)
    rs("age") = 3.5: Say "3.5 to long " & Show(rs("age").Value)
    rs("b") = 256: Say "256 to byte"
    rs("s") = 40000: Say "40000 to integer"
    rs("age") = 5000000000#: Say "5e9 to long"
    rs("paid") = 7: Say "7 to boolean " & Show(rs("paid").Value)
    rs("born") = "2020-02-03": Say "text to date " & Show(rs("born").Value)
    rs("born") = "nothing": Say "bad text to date"
    rs("sum1") = "1.23456": Say "text to currency " & Show(rs("sum1").Value)
    rs("sum1") = Null: Say "null " & Show(rs("sum1").Value)
    rs("zzz") = 1: Say "no field"
    rs.CancelUpdate
    rs.Update: Say "update alone"
    rs("age") = 5: Say "assign without edit"
    rs.Edit: rs("age") = 99: rs.MoveNext: State "move with edit": Debug.Print rs("name").Value
    rs.MovePrevious: Debug.Print rs("age").Value
    rs.Edit: rs("age") = 98: rs.Update: Say "edited " & rs("age").Value
    rs.Close
    x = rs.EOF: Say "closed"

    Set rs = db.OpenRecordset("SELECT name, age FROM p ORDER BY age", dbOpenDynaset)
    rs.MoveLast: rs.MoveFirst
    State "select"
    Debug.Print rs.Name & " " & rs.PercentPosition
    rs.MoveLast: State "last": Debug.Print rs.PercentPosition
    rs.MoveNext: State "to eof"
    rs.MoveNext: Say "beyond eof"
    rs.MovePrevious: Say "back " & rs("name").Value
    rs.MoveFirst: rs.MovePrevious: State "before first"
    rs.MovePrevious: Say "beyond bof"
    x = rs("name").Value: Say "read at bof"
    rs.MoveNext: Say rs("name").Value
    rs.Move 2: Say rs("name").Value
    rs.Move -9: State "move -9"
    rs.Move 99: State "move 99"
    rs.MoveFirst: rs.Move 1
    rs.Delete: Say "delete"
    x = rs("name").Value: Say "read deleted"
    rs.MoveNext: State "after delete": Debug.Print rs("name").Value
    rs.Delete: rs.MovePrevious: Say "previous of deleted " & rs("name").Value
    rs.FindFirst "age > 43": Say "find " & rs.NoMatch & " " & rs("name").Value
    rs.FindNext "age > 43": Say "next " & rs.NoMatch & " " & rs("name").Value
    rs.FindNext "age > 43": Say "next " & rs.NoMatch & " " & rs("name").Value
    rs.FindNext "age > 43": Say "next " & rs.NoMatch
    rs.FindPrevious "age > 1": Say "previous " & rs.NoMatch
    rs.FindFirst "name = 'n5'": Say "case " & rs.NoMatch & " " & rs("name").Value
    rs.FindFirst "name Like 'n*'": Say "like " & rs.NoMatch & " " & rs("name").Value
    rs.FindFirst "[name] = ""N4"" Or age = 1000": Say "quotes " & rs.NoMatch & " " & rs("name").Value
    rs.FindFirst "zz = 1": Say "find no field"
    rs.FindFirst "age = = 1": Say "find syntax"
    rs.FindLast "age < 1000": Say "findlast " & rs("name").Value
    b = rs.Bookmark
    rs.MoveFirst
    rs.Bookmark = b: Say "bookmark " & rs("name").Value
    rs.AbsolutePosition = 1: Say "absolute " & rs("name").Value
    rs.AbsolutePosition = 1000: Say "absolute 1000"
    Set c = rs.Clone: c.MoveFirst: Say "clone " & c("name").Value & " " & c.RecordCount
    c.Bookmark = rs.Bookmark: Say "clone's bookmark " & c("name").Value
    rs.MoveFirst
    g = rs.GetRows(2): Say "getrows " & UBound(g, 1) & " " & UBound(g, 2) & " " & g(0, 0) & " " & g(0, 1) & " " & g(1, 1)
    State "after getrows"
    g = rs.GetRows(100): Say "getrows " & UBound(g, 2): State "after"
    rs.Close

    Set rs = db.OpenRecordset("p", dbOpenDynaset)
    rs.Filter = "age > 40"
    rs.Sort = "age DESC"
    Set c = rs.OpenRecordset
    Do Until c.EOF
        Debug.Print c("name").Value & " " & c("age").Value
        c.MoveNext
    Loop
    c.Close: rs.Close

    Set rs = db.OpenRecordset("SELECT count(*) AS n, sum(age) AS total, max(name) AS last FROM p", dbOpenSnapshot)
    State "aggregate"
    Debug.Print rs("n").Value & " " & rs("total").Value & " " & rs("last").Value & " " & rs.Updatable & " " & rs.Type
    rs.Edit: Say "edit snapshot"
    rs.AddNew: Say "addnew snapshot"
    rs.Close
    Set rs = db.OpenRecordset("SELECT DISTINCT age FROM p", dbOpenDynaset)
    rs.Edit: Say "edit distinct"
    rs.Close
    Set rs = db.OpenRecordset("p", dbOpenForwardOnly)
    Debug.Print rs.Type
    rs.MoveNext: Say "forward"
    rs.MovePrevious: Say "forward's previous"
    rs.MoveFirst: Say "forward's first"
    rs.Close

    db.Execute "INSERT INTO p (id, name) VALUES (1, 'dup')": Say "duplicate " & db.RecordsAffected
    db.Execute "INSERT INTO p (id, name) VALUES (1, 'dup')", dbFailOnError: Say "duplicate"
    db.Execute "INSERT INTO p (name) VALUES ('Zed')", dbFailOnError: Say "insert " & db.RecordsAffected
    db.Execute "UPDATE p SET age = age + 1 WHERE age > 40": Say "update " & db.RecordsAffected
    db.Execute "UPDATE p SET born = #12/31/2025# WHERE name = 'zed'": Say "date " & db.RecordsAffected
    db.Execute "DELETE FROM p WHERE name = 'nobody'": Say "delete " & db.RecordsAffected
    db.Execute "DELETE * FROM p WHERE name = 'zed' AND born > #12/30/2025 11:00:00 PM#": Say "delete * " & db.RecordsAffected
    db.Execute "SELECT * FROM p": Say "execute select"
    db.Execute "SELEC": Say "nonsense"
    db.Execute "INSERT INTO nowhere (a) VALUES (1)": Say "no table"
    db.Execute "INSERT INTO p (zz) VALUES (1)": Say "no column"
    db.Execute "UPDATE p SET zz = 1": Say "no column"
    Set rs = db.OpenRecordset("nowhere"): Say "open nowhere"
    Set rs = db.OpenRecordset("SELECT * FROM nowhere"): Say "select nowhere"
    Set rs = db.OpenRecordset("SELECT zz FROM p"): Say "select no column"
    Set rs = db.OpenRecordset("SELECT FROM WHERE"): Say "select nonsense"

    Set rs = db.OpenRecordset("SELECT TOP 2 name & '!' AS n, Left(name, 1) AS l, UCase(name) AS u, Len(name) AS k, Year(born) AS y, age FROM p ORDER BY id")
    Do Until rs.EOF
        Debug.Print rs("n").Value & " " & rs("l").Value & " " & rs("u").Value & " " & rs("k").Value & " " & Show(rs("y").Value) & " " & rs("age").Value
        rs.MoveNext
    Loop
    rs.Close

    BeginTrans
    db.Execute "DELETE FROM p"
    DBEngine.Rollback: Say "rollback"
    BeginTrans
    db.Execute "UPDATE p SET age = 7 WHERE id = 1"
    DBEngine.CommitTrans: Say "commit"
    DBEngine.CommitTrans: Say "commit alone"
    DBEngine.Rollback: Say "rollback alone"
    Set rs = db.OpenRecordset("SELECT count(*), max(age), min(age) FROM p")
    Debug.Print rs(0).Value & " " & rs(1).Value & " " & rs(2).Value
    rs.Close

    Set q = db.CreateQueryDef("", "PARAMETERS a Long, n Text; SELECT name FROM p WHERE age = [a] OR name = n ORDER BY name")
    Debug.Print q.Parameters.Count & " " & q.Parameters(0).Name & " " & q.Parameters(1).Name
    Set rs = q.OpenRecordset(): Say "no values"
    q.Parameters("a") = 7: q.Parameters("n").Value = "N5"
    Set rs = q.OpenRecordset(): Say "query"
    Do Until rs.EOF
        Debug.Print rs("name").Value
        rs.MoveNext
    Loop
    rs.Close
    Set q = db.CreateQueryDef("", "UPDATE p SET age = [new age] WHERE name = [who]")
    Debug.Print q.Parameters.Count
    q.Parameters("new age") = 70: q.Parameters("who") = "N5"
    q.Execute: Say "query " & q.RecordsAffected
    Set q = db.CreateQueryDef("old", "SELECT * FROM p WHERE age >= 45"): Say "stored"
    Set rs = db.OpenRecordset("old"): rs.MoveLast: Say "from it " & rs.RecordCount
    rs.Close
    Debug.Print db.QueryDefs.Count & " " & db.QueryDefs(0).Name
    db.QueryDefs.Delete "old": Say "deleted " & db.QueryDefs.Count
    db.QueryDefs.Delete "old": Say "again"
    db.Close
    x = db.Name: Say "closed database"
    Set db = CreateDatabase("t.mdb", dbLangGeneral): Say "create again"
    Set db = OpenDatabase("none.mdb"): Say "open nothing"
    Kill "t.mdb"
End Sub
