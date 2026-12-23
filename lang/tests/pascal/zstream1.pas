program zstream1;
// not: tos (it stops with an error on the Atari part way, in zlib-ng with larger data: open, doc\pascal-libs-plan.md)

{ Free Pascal's zstream unit: TCompressionStream and TDecompressionStream round trips (0 bytes to 1 MB, every level,
  zlib format and raw deflate), reading in pieces, seeking, corrupt and cut-off data, TGZFileStream on a file.
  Compressed sizes and bytes differ between zlib implementations, so only what the data decompresses to is shown. }

uses
  SysUtils, Classes, zstream, paszlib;

var
  Seed: Cardinal;
  Progressed: Integer;

type
  TCounter = class
    procedure Tick(Sender: TObject);
  end;

procedure TCounter.Tick(Sender: TObject);
begin
  Inc(Progressed);
end;

function NextRandom: Cardinal;
begin
  Seed := Seed * 1103515245 + 12345;
  Result := (Seed shr 16) and $7FFF;
end;

{ N bytes: runs of words, of one byte repeated and of noise (made in an array: a string written a character at a
  time is slow in gxPascal) }
function MakeData(N: Integer): string;
const
  Words: array[0..5] of string = ('zlib ', 'deflate ', 'Pascal ', 'stream ', 'gxPascal ', 'data ');
var
  B: array of Byte;
  I, K, Run: Integer;
  W: string;
  C: Byte;
begin
  SetLength(B, N + 1);
  I := 0;
  while I < N do
  begin
    Run := 1 + Integer(NextRandom mod 200);
    case NextRandom mod 3 of
      0:
        for K := 1 to Run do
        begin
          W := Words[NextRandom mod 6];
          if I >= N then
            Break;
          B[I] := Ord(W[1 + (K mod Length(W))]);
          Inc(I);
        end;
      1:
        begin
          C := NextRandom mod 256;
          for K := 1 to Run do
            if I < N then
            begin
              B[I] := C;
              Inc(I);
            end;
        end;
    else
      for K := 1 to Run do
        if I < N then
        begin
          B[I] := NextRandom mod 256;
          Inc(I);
        end;
    end;
  end;
  SetLength(Result, N);
  if N > 0 then
    Move(B[0], Result[1], N);
end;

function Crc(const S: string): string;
begin
  if S = '' then
    Result := HexStr(crc32(0, nil, 0), 8)
  else
    Result := HexStr(crc32(0, @S[1], Length(S)), 8);
end;

function Compress(const S: string; Level: Tcompressionlevel; Raw: Boolean): TMemoryStream;
var
  C: TCompressionStream;
  I, N: Integer;
begin
  Result := TMemoryStream.Create;
  C := TCompressionStream.Create(Level, Result, Raw);
  try
    { written in pieces of growing size }
    I := 1;
    N := 1;
    while I <= Length(S) do
    begin
      if I + N - 1 > Length(S) then
        N := Length(S) - I + 1;
      C.WriteBuffer(S[I], N);
      Inc(I, N);
      N := N * 2 + 1;
    end;
  finally
    C.Free;
  end;
  Result.Position := 0;
end;

function Decompress(M: TStream; Raw: Boolean; Piece: Integer): string;
var
  D: TDecompressionStream;
  Buf: array of Byte;
  N: Integer;
begin
  Result := '';
  SetLength(Buf, Piece);
  D := TDecompressionStream.Create(M, Raw);
  try
    repeat
      N := D.Read(Buf[0], Piece);
      if N > 0 then
      begin
        SetLength(Result, Length(Result) + N);
        Move(Buf[0], Result[Length(Result) - N + 1], N);
      end;
    until N = 0;
  finally
    D.Free;
  end;
end;

procedure RoundTrips;
const
  Sizes: array[0..5] of Integer = (0, 1, 100, 4097, 65536, 1048576);
  LevelNames: array[Tcompressionlevel] of string = ('clnone', 'clfastest', 'cldefault', 'clmax');
var
  I: Integer;
  L: Tcompressionlevel;
  Raw: Boolean;
  S, T: string;
  M: TMemoryStream;
begin
  WriteLn('-- round trips');
  for I := 0 to High(Sizes) do
  begin
    Seed := 1000 + I;
    S := MakeData(Sizes[I]);
    WriteLn(Sizes[I], ' bytes, crc ', Crc(S));
    for L := Low(Tcompressionlevel) to High(Tcompressionlevel) do
      for Raw := False to True do
      begin
        if (Sizes[I] = 1048576) and (L in [clnone, clfastest]) then
          Continue;
        M := Compress(S, L, Raw);
        try
          T := Decompress(M, Raw, 1000 + 7 * I);
          WriteLn('  ', LevelNames[L], ' raw=', Raw, ': ', Length(T), ' ', T = S, ' ', Crc(T));
        finally
          M.Free;
        end;
      end;
  end;
end;

procedure ReadExact;
var
  S, T: string;
  M: TMemoryStream;
  D: TDecompressionStream;
  Buf: array[0..99] of Char;
  N: Integer;
begin
  WriteLn('-- exact reads');
  Seed := 7;
  S := MakeData(5000);
  M := Compress(S, cldefault, False);
  D := TDecompressionStream.Create(M);
  try
    SetLength(T, 5000);
    D.ReadBuffer(T[1], 5000);
    WriteLn('ReadBuffer 5000: ', T = S, ' position ', D.Position);
    N := D.Read(Buf, 100);
    WriteLn('read past the end: ', N);
    N := D.Read(Buf, 100);
    WriteLn('and again: ', N);
  finally
    D.Free;
    M.Free;
  end;
end;

{ (Free Pascal 3.2.2's TDecompressionStream inflates what it skips into its own input buffer, so its forward seeks
  go wrong once the compressed data is more than a little: the data here stays small) }
procedure SeekTo(D: TDecompressionStream; const S, Name: string; Offset: Int64; Origin: TSeekOrigin);
var
  P: Int64;
  T: string;
begin
  P := D.Seek(Offset, Origin);
  SetLength(T, 5);
  D.ReadBuffer(T[1], 5);
  WriteLn(Name, ': ', P, ' ', T = Copy(S, P + 1, 5), ' position ', D.Position);
end;

procedure Seeking;
var
  S: string;
  M: TMemoryStream;
  C: TCompressionStream;
  D: TDecompressionStream;
  V, W: LongWord;
  I, K: Integer;
begin
  WriteLn('-- seeking');
  V := $123456;
  M := TMemoryStream.Create;
  C := TCompressionStream.Create(clmax, M);
  C.WriteBuffer(V, 4);
  C.Free;
  M.Position := 0;
  D := TDecompressionStream.Create(M);
  try
    D.ReadBuffer(W, 4);
    WriteLn('read: ', W = V, ' position ', D.Position);
    D.Seek(0, soBeginning);
    WriteLn('seek 0: position ', D.Position);
    D.ReadBuffer(W, 4);
    WriteLn('read: ', W = V, ' position ', D.Position);
    D.Seek(-4, soCurrent);
    WriteLn('seek -4: position ', D.Position);
    D.ReadBuffer(W, 4);
    WriteLn('read: ', W = V, ' position ', D.Position);
    D.Seek(4, soBeginning);
    WriteLn('seek 4: position ', D.Position);
  finally
    D.Free;
    M.Free;
  end;
  for I := 1 to 3 do
  begin
    SetLength(S, 60 * I);
    for K := 1 to Length(S) do
      S[K] := Chr(65 + K mod 26);
    M := TMemoryStream.Create;
    C := TCompressionStream.Create(cldefault, M, True);
    C.WriteBuffer(S[1], Length(S));
    C.Free;
    M.Position := 0;
    D := TDecompressionStream.Create(M, True);
    try
      WriteLn(Length(S), ' bytes:');
      SeekTo(D, S, '  seek 10', 10, soBeginning);
      SeekTo(D, S, '  seek +5', 5, soCurrent);
      SeekTo(D, S, '  seek 0', 0, soBeginning);
      SeekTo(D, S, '  seek 30', 30, soBeginning);
      SeekTo(D, S, '  seek -10', -10, soCurrent);
    finally
      D.Free;
      M.Free;
    end;
  end;
end;

procedure SeekErrors;
var
  M: TMemoryStream;
  D: TDecompressionStream;
begin
  WriteLn('-- seek errors');
  Seed := 5;
  M := Compress(MakeData(1000), cldefault, True);
  D := TDecompressionStream.Create(M, True);
  try
    try
      D.Seek(-1, soBeginning);
      WriteLn('no error');
    except
      on E: Exception do
        WriteLn('seek -1: ', E.ClassName);
    end;
    try
      D.Seek(0, soEnd);
      WriteLn('no error');
    except
      on E: Exception do
        WriteLn('seek from the end: ', E.ClassName);
    end;
    try
      D.Seek(1001, soBeginning);
      WriteLn('no error');
    except
      on E: Exception do
        WriteLn('seek past the end: ', E.ClassName);
    end;
  finally
    D.Free;
    M.Free;
  end;
end;

function TryDecompress(const Data: string; Raw: Boolean): string;
var
  M: TMemoryStream;
begin
  M := TMemoryStream.Create;
  try
    if Data <> '' then
      M.WriteBuffer(Data[1], Length(Data));
    M.Position := 0;
    try
      Result := 'ok ' + IntToStr(Length(Decompress(M, Raw, 512)));
    except
      on E: Exception do
        Result := E.ClassName;
    end;
  finally
    M.Free;
  end;
end;

procedure BadData;
var
  S, Z: string;
  M: TMemoryStream;
begin
  WriteLn('-- bad data');
  WriteLn('not zlib: ', TryDecompress('not zlib data at all', False));
  Seed := 11;
  S := MakeData(20000);
  M := Compress(S, cldefault, False);
  try
    SetLength(Z, M.Size);
    M.ReadBuffer(Z[1], M.Size);
  finally
    M.Free;
  end;
  WriteLn('whole: ', TryDecompress(Z, False));
  WriteLn('cut in half: ', TryDecompress(Copy(Z, 1, Length(Z) div 2), False));
  Z[Length(Z)] := Chr(Ord(Z[Length(Z)]) xor $55);
  WriteLn('check value changed: ', TryDecompress(Z, False));
  WriteLn('empty: ', TryDecompress('', False));
end;

procedure Progress;
var
  S: string;
  M: TMemoryStream;
  C: TCompressionStream;
  D: TDecompressionStream;
  K: TCounter;
begin
  WriteLn('-- OnProgress');
  K := TCounter.Create;
  M := TMemoryStream.Create;
  try
    Seed := 3;
    S := MakeData(300000);
    Progressed := 0;
    C := TCompressionStream.Create(clfastest, M);
    C.OnProgress := K.Tick;
    C.WriteBuffer(S[1], Length(S));
    C.Free;
    WriteLn('compression progressed: ', Progressed > 0);
    M.Position := 0;
    Progressed := 0;
    D := TDecompressionStream.Create(M);
    D.OnProgress := K.Tick;
    SetLength(S, 300000);
    D.ReadBuffer(S[1], 300000);
    D.Free;
    WriteLn('decompression progressed: ', Progressed > 0);
  finally
    M.Free;
    K.Free;
  end;
end;

procedure GZFile(const Dir: string);
var
  S, T: string;
  G: TGZFileStream;
  N: Integer;
  Name: string;
begin
  WriteLn('-- TGZFileStream');
  Name := Dir + PathDelim + 'data.gz';
  Seed := 42;
  S := MakeData(200000);
  G := TGZFileStream.Create(Name, gzopenwrite);
  try
    G.WriteBuffer(S[1], 100000);
    G.WriteBuffer(S[100001], 100000);
  finally
    G.Free;
  end;
  WriteLn('written: ', FileExists(Name));
  G := TGZFileStream.Create(Name, gzopenread);
  try
    SetLength(T, 300000);
    N := G.Read(T[1], 300000);
    SetLength(T, N);
    WriteLn('read back: ', N, ' ', T = S);
    G.Seek(1000, soBeginning);
    SetLength(T, 20);
    G.ReadBuffer(T[1], 20);
    WriteLn('seek 1000: ', T = Copy(S, 1001, 20), ' position ', G.Position);
    try
      G.Write(S[1], 1);
      WriteLn('no error');
    except
      on E: Exception do
        WriteLn('write to a file read: ', E.ClassName);
    end;
  finally
    G.Free;
  end;
  try
    G := TGZFileStream.Create(Dir + PathDelim + 'missing.gz', gzopenread);
    G.Free;
    WriteLn('no error');
  except
    on E: Exception do
      WriteLn('missing file: ', E.ClassName);
  end;
  DeleteFile(Name);
end;

procedure Errors;
var
  M: TMemoryStream;
  C: TCompressionStream;
  D: TDecompressionStream;
  B: Byte;
begin
  WriteLn('-- the wrong direction');
  M := TMemoryStream.Create;
  try
    C := TCompressionStream.Create(cldefault, M);
    try
      try
        C.Read(B, 1);
        WriteLn('no error');
      except
        on E: Exception do
          WriteLn('read from a compression stream: ', E.ClassName);
      end;
    finally
      C.Free;
    end;
    M.Position := 0;
    D := TDecompressionStream.Create(M);
    try
      try
        D.Write(B, 1);
        WriteLn('no error');
      except
        on E: Exception do
          WriteLn('write to a decompression stream: ', E.ClassName);
      end;
    finally
      D.Free;
    end;
  finally
    M.Free;
  end;
  WriteLn('EDecompressionError is an EZlibError: ', EDecompressionError.InheritsFrom(EZlibError));
  WriteLn('EZlibError is an EStreamError: ', EZlibError.InheritsFrom(EStreamError));
end;

const
  Dir = 'zstream1.tmp';

begin
  RoundTrips;
  ReadExact;
  Seeking;
  SeekErrors;
  BadData;
  Progress;
  if not DirectoryExists(Dir) then
    CreateDir(Dir);
  GZFile(Dir);
  RemoveDir(Dir);
  WriteLn('folder removed: ', not DirectoryExists(Dir));
  Errors;
end.
