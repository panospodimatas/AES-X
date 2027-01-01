program zipunit;
{ TZipFile }
uses System.SysUtils, System.Classes, System.IOUtils, System.Zip;
var
  Dir, N: string;
  Z: TZipFile;
  B: TBytes;
  M: TMemoryStream;
  S: TStream;
  H: TZipHeader;
  I: Integer;
begin
  Dir := TPath.Combine(TPath.GetTempPath, 'gxzip' + Copy(TPath.GetGUIDFileName, 1, 8));
  TDirectory.CreateDirectory(TPath.Combine(Dir, 'in', 'süb'));
  TFile.WriteAllText(TPath.Combine(Dir, 'in', 'a.txt'), StringOfChar('a', 5000));
  TFile.WriteAllText(TPath.Combine(Dir, 'in', 'süb', 'b.txt'), 'short');
  TFile.WriteAllText(TPath.Combine(Dir, 'in', 'empty'), '');
  N := TPath.Combine(Dir, 'x.zip');
  TZipFile.ZipDirectoryContents(N, TPath.Combine(Dir, 'in'));
  WriteLn(TZipFile.IsValid(N), ' ', TZipFile.IsValid(TPath.Combine(Dir, 'in', 'a.txt')), ' ', Length(TZipFile.GetZipFileInfos(N)));
  Z := TZipFile.Create;
  Z.Open(N, zmReadWrite);
  Z.Add(TEncoding.UTF8.GetBytes('added'), 'new\c.txt');
  Z.Comment := 'the comment';
  Z.FileComment[Z.IndexOf('new/c.txt')] := 'é';
  Z.Close;
  Z.Open(N, zmRead);
  WriteLn(Z.FileCount, ' ', Z.Comment, ' ', Z.FileComment[3], ' ', Z.IndexOf('a.txt') >= 0, ' ', Z.IndexOf('SÜB/b.txt') >= 0, ' ', Z.IndexOf('no'));
  Z.Read('süb/b.txt', B);
  WriteLn(TEncoding.UTF8.GetString(B));
  I := Z.IndexOf('a.txt');
  WriteLn(Z.FileInfo[I].UncompressedSize, ' ', Z.FileInfo[I].CompressedSize < 100, ' ', TZipCompression(Z.FileInfo[I].CompressionMethod) = zcDeflate);
  Z.Read(I, S, H);
  WriteLn(S.Size, ' ', H.CRC32 = Z.FileInfo[I].CRC32);
  S.Free;
  try
    Z.Read('none', B);
  except
    on E: EZipFileNotFoundException do WriteLn(E.Message);
  end;
  Z.Close;
  TZipFile.ExtractZipFile(N, TPath.Combine(Dir, 'out'));
  WriteLn(TFile.ReadAllText(TPath.Combine([Dir, 'out', 'new', 'c.txt'])), ' ', TFile.ReadAllText(TPath.Combine(Dir, 'out', 'a.txt')) = StringOfChar('a', 5000), ' ', TFile.GetSize(TPath.Combine(Dir, 'out', 'empty')),
    ' ', Abs(TFile.GetLastWriteTime(TPath.Combine(Dir, 'out', 'a.txt')) - Now) < 0.01);
  M := TMemoryStream.Create;
  Z.Open(M, zmWrite);
  Z.Add(TEncoding.UTF8.GetBytes('in memory, in memory, in memory'), 'm.txt', zcDeflate);
  Z.Add(TEncoding.UTF8.GetBytes('../ stays'), '../evil.txt', zcStored);
  Z.Close;
  M.Position := 0;
  Z.Open(M, zmRead);
  Z.Read(0, B);
  WriteLn(TEncoding.UTF8.GetString(B), ' ', Z.FileNames[1]);
  try
    Z.ExtractAll(TPath.Combine(Dir, 'out2'));
  except
    on E: EZipException do WriteLn(E.ClassName);
  end;
  Z.Free;
  M.Free;
  if ParamCount = 0 then
    TDirectory.Delete(Dir, True);
  WriteLn(TDirectory.Exists(Dir));
end.
