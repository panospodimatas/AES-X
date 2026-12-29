' FileSystemObject and TextStream (A13 V6): what Windows' own gives, line for line (VBScript runs all but the parts
' between vbs-skip and vbs-end). Works in a folder of its own, in the current one
Option Explicit

Dim fs As Object

Sub E(what As String)
    Debug.Print what & ": " & Err.Number
    Err.Clear
End Sub

Function Shown(ByVal s As String) As String
    Shown = Replace(Replace(Replace(s, vbCr, "\r"), vbLf, "\n"), vbTab, "\t")
End Function

Sub Make(name As String, text As String)
    Dim t As Object
    Set t = fs.CreateTextFile(name, True)
    t.Write text
    t.Close
End Sub

Function Whole(name As String) As String
    Dim t As Object
    Set t = fs.OpenTextFile(name)
    Whole = ""
    If Not t.AtEndOfStream Then Whole = Shown(t.ReadAll)
    t.Close
End Function

Sub Names(title As String, list As Object)
    Dim f As Object, s As String
    For Each f In list
        s = s & " " & f.Name
    Next
    Debug.Print title & " " & list.Count & ":" & s
End Sub

Sub PathNames()
    Dim p As Variant
    For Each p In Array("a.txt", "dir/a.b.txt", "dir\sub\noext", "dir\", "a\b\\", ".cfg", "x.", "", "a/b.c/d", "..", "dir\..")
        Debug.Print p & ": [" & fs.GetFileName(p) & "] [" & fs.GetBaseName(p) & "] [" & fs.GetExtensionName(p) & "] [" & fs.GetParentFolderName(p) & "] [" & fs.GetDriveName(p) & "]"
    Next
    Debug.Print fs.BuildPath("a/", "b") & " " & fs.BuildPath("a/", "/b") & " " & fs.BuildPath("a/b", "/c") & " " & fs.BuildPath("", "b") & " " & fs.BuildPath("a", "")
    Debug.Print Len(fs.GetTempName) & " " & Left(fs.GetTempName, 3) & " " & Right(fs.GetTempName, 4) & " " & (fs.GetTempName <> fs.GetTempName)
    Debug.Print fs.GetFileName(fs.GetAbsolutePathName("x/../work.dir/.")) & " " & (fs.GetAbsolutePathName("") = fs.GetAbsolutePathName("."))
End Sub

Sub Reading()
    Dim t As Object, s As String
    Make "r.txt", "one" & vbCrLf & "two" & vbLf & vbLf & "vier" & vbCrLf & "end"
    Set t = fs.OpenTextFile("r.txt", 1)
    Debug.Print TypeName(t) & t.Line & t.Column & t.AtEndOfLine & t.AtEndOfStream
    s = t.Read(2)
    Debug.Print s & t.Line & t.Column & t.AtEndOfLine
    s = t.Read(1)
    Debug.Print s & t.Line & t.Column & t.AtEndOfLine
    s = Shown(t.Read(2))
    Debug.Print s & t.Line & t.Column
    s = t.ReadLine
    Debug.Print s & t.Line & t.Column & t.AtEndOfLine
    s = t.ReadLine
    Debug.Print "[" & s & "]" & t.Line
    t.Skip 2
    s = t.ReadLine
    Debug.Print s & t.Line
    s = t.Read(2)
    Debug.Print s & t.Column
    s = t.ReadAll
    Debug.Print s & t.Column & t.AtEndOfStream & t.AtEndOfLine
    t.Close
    Set t = fs.OpenTextFile("r.txt")
    t.SkipLine
    t.SkipLine
    Debug.Print t.Line & t.Column
    t.Skip 1000
    Debug.Print t.AtEndOfStream
    On Error Resume Next
    t.Read 1
    E "Read at the end"
    t.ReadLine
    E "ReadLine at the end"
    t.ReadAll
    E "ReadAll at the end"
    t.Skip 1
    E "Skip at the end"
    t.SkipLine
    E "SkipLine at the end"
    t.Read 0
    E "Read 0"
    t.Read -1
    E "Read -1"
    t.Write "x"
    E "Write"
    t.Close
    t.Close
    E "Close twice"
    t.Read 1
    E "closed"
    Make "empty.txt", ""
    Set t = fs.OpenTextFile("empty.txt")
    Debug.Print t.AtEndOfStream & t.AtEndOfLine & t.Line & t.Column
    t.ReadAll
    E "ReadAll of an empty file"
    t.Close
End Sub

Sub Writing()
    Dim t As Object, s As String
    Set t = fs.CreateTextFile("w.txt")
    t.Write "a"
    t.WriteLine "bc"
    Debug.Print t.Line & t.Column
    t.WriteBlankLines 2
    t.WriteLine
    t.Write 12
    t.Write "x" & vbLf & "yz"
    Debug.Print t.Line & t.Column
    On Error Resume Next
    t.Write Null
    E "Write Null"
    t.WriteBlankLines -1
    E "WriteBlankLines -1"
    t.ReadLine
    E "ReadLine of a writing one"
    Debug.Print t.AtEndOfStream
    E "AtEndOfStream"
    On Error GoTo 0
    t.Close
    Debug.Print Whole("w.txt") & " " & fs.GetFile("w.txt").Size
    Set t = fs.OpenTextFile("w.txt", 8)
    Debug.Print t.Line & t.Column
    t.Write "!"
    t.Close
    Set t = fs.OpenTextFile("new.txt", 8, True)
    t.Write "new"
    t.Close
    Debug.Print Whole("w.txt") & " " & Whole("new.txt")
    Set t = fs.OpenTextFile("w.txt", 2)
    t.Write "short"
    t.Close
    Debug.Print Whole("w.txt")
    ' UTF-16
    Set t = fs.CreateTextFile("u.txt", True, True)
    t.WriteLine "Ωμέγα ☺"
    t.Close
    Debug.Print fs.GetFile("u.txt").Size
    Set t = fs.OpenTextFile("u.txt", 8, False, -1)
    ' vbs-skip
    Debug.Print t.Line & t.Column
    ' vbs-end
    t.Write "é"
    t.Close
    Set t = fs.OpenTextFile("u.txt", 1, False, -1)
    s = t.ReadLine
    s = s & "|" & t.ReadAll
    Debug.Print s & "|" & t.Column
    t.Close
    Set t = fs.OpenTextFile("u.txt", 1, False, -2)
    Debug.Print Len(t.ReadAll) & " " & fs.GetFile("u.txt").Size
    t.Close
End Sub

Sub FilesAndFolders()
    Dim f As Object, d As Object, x As Object
    Set d = fs.CreateFolder("d")
    Debug.Print TypeName(d) & " " & d.Name & " " & fs.FolderExists("d") & fs.FileExists("d") & " " & (d.ParentFolder.Path = fs.GetAbsolutePathName(".")) & " " & d.IsRootFolder
    fs.CreateFolder "d/sub"
    Set x = d.SubFolders.Add("sub2")
    Debug.Print x.Name & " " & (x.Path = fs.GetAbsolutePathName("d/sub2")) & " " & TypeName(d.SubFolders) & TypeName(d.Files)
    Make "d/b.txt", "12345"
    Make "d/a.txt", "123"
    Make "d/c.dat", "1"
    Make "d/sub/deep.txt", "1234567890"
    Names "files", d.Files
    Names "folders", d.SubFolders
    Debug.Print d.Size & " " & d.Files("a.txt").Size & " " & d.SubFolders("sub").Files.Item("deep.txt").Name
    Set f = fs.GetFile("d/a.txt")
    Debug.Print TypeName(f) & " " & f.Name & " " & f.ParentFolder.Name & " " & (f.Path = fs.GetAbsolutePathName("d/a.txt")) & " " & (Abs(Now - f.DateLastModified) < 1)
    ' copies
    f.Copy "d/copy.txt"
    fs.CopyFile "d/*.txt", "d/sub2"
    fs.CopyFile "d/c.dat", "d/sub2/"
    Names "sub2", x.Files
    fs.CopyFolder "d/sub2", "d/sub3"
    fs.CopyFolder "d/sub", "d/sub3/"
    Debug.Print fs.FileExists("d/sub3/a.txt") & fs.FileExists("d/sub3/sub/deep.txt")
    ' moves
    fs.MoveFile "d/copy.txt", "d/moved.txt"
    fs.MoveFile "d/sub2/*.txt", "d/sub/"
    Names "sub", fs.GetFolder("d/sub").Files
    Names "sub2", x.Files
    f.Name = "renamed.txt"
    Debug.Print f.Name & " " & fs.FileExists("d/a.txt") & fs.FileExists("d/renamed.txt")
    f.Move "d/sub/"
    Debug.Print f.ParentFolder.Name & " " & fs.FileExists("d/sub/renamed.txt")
    x.Name = "two"
    x.Move "d/sub3/"
    Debug.Print x.Name & " " & x.ParentFolder.Name & " " & fs.FolderExists("d/sub3/two")
    ' attributes
    f.Attributes = 1
    Debug.Print (f.Attributes And 1) & " " & (d.Attributes And 16)
    On Error Resume Next
    f.Delete
    E "Delete of a read-only file"
    fs.DeleteFile "d/sub/renamed.txt"
    E "DeleteFile"
    fs.DeleteFile "d/sub/renamed.txt", True
    E "DeleteFile, by force"
    x.Delete
    Debug.Print x.Size
    E "a folder that is gone"
    fs.DeleteFile "d/*.txt"
    Names "left", d.Files
    fs.DeleteFolder "d/sub*"
    Names "left", d.SubFolders
    E "none"
    d.Delete
    Debug.Print fs.FolderExists("d")
End Sub

Sub Errors()
    Dim t As Object, n As Variant
    On Error Resume Next
    Make "f.txt", "f"
    fs.CreateFolder "g"
    Set t = fs.OpenTextFile("none.txt")
    E "OpenTextFile"
    Set t = fs.OpenTextFile("none/none.txt")
    E "in no folder"
    Set t = fs.OpenTextFile("none/none.txt", 2, True)
    E "making it in no folder"
    Set t = fs.OpenTextFile("f.txt", 3)
    E "mode 3"
    Set t = fs.OpenTextFile("g")
    E "a folder"
    Set t = fs.OpenTextFile("a?b")
    E "a?b"
    Set t = fs.CreateTextFile("f.txt", False)
    E "CreateTextFile"
    Set t = fs.CreateTextFile("")
    E "CreateTextFile of nothing"
    Set t = fs.GetFile("none.txt")
    E "GetFile"
    Set t = fs.GetFile("g")
    E "GetFile of a folder"
    Set t = fs.GetFolder("none")
    E "GetFolder"
    Set t = fs.GetFolder("f.txt")
    E "GetFolder of a file"
    fs.CreateFolder "g"
    E "CreateFolder"
    fs.CreateFolder "none/g"
    E "CreateFolder in no folder"
    fs.DeleteFile "none.txt"
    E "DeleteFile"
    fs.DeleteFile "none*"
    E "DeleteFile none*"
    fs.DeleteFolder "none"
    E "DeleteFolder"
    fs.DeleteFolder "g/"
    E "DeleteFolder g/"
    fs.CopyFile "none.txt", "x.txt"
    E "CopyFile"
    fs.CopyFile "f.txt", "none/x.txt"
    E "CopyFile to no folder"
    fs.CopyFile "f.txt", "g"
    E "CopyFile onto a folder"
    Make "x.txt", "x"
    fs.CopyFile "f.txt", "x.txt", False
    E "CopyFile onto a file"
    fs.MoveFile "f.txt", "x.txt"
    E "MoveFile onto a file"
    fs.MoveFolder "g", "none/g"
    E "MoveFolder to no folder"
    fs.CopyFolder "g", "g/h"
    E "CopyFolder into itself"
    fs.MoveFolder "g", "g/h"
    E "MoveFolder into itself"
    fs.GetFile("f.txt").Name = "x.txt"
    E "Name of another"
    fs.GetFile("f.txt").Name = "a/b"
    E "Name with a path"
    Set t = fs.GetFolder("g").Files("none")
    E "Files"
    Set t = fs.GetFolder("g").Files(1)
    E "Files by number"
    Set t = fs.GetFolder("g").SubFolders("none")
    E "SubFolders"
    Set t = fs.GetSpecialFolder(9)
    E "GetSpecialFolder"
    fs.NoSuch
    E "NoSuch"
    Debug.Print fs.FileExists("none") & fs.FileExists("") & fs.FolderExists("") & fs.DriveExists("1:")
    Debug.Print fs.FolderExists(fs.GetSpecialFolder(2)) & (fs.Drives.Count > 0) & TypeName(fs.Drives)
End Sub

' vbs-skip
Sub Typed()
    Dim f As New FileSystemObject, t As TextStream, fl As File, fo As Folder, fd As Scripting.Folder, dr As Drive, s As String
    Set t = f.OpenTextFile("typed.txt", ForWriting, True, TristateFalse)
    t.WriteLine "one"
    t.WriteLine "two"
    t.Close
    Set t = f.OpenTextFile("typed.txt", ForReading)
    Do Until t.AtEndOfStream
        s = s & t.ReadLine & ";"
    Loop
    t.Close
    Debug.Print s
    ' text is UTF-8, with or without the mark at its start
    Set t = f.CreateTextFile("utf8.txt")
    t.Write "Ωμέγα é"
    t.Close
    Set t = f.OpenTextFile("utf8.txt")
    s = t.Read(5)
    s = s & t.Column
    s = s & t.ReadAll
    Debug.Print s & t.Column & " " & f.GetFile("utf8.txt").Size
    t.Close
    Open "utf8.txt" For Output As #1
    Print #1, ChrW(&HFEFF) & "marked"
    Close #1
    Debug.Print f.OpenTextFile("utf8.txt").ReadLine
    Set fo = f.GetFolder(".")
    For Each fl In fo.Files
        If fl.Attributes And Directory Then Debug.Print "a folder?"
        If fl.Name = "typed.txt" Then Debug.Print fl.Size & " " & f.GetExtensionName(fl.Path)
    Next fl
    For Each fd In fo.SubFolders
        Debug.Print fd.Name
    Next
    Set dr = fo.Drive
    Debug.Print dr.IsReady & (dr.TotalSize > 0) & (dr.FreeSpace > 0) & (dr.RootFolder.IsRootFolder) & (dr.RootFolder.ParentFolder Is Nothing) & "[" & dr.RootFolder.Name & "]"
    Debug.Print (TypeOf f Is FileSystemObject) & (TypeOf dr Is Drive) & (dr.DriveType = Fixed Or dr.DriveType = Remote)
    f.GetStandardStream(StdOut).WriteLine "through StdOut"
End Sub
' vbs-end

Sub Main()
    Set fs = New FileSystemObject
    If fs.FolderExists("fswork") Then fs.DeleteFolder "fswork", True
    fs.CreateFolder "fswork"
    ' vbs-skip
    ChDir "fswork"
    ' vbs-end
    PathNames
    Reading
    Writing
    FilesAndFolders
    Errors
    ' vbs-skip
    Typed
    ChDir ".."
    fs.DeleteFolder "fswork", True
    ' vbs-end
End Sub
