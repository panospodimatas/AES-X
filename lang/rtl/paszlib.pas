unit paszlib;

{ gxPascal's RTL: Free Pascal's paszlib unit -- zlib's API with Pascal types (TZStream is zbase's z_stream, PChar
  buffers, Cardinal sizes, var parameters), which Free Pascal implements in Pascal. Here each function calls the
  zlib C library in gxPascal's run time (zlib-ng): an Init function makes the C stream that the record's state
  points to, each call copies the buffer fields to it and back (with the totals, the checksum and msg), an End
  function frees it. The compressed bytes are zlib-ng's, so they can differ from Free Pascal's (the data they
  decompress to is the same). Written from Free Pascal's documentation and zlib.h. }

{$MODE OBJFPC}
{$H+}

interface

uses
  zbase;

const
  ZLIB_VERSION = '1.2';

type
  z_off_t = LongInt;

  TInternalState = record
  end;
  PInternalState = ^TInternalState;

  TZStream = z_stream;
  PZstream = ^TZStream;

  gzFile = Pointer;

const
  Z_NO_FLUSH = 0;
  Z_PARTIAL_FLUSH = 1;
  Z_SYNC_FLUSH = 2;
  Z_FULL_FLUSH = 3;
  Z_FINISH = 4;

  Z_OK = 0;
  Z_STREAM_END = 1;
  Z_NEED_DICT = 2;
  Z_ERRNO = -1;
  Z_STREAM_ERROR = -2;
  Z_DATA_ERROR = -3;
  Z_MEM_ERROR = -4;
  Z_BUF_ERROR = -5;
  Z_VERSION_ERROR = -6;

  Z_NO_COMPRESSION = 0;
  Z_BEST_SPEED = 1;
  Z_BEST_COMPRESSION = 9;
  Z_DEFAULT_COMPRESSION = -1;

  Z_FILTERED = 1;
  Z_HUFFMAN_ONLY = 2;
  Z_DEFAULT_STRATEGY = 0;

  Z_BINARY = 0;
  Z_ASCII = 1;
  Z_UNKNOWN = 2;

  Z_DEFLATED = 8;

  Z_NULL = nil;

function zlibVersion: string;
function deflate(var strm: TZstream; flush: LongInt): LongInt;
function deflateEnd(var strm: TZstream): LongInt;
function inflate(var strm: TZstream; flush: LongInt): LongInt;
function inflateEnd(var strm: TZstream): LongInt;
function deflateSetDictionary(var strm: TZstream; dictionary: PChar; dictLength: Cardinal): LongInt;
function deflateCopy(var dest, source: TZstream): LongInt;
function deflateReset(var strm: TZstream): LongInt;
function deflateParams(var strm: TZstream; level: LongInt; strategy: LongInt): LongInt;
function inflateSetDictionary(var strm: TZStream; dictionary: PChar; dictLength: Cardinal): LongInt;
function inflateSync(var strm: TZStream): LongInt;
function inflateReset(var strm: TZStream): LongInt;
function compress(dest: PChar; var destLen: Cardinal; source: PChar; sourceLen: Cardinal): LongInt;
function compress2(dest: PChar; var destLen: Cardinal; source: PChar; sourceLen: Cardinal; level: LongInt): LongInt;
function uncompress(dest: PChar; var destLen: Cardinal; source: PChar; sourceLen: Cardinal): LongInt;
function gzopen(path: PChar; mode: PChar): gzFile;
function gzsetparams(Thefile: gzFile; level: LongInt; strategy: LongInt): LongInt;
function gzread(thefile: gzFile; buf: Pointer; len: Cardinal): LongInt;
function gzwrite(thefile: gzFile; buf: Pointer; len: Cardinal): LongInt;
function gzputs(thefile: gzFile; s: PChar): LongInt;
function gzgets(thefile: gzFile; buf: PChar; len: LongInt): PChar;
function gzputc(thefile: gzFile; c: Char): LongInt;
function gzgetc(thefile: gzFile): Char;
function gzflush(thefile: gzFile; flush: LongInt): LongInt;
function gzseek(thefile: gzFile; offset: z_off_t; whence: LongInt): z_off_t;
function gzrewind(thefile: gzFile): LongInt;
function gztell(thefile: gzFile): z_off_t;
function gzeof(thefile: gzFile): LongBool;
function gzclose(thefile: gzFile): LongInt;
function gzerror(thefile: gzFile; var errnum: SmallInt): string;
function adler32(theadler: Cardinal; buf: PChar; len: Cardinal): Cardinal;
function crc32(thecrc: Cardinal; buf: PChar; len: Cardinal): Cardinal;
function deflateInit_(var strm: TZStream; level: LongInt; version: PChar; stream_size: LongInt): LongInt;
function inflateInit_(var strm: TZStream; version: PChar; stream_size: LongInt): LongInt;
function deflateInit2_(var strm: TZStream; level: LongInt; method: LongInt; windowBits: LongInt; memLevel: LongInt;
  strategy: LongInt; version: PChar; stream_size: LongInt): LongInt;
function inflateInit2_(var strm: TZStream; windowBits: LongInt; version: PChar; stream_size: LongInt): LongInt;
function deflateInit(var strm: TZStream; level: LongInt): LongInt;
function inflateInit(var strm: TZStream): LongInt;
function deflateInit2(var strm: TZStream; level, method, windowBits, memLevel, strategy: LongInt): LongInt;
function inflateInit2(var strm: TZStream; windowBits: LongInt): LongInt;
function zError(err: LongInt): string;
function inflateSyncPoint(z: PZstream): LongInt;
function get_crc_table: Pointer;

implementation

uses
  SysUtils, ctypes, zlib;

{ ---- the C stream behind the record ---- }

{ the record's buffer fields to the C stream (nil: no Init yet, or End done) }
function CIn(var strm: TZStream): pInternal_state;
begin
  Result := strm.state;
  if Result = nil then
    Exit;
  Result^.strm.next_in := pBytef(strm.next_in);
  Result^.strm.avail_in := strm.avail_in;
  Result^.strm.next_out := pBytef(strm.next_out);
  Result^.strm.avail_out := strm.avail_out;
end;

{ and back, with what the library worked out; R passed through }
function COut(var strm: TZStream; P: pInternal_state; R: LongInt): LongInt;
begin
  strm.next_in := PByte(P^.strm.next_in);
  strm.avail_in := P^.strm.avail_in;
  strm.next_out := PByte(P^.strm.next_out);
  strm.avail_out := P^.strm.avail_out;
  strm.total_in := QWord(P^.strm.total_in);
  strm.total_out := QWord(P^.strm.total_out);
  strm.adler := Cardinal(P^.strm.adler);
  strm.data_type := P^.strm.data_type;
  if P^.strm.msg <> nil then
    strm.msg := StrPas(PChar(P^.strm.msg))
  else
    strm.msg := '';
  Result := R;
end;

function NewState(var strm: TZStream; version: PChar; Deflating: Boolean): pInternal_state;
begin
  Result := nil;
  strm.state := nil;
  if (version = nil) or (version^ <> '1') then
    Exit;
  New(Result);
  FillChar(Result^, SizeOf(Result^), 0);
  Result^.deflating := Deflating;
  strm.state := Result;
  strm.msg := '';
  strm.total_in := 0;
  strm.total_out := 0;
  CIn(strm);
end;

{ an Init's result: the state kept, or freed if the library refused }
function Started(var strm: TZStream; P: pInternal_state; R: LongInt): LongInt;
begin
  COut(strm, P, R);
  if R <> Z_OK then
  begin
    Dispose(P);
    strm.state := nil;
  end;
  Result := R;
end;

function Ended(var strm: TZStream; P: pInternal_state; R: LongInt): LongInt;
begin
  COut(strm, P, R);
  Dispose(P);
  strm.state := nil;
  Result := R;
end;

{ ---- streams ---- }

function deflateInit2_(var strm: TZStream; level: LongInt; method: LongInt; windowBits: LongInt; memLevel: LongInt;
  strategy: LongInt; version: PChar; stream_size: LongInt): LongInt;
var
  P: pInternal_state;
begin
  P := NewState(strm, version, True);
  if P = nil then
    Exit(Z_VERSION_ERROR);
  Result := Started(strm, P, zlib.deflateInit2(P^.strm, level, method, windowBits, memLevel, strategy));
end;

function deflateInit_(var strm: TZStream; level: LongInt; version: PChar; stream_size: LongInt): LongInt;
begin
  Result := deflateInit2_(strm, level, Z_DEFLATED, MAX_WBITS, DEF_MEM_LEVEL, Z_DEFAULT_STRATEGY, version,
    stream_size);
end;

function deflateInit2(var strm: TZStream; level, method, windowBits, memLevel, strategy: LongInt): LongInt;
begin
  Result := deflateInit2_(strm, level, method, windowBits, memLevel, strategy, ZLIB_VERSION, SizeOf(TZStream));
end;

function deflateInit(var strm: TZStream; level: LongInt): LongInt;
begin
  Result := deflateInit_(strm, level, ZLIB_VERSION, SizeOf(TZStream));
end;

function inflateInit2_(var strm: TZStream; windowBits: LongInt; version: PChar; stream_size: LongInt): LongInt;
var
  P: pInternal_state;
begin
  P := NewState(strm, version, False);
  if P = nil then
    Exit(Z_VERSION_ERROR);
  Result := Started(strm, P, zlib.inflateInit2(P^.strm, windowBits));
end;

function inflateInit_(var strm: TZStream; version: PChar; stream_size: LongInt): LongInt;
begin
  Result := inflateInit2_(strm, DEF_WBITS, version, stream_size);
end;

function inflateInit2(var strm: TZStream; windowBits: LongInt): LongInt;
begin
  Result := inflateInit2_(strm, windowBits, ZLIB_VERSION, SizeOf(TZStream));
end;

function inflateInit(var strm: TZStream): LongInt;
begin
  Result := inflateInit_(strm, ZLIB_VERSION, SizeOf(TZStream));
end;

function deflate(var strm: TZstream; flush: LongInt): LongInt;
var
  P: pInternal_state;
begin
  P := CIn(strm);
  if (P = nil) or not P^.deflating then
    Exit(Z_STREAM_ERROR);
  Result := COut(strm, P, zlib.deflate(P^.strm, flush));
end;

function deflateEnd(var strm: TZstream): LongInt;
var
  P: pInternal_state;
begin
  P := CIn(strm);
  if (P = nil) or not P^.deflating then
    Exit(Z_STREAM_ERROR);
  Result := Ended(strm, P, zlib.deflateEnd(P^.strm));
end;

function inflate(var strm: TZstream; flush: LongInt): LongInt;
var
  P: pInternal_state;
begin
  P := CIn(strm);
  if (P = nil) or P^.deflating then
    Exit(Z_STREAM_ERROR);
  Result := COut(strm, P, zlib.inflate(P^.strm, flush));
end;

function inflateEnd(var strm: TZstream): LongInt;
var
  P: pInternal_state;
begin
  P := CIn(strm);
  if (P = nil) or P^.deflating then
    Exit(Z_STREAM_ERROR);
  Result := Ended(strm, P, zlib.inflateEnd(P^.strm));
end;

function deflateSetDictionary(var strm: TZstream; dictionary: PChar; dictLength: Cardinal): LongInt;
var
  P: pInternal_state;
begin
  P := CIn(strm);
  if (P = nil) or not P^.deflating then
    Exit(Z_STREAM_ERROR);
  Result := COut(strm, P, zlib.deflateSetDictionary(P^.strm, pBytef(dictionary), dictLength));
end;

function deflateCopy(var dest, source: TZstream): LongInt;
var
  P, Q: pInternal_state;
begin
  P := CIn(source);
  if (P = nil) or not P^.deflating then
    Exit(Z_STREAM_ERROR);
  dest := source;
  New(Q);
  FillChar(Q^, SizeOf(Q^), 0);
  Q^.deflating := True;
  Result := zlib.deflateCopy(Q^.strm, P^.strm);
  if Result <> Z_OK then
  begin
    Dispose(Q);
    dest.state := nil;
  end
  else
    dest.state := Q;
end;

function deflateReset(var strm: TZstream): LongInt;
var
  P: pInternal_state;
begin
  P := CIn(strm);
  if (P = nil) or not P^.deflating then
    Exit(Z_STREAM_ERROR);
  Result := COut(strm, P, zlib.deflateReset(P^.strm));
end;

function deflateParams(var strm: TZstream; level: LongInt; strategy: LongInt): LongInt;
var
  P: pInternal_state;
begin
  P := CIn(strm);
  if (P = nil) or not P^.deflating then
    Exit(Z_STREAM_ERROR);
  Result := COut(strm, P, zlib.deflateParams(P^.strm, level, strategy));
end;

function inflateSetDictionary(var strm: TZStream; dictionary: PChar; dictLength: Cardinal): LongInt;
var
  P: pInternal_state;
begin
  P := CIn(strm);
  if (P = nil) or P^.deflating then
    Exit(Z_STREAM_ERROR);
  Result := COut(strm, P, zlib.inflateSetDictionary(P^.strm, pBytef(dictionary), dictLength));
end;

function inflateSync(var strm: TZStream): LongInt;
var
  P: pInternal_state;
begin
  P := CIn(strm);
  if (P = nil) or P^.deflating then
    Exit(Z_STREAM_ERROR);
  Result := COut(strm, P, zlib.inflateSync(P^.strm));
end;

function inflateReset(var strm: TZStream): LongInt;
var
  P: pInternal_state;
begin
  P := CIn(strm);
  if (P = nil) or P^.deflating then
    Exit(Z_STREAM_ERROR);
  Result := COut(strm, P, zlib.inflateReset(P^.strm));
end;

function inflateSyncPoint(z: PZstream): LongInt;
var
  P: pInternal_state;
begin
  if z = nil then
    Exit(Z_STREAM_ERROR);
  P := CIn(z^);
  if (P = nil) or P^.deflating then
    Exit(Z_STREAM_ERROR);
  Result := zlib.inflateSyncPoint(P^.strm);
end;

{ ---- in one call ---- }

function compress2(dest: PChar; var destLen: Cardinal; source: PChar; sourceLen: Cardinal; level: LongInt): LongInt;
var
  L: uLongf;
begin
  L := destLen;
  Result := zlib.compress2(pBytef(dest), @L, pBytef(source), sourceLen, level);
  destLen := Cardinal(L);
end;

function compress(dest: PChar; var destLen: Cardinal; source: PChar; sourceLen: Cardinal): LongInt;
begin
  Result := compress2(dest, destLen, source, sourceLen, Z_DEFAULT_COMPRESSION);
end;

function uncompress(dest: PChar; var destLen: Cardinal; source: PChar; sourceLen: Cardinal): LongInt;
var
  L: uLongf;
begin
  L := destLen;
  Result := zlib.uncompress(pBytef(dest), @L, pBytef(source), sourceLen);
  destLen := Cardinal(L);
end;

{ ---- .gz files ---- }

function gzopen(path: PChar; mode: PChar): gzFile;
begin
  Result := zlib.gzopen(path, mode);
end;

function gzsetparams(Thefile: gzFile; level: LongInt; strategy: LongInt): LongInt;
begin
  Result := zlib.gzsetparams(Thefile, level, strategy);
end;

function gzread(thefile: gzFile; buf: Pointer; len: Cardinal): LongInt;
begin
  Result := zlib.gzread(thefile, buf, len);
end;

function gzwrite(thefile: gzFile; buf: Pointer; len: Cardinal): LongInt;
begin
  Result := zlib.gzwrite(thefile, buf, len);
end;

function gzputs(thefile: gzFile; s: PChar): LongInt;
begin
  Result := zlib.gzputs(thefile, pBytef(s));
end;

function gzgets(thefile: gzFile; buf: PChar; len: LongInt): PChar;
begin
  Result := PChar(zlib.gzgets(thefile, pBytef(buf), len));
end;

function gzputc(thefile: gzFile; c: Char): LongInt;
begin
  Result := zlib.gzputc(thefile, Ord(c));
end;

function gzgetc(thefile: gzFile): Char;
begin
  Result := Chr(Byte(zlib.gzgetc(thefile)));
end;

function gzflush(thefile: gzFile; flush: LongInt): LongInt;
begin
  Result := zlib.gzflush(thefile, flush);
end;

function gzseek(thefile: gzFile; offset: z_off_t; whence: LongInt): z_off_t;
begin
  Result := z_off_t(zlib.gzseek(thefile, offset, whence));
end;

function gzrewind(thefile: gzFile): LongInt;
begin
  Result := zlib.gzrewind(thefile);
end;

function gztell(thefile: gzFile): z_off_t;
begin
  Result := z_off_t(zlib.gztell(thefile));
end;

function gzeof(thefile: gzFile): LongBool;
begin
  Result := zlib.gzeof(thefile);
end;

function gzclose(thefile: gzFile): LongInt;
begin
  Result := zlib.gzclose(thefile);
end;

function gzerror(thefile: gzFile; var errnum: SmallInt): string;
var
  E: cint;
  P: pBytef;
begin
  E := 0;
  P := zlib.gzerror(thefile, E);
  errnum := E;
  if P <> nil then
    Result := StrPas(PChar(P))
  else
    Result := '';
end;

{ ---- checksums and the rest ---- }

function adler32(theadler: Cardinal; buf: PChar; len: Cardinal): Cardinal;
begin
  Result := Cardinal(zlib.adler32(theadler, pBytef(buf), len));
end;

function crc32(thecrc: Cardinal; buf: PChar; len: Cardinal): Cardinal;
begin
  Result := Cardinal(zlib.crc32(thecrc, pBytef(buf), len));
end;

function zlibVersion: string;
begin
  Result := zbase.zlibVersion;
end;

function zError(err: LongInt): string;
begin
  Result := zbase.zError(err);
end;

function get_crc_table: Pointer;
begin
  Result := zlib.get_crc_table;
end;

end.
