program sufiles;
{ SysUtils' files by handle and by search, file dates and paths }
uses SysUtils;

var
  H: THandle;
  Buf: array[0..15] of Char;
  N, I: Integer;
  SR: TSearchRec;
  Names: array of string;
  T: string;
  D: TDateTime;
  Age: LongInt;
  P: Int64;

procedure Sort(var A: array of string);
var
  I, J: Integer;
  S: string;
begin
  for I := 0 to High(A) do
    for J := I + 1 to High(A) do
      if A[J] < A[I] then
      begin
        S := A[I];
        A[I] := A[J];
        A[J] := S;
      end;
end;

begin
  ForceDirectories('sfdir' + PathDelim + 'sub');
  H := FileCreate('sfdir' + PathDelim + 'a.txt');
  WriteLn('create ', H <> feInvalidHandle);
  T := 'Hello, files!';
  WriteLn('write ', FileWrite(H, T[1], Length(T)));
  WriteLn('seek ', FileSeek(H, 0, fsFromCurrent), ' ', FileSeek(H, 7, fsFromBeginning));
  T := 'FILES';
  FileWrite(H, T[1], 5);
  P := 0;
  WriteLn('seek64 ', FileSeek(H, P, fsFromEnd));
  WriteLn('flush ', FileFlush(H));
  FileClose(H);
  H := FileOpen('sfdir' + PathDelim + 'a.txt', fmOpenRead or fmShareDenyNone);
  WriteLn('open ', H <> feInvalidHandle);
  FillChar(Buf, SizeOf(Buf), 0);
  N := FileRead(H, Buf, SizeOf(Buf));
  WriteLn('read ', N, ' ', string(PChar(@Buf[0])));
  WriteLn('read at end ', FileRead(H, Buf, 4));
  WriteLn('date ', FileGetDate(H) > 0);
  FileClose(H);
  H := FileOpen('sfdir' + PathDelim + 'a.txt', fmOpenReadWrite);
  WriteLn('truncate ', FileTruncate(H, 5), ' ', FileSeek(H, 0, fsFromEnd));
  FileClose(H);
  WriteLn('missing ', FileOpen('sfdir' + PathDelim + 'none.txt', fmOpenRead) = feInvalidHandle);
  H := FileCreate('sfdir' + PathDelim + 'b.dat');
  FileWrite(H, Buf, 3);
  FileClose(H);
  H := FileCreate('sfdir' + PathDelim + 'sub' + PathDelim + 'c.txt');
  FileClose(H);

  Age := FileAge('sfdir' + PathDelim + 'a.txt');
  WriteLn('age ', Age <> -1, ' ', FileAge('sfdir' + PathDelim + 'none') = -1, ' ', FileAge('sfdir') = -1);
  WriteLn('age out ', FileAge('sfdir' + PathDelim + 'a.txt', D), ' ', Abs(D - Now) < 1);
  WriteLn('filedate ', FormatDateTime('yyyy-mm-dd hh:nn:ss', FileDateToDateTime(DateTimeToFileDate(EncodeDate(2024, 2, 29) + EncodeTime(13, 45, 31, 0)))));
  WriteLn('attr ', FileGetAttr('sfdir') and faDirectory <> 0, ' ', FileGetAttr('sfdir' + PathDelim + 'a.txt') and faDirectory, ' ',
    FileGetAttr('sfdir' + PathDelim + 'none'), ' ', FileIsReadOnly('sfdir' + PathDelim + 'a.txt'));

  SetLength(Names, 0);
  if FindFirst('sfdir' + PathDelim + '*', faAnyFile, SR) = 0 then
  begin
    repeat
      if (SR.Name <> '.') and (SR.Name <> '..') then
      begin
        SetLength(Names, Length(Names) + 1);
        T := SR.Name;
        if SR.Attr and faDirectory <> 0 then
          T := T + '/'
        else
          T := T + ' ' + IntToStr(SR.Size);
        Names[High(Names)] := T;
      end;
    until FindNext(SR) <> 0;
    FindClose(SR);
  end;
  Sort(Names);
  for I := 0 to High(Names) do
    WriteLn('found ', Names[I]);
  SetLength(Names, 0);
  if FindFirst('sfdir' + PathDelim + '*.txt', faAnyFile and not faDirectory, SR) = 0 then
  begin
    repeat
      SetLength(Names, Length(Names) + 1);
      Names[High(Names)] := SR.Name;
    until FindNext(SR) <> 0;
    FindClose(SR);
  end;
  WriteLn('txt ', Length(Names), ' ', Names[0]);
  SetLength(Names, 0);
  if FindFirst('sfdir' + PathDelim + '*', 0, SR) = 0 then
  begin
    repeat
      SetLength(Names, Length(Names) + 1);
      Names[High(Names)] := SR.Name;
    until FindNext(SR) <> 0;
    FindClose(SR);
  end;
  Sort(Names);
  WriteLn('files only ', Length(Names), ' ', Names[0], ' ', Names[1]);
  WriteLn('none ', FindFirst('sfdir' + PathDelim + '*.zzz', faAnyFile, SR) <> 0);
  FindClose(SR);

  WriteLn('search ', FileSearch('c.txt', 'sfdir;sfdir' + PathDelim + 'sub') <> '', ' ', FileSearch('q.txt', 'sfdir') = '');
  T := ExpandFileName('sfdir' + PathDelim + 'sub' + PathDelim + '..' + PathDelim + 'a.txt');
  WriteLn('expand ', T = IncludeTrailingPathDelimiter(GetCurrentDir) + 'sfdir' + PathDelim + 'a.txt');
  WriteLn('relative ', ExtractRelativePath('C:\a\b\c\x.txt', 'C:\a\d\y.txt'));
  WriteLn('relative ', ExtractRelativePath('C:\a\b\', 'C:\a\b\c\y.txt'));
  WriteLn('relative ', ExtractRelativePath('C:\a\b\', 'D:\y.txt'));
  WriteLn('drive ', ExtractFileDrive('C:\x\y'), ' ', ExtractFileDrive('\\srv\share\x'), ' [', ExtractFileDrive('x\y'), ']');
  WriteLn('lead ', IncludeLeadingPathDelimiter('a'), ' ', ExcludeLeadingPathDelimiter('\a'), ' ', IsPathDelimiter('a\b', 2));
  WriteLn('concat ', ConcatPaths(['a', 'b\', '\c']));
  WriteLn('temp ', GetTempDir <> '', ' ', IsPathDelimiter(GetTempDir, Length(GetTempDir)), ' ', DirectoryExists(GetTempDir));
  WriteLn('setcur ', SetCurrentDir('sfdir'), ' ', FileExists('a.txt'), ' ', SetCurrentDir('..'), ' ', SetCurrentDir('nodir'));

  DeleteFile('sfdir' + PathDelim + 'sub' + PathDelim + 'c.txt');
  RemoveDir('sfdir' + PathDelim + 'sub');
  DeleteFile('sfdir' + PathDelim + 'a.txt');
  DeleteFile('sfdir' + PathDelim + 'b.dat');
  WriteLn('cleaned ', RemoveDir('sfdir'));
end.
