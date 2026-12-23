program zlib1;
// not: tos (it stops with an error on the Atari part way, in zlib-ng with larger data: open, doc\pascal-libs-plan.md)

{ Free Pascal's zlib unit (the zlib C library's API): checksums, compress and uncompress, deflate and inflate on a
  z_stream in pieces (zlib, raw and gzip formats), the error codes, .gz files. Only what doesn't depend on the
  zlib version is shown: compressed sizes and bytes are not. (Free Pascal links zlib1.dll / libz for this unit.) }

uses
  SysUtils, zlib;

const
  WBITS = 15;     { zlib's largest window: 32 KB }

var
  Seed: Cardinal;

function NextRandom: Cardinal;
begin
  Seed := Seed * 1103515245 + 12345;
  Result := (Seed shr 16) and $7FFF;
end;

{ N bytes of text and noise }
function MakeData(N: Integer): string;
var
  B: array of Byte;
  I: Integer;
begin
  SetLength(B, N + 1);
  for I := 0 to N - 1 do
    if (I div 500) mod 2 = 0 then
      B[I] := Ord('a') + (I * 7 + I div 13) mod 26
    else
      B[I] := NextRandom mod 256;
  SetLength(Result, N);
  if N > 0 then
    Move(B[0], Result[1], N);
end;

function P(const S: string): pBytef;
begin
  if S = '' then
    Result := nil
  else
    Result := pBytef(PChar(S));
end;

function Hex(V: uLong): string;
begin
  Result := HexStr(Int64(V), 8);
end;

procedure Checksums;
var
  S: string;
  C: uLong;
begin
  WriteLn('-- checksums');
  S := '123456789';
  WriteLn('crc32 of nothing: ', Hex(crc32(0, nil, 0)));
  WriteLn('crc32 123456789: ', Hex(crc32(0, P(S), 9)));
  C := crc32(0, nil, 0);
  C := crc32(C, P(S), 4);
  C := crc32(C, pBytef(@S[5]), 5);
  WriteLn('crc32 in two parts: ', Hex(C));
  WriteLn('crc32_combine: ', Hex(crc32_combine(crc32(0, P(S), 4), crc32(0, pBytef(@S[5]), 5), 5)));
  S := 'The quick brown fox jumps over the lazy dog';
  WriteLn('crc32 fox: ', Hex(crc32(0, P(S), Length(S))));
  WriteLn('adler32 of nothing: ', Hex(adler32(0, nil, 0)));
  S := 'Wikipedia';
  WriteLn('adler32 Wikipedia: ', Hex(adler32(1, P(S), Length(S))));
  WriteLn('adler32_combine: ', Hex(adler32_combine(adler32(1, P(S), 3), adler32(1, pBytef(@S[4]), 6), 6)));
  Seed := 1;
  S := MakeData(100000);
  WriteLn('crc32 100000: ', Hex(crc32(0, P(S), Length(S))), ' adler32: ', Hex(adler32(1, P(S), Length(S))));
end;

procedure OneCall;
const
  Sizes: array[0..4] of Integer = (0, 1, 1000, 100000, 300000);
var
  I, R, Level: Integer;
  S, Z, U: string;
  ZL, UL: uLongf;
  Ok: Boolean;
begin
  WriteLn('-- compress and uncompress');
  for I := 0 to High(Sizes) do
  begin
    Seed := I + 10;
    S := MakeData(Sizes[I]);
    ZL := compressBound(Length(S));
    SetLength(Z, ZL);
    R := compress(P(Z), @ZL, P(S), Length(S));
    WriteLn(Sizes[I], ' bytes: compress ', R, ', within compressBound ', ZL <= compressBound(Length(S)));
    SetLength(Z, ZL);
    UL := Length(S) + 10;
    SetLength(U, UL);
    R := uncompress(P(U), @UL, P(Z), ZL);
    SetLength(U, UL);
    WriteLn('  uncompress ', R, ': ', UL, ' ', U = S);
  end;
  Seed := 77;
  S := MakeData(20000);
  Ok := True;
  for Level := 0 to 9 do
  begin
    ZL := compressBound(Length(S));
    SetLength(Z, ZL);
    R := compress2(P(Z), @ZL, P(S), Length(S), Level);
    UL := Length(S);
    SetLength(U, UL);
    if (R <> Z_OK) or (uncompress(P(U), @UL, P(Z), ZL) <> Z_OK) or (UL <> uLongf(Length(S))) or (U <> S) then
      Ok := False;
  end;
  WriteLn('compress2 levels 0 to 9 round trip: ', Ok);
  ZL := compressBound(Length(S));
  SetLength(Z, ZL);
  WriteLn('compress2 level 10: ', compress2(P(Z), @ZL, P(S), Length(S), 10));
end;

procedure OneCallErrors;
var
  S, Z, U: string;
  ZL, UL: uLongf;
begin
  WriteLn('-- errors');
  Seed := 5;
  S := MakeData(5000);
  ZL := compressBound(Length(S));
  SetLength(Z, ZL);
  compress(P(Z), @ZL, P(S), Length(S));
  SetLength(Z, ZL);
  UL := 100;
  SetLength(U, 5000);
  WriteLn('output too small: ', uncompress(P(U), @UL, P(Z), ZL));
  UL := 5000;
  WriteLn('input cut short: ', uncompress(P(U), @UL, P(Z), ZL div 2));
  U := 'this is not zlib data';
  UL := 5000;
  SetLength(S, 5000);
  WriteLn('not zlib data: ', uncompress(P(S), @UL, P(U), Length(U)));
  Z[ZL] := Chr(Ord(Z[ZL]) xor 1);
  UL := 5000;
  WriteLn('check value changed: ', uncompress(P(S), @UL, P(Z), ZL));
  ZL := 5;
  SetLength(Z, 10);
  WriteLn('compress output too small: ', compress(P(Z), @ZL, P(S), Length(S)));
  WriteLn('zError(Z_DATA_ERROR): ', StrPas(zError(Z_DATA_ERROR)));
  WriteLn('zError(Z_BUF_ERROR): ', StrPas(zError(Z_BUF_ERROR)));
  WriteLn('zError(Z_STREAM_END): ', StrPas(zError(Z_STREAM_END)));
end;

{ deflate in pieces: Input fed In bytes at a time, the output taken Out bytes at a time }
function DeflatePieces(const Input: string; Level, Bits, InPiece, OutPiece: Integer; out Check: uLong): string;
var
  Z: z_stream;
  Buf: array of Byte;
  Pos, N, R, Flush, Got: Integer;
begin
  Result := '';
  SetLength(Buf, OutPiece);
  FillChar(Z, SizeOf(Z), 0);
  R := deflateInit2(Z, Level, Z_DEFLATED, Bits, 8, Z_DEFAULT_STRATEGY);
  if R <> Z_OK then
  begin
    WriteLn('deflateInit2: ', R);
    Exit;
  end;
  Pos := 1;
  repeat
    N := Length(Input) - Pos + 1;
    if N > InPiece then
      N := InPiece;
    Z.next_in := P(Input);
    if N > 0 then
      Z.next_in := pBytef(@Input[Pos]);
    Z.avail_in := N;
    Inc(Pos, N);
    if Pos > Length(Input) then
      Flush := Z_FINISH
    else
      Flush := Z_NO_FLUSH;
    repeat
      Z.next_out := pBytef(@Buf[0]);
      Z.avail_out := OutPiece;
      R := deflate(Z, Flush);
      Got := OutPiece - Integer(Z.avail_out);
      if Got > 0 then
      begin
        SetLength(Result, Length(Result) + Got);
        Move(Buf[0], Result[Length(Result) - Got + 1], Got);
      end;
    until Z.avail_out <> 0;
  until Flush = Z_FINISH;
  if R <> Z_STREAM_END then
    WriteLn('deflate ended with ', R);
  if Z.total_in <> uLong(Length(Input)) then
    WriteLn('total_in ', Z.total_in);
  if Z.total_out <> uLong(Length(Result)) then
    WriteLn('total_out ', Z.total_out);
  Check := Z.adler;
  R := deflateEnd(Z);
  if R <> Z_OK then
    WriteLn('deflateEnd: ', R);
end;

function InflatePieces(const Input: string; Bits, InPiece, OutPiece: Integer; out Check: uLong; out Code: Integer): string;
var
  Z: z_stream;
  Buf: array of Byte;
  Pos, N, Got: Integer;
begin
  Result := '';
  SetLength(Buf, OutPiece);
  FillChar(Z, SizeOf(Z), 0);
  Code := inflateInit2(Z, Bits);
  if Code <> Z_OK then
    Exit;
  Pos := 1;
  repeat
    N := Length(Input) - Pos + 1;
    if N > InPiece then
      N := InPiece;
    if N <= 0 then
      Break;
    Z.next_in := pBytef(@Input[Pos]);
    Z.avail_in := N;
    Inc(Pos, N);
    repeat
      Z.next_out := pBytef(@Buf[0]);
      Z.avail_out := OutPiece;
      Code := inflate(Z, Z_NO_FLUSH);
      Got := OutPiece - Integer(Z.avail_out);
      if Got > 0 then
      begin
        SetLength(Result, Length(Result) + Got);
        Move(Buf[0], Result[Length(Result) - Got + 1], Got);
      end;
    until (Z.avail_out <> 0) or (Code <> Z_OK);
    if Code = Z_BUF_ERROR then      { (no progress: the next piece of input is needed) }
      Code := Z_OK;
  until Code <> Z_OK;
  if (Code = Z_STREAM_END) and (Z.total_out <> uLong(Length(Result))) then
    WriteLn('total_out ', Z.total_out);
  Check := Z.adler;
  inflateEnd(Z);
end;

procedure Streams;
const
  Formats: array[0..2] of string = ('zlib', 'raw', 'gzip');
  Bits: array[0..2] of Integer = (WBITS, -WBITS, WBITS + 16);
var
  S, Z, U: string;
  F, Code: Integer;
  C1, C2: uLong;
begin
  WriteLn('-- deflate and inflate in pieces');
  Seed := 3;
  S := MakeData(250000);
  WriteLn('data: ', Length(S), ' crc32 ', Hex(crc32(0, P(S), Length(S))), ' adler32 ',
    Hex(adler32(1, P(S), Length(S))));
  for F := 0 to 2 do
  begin
    Z := DeflatePieces(S, Z_DEFAULT_COMPRESSION, Bits[F], 7000, 1000, C1);
    U := InflatePieces(Z, Bits[F], 3000, 777, C2, Code);
    Write(Formats[F], ': inflate ', Code, ', ', Length(U), ' ', U = S);
    if F = 0 then
      Write(', deflate''s adler ', Hex(C1), ', inflate''s ', Hex(C2))
    else if F = 2 then
      Write(', deflate''s crc ', Hex(C1), ', inflate''s ', Hex(C2));
    WriteLn;
    if F = 2 then
    begin
      { zlib and gzip told apart by inflate (windowBits + 32) }
      U := InflatePieces(Z, WBITS + 32, 100000, 100000, C2, Code);
      WriteLn('gzip found by itself: ', Code, ' ', U = S);
    end;
  end;
  Z := DeflatePieces(S, Z_BEST_SPEED, WBITS, 250000, 500000, C1);
  U := InflatePieces(Z, WBITS + 32, 1, 1, C2, Code);
  WriteLn('a byte at a time: ', Code, ' ', U = S);
  Z := DeflatePieces('', Z_DEFAULT_COMPRESSION, WBITS, 10, 10, C1);
  U := InflatePieces(Z, WBITS, 10, 10, C2, Code);
  WriteLn('nothing: ', Code, ' ', Length(U), ' adler ', Hex(C1));
end;

procedure StreamErrors;
var
  Z: z_stream;
  S: string;
  Buf: array[0..99] of Byte;
  R: Integer;
begin
  WriteLn('-- stream errors');
  FillChar(Z, SizeOf(Z), 0);
  WriteLn('deflateInit level 42: ', deflateInit(Z, 42));
  FillChar(Z, SizeOf(Z), 0);
  WriteLn('deflateInit2 windowBits 3: ', deflateInit2(Z, 6, Z_DEFLATED, 3, 8, 0));
  FillChar(Z, SizeOf(Z), 0);
  WriteLn('inflateEnd without inflateInit: ', inflateEnd(Z));
  WriteLn('deflate without deflateInit: ', deflate(Z, Z_FINISH));
  FillChar(Z, SizeOf(Z), 0);
  WriteLn('inflateInit: ', inflateInit(Z));
  S := 'not zlib';
  Z.next_in := P(S);
  Z.avail_in := Length(S);
  Z.next_out := pBytef(@Buf[0]);
  Z.avail_out := SizeOf(Buf);
  R := inflate(Z, Z_NO_FLUSH);
  Write('inflate of text: ', R);
  if Z.msg <> nil then
    Write(' (', StrPas(PChar(Z.msg)), ')');
  WriteLn;
  WriteLn('inflateEnd: ', inflateEnd(Z));
  FillChar(Z, SizeOf(Z), 0);
  deflateInit(Z, 6);
  Z.next_in := P(S);
  Z.avail_in := Length(S);
  Z.next_out := pBytef(@Buf[0]);
  Z.avail_out := SizeOf(Buf);
  WriteLn('deflate Z_FINISH: ', deflate(Z, Z_FINISH));
  WriteLn('and again: ', deflate(Z, Z_FINISH));
  WriteLn('deflateReset: ', deflateReset(Z), ' total_in ', Z.total_in);
  WriteLn('deflateEnd: ', deflateEnd(Z));
  FillChar(Z, SizeOf(Z), 0);
  deflateInit(Z, 6);
  WriteLn('deflateBound(1000) >= 1000: ', deflateBound(Z, 1000) >= 1000);
  deflateEnd(Z);
end;

procedure GzFiles(const Dir: string);
var
  F: gzFile;
  Name, S, T: string;
  Line: array[0..99] of Char;
  N: Integer;
begin
  WriteLn('-- .gz files');
  Name := Dir + '/test.gz';
  Seed := 9;
  S := MakeData(30000);
  F := gzopen(PChar(Name), 'wb9');
  WriteLn('gzopen to write: ', F <> nil);
  gzputs(F, pBytef(PChar('first line'#10)));
  gzputs(F, pBytef(PChar('second line'#10)));
  WriteLn('gzwrite: ', gzwrite(F, P(S), Length(S)));
  WriteLn('gzclose: ', gzclose(F));
  F := gzopen(PChar(Name), 'rb');
  WriteLn('gzopen to read: ', F <> nil);
  gzgets(F, pBytef(@Line[0]), SizeOf(Line));
  WriteLn('gzgets: ', TrimRight(StrPas(Line)));
  gzgets(F, pBytef(@Line[0]), SizeOf(Line));
  WriteLn('gzgets: ', TrimRight(StrPas(Line)));
  WriteLn('gzeof: ', gzeof(F));
  SetLength(T, 40000);
  N := gzread(F, P(T), 40000);
  SetLength(T, N);
  WriteLn('gzread: ', N, ' ', T = S);
  WriteLn('gzeof: ', gzeof(F));
  WriteLn('gzclose: ', gzclose(F));
  F := gzopen(PChar(Dir + '/missing.gz'), 'rb');
  WriteLn('gzopen of a missing file: ', F <> nil);
  DeleteFile(Name);
end;

const
  Dir = 'zlib1.tmp';

begin
  WriteLn('zlibVersion: ', Length(StrPas(zlibVersion)) > 0);
  Checksums;
  OneCall;
  OneCallErrors;
  Streams;
  StreamErrors;
  if not DirectoryExists(Dir) then
    CreateDir(Dir);
  GzFiles(Dir);
  RemoveDir(Dir);
  WriteLn('folder removed: ', not DirectoryExists(Dir));
end.
