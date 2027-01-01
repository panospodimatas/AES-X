program ioutils1;
{ TFile, TDirectory, TPath }
uses System.SysUtils, System.Classes, System.Types, System.IOUtils, System.Masks;

var
  Dir, S: string;
  L: TStringDynArray;
  B: TBytes;
  W: TStreamWriter;
  R: TStreamReader;
  F: TFileStream;
  D: TDateTime;

procedure Show(const A: TStringDynArray);
var
  I: Integer;
  T: TStringList;
begin
  T := TStringList.Create;
  try
    for I := 0 to High(A) do
      T.Add(StringReplace(Copy(A[I], Length(Dir) + 2, MaxInt), PathDelim, '/', [rfReplaceAll]));
    T.Sort;
    WriteLn(Length(A), ': ', T.CommaText);
  finally
    T.Free;
  end;
end;

procedure Fails(const What: string; P: TProc);
begin
  try
    P();
    WriteLn(What, ': no exception');
  except
    on E: Exception do
      WriteLn(What, ': ', E.ClassName);
  end;
end;

begin
  Dir := TPath.Combine(TPath.GetTempPath, 'gxio' + TPath.GetGUIDFileName);
  Dir := Copy(Dir, 1, Length(Dir) - 24);
  WriteLn(TDirectory.Exists(Dir));
  TDirectory.CreateDirectory(TPath.Combine(Dir, 'one', 'two'));
  WriteLn(TDirectory.Exists(Dir), ' ', TDirectory.IsEmpty(TPath.Combine(Dir, 'one')), ' ', TDirectory.IsEmpty(TPath.Combine([Dir, 'one', 'two'])));
  S := TPath.Combine(Dir, 'a.txt');
  TFile.WriteAllText(S, 'Hello é'#10'two'#13#10'three');
  TFile.AppendAllText(S, '!'#10);
  WriteLn(TFile.GetSize(S), ' ', Length(TFile.ReadAllText(S)));
  for S in TFile.ReadAllLines(S) do
    Write('[', S, ']');
  WriteLn;
  S := TPath.Combine(Dir, 'b.txt');
  TFile.WriteAllText(S, 'Ωé', TEncoding.Unicode);
  TFile.AppendAllText(S, '!');
  B := TFile.ReadAllBytes(S);
  WriteLn(Length(B), ' ', B[0], ' ', B[1], ' ', TFile.ReadAllText(S));
  TFile.WriteAllLines(TPath.Combine(Dir, 'one', 'c.pas'), ['x', '', 'z']);
  WriteLn(Length(TFile.ReadAllLines(TPath.Combine(Dir, 'one', 'c.pas'))));
  TFile.Copy(S, TPath.Combine([Dir, 'one', 'two', 'd.txt']));
  Show(TDirectory.GetFiles(Dir));
  Show(TDirectory.GetDirectories(Dir, '*', TSearchOption.soAllDirectories));
  Show(TDirectory.GetFiles(Dir, '*.txt', TSearchOption.soAllDirectories));
  Show(TDirectory.GetFileSystemEntries(Dir));
  L := TDirectory.GetFiles(Dir, '*', TSearchOption.soAllDirectories,
    function(const Path: string; const SearchRec: TSearchRec): Boolean
    begin
      Result := SearchRec.Name[1] > 'b';
    end);
  Show(L);
  Fails('copy over', procedure begin TFile.Copy(S, TPath.Combine(Dir, 'a.txt')); end);
  TFile.Copy(S, TPath.Combine(Dir, 'a.txt'), True);
  WriteLn(TFile.ReadAllText(TPath.Combine(Dir, 'a.txt')));
  TFile.Move(S, TPath.Combine(Dir, 'e.dat'));
  WriteLn(TFile.Exists(S), ' ', TFile.Exists(TPath.Combine(Dir, 'e.dat')));
  Fails('no file', procedure begin TFile.ReadAllText(S); end);
  Fails('no folder', procedure begin TDirectory.GetFiles(S); end);
  Fails('not empty', procedure begin TDirectory.Delete(Dir); end);
  Fails('empty path', procedure begin TFile.WriteAllText('', ''); end);
  W := TFile.CreateText(S);
  W.WriteLine('first');
  W.Free;
  W := TFile.AppendText(S);
  W.WriteLine('second');
  W.Free;
  R := TFile.OpenText(S);
  while not R.EndOfStream do
    Write(R.ReadLine, ' ');
  R.Free;
  F := TFile.Open(S, TFileMode.fmAppend);
  WriteLn(F.Position > 10);
  F.Free;
  TFile.Replace(S, TPath.Combine(Dir, 'e.dat'), TPath.Combine(Dir, 'f.bak'));
  Show(TDirectory.GetFiles(Dir));
  S := TPath.Combine(Dir, 'f.bak');
  D := EncodeDate(2020, 2, 29) + EncodeTime(12, 30, 40, 0);
  TFile.SetLastWriteTime(S, D);
  WriteLn(FormatDateTime('yyyy-mm-dd hh:nn:ss', TFile.GetLastWriteTime(S)), ' ', Abs(TFile.GetLastWriteTimeUtc(S) - D) < 0.6);
  TFile.SetAttributes(S, [TFileAttribute.faReadOnly]);
  WriteLn(TFileAttribute.faReadOnly in TFile.GetAttributes(S), ' ', TFileAttribute.faDirectory in TDirectory.GetAttributes(Dir));
  TFile.SetAttributes(S, []);
  WriteLn(TFileAttribute.faReadOnly in TFile.GetAttributes(S), ' ', Now - TFile.GetCreationTime(TPath.Combine(Dir, 'e.dat')) < 0.01);
  TDirectory.Move(TPath.Combine(Dir, 'one'), TPath.Combine(Dir, 'uno'));
  TDirectory.Copy(TPath.Combine(Dir, 'uno'), TPath.Combine(Dir, 'due'));
  Show(TDirectory.GetFiles(Dir, '?.*', TSearchOption.soAllDirectories));
  TDirectory.Delete(Dir, True);
  WriteLn(TDirectory.Exists(Dir));
  S := TPath.GetTempFileName;
  WriteLn(TFile.Exists(S), ' ', TFile.GetSize(S), ' ', TPath.GetExtension(S));
  TFile.Delete(S);
  WriteLn(TFile.Exists(S));
  S := 'dir' + PathDelim + 'sub.d' + PathDelim + 'name.tar.gz';
  WriteLn(TPath.GetFileName(S), ' ', TPath.GetFileNameWithoutExtension(S), ' ', TPath.GetExtension(S), ' ',
    StringReplace(TPath.GetDirectoryName(S), PathDelim, '/', [rfReplaceAll]), ' ', TPath.GetFileName(TPath.ChangeExtension(S, 'zip')), ' ',
    TPath.HasExtension('dir.x' + PathDelim + 'name'), ' ', TPath.IsPathRooted(S), ' ', TPath.IsPathRooted(PathDelim + 'x'));
  WriteLn(Length(TPath.GetRandomFileName), ' ', TPath.GetRandomFileName[9], ' ', TPath.GetFullPath('x') = TPath.Combine(GetCurrentDir, 'x'), ' ', TPath.GetHomePath <> '');
  WriteLn(MatchesMask('Readme.TXT', '*.txt'), ' ', MatchesMask('abc', 'a[a-c]?'), ' ', MatchesMask('abc', 'a[!a-c]?'), ' ', MatchesMask('ΩΜΕΓΑ', 'ω?ε*'), ' ', MatchesMaskList('x.inc', '*.pas; *.inc'), ' ', MatchesMask('aXbXc', '*x?'));
end.
