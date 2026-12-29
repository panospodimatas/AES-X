' DAO (A13 V6): Jet's SQL: dates, Yes, Like, the operators and functions, joins and sums, SELECT INTO
' (compared with Windows' own DAO)
' not: tos
' web: files in memory
Option Explicit
Dim db As Database, rs As Recordset, r2 As Recordset, f As Field
Sub Say(s)
    If Err.Number <> 0 Then Debug.Print s & " ERR " & Err.Number Else Debug.Print s
    Err.Clear
End Sub
Function Show(v)
    If IsNull(v) Then Show = "Null" Else Show = VarType(v) & ":" & v
End Function
Sub Q(s)
    Dim i, t
    Set rs = db.OpenRecordset(s)
    If Err.Number <> 0 Then
        Say s
        Exit Sub
    End If
    t = ""
    Do Until rs.EOF
        For i = 0 To rs.Fields.Count - 1
            t = t & Show(rs(i).Value) & " "
        Next
        t = t & "| "
        rs.MoveNext
    Loop
    Debug.Print s & " -> " & t
    rs.Close
    Say "  ok"
End Sub
Sub Main()
    Dim i, e
    On Error Resume Next
    Kill "t3.mdb": Err.Clear
    Set db = CreateDatabase("t3.mdb", dbLangGeneral): Say "db"
    db.Execute "CREATE TABLE c (id COUNTER PRIMARY KEY, name TEXT(20), city TEXT(20), born DATETIME, pay CURRENCY, vip YESNO, w DOUBLE)": Say "c"
    db.Execute "CREATE TABLE o (id COUNTER PRIMARY KEY, cust LONG REFERENCES c (id), n SHORT, what TEXT(20))": Say "o"
    db.Execute "INSERT INTO c (name, city, born, pay, vip, w) VALUES ('Ann', 'Rome', #3/15/1990#, 10.5, True, 1.5)": Say "1"
    db.Execute "INSERT INTO c (name, city, born, pay, vip, w) VALUES ('Bob', 'Oslo', #12/1/1985 10:30:00#, 20, False, 2.5)": Say "2"
    db.Execute "INSERT INTO c (name, city, born, pay, vip, w) VALUES (""Cy O'Dee"", NULL, NULL, NULL, Yes, NULL)": Say "3"
    db.Execute "INSERT INTO o (cust, n, what) VALUES (1, 5, 'tea')"
    db.Execute "INSERT INTO o (cust, n, what) VALUES (1, 2, 'cup')"
    db.Execute "INSERT INTO o (cust, n, what) VALUES (2, 1, 'tea')": Say "orders"
    db.Execute "INSERT INTO o (cust, n, what) VALUES (9, 1, 'tea')", dbFailOnError: Say "no such customer"
    db.Execute "DELETE FROM c WHERE id = 1", dbFailOnError: Say "customer with orders"
    Q "SELECT name FROM c WHERE born > #1/1/1988#"
    Q "SELECT name FROM c WHERE born = #3/15/1990#"
    Q "SELECT name FROM c WHERE vip = True ORDER BY name DESC"
    Q "SELECT name FROM c WHERE vip"
    Q "SELECT name FROM c WHERE NOT vip"
    Q "SELECT name FROM c WHERE city IS NULL"
    Q "SELECT name FROM c WHERE name LIKE '*n*'"
    Q "SELECT name FROM c WHERE name LIKE '?o?'"
    Q "SELECT name FROM c WHERE name LIKE '[A-B]*'"
    Q "SELECT name FROM c WHERE name = 'ANN'"
    Q "SELECT name FROM c WHERE name IN ('ann', 'BOB') ORDER BY name"
    Q "SELECT name FROM c WHERE pay BETWEEN 10 AND 15"
    Q "SELECT name & '/' & city FROM c ORDER BY id"
    Q "SELECT name + '/' + city FROM c ORDER BY id"
    Q "SELECT IIf(vip, 'yes', 'no') AS v FROM c ORDER BY id"
    Q "SELECT Count(*) FROM c"
    Q "SELECT Count(city) FROM c"
    Q "SELECT Sum(pay) FROM c"
    Q "SELECT Avg(w) FROM c"
    Q "SELECT Max(born) FROM c"
    Q "SELECT Min(name) FROM c"
    Q "SELECT Sum(n) FROM o"
    Q "SELECT Sum(n) FROM o WHERE id > 99"
    Q "SELECT cust, Sum(n) AS s FROM o GROUP BY cust ORDER BY cust"
    Q "SELECT cust, Sum(n) AS s FROM o GROUP BY cust HAVING Sum(n) > 2"
    Q "SELECT c.name, o.what FROM c INNER JOIN o ON c.id = o.cust ORDER BY o.id"
    Q "SELECT c.name, o.what FROM c LEFT JOIN o ON c.id = o.cust ORDER BY c.id, o.id"
    Q "SELECT DISTINCT what FROM o ORDER BY what"
    Q "SELECT TOP 1 name FROM c ORDER BY name DESC"
    Q "SELECT name FROM c WHERE id IN (SELECT cust FROM o WHERE what = 'cup')"
    Q "SELECT 7 \ 2, 7 Mod 4, 2 ^ 3, 7 / 2"
    Q "SELECT pay * 2, w * 2, id * 2 FROM c WHERE id = 1"
    Q "SELECT born + 1 FROM c WHERE id = 1"
    Q "SELECT Mid(name, 2), Mid(name, 1, 2), Right(name, 2), LCase(name) FROM c WHERE id = 2"
    Q "SELECT InStr(name, 'o'), Trim('  a  '), Abs(-3), Round(2.567, 1) FROM c WHERE id = 2"
    Q "SELECT Format(born, 'yyyy-mm-dd') FROM c WHERE id = 1"
    Q "SELECT DateAdd('d', 1, born), DateDiff('d', born, #3/20/1990#) FROM c WHERE id = 1"
    Q "SELECT First(name), Last(name) FROM c"
    Q "SELECT [name], [c].[city] FROM [c] WHERE [c].[id] = 1"
    Q "SELECT name AS [full name] FROM c WHERE id = 1"
    Q "SELECT id FROM c UNION SELECT n FROM o"
    Q "SELECT name FROM c, o WHERE c.id = o.cust AND o.n = 1"
    Q "SELECT vip, born, pay, w FROM c ORDER BY id"
    db.Execute "UPDATE c SET pay = pay * 2, city = 'Kyiv' WHERE id = 1": Say "update " & db.RecordsAffected
    db.Execute "UPDATE c SET vip = No WHERE id = 1": Say "update " & db.RecordsAffected
    db.Execute "SELECT id, name INTO copy FROM c": Say "into " & db.RecordsAffected
    Q "SELECT * FROM copy ORDER BY id"
    db.Execute "INSERT INTO copy SELECT id + 10, name FROM c": Say "insert select " & db.RecordsAffected
    db.Execute "DELETE * FROM copy WHERE id > 10": Say "delete * " & db.RecordsAffected
    db.Execute "ALTER TABLE copy ADD COLUMN extra TEXT(5)": Say "alter add"
    db.Execute "ALTER TABLE copy DROP COLUMN extra": Say "alter drop"
    Set rs = db.OpenRecordset("SELECT c.name, o.what, o.n FROM c INNER JOIN o ON c.id = o.cust ORDER BY o.id", dbOpenDynaset)
    Debug.Print rs.Updatable & " " & rs(0).SourceTable & " " & rs(1).SourceField & " " & rs(2).Type
    Set r2 = rs.Clone: Say "clone"
    r2.MoveLast: Debug.Print rs("what").Value & " " & r2("what").Value
    r2.Close: rs.Close
    Set rs = db.OpenRecordset("c", dbOpenDynaset)
    rs.Sort = "name DESC": Set r2 = rs.OpenRecordset: Debug.Print r2("name").Value: r2.Close: Say "sort"
    rs.Filter = "vip = True": Set r2 = rs.OpenRecordset: r2.MoveLast: Debug.Print r2.RecordCount & " " & r2("name").Value: r2.Close: Say "filter"
    rs.AbsolutePosition = 1: Say "position " & rs("name").Value & " " & rs.PercentPosition
    db.Execute "INSERT INTO c (name) VALUES ('Dan')"
    rs.Requery: rs.MoveLast: Say "requery " & rs.RecordCount
    rs.Close
    BeginTrans
    Set rs = db.OpenRecordset("c")
    rs.AddNew: rs("name") = "Eve": rs.Update
    Rollback
    rs.Requery: Say "requery a table"
    Debug.Print rs.RecordCount
    rs.Close
    Debug.Print db.TableDefs("o").Fields("cust").Type & " " & db.Updatable & " " & db.Connect & "."
    db.Close
    Set db = OpenDatabase("t3.mdb", False, True): Say "open to read"
    db.Execute "DELETE FROM o", dbFailOnError: Say "write": Debug.Print db.Updatable
    db.Close
    Debug.Print DBEngine.Errors.Count
    Kill "t3.mdb"
End Sub
