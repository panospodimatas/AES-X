Attribute VB_Name = "ShelfData"
Option Explicit

' The database of the bound controls' tests: three books, the second with a picture of 4 x 2 dots
Public Sub MakeShelf(ByVal file As String)
    Dim db As Database, td As TableDef, f As Field, rs As Recordset, i As Integer
    Dim b() As Byte
    If Dir$(file) <> "" Then Kill file
    Set db = CreateDatabase(file, dbLangGeneral)
    Set td = db.CreateTableDef("books")
    Set f = td.CreateField("no", dbLong)
    f.Attributes = dbAutoIncrField
    td.Fields.Append f
    td.Fields.Append td.CreateField("title", dbText, 40)
    td.Fields.Append td.CreateField("pages", dbInteger)
    td.Fields.Append td.CreateField("been", dbBoolean)
    td.Fields.Append td.CreateField("kind", dbText, 20)
    td.Fields.Append td.CreateField("place", dbText, 20)
    td.Fields.Append td.CreateField("got", dbDate)
    td.Fields.Append td.CreateField("cover", dbLongBinary)
    db.TableDefs.Append td
    Set rs = db.OpenRecordset("books")
    For i = 1 To 3
        rs.AddNew
        rs!title = Choose(i, "Emma", "Odes", "Annals")
        If i <> 2 Then rs!pages = i * 100
        rs!been = (i = 2)
        rs!kind = Choose(i, "novel", "poems", "history")
        If i < 3 Then rs!place = Choose(i, "left", "right")
        rs!got = DateSerial(2020 + i, i, 10 + i)
        If i = 2 Then
            Dot b
            rs!cover = b
        End If
        rs.Update
    Next
    rs.Close
    db.Close
End Sub

' A BMP of 4 x 2 dots, 24 bits each
Private Sub Dot(b() As Byte)
    Dim i As Integer
    ReDim b(77)
    b(0) = 66: b(1) = 77: b(2) = 78: b(10) = 54: b(14) = 40: b(18) = 4: b(22) = 2: b(26) = 1: b(28) = 24: b(34) = 24
    For i = 54 To 77
        b(i) = 128
    Next
End Sub
