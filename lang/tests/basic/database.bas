' DAO (A13 V6): a usual VB6 program's use of the database
' not: tos
' web: files in memory
Option Explicit
Private Type Person
    Name As String * 10
    Age As Integer
    Pay As Currency
End Type

Private mDb As DAO.Database

Private Function OpenIt(ByVal path As String) As Database
    If Len(Dir$(path)) > 0 Then Kill path
    Set OpenIt = DBEngine.Workspaces(0).CreateDatabase(path, dbLangGeneral)
End Function

Private Sub Fill(db As Database)
    Dim rs As Recordset, i As Integer, b() As Byte
    Set rs = db.OpenRecordset("people", dbOpenDynaset)
    With rs
        For i = 1 To 4
            .AddNew
            !Name = Choose(i, "Ann", "Bob", "Cid", "Dot")
            ![age] = 20 + i
            .Fields("pay") = 100.25 * i
            !born = DateSerial(1990 + i, i, i)
            If i = 2 Then
                ReDim b(0 To 299)
                b(0) = 7: b(299) = 9
                !photo = b
            End If
            If i Mod 2 = 0 Then !note = "note " & i
            .Update
            .Bookmark = .LastModified
            Debug.Print !id & ":" & !Name & " ";
        Next i
        Debug.Print .RecordCount
        .Close
    End With
End Sub

Private Function Total(rs As Recordset) As Currency
    Dim c As Currency
    If Not (rs.BOF And rs.EOF) Then rs.MoveFirst
    While Not rs.EOF
        c = c + rs!pay
        rs.MoveNext
    Wend
    Total = c
End Function

Private Sub Twice(ByRef n As Integer)
    n = n * 2
End Sub

Private Function Up(ByVal s As String) As String
    Up = UCase$(s)
End Function

Sub Main()
    Dim rs As Recordset, f As Field, fs As Fields, p(1 To 4) As Person, i As Integer, s As String, td As TableDef, qd As QueryDef
    Dim v As Variant, b() As Byte, d As Date, ws As Workspace, pr As Parameter, e As Object, age As Integer
    Set mDb = OpenIt("people.mdb")
    mDb.Execute "CREATE TABLE people (id COUNTER PRIMARY KEY, name TEXT(10) NOT NULL, age INTEGER, pay CURRENCY, born DATETIME, note MEMO, photo LONGBINARY)", dbFailOnError
    Fill mDb
    Set rs = mDb.OpenRecordset("SELECT * FROM people ORDER BY name DESC", dbOpenSnapshot)
    Debug.Print TypeName(mDb) & " " & TypeName(rs) & " " & TypeName(rs.Fields) & " " & TypeName(rs.Fields(0)) & " " & TypeName(rs!pay.Value) & " " & (TypeOf rs Is Recordset)
    i = 0
    Do While Not rs.EOF
        i = i + 1
        p(i).Name = rs!Name
        p(i).Age = rs!age
        p(i).Pay = rs("pay")
        s = s & Up(rs!Name) & Len(rs!Name) & " " & Left$(rs!Name, 1) & IIf(IsNull(rs!note), "-", rs!note) & "; "
        rs.MoveNext
    Loop
    Debug.Print s
    Debug.Print p(1).Name & p(4).Age & " " & p(2).Pay
    Debug.Print Total(rs) & " " & Format$(Total(rs), "0.00")
    rs.MoveFirst
    For Each f In rs.Fields
        Debug.Print f.Name & "=" & f.Type & "/" & f.Size & " ";
    Next f
    Debug.Print
    Set f = rs.Fields("name")
    Debug.Print f & " " & f.Value;
    rs.MoveNext
    Debug.Print " " & f & " " & f.Value
    Set fs = rs.Fields
    Debug.Print fs.Count & " " & fs(1) & " " & fs!age
    d = rs!born
    Debug.Print Format$(d, "yyyy-mm-dd") & " " & Year(rs!born) & " " & (rs!born > #1/1/1992#) & " " & DateDiff("d", rs!born, #12/31/1993#)
    age = rs!age
    Twice age
    Debug.Print age & " " & rs!age * 2 & " " & rs!age + 1 & " " & (rs!Name = "cid") & " " & (rs!Name Like "C*") & " " & Val(rs!age)
    Select Case rs!Name
    Case "Cid": Debug.Print "it is Cid"
    Case Else: Debug.Print "who?"
    End Select
    rs.FindFirst "name = 'Bob'"
    b = rs!photo
    Debug.Print LBound(b) & " " & UBound(b) & " " & b(0) & " " & b(299) & " " & rs!photo.FieldSize
    rs.FindFirst "name = '" & Replace("O'Dee", "'", "''") & "'"
    Debug.Print rs.NoMatch
    rs.MoveFirst
    v = rs.GetRows(10)
    Debug.Print UBound(v, 1) & " " & UBound(v, 2) & " " & v(1, 0) & " " & v(1, 3) & " " & rs.EOF
    rs.Close

    Set rs = mDb.OpenRecordset("people")
    rs.Index = "PrimaryKey"
    For i = 1 To 5 Step 2
        rs.Seek "=", i
        If rs.NoMatch Then Debug.Print "no " & i Else Debug.Print "yes " & i & " " & rs!Name
    Next i
    rs.Close

    Set ws = DBEngine.Workspaces(0)
    ws.BeginTrans
    mDb.Execute "UPDATE people SET pay = pay * 1.1 WHERE age > 22", dbFailOnError
    Debug.Print mDb.RecordsAffected;
    ws.Rollback
    Debug.Print mDb.OpenRecordset("SELECT Sum(pay) FROM people")(0)
    ws.BeginTrans
    mDb.Execute "DELETE FROM people WHERE name = 'Dot'"
    ws.CommitTrans
    Debug.Print mDb.OpenRecordset("SELECT Count(*) AS n FROM people")!n

    Set qd = mDb.CreateQueryDef("", "PARAMETERS [from] DATETIME, who TEXT; SELECT name FROM people WHERE born >= [from] AND name <> who ORDER BY id")
    qd.Parameters("from") = #1/1/1992#
    qd!who = "Zoe"
    For Each pr In qd.Parameters
        Debug.Print pr.Name & "=" & pr.Value & " ";
    Next
    Set rs = qd.OpenRecordset(dbOpenSnapshot)
    Do Until rs.EOF
        Debug.Print rs!Name & " ";
        rs.MoveNext
    Loop
    Debug.Print
    For Each td In mDb.TableDefs
        If (td.Attributes And dbSystemObject) = 0 Then Debug.Print td.Name & " " & td.RecordCount & " " & td.Fields("name").Required
    Next

    On Error GoTo Bad
    mDb.Execute "INSERT INTO people (name) VALUES (NULL)", dbFailOnError
    Debug.Print "not here"
    Set rs = mDb.OpenRecordset("nothing")
    Debug.Print "nor here"
    Set rs = Nothing
    Debug.Print rs.EOF
    mDb.Close
    Set mDb = Nothing
    Kill "people.mdb"
    Debug.Print "done"
    Exit Sub
Bad:
    Debug.Print Err.Number & " " & Err.Source & ": " & Err.Description
    If Err.Number <> 91 Then
        For Each e In DBEngine.Errors
            Debug.Print "  " & e.Number & " " & e.Source
        Next e
    End If
    Resume Next
End Sub
