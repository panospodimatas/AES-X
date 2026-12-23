program zipper1;

{ Free Pascal's zipper unit: a zip made from files (text, binary, empty, a folder and a file in it) and a stream,
  listed, extracted to a folder, by name and flat, into memory (OnCreateStream / OnDoneStream), from memory
  (OnOpenInputStream); errors; and two small zips embedded below, one made by Free Pascal 3.2.2 and one by
  gxPascal, which both must read the same. Compressed sizes differ between Free Pascal's deflate and zlib-ng, so
  they are never shown: names, sizes, CRCs and contents are. }

uses
  SysUtils, Classes, zipper, zstream;

const
  Dir = 'zipper1.tmp';

  { made by Free Pascal 3.2.2's TZipper: docs/stored.txt (stored), docs/deflated.txt, empty.dat, a comment }
  FpcZip: array[0..384] of Byte = (
    $50,$4B,$03,$04,$14,$00,$00,$00,$00,$00,$C4,$28,$64,$52,$C1,$F7,$AF,$51,$18,$00,$00,$00,$18,$00,$00,$00,
    $0F,$00,$00,$00,$64,$6F,$63,$73,$2F,$73,$74,$6F,$72,$65,$64,$2E,$74,$78,$74,$73,$74,$6F,$72,$65,$64,$20,
    $74,$65,$78,$74,$0A,$73,$65,$63,$6F,$6E,$64,$20,$6C,$69,$6E,$65,$0A,$50,$4B,$03,$04,$14,$00,$00,$00,$08,
    $00,$7D,$BF,$9F,$55,$1E,$1D,$FF,$FC,$12,$00,$00,$00,$FC,$01,$00,$00,$11,$00,$00,$00,$64,$6F,$63,$73,$2F,
    $64,$65,$66,$6C,$61,$74,$65,$64,$2E,$74,$78,$74,$AB,$A8,$18,$05,$C4,$82,$94,$D4,$B4,$9C,$C4,$92,$D4,$94,
    $CA,$61,$02,$00,$50,$4B,$03,$04,$14,$00,$00,$00,$00,$00,$00,$00,$21,$26,$00,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$09,$00,$00,$00,$65,$6D,$70,$74,$79,$2E,$64,$61,$74,$50,$4B,$01,$02,$14,$00,$14,$00,$00,
    $00,$00,$00,$C4,$28,$64,$52,$C1,$F7,$AF,$51,$18,$00,$00,$00,$18,$00,$00,$00,$0F,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$20,$00,$00,$00,$00,$00,$00,$00,$64,$6F,$63,$73,$2F,$73,$74,$6F,$72,$65,$64,$2E,$74,$78,$74,
    $50,$4B,$01,$02,$14,$00,$14,$00,$00,$00,$08,$00,$7D,$BF,$9F,$55,$1E,$1D,$FF,$FC,$12,$00,$00,$00,$FC,$01,
    $00,$00,$11,$00,$00,$00,$00,$00,$00,$00,$00,$00,$20,$00,$00,$00,$45,$00,$00,$00,$64,$6F,$63,$73,$2F,$64,
    $65,$66,$6C,$61,$74,$65,$64,$2E,$74,$78,$74,$50,$4B,$01,$02,$14,$00,$14,$00,$00,$00,$00,$00,$00,$00,$21,
    $26,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$09,$00,$00,$00,$00,$00,$00,$00,$00,$00,$20,$00,$00,
    $00,$86,$00,$00,$00,$65,$6D,$70,$74,$79,$2E,$64,$61,$74,$50,$4B,$05,$06,$00,$00,$00,$00,$03,$00,$03,$00,
    $B3,$00,$00,$00,$AD,$00,$00,$00,$0B,$00,$63,$72,$6F,$73,$73,$2D,$63,$68,$65,$63,$6B
  );

  { the same entries, made by gxPascal's TZipper }
  GxZip: array[0..385] of Byte = (
    $50,$4B,$03,$04,$14,$00,$00,$00,$00,$00,$C4,$28,$64,$52,$C1,$F7,$AF,$51,$18,$00,$00,$00,$18,$00,$00,$00,
    $0F,$00,$00,$00,$64,$6F,$63,$73,$2F,$73,$74,$6F,$72,$65,$64,$2E,$74,$78,$74,$73,$74,$6F,$72,$65,$64,$20,
    $74,$65,$78,$74,$0A,$73,$65,$63,$6F,$6E,$64,$20,$6C,$69,$6E,$65,$0A,$50,$4B,$03,$04,$14,$00,$00,$00,$08,
    $00,$7D,$BF,$9F,$55,$1E,$1D,$FF,$FC,$13,$00,$00,$00,$FC,$01,$00,$00,$11,$00,$00,$00,$64,$6F,$63,$73,$2F,
    $64,$65,$66,$6C,$61,$74,$65,$64,$2E,$74,$78,$74,$AB,$A8,$18,$05,$15,$44,$82,$94,$D4,$B4,$9C,$C4,$92,$D4,
    $94,$CA,$61,$02,$00,$50,$4B,$03,$04,$14,$00,$00,$00,$00,$00,$00,$00,$21,$26,$00,$00,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$00,$09,$00,$00,$00,$65,$6D,$70,$74,$79,$2E,$64,$61,$74,$50,$4B,$01,$02,$14,$00,$14,$00,
    $00,$00,$00,$00,$C4,$28,$64,$52,$C1,$F7,$AF,$51,$18,$00,$00,$00,$18,$00,$00,$00,$0F,$00,$00,$00,$00,$00,
    $00,$00,$00,$00,$20,$00,$00,$00,$00,$00,$00,$00,$64,$6F,$63,$73,$2F,$73,$74,$6F,$72,$65,$64,$2E,$74,$78,
    $74,$50,$4B,$01,$02,$14,$00,$14,$00,$00,$00,$08,$00,$7D,$BF,$9F,$55,$1E,$1D,$FF,$FC,$13,$00,$00,$00,$FC,
    $01,$00,$00,$11,$00,$00,$00,$00,$00,$00,$00,$00,$00,$20,$00,$00,$00,$45,$00,$00,$00,$64,$6F,$63,$73,$2F,
    $64,$65,$66,$6C,$61,$74,$65,$64,$2E,$74,$78,$74,$50,$4B,$01,$02,$14,$00,$14,$00,$00,$00,$00,$00,$00,$00,
    $21,$26,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$00,$09,$00,$00,$00,$00,$00,$00,$00,$00,$00,$20,$00,
    $00,$00,$87,$00,$00,$00,$65,$6D,$70,$74,$79,$2E,$64,$61,$74,$50,$4B,$05,$06,$00,$00,$00,$00,$03,$00,$03,
    $00,$B3,$00,$00,$00,$AE,$00,$00,$00,$0B,$00,$63,$72,$6F,$73,$73,$2D,$63,$68,$65,$63,$6B
  );

var
  Seed: Cardinal;
  Log: string;

function NextRandom: Cardinal;
begin
  Seed := Seed * 1103515245 + 12345;
  Result := (Seed shr 16) and $7FFF;
end;

function MakeData(N: Integer): string;
var
  B: array of Byte;
  I: Integer;
begin
  SetLength(B, N + 1);
  for I := 0 to N - 1 do
    if (I div 1000) mod 3 = 0 then
      B[I] := NextRandom mod 256
    else
      B[I] := Ord('A') + I mod 23;
  SetLength(Result, N);
  if N > 0 then
    Move(B[0], Result[1], N);
end;

function Crc(const S: string): string;
var
  C: LongWord;
  I: Integer;
begin
  C := $FFFFFFFF;
  for I := 1 to Length(S) do
    C := Crc_32_Tab[Byte(C xor Ord(S[I]))] xor (C shr 8);
  Result := HexStr(not C, 8);
end;

procedure SaveFile(const Name, S: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(Name, fmCreate);
  try
    if S <> '' then
      F.WriteBuffer(S[1], Length(S));
  finally
    F.Free;
  end;
end;

function LoadFile(const Name: string): string;
var
  F: TFileStream;
begin
  Result := '';
  if not FileExists(Name) then
    Exit('(missing)');
  F := TFileStream.Create(Name, fmOpenRead);
  try
    SetLength(Result, F.Size);
    if F.Size > 0 then
      F.ReadBuffer(Result[1], F.Size);
  finally
    F.Free;
  end;
end;

function StreamText(S: TStream): string;
begin
  SetLength(Result, S.Size);
  S.Position := 0;
  if S.Size > 0 then
    S.ReadBuffer(Result[1], S.Size);
end;

{ (a file's date is the time the test made it: shown as "today") }
function Stamp(D: TDateTime): string;
begin
  if Abs(D - Now) < 1 then
    Result := 'today'
  else
    Result := FormatDateTime('yyyy-mm-dd hh:nn:ss', D);
end;

{ ---- the events ---- }

type
  THandler = class
    Prefix: string;
    procedure StartFile(Sender: TObject; const AFileName: string);
    procedure CreateStream(Sender: TObject; var AStream: TStream; AItem: TFullZipFileEntry);
    procedure DoneStream(Sender: TObject; var AStream: TStream; AItem: TFullZipFileEntry);
  end;

procedure THandler.StartFile(Sender: TObject; const AFileName: string);
begin
  Log := Log + Prefix + ExtractFileName(AFileName) + '|';
end;

procedure THandler.CreateStream(Sender: TObject; var AStream: TStream; AItem: TFullZipFileEntry);
begin
  AStream := TMemoryStream.Create;
end;

procedure THandler.DoneStream(Sender: TObject; var AStream: TStream; AItem: TFullZipFileEntry);
var
  S: string;
begin
  S := StreamText(AStream);
  WriteLn('  ', AItem.ArchiveFileName, ': ', Length(S), ' bytes, crc ', Crc(S), ', ', Stamp(AItem.DateTime));
  AStream.Free;
  AStream := nil;
end;

type
  TMemInput = class
    Data: TMemoryStream;
    procedure OpenInput(Sender: TObject; var AStream: TStream);
    procedure CloseInput(Sender: TObject; var AStream: TStream);
  end;

procedure TMemInput.OpenInput(Sender: TObject; var AStream: TStream);
begin
  Data.Position := 0;
  AStream := Data;
end;

{ the stream stays the program's: not freed by the unzipper }
procedure TMemInput.CloseInput(Sender: TObject; var AStream: TStream);
begin
  AStream := nil;
end;

{ ---- the tests ---- }

var
  Text, Binary, Inner, Streamed: string;

procedure MakeFiles;
begin
  ForceDirectories(Dir + '/src/sub');
  Text := 'Line one'#10'Line two'#10'Line three, the last'#10;
  Seed := 17;
  Binary := MakeData(70000);
  Inner := 'inside a folder';
  Streamed := 'from a stream, stored';
  SaveFile(Dir + '/src/hello.txt', Text);
  SaveFile(Dir + '/src/data.bin', Binary);
  SaveFile(Dir + '/src/empty.txt', '');
  SaveFile(Dir + '/src/sub/inner.txt', Inner);
end;

procedure MakeZip;
var
  Z: TZipper;
  S: TStringStream;
  E: TZipFileEntry;
  H: THandler;
begin
  WriteLn('-- zipping');
  H := THandler.Create;
  H.Prefix := 'start ';
  S := TStringStream.Create(Streamed);
  Z := TZipper.Create;
  try
    Z.FileName := Dir + '/test.zip';
    Z.FileComment := 'made by zipper1';
    Z.InMemSize := 10000;     { (data.bin goes through a temporary file) }
    Z.OnStartFile := H.StartFile;
    Z.Entries.AddFileEntry(Dir + '/src/hello.txt', 'hello.txt');
    Z.Entries.AddFileEntry(Dir + '/src/data.bin', 'data.bin');
    Z.Entries.AddFileEntry(Dir + '/src/empty.txt', 'empty.txt');
    Z.Entries.AddFileEntry(Dir + '/src/sub', 'sub/');
    Z.Entries.AddFileEntry(Dir + '/src/sub/inner.txt', 'sub/inner.txt');
    E := Z.Entries.AddFileEntry(S, 'streamed.txt');
    E.CompressionLevel := clnone;
    E.DateTime := EncodeDate(2024, 5, 17) + EncodeTime(13, 45, 31, 0);
    Z.ZipAllFiles;
    WriteLn('entries: ', Z.Entries.Count);
  finally
    Z.Free;
    S.Free;
    H.Free;
  end;
  WriteLn(Log);
  Log := '';
  WriteLn('zip written: ', FileExists(Dir + '/test.zip'), ', temporary file gone: ',
    not FileExists(Dir + '/test00000.tmp'));
end;

procedure ListZip;
var
  U: TUnZipper;
  I: Integer;
  E: TFullZipFileEntry;
begin
  WriteLn('-- Examine');
  U := TUnZipper.Create;
  try
    U.FileName := Dir + '/test.zip';
    U.Examine;
    WriteLn('comment: ', U.FileComment);
    for I := 0 to U.Entries.Count - 1 do
    begin
      E := U.Entries[I];
      WriteLn(E.ArchiveFileName, ': size ', E.Size, ', crc ', HexStr(E.CRC32, 8), ', directory ', E.IsDirectory,
        ', disk name "', E.DiskFileName, '"');
    end;
    WriteLn('streamed.txt dated ', Stamp(U.Entries[5].DateTime));
  finally
    U.Free;
  end;
end;

procedure ExtractAll;
var
  U: TUnZipper;
begin
  WriteLn('-- UnZipAllFiles');
  U := TUnZipper.Create;
  try
    U.FileName := Dir + '/test.zip';
    U.OutputPath := Dir + '/out';
    U.UnZipAllFiles;
    WriteLn('entries: ', U.Entries.Count);
  finally
    U.Free;
  end;
  WriteLn('hello.txt: ', LoadFile(Dir + '/out/hello.txt') = Text);
  WriteLn('data.bin: ', LoadFile(Dir + '/out/data.bin') = Binary);
  WriteLn('empty.txt: ', FileExists(Dir + '/out/empty.txt'), ' ', Length(LoadFile(Dir + '/out/empty.txt')));
  WriteLn('sub: ', DirectoryExists(Dir + '/out/sub'));
  WriteLn('sub/inner.txt: ', LoadFile(Dir + '/out/sub/inner.txt') = Inner);
  WriteLn('streamed.txt: ', LoadFile(Dir + '/out/streamed.txt') = Streamed);
end;

procedure ExtractSome;
var
  U: TUnZipper;
begin
  WriteLn('-- UnZipFiles, Flat');
  U := TUnZipper.Create;
  try
    U.OutputPath := Dir + '/out2';
    U.Flat := True;
    U.UnZipFiles(Dir + '/test.zip', ['sub/inner.txt', 'hello.txt', 'no such entry']);
  finally
    U.Free;
  end;
  WriteLn('inner.txt: ', LoadFile(Dir + '/out2/inner.txt') = Inner);
  WriteLn('hello.txt: ', LoadFile(Dir + '/out2/hello.txt') = Text);
  WriteLn('data.bin: ', FileExists(Dir + '/out2/data.bin'), ', sub: ', DirectoryExists(Dir + '/out2/sub'));
  TUnZipper.Unzip(Dir + '/test.zip', 'empty.txt');
  WriteLn('class Unzip of empty.txt: ', FileExists('empty.txt'));
  DeleteFile('empty.txt');
end;

procedure ToMemory(const Title: string; Input: TMemoryStream; const ZipName: string);
var
  U: TUnZipper;
  H: THandler;
  M: TMemInput;
begin
  WriteLn('-- ', Title);
  U := TUnZipper.Create;
  H := THandler.Create;
  M := TMemInput.Create;
  try
    if Input <> nil then
    begin
      M.Data := Input;
      U.OnOpenInputStream := M.OpenInput;
      U.OnCloseInputStream := M.CloseInput;
    end
    else
      U.FileName := ZipName;
    U.OnCreateStream := H.CreateStream;
    U.OnDoneStream := H.DoneStream;
    U.UnZipAllFiles;
    if U.FileComment <> '' then
      WriteLn('  comment: ', U.FileComment);
  finally
    M.Free;
    H.Free;
    U.Free;
  end;
end;

procedure FromBytes(const Title: string; const B: array of Byte);
var
  M: TMemoryStream;
begin
  M := TMemoryStream.Create;
  try
    M.WriteBuffer(B[0], Length(B));
    ToMemory(Title, M, '');
  finally
    M.Free;
  end;
end;

procedure StreamToStream;
var
  Z: TZipper;
  M: TMemoryStream;
  A, B: TStringStream;
  E: TZipFileEntry;
begin
  M := TMemoryStream.Create;
  A := TStringStream.Create(StringOfChar('a', 5000));
  B := TStringStream.Create('b');
  Z := TZipper.Create;
  try
    E := Z.Entries.AddFileEntry(A, 'dir/a.txt');
    E.DateTime := EncodeDate(2001, 2, 3) + EncodeTime(4, 5, 6, 0);
    E.CompressionLevel := clmax;
    E := Z.Entries.AddFileEntry(B, 'b.txt');
    E.DateTime := EncodeDate(2030, 12, 31) + EncodeTime(23, 59, 59, 0);
    E.CompressionLevel := clfastest;
    Z.SaveToStream(M);
    ToMemory('SaveToStream, read back from memory', M, '');
  finally
    Z.Free;
    A.Free;
    B.Free;
    M.Free;
  end;
end;

function TryExamine(const Name: string): string;
var
  U: TUnZipper;
begin
  U := TUnZipper.Create;
  try
    try
      U.FileName := Name;
      U.Examine;
      Result := 'ok, ' + IntToStr(U.Entries.Count) + ' entries';
    except
      on E: Exception do
        Result := E.ClassName;
    end;
  finally
    U.Free;
  end;
end;

procedure Errors;
var
  Z: TZipper;
  U: TUnZipper;
  M: TMemoryStream;
  B: array of Byte;
  H: THandler;
  I: Integer;
begin
  WriteLn('-- errors');
  SaveFile(Dir + '/not.zip', 'This is not a zip file, only some text that is long enough.');
  WriteLn('not a zip: ', TryExamine(Dir + '/not.zip'));
  WriteLn('no such file: ', TryExamine(Dir + '/missing.zip'));
  SaveFile(Dir + '/short.zip', 'PK');
  WriteLn('two bytes: ', TryExamine(Dir + '/short.zip'));
  Z := TZipper.Create;
  try
    Z.FileName := Dir + '/bad.zip';
    Z.Entries.AddFileEntry(Dir + '/src/no-such-file.txt');
    try
      Z.ZipAllFiles;
      WriteLn('no error');
    except
      on E: Exception do
        WriteLn('zipping a missing file: ', E.ClassName);
    end;
  finally
    Z.Free;
  end;
  { Free Pascal's zip with the deflated entry's CRC changed in its local header }
  SetLength(B, Length(GxZip));
  Move(FpcZip[0], B[0], Length(FpcZip));
  I := 0;
  while not ((B[I] = $50) and (B[I + 1] = $4B) and (B[I + 2] = 3) and (B[I + 3] = 4) and (B[I + 8] = 8)) do
    Inc(I);
  B[I + 14] := B[I + 14] xor $FF;
  M := TMemoryStream.Create;
  U := TUnZipper.Create;
  H := THandler.Create;
  try
    M.WriteBuffer(B[0], Length(FpcZip));
    M.Position := 0;
    SaveFile(Dir + '/crc.zip', StreamText(M));
    U.FileName := Dir + '/crc.zip';
    U.OnCreateStream := H.CreateStream;
    U.OnDoneStream := H.DoneStream;
    try
      U.UnZipFile('docs/deflated.txt');
      WriteLn('no error');
    except
      on E: Exception do
        WriteLn('wrong CRC: ', E.ClassName);
    end;
  finally
    H.Free;
    U.Free;
    M.Free;
  end;
end;

procedure CleanUp;
const
  Files: array[0..14] of string = ('src/hello.txt', 'src/data.bin', 'src/empty.txt', 'src/sub/inner.txt',
    'out/hello.txt', 'out/data.bin', 'out/empty.txt', 'out/sub/inner.txt', 'out/streamed.txt', 'out2/inner.txt',
    'out2/hello.txt', 'test.zip', 'not.zip', 'short.zip', 'crc.zip');
  Dirs: array[0..5] of string = ('src/sub', 'src', 'out/sub', 'out', 'out2', '');
var
  I: Integer;
begin
  for I := 0 to High(Files) do
    DeleteFile(Dir + '/' + Files[I]);
  DeleteFile(Dir + '/bad.zip');
  for I := 0 to High(Dirs) do
    RemoveDir(Dir + '/' + Dirs[I]);
  RemoveDir(Dir);
  WriteLn('folder removed: ', not DirectoryExists(Dir));
end;

begin
  MakeFiles;
  MakeZip;
  ListZip;
  ExtractAll;
  ExtractSome;
  ToMemory('OnCreateStream / OnDoneStream', nil, Dir + '/test.zip');
  StreamToStream;
  FromBytes('the zip Free Pascal made', FpcZip);
  FromBytes('the zip gxPascal made', GxZip);
  Errors;
  CleanUp;
end.
