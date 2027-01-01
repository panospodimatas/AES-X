unit Zip;
{ gxPascal's RTL: Delphi's System.Zip -- TZipFile: a zip file's list, its files taken out and new ones put in, each
  stored or deflated.  Written from Delphi's documentation and PKWARE's APPNOTE (up to 4 GB and 65535 files: no Zip64;
  encrypted entries are listed, not read). }

{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Generics.Collections;

type
  EZipException = class(Exception);
  EZipFileNotFoundException = class(EZipException);

  TZipCompression = (zcStored = 0, zcShrunk, zcReduce1, zcReduce2, zcReduce3, zcReduce4, zcImplode, zcTokenize, zcDeflate,
    zcDeflate64, zcPKImplode, zcBZIP2 = 12, zcLZMA = 14, zcTERSE = 18, zcLZ77, zcWavePack = 97, zcPPMdI1);

  { an entry as it is in the zip's directory }
  TZipHeader = record
    MadeByVersion: UInt16;
    RequiredVersion: UInt16;
    Flag: UInt16;
    CompressionMethod: UInt16;
    ModifiedDateTime: UInt32;
    CRC32: UInt32;
    CompressedSize: UInt32;
    UncompressedSize: UInt32;
    FileNameLength: UInt16;
    ExtraFieldLength: UInt16;
    FileCommentLength: UInt16;
    DiskNumberStart: UInt16;
    InternalAttributes: UInt16;
    ExternalAttributes: UInt32;
    LocalHeaderOffset: UInt32;
    FileName: TBytes;
    ExtraField: TBytes;
    FileComment: TBytes;
    function GetUTF8Support: Boolean;
    procedure SetUTF8Support(Value: Boolean);
    property UTF8Support: Boolean read GetUTF8Support write SetUTF8Support;
  end;
  PZipHeader = ^TZipHeader;

  TZipProgressEvent = procedure(Sender: TObject; FileName: string; Header: TZipHeader; Position: Int64) of object;

  TZipMode = (zmClosed, zmRead, zmReadWrite, zmWrite);

  TZipFile = class
  private
    FMode: TZipMode;
    FStream: TStream;
    FOwned: Boolean;
    FStart: Int64;
    FDirectory: Int64;
    FFiles: TList<TZipHeader>;
    FComment: string;
    FUTF8: Boolean;
    FOnProgress: TZipProgressEvent;
    function GetFileComment(Index: Integer): string;
    function GetFileCount: Integer;
    function GetFileInfo(Index: Integer): TZipHeader;
    function GetFileName(Index: Integer): string;
    function GetFileNames: TArray<string>;
    function GetFileInfos: TArray<TZipHeader>;
    procedure SetFileComment(Index: Integer; Value: string);
    procedure Needs(Writing: Boolean);
    procedure Check(Index: Integer);
    procedure ReadDirectory;
    procedure WriteDirectory;
    function NameOf(const H: TZipHeader): string;
    function DataAt(const H: TZipHeader): Int64;
  public
    constructor Create;
    destructor Destroy; override;
    class function GetZipFileInfos(const AZipFileName: string): TArray<TZipHeader>; static;
    class function IsValid(const ZipFileName: string): Boolean; overload; static;
    class function IsValid(AStream: TStream): Boolean; overload; static;
    class procedure ExtractZipFile(const ZipFileName: string; const Path: string; ZipProgress: TZipProgressEvent = nil); static;
    { a folder with all that is in it }
    class procedure ZipDirectoryContents(const ZipFileName: string; const Path: string; Compression: TZipCompression = zcDeflate;
      ZipProgress: TZipProgressEvent = nil); static;
    procedure Open(const ZipFileName: string; OpenMode: TZipMode); overload;
    procedure Open(ZipFileStream: TStream; OpenMode: TZipMode); overload;
    procedure Close;
    procedure Extract(const FileName: string; const Path: string = ''; CreateSubdirs: Boolean = True); overload;
    procedure Extract(Index: Integer; const Path: string = ''; CreateSubdirs: Boolean = True); overload;
    procedure ExtractAll(const Path: string = '');
    procedure Read(const FileName: string; out Bytes: TBytes); overload;
    procedure Read(Index: Integer; out Bytes: TBytes); overload;
    { Stream is the caller's to free }
    procedure Read(const FileName: string; out Stream: TStream; out LocalHeader: TZipHeader); overload;
    procedure Read(Index: Integer; out Stream: TStream; out LocalHeader: TZipHeader); overload;
    procedure Add(const FileName: string; const ArchiveFileName: string = ''; Compression: TZipCompression = zcDeflate); overload;
    procedure Add(Data: TBytes; const ArchiveFileName: string; Compression: TZipCompression = zcDeflate); overload;
    procedure Add(Data: TStream; const ArchiveFileName: string; Compression: TZipCompression = zcDeflate; AExternalAttributes: UInt32 = 0); overload;
    function IndexOf(const FileName: string): Integer;
    property Mode: TZipMode read FMode;
    property FileCount: Integer read GetFileCount;
    property FileName[Index: Integer]: string read GetFileName;
    property FileNames: TArray<string> read GetFileNames;
    property FileInfo[Index: Integer]: TZipHeader read GetFileInfo;
    property FileInfos: TArray<TZipHeader> read GetFileInfos;
    property FileComment[Index: Integer]: string read GetFileComment write SetFileComment;
    property Comment: string read FComment write FComment;
    property UTF8Support: Boolean read FUTF8 write FUTF8 default True;
    property OnProgress: TZipProgressEvent read FOnProgress write FOnProgress;
  end;

implementation

uses
  Character, IOUtils, ZStream, CRC;

const
  LocalSign = LongWord($04034B50);
  CentralSign = LongWord($02014B50);
  EndSign = LongWord($06054B50);

{ little-endian numbers }

function Get(const B: TBytes; At, N: Integer): LongWord;
var
  I: Integer;
begin
  Result := 0;
  for I := N - 1 downto 0 do
    Result := (Result shl 8) or B[At + I];
end;

procedure Put(var B: TBytes; V: LongWord; N: Integer);
var
  At, I: Integer;
begin
  At := Length(B);
  SetLength(B, At + N);
  for I := 0 to N - 1 do
    B[At + I] := Byte(V shr (I * 8));
end;

function CrcOf(const B: TBytes): LongWord;
begin
  Result := crc32(0, nil, 0);
  if Length(B) > 0 then
    Result := crc32(Result, @B[0], Length(B));
end;

{ raw deflate, both ways }

function Deflated(const B: TBytes): TBytes;
var
  M: TMemoryStream;
  C: TCompressionStream;
begin
  M := TMemoryStream.Create;
  try
    C := TCompressionStream.Create(clDefault, M, True);
    try
      if Length(B) > 0 then
        C.WriteBuffer(B[0], Length(B));
    finally
      C.Free;
    end;
    SetLength(Result, M.Size);
    if M.Size > 0 then
      Move(M.Memory^, Result[0], M.Size);
  finally
    M.Free;
  end;
end;

function Inflated(const B: TBytes; Size: LongWord): TBytes;
var
  M: TMemoryStream;
  D: TDecompressionStream;
  N, K: Integer;
begin
  Result := nil;
  if Size = 0 then
    Exit;
  M := TMemoryStream.Create;
  try
    if Length(B) > 0 then
      M.WriteBuffer(B[0], Length(B));
    M.Position := 0;
    D := TDecompressionStream.Create(M, True);
    try
      SetLength(Result, Size);
      N := 0;
      while N < Length(Result) do
      begin
        K := D.Read(Result[N], Length(Result) - N);
        if K <= 0 then
          raise EZipException.Create('Invalid zip file: an entry ends early');
        Inc(N, K);
      end;
    finally
      D.Free;
    end;
  finally
    M.Free;
  end;
end;

{ TZipHeader }

function TZipHeader.GetUTF8Support: Boolean;
begin
  Result := Flag and $800 <> 0;
end;

procedure TZipHeader.SetUTF8Support(Value: Boolean);
begin
  if Value then
    Flag := Flag or $800
  else
    Flag := Flag and not $800;
end;

{ TZipFile }

constructor TZipFile.Create;
begin
  inherited Create;
  FFiles := TList<TZipHeader>.Create;
  FUTF8 := True;
end;

destructor TZipFile.Destroy;
begin
  Close;
  FFiles.Free;
  inherited Destroy;
end;

procedure TZipFile.Needs(Writing: Boolean);
begin
  if FMode = zmClosed then
    raise EZipException.Create('The zip file must be open');
  if Writing and (FMode = zmRead) then
    raise EZipException.Create('The zip file must be open for writing');
  if not Writing and (FMode = zmWrite) then
    raise EZipException.Create('The zip file must be open for reading');
end;

procedure TZipFile.Check(Index: Integer);
begin
  if (Index < 0) or (Index >= FFiles.Count) then
    raise EZipException.CreateFmt('The zip file has no entry %d', [Index]);
end;

procedure TZipFile.Open(const ZipFileName: string; OpenMode: TZipMode);
var
  F: TFileStream;
begin
  Close;
  if OpenMode = zmClosed then
    Exit;
  case OpenMode of
    zmRead: F := TFileStream.Create(ZipFileName, fmOpenRead or fmShareDenyWrite);
    zmReadWrite:
      if FileExists(ZipFileName) then
        F := TFileStream.Create(ZipFileName, fmOpenReadWrite)
      else
        F := TFileStream.Create(ZipFileName, fmCreate);
  else
    F := TFileStream.Create(ZipFileName, fmCreate);
  end;
  try
    Open(F, OpenMode);
  except
    F.Free;
    raise;
  end;
  FOwned := True;
end;

procedure TZipFile.Open(ZipFileStream: TStream; OpenMode: TZipMode);
begin
  Close;
  if OpenMode = zmClosed then
    Exit;
  FStream := ZipFileStream;
  FOwned := False;
  FStart := ZipFileStream.Position;
  FDirectory := FStart;
  FFiles.Clear;
  FComment := '';
  if (OpenMode = zmRead) or ((OpenMode = zmReadWrite) and (ZipFileStream.Size > FStart)) then
  try
    ReadDirectory;
  except
    FStream := nil;
    raise;
  end;
  FMode := OpenMode;
end;

procedure TZipFile.Close;
begin
  try
    if (FMode = zmWrite) or (FMode = zmReadWrite) then
      WriteDirectory;
  finally
    FMode := zmClosed;
    if FOwned then
      FStream.Free;
    FStream := nil;
    FOwned := False;
    FFiles.Clear;
    FComment := '';
  end;
end;

procedure TZipFile.ReadDirectory;
var
  B: TBytes;
  Size, At: Int64;
  I, N, Count: Integer;
  H: TZipHeader;
  Len: LongWord;

  procedure Bad;
  begin
    raise EZipException.Create('Invalid zip file');
  end;

  function Part(var P: Integer; Count: Integer): TBytes;
  begin
    if P + Count > Length(B) then
      Bad;
    Result := Copy(B, P, Count);
    Inc(P, Count);
  end;

begin
  { the end record, looked for from the end: a comment of up to 64 KB is after it }
  Size := FStream.Size - FStart;
  N := 65557;
  if Size < N then
    N := Size;
  if N < 22 then
    Bad;
  FStream.Position := FStart + Size - N;
  SetLength(B, N);
  FStream.ReadBuffer(B[0], N);
  I := N - 22;
  while (I >= 0) and not ((Get(B, I, 4) = EndSign) and (I + 22 + Integer(Get(B, I + 20, 2)) <= N)) do
    Dec(I);
  if I < 0 then
    Bad;
  Count := Get(B, I + 10, 2);
  Len := Get(B, I + 12, 4);
  At := Get(B, I + 16, 4);
  if (At = $FFFFFFFF) or (Len = $FFFFFFFF) then
    raise EZipException.Create('The zip file is a Zip64 one');
  FComment := TEncoding.UTF8.GetString(B, I + 22, Get(B, I + 20, 2));
  { (something may be before the zip: a program that takes itself out) }
  FStart := FStart + Size - N + I - Len - At;
  FDirectory := FStart + At;
  if (FDirectory < 0) or (Len > Size) then
    Bad;
  FStream.Position := FDirectory;
  SetLength(B, Len);
  if Len > 0 then
    FStream.ReadBuffer(B[0], Len);
  N := 0;
  for I := 1 to Count do
  begin
    if (N + 46 > Length(B)) or (Get(B, N, 4) <> CentralSign) then
      Bad;
    H.MadeByVersion := Get(B, N + 4, 2);
    H.RequiredVersion := Get(B, N + 6, 2);
    H.Flag := Get(B, N + 8, 2);
    H.CompressionMethod := Get(B, N + 10, 2);
    H.ModifiedDateTime := Get(B, N + 12, 4);
    H.CRC32 := Get(B, N + 16, 4);
    H.CompressedSize := Get(B, N + 20, 4);
    H.UncompressedSize := Get(B, N + 24, 4);
    H.FileNameLength := Get(B, N + 28, 2);
    H.ExtraFieldLength := Get(B, N + 30, 2);
    H.FileCommentLength := Get(B, N + 32, 2);
    H.DiskNumberStart := Get(B, N + 34, 2);
    H.InternalAttributes := Get(B, N + 36, 2);
    H.ExternalAttributes := Get(B, N + 38, 4);
    H.LocalHeaderOffset := Get(B, N + 42, 4);
    Inc(N, 46);
    H.FileName := Part(N, H.FileNameLength);
    H.ExtraField := Part(N, H.ExtraFieldLength);
    H.FileComment := Part(N, H.FileCommentLength);
    FFiles.Add(H);
  end;
end;

{ a local header (Central False) or a directory's entry }
function HeaderBytes(const H: TZipHeader; Central: Boolean): TBytes;
begin
  Result := nil;
  if Central then
  begin
    Put(Result, CentralSign, 4);
    Put(Result, H.MadeByVersion, 2);
  end
  else
    Put(Result, LocalSign, 4);
  Put(Result, H.RequiredVersion, 2);
  Put(Result, H.Flag, 2);
  Put(Result, H.CompressionMethod, 2);
  Put(Result, H.ModifiedDateTime, 4);
  Put(Result, H.CRC32, 4);
  Put(Result, H.CompressedSize, 4);
  Put(Result, H.UncompressedSize, 4);
  Put(Result, Length(H.FileName), 2);
  if Central then
  begin
    Put(Result, Length(H.ExtraField), 2);
    Put(Result, Length(H.FileComment), 2);
    Put(Result, 0, 2);
    Put(Result, H.InternalAttributes, 2);
    Put(Result, H.ExternalAttributes, 4);
    Put(Result, H.LocalHeaderOffset, 4);
    Result := Result + H.FileName + H.ExtraField + H.FileComment;
  end
  else
  begin
    Put(Result, 0, 2);
    Result := Result + H.FileName;
  end;
end;

procedure TZipFile.WriteDirectory;
var
  I: Integer;
  B, C: TBytes;
  Len: Int64;
begin
  FStream.Position := FDirectory;
  for I := 0 to FFiles.Count - 1 do
  begin
    B := HeaderBytes(FFiles[I], True);
    FStream.WriteBuffer(B[0], Length(B));
  end;
  Len := FStream.Position - FDirectory;
  C := TEncoding.UTF8.GetBytes(FComment);
  if Length(C) > 65535 then
    SetLength(C, 65535);
  B := nil;
  Put(B, EndSign, 4);
  Put(B, 0, 4);
  Put(B, FFiles.Count, 2);
  Put(B, FFiles.Count, 2);
  Put(B, Len, 4);
  Put(B, FDirectory - FStart, 4);
  Put(B, Length(C), 2);
  B := B + C;
  FStream.WriteBuffer(B[0], Length(B));
  if FStream.Size > FStream.Position then
    FStream.Size := FStream.Position;
end;

{ code page 437's upper half, as Unicode's }
const
  Dos: array[0..127] of Word = (
    $C7, $FC, $E9, $E2, $E4, $E0, $E5, $E7, $EA, $EB, $E8, $EF, $EE, $EC, $C4, $C5,
    $C9, $E6, $C6, $F4, $F6, $F2, $FB, $F9, $FF, $D6, $DC, $A2, $A3, $A5, $20A7, $192,
    $E1, $ED, $F3, $FA, $F1, $D1, $AA, $BA, $BF, $2310, $AC, $BD, $BC, $A1, $AB, $BB,
    $2591, $2592, $2593, $2502, $2524, $2561, $2562, $2556, $2555, $2563, $2551, $2557, $255D, $255C, $255B, $2510,
    $2514, $2534, $252C, $251C, $2500, $253C, $255E, $255F, $255A, $2554, $2569, $2566, $2560, $2550, $256C, $2567,
    $2568, $2564, $2565, $2559, $2558, $2552, $2553, $256B, $256A, $2518, $250C, $2588, $2584, $258C, $2590, $2580,
    $3B1, $DF, $393, $3C0, $3A3, $3C3, $B5, $3C4, $3A6, $398, $3A9, $3B4, $221E, $3C6, $3B5, $2229,
    $2261, $B1, $2265, $2264, $2320, $2321, $F7, $2248, $B0, $2219, $B7, $221A, $207F, $B2, $25A0, $A0);

{ a name or comment: UTF-8 where the entry says so, else DOS's }
function TextOf(const B: TBytes; Utf8: Boolean): string;
var
  I: Integer;
begin
  Result := '';
  if Utf8 then
    Exit(TEncoding.UTF8.GetString(B));
  for I := 0 to High(B) do
    if B[I] < 128 then
      Result := Result + Chr(B[I])
    else
      Result := Result + string(WideChar(Dos[B[I] - 128]));
end;

function TZipFile.NameOf(const H: TZipHeader): string;
begin
  Result := TextOf(H.FileName, H.Flag and $800 <> 0);
end;

function TZipFile.GetFileComment(Index: Integer): string;
begin
  Check(Index);
  Result := TextOf(FFiles[Index].FileComment, FFiles[Index].Flag and $800 <> 0);
end;

procedure TZipFile.SetFileComment(Index: Integer; Value: string);
var
  H: TZipHeader;
begin
  Needs(True);
  Check(Index);
  H := FFiles[Index];
  { (one flag says it of both) }
  H.FileName := TEncoding.UTF8.GetBytes(NameOf(H));
  H.FileNameLength := Length(H.FileName);
  H.UTF8Support := True;
  H.FileComment := TEncoding.UTF8.GetBytes(Value);
  H.FileCommentLength := Length(H.FileComment);
  FFiles[Index] := H;
end;

function TZipFile.GetFileCount: Integer;
begin
  if FMode = zmClosed then
    raise EZipException.Create('The zip file must be open');
  Result := FFiles.Count;
end;

function TZipFile.GetFileInfo(Index: Integer): TZipHeader;
begin
  Check(Index);
  Result := FFiles[Index];
end;

function TZipFile.GetFileName(Index: Integer): string;
begin
  Check(Index);
  Result := NameOf(FFiles[Index]);
end;

function TZipFile.GetFileNames: TArray<string>;
var
  I: Integer;
begin
  SetLength(Result, FFiles.Count);
  for I := 0 to FFiles.Count - 1 do
    Result[I] := NameOf(FFiles[I]);
end;

function TZipFile.GetFileInfos: TArray<TZipHeader>;
begin
  Result := FFiles.ToArray;
end;

function TZipFile.IndexOf(const FileName: string): Integer;
var
  I: Integer;
  S: string;
begin
  S := ToUpper(StringReplace(FileName, '\', '/', [rfReplaceAll]));
  for I := 0 to FFiles.Count - 1 do
    if ToUpper(NameOf(FFiles[I])) = S then
      Exit(I);
  Result := -1;
end;

{ where an entry's data starts: after its local header }
function TZipFile.DataAt(const H: TZipHeader): Int64;
var
  B: TBytes;
begin
  SetLength(B, 30);
  FStream.Position := FStart + H.LocalHeaderOffset;
  FStream.ReadBuffer(B[0], 30);
  if Get(B, 0, 4) <> LocalSign then
    raise EZipException.Create('Invalid zip file: an entry is not where the directory says');
  Result := FStart + Int64(H.LocalHeaderOffset) + 30 + Get(B, 26, 2) + Get(B, 28, 2);
end;

procedure TZipFile.Read(Index: Integer; out Bytes: TBytes);
var
  H: TZipHeader;
  B: TBytes;
begin
  Needs(False);
  Check(Index);
  H := FFiles[Index];
  if H.Flag and 1 <> 0 then
    raise EZipException.Create('The zip file''s entry is encrypted');
  FStream.Position := DataAt(H);
  if H.CompressedSize > FStream.Size then
    raise EZipException.Create('Invalid zip file: an entry ends early');
  SetLength(B, H.CompressedSize);
  if Length(B) > 0 then
    FStream.ReadBuffer(B[0], Length(B));
  case H.CompressionMethod of
    Ord(zcStored): Bytes := B;
    Ord(zcDeflate): Bytes := Inflated(B, H.UncompressedSize);
  else
    raise EZipException.CreateFmt('The compression method %d is not supported', [H.CompressionMethod]);
  end;
  if CrcOf(Bytes) <> H.CRC32 then
    raise EZipException.Create('Invalid zip file: an entry''s checksum is wrong');
  if Assigned(FOnProgress) then
    FOnProgress(Self, NameOf(H), H, H.UncompressedSize);
end;

procedure TZipFile.Read(const FileName: string; out Bytes: TBytes);
var
  I: Integer;
begin
  Needs(False);
  I := IndexOf(FileName);
  if I < 0 then
    raise EZipFileNotFoundException.CreateFmt('The zip file has no file %s', [FileName]);
  Read(I, Bytes);
end;

procedure TZipFile.Read(Index: Integer; out Stream: TStream; out LocalHeader: TZipHeader);
var
  B: TBytes;
begin
  Read(Index, B);
  LocalHeader := FFiles[Index];
  Stream := TMemoryStream.Create;
  if Length(B) > 0 then
    Stream.WriteBuffer(B[0], Length(B));
  Stream.Position := 0;
end;

procedure TZipFile.Read(const FileName: string; out Stream: TStream; out LocalHeader: TZipHeader);
var
  I: Integer;
begin
  Needs(False);
  I := IndexOf(FileName);
  if I < 0 then
    raise EZipFileNotFoundException.CreateFmt('The zip file has no file %s', [FileName]);
  Read(I, Stream, LocalHeader);
end;

{ whether a name stays inside the folder it goes to }
function Inside(const Name: string): Boolean;
var
  S: string;
begin
  S := '/' + StringReplace(Name, '\', '/', [rfReplaceAll]) + '/';
  Result := (Pos('/../', S) = 0) and not ((Name <> '') and (Name[1] in ['/', '\'])) and (Pos(':', Name) = 0);
end;

procedure TZipFile.Extract(Index: Integer; const Path: string; CreateSubdirs: Boolean);
var
  S, Full: string;
  B: TBytes;
  D: TDateTime;
begin
  Needs(False);
  Check(Index);
  S := NameOf(FFiles[Index]);
  if not Inside(S) then
    raise EZipException.CreateFmt('The entry %s would go outside the folder', [S]);
  if PathDelim <> '/' then
    S := StringReplace(S, '/', PathDelim, [rfReplaceAll]);
  if not CreateSubdirs then
    S := TPath.GetFileName(S);
  Full := TPath.Combine(Path, S);
  if (S = '') or (S[Length(S)] = PathDelim) then
  begin
    { a folder's own entry }
    if (S <> '') and CreateSubdirs then
      TDirectory.CreateDirectory(Full);
    Exit;
  end;
  Read(Index, B);
  if TPath.GetDirectoryName(Full) <> '' then
    TDirectory.CreateDirectory(TPath.GetDirectoryName(Full));
  TFile.WriteAllBytes(Full, B);
  D := FileDateToDateTime(LongInt(FFiles[Index].ModifiedDateTime));
  if D > 0 then
    TFile.SetLastWriteTime(Full, D);
end;

procedure TZipFile.Extract(const FileName: string; const Path: string; CreateSubdirs: Boolean);
var
  I: Integer;
begin
  Needs(False);
  I := IndexOf(FileName);
  if I < 0 then
    raise EZipFileNotFoundException.CreateFmt('The zip file has no file %s', [FileName]);
  Extract(I, Path, CreateSubdirs);
end;

procedure TZipFile.ExtractAll(const Path: string);
var
  I: Integer;
begin
  Needs(False);
  for I := 0 to FFiles.Count - 1 do
    Extract(I, Path, True);
end;

procedure TZipFile.Add(Data: TStream; const ArchiveFileName: string; Compression: TZipCompression; AExternalAttributes: UInt32);
var
  H: TZipHeader;
  B, C: TBytes;
  I: Integer;
  Name: string;
begin
  Needs(True);
  if not (Compression in [zcStored, zcDeflate]) then
    raise EZipException.CreateFmt('The compression method %d is not supported', [Ord(Compression)]);
  if FFiles.Count >= 65535 then
    raise EZipException.Create('The zip file is full');
  SetLength(B, Data.Size - Data.Position);
  if Length(B) > 0 then
    Data.ReadBuffer(B[0], Length(B));
  Name := StringReplace(ArchiveFileName, '\', '/', [rfReplaceAll]);
  H.MadeByVersion := 20;
  H.RequiredVersion := 20;
  H.Flag := 0;
  for I := 1 to Length(Name) do
    if Ord(Name[I]) > 127 then
      H.Flag := $800;
  H.CRC32 := CrcOf(B);
  H.UncompressedSize := Length(B);
  C := B;
  if (Compression = zcDeflate) and (Length(B) > 0) then
  begin
    C := Deflated(B);
    { (what gets no smaller is stored) }
    if Length(C) >= Length(B) then
    begin
      C := B;
      Compression := zcStored;
    end;
  end
  else
    Compression := zcStored;
  H.CompressionMethod := Ord(Compression);
  H.CompressedSize := Length(C);
  H.ModifiedDateTime := LongWord(DateTimeToFileDate(Now));
  if Data is TFileStream then
    H.ModifiedDateTime := LongWord(DateTimeToFileDate(TFile.GetLastWriteTime(TFileStream(Data).FileName)));
  H.DiskNumberStart := 0;
  H.InternalAttributes := 0;
  H.ExternalAttributes := AExternalAttributes;
  H.LocalHeaderOffset := LongWord(FDirectory - FStart);
  H.FileName := TEncoding.UTF8.GetBytes(Name);
  H.FileNameLength := Length(H.FileName);
  H.ExtraField := nil;
  H.ExtraFieldLength := 0;
  H.FileComment := nil;
  H.FileCommentLength := 0;
  FStream.Position := FDirectory;
  B := HeaderBytes(H, False);
  FStream.WriteBuffer(B[0], Length(B));
  if Length(C) > 0 then
    FStream.WriteBuffer(C[0], Length(C));
  FDirectory := FStream.Position;
  FFiles.Add(H);
  if Assigned(FOnProgress) then
    FOnProgress(Self, Name, H, H.UncompressedSize);
end;

procedure TZipFile.Add(Data: TBytes; const ArchiveFileName: string; Compression: TZipCompression);
var
  M: TBytesStream;
begin
  M := TBytesStream.Create(Data);
  try
    Add(M, ArchiveFileName, Compression, 0);
  finally
    M.Free;
  end;
end;

procedure TZipFile.Add(const FileName: string; const ArchiveFileName: string; Compression: TZipCompression);
var
  F: TFileStream;
  Name: string;
begin
  Needs(True);
  Name := ArchiveFileName;
  if Name = '' then
    Name := TPath.GetFileName(FileName);
  F := TFileStream.Create(FileName, fmOpenRead or fmShareDenyWrite);
  try
    Add(F, Name, Compression, 0);
  finally
    F.Free;
  end;
end;

class function TZipFile.GetZipFileInfos(const AZipFileName: string): TArray<TZipHeader>;
var
  Z: TZipFile;
begin
  Z := TZipFile.Create;
  try
    Z.Open(AZipFileName, zmRead);
    Result := Z.FileInfos;
  finally
    Z.Free;
  end;
end;

class function TZipFile.IsValid(AStream: TStream): Boolean;
var
  Z: TZipFile;
  P: Int64;
begin
  P := AStream.Position;
  Z := TZipFile.Create;
  try
    try
      Z.Open(AStream, zmRead);
      Result := True;
    except
      on Exception do
        Result := False;
    end;
  finally
    Z.Free;
    AStream.Position := P;
  end;
end;

class function TZipFile.IsValid(const ZipFileName: string): Boolean;
var
  F: TFileStream;
begin
  Result := False;
  if not FileExists(ZipFileName) then
    Exit;
  F := TFileStream.Create(ZipFileName, fmOpenRead or fmShareDenyWrite);
  try
    Result := IsValid(F);
  finally
    F.Free;
  end;
end;

class procedure TZipFile.ExtractZipFile(const ZipFileName: string; const Path: string; ZipProgress: TZipProgressEvent);
var
  Z: TZipFile;
begin
  Z := TZipFile.Create;
  try
    Z.OnProgress := ZipProgress;
    Z.Open(ZipFileName, zmRead);
    Z.ExtractAll(Path);
  finally
    Z.Free;
  end;
end;

class procedure TZipFile.ZipDirectoryContents(const ZipFileName: string; const Path: string; Compression: TZipCompression;
  ZipProgress: TZipProgressEvent);
var
  Z: TZipFile;
  S, Root, Own: string;
begin
  Root := IncludeTrailingPathDelimiter(Path);
  Own := ExpandFileName(ZipFileName);
  Z := TZipFile.Create;
  try
    Z.OnProgress := ZipProgress;
    Z.Open(ZipFileName, zmWrite);
    for S in TDirectory.GetFiles(Root, '*', TSearchOption.soAllDirectories) do
      { (the zip itself may be in there) }
      if not SameFileName(ExpandFileName(S), Own) then
        Z.Add(S, Copy(S, Length(Root) + 1, MaxInt), Compression);
  finally
    Z.Free;
  end;
end;

end.
