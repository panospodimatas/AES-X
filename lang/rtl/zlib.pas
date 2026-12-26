unit zlib;

{ gxPascal's RTL: Free Pascal's zlib unit -- the zlib C library's API as Pascal declarations. gxPascal's run time
  (nprt) carries zlib-ng built zlib-compatible, so the functions are the C library's own, linked when used: no DLL
  or shared library to ship. The types come from ctypes, so z_stream has C's layout on every target (uLong is 32
  bits on Windows and 32-bit targets, 64 bits on 64-bit Unix). deflateInit, inflateInit and their "2" forms are
  Pascal helpers passing the version and the record's size, as zlib.h's macros do. Written from zlib.h and Free
  Pascal's documentation. }

{$MODE OBJFPC}
{$H+}

interface

uses
  ctypes;

const
  { the version these declarations follow (the library checks the first digit) }
  ZLIB_VERSION = '1.2.3';
  ZLIB_VERNUM = $1230;

type
  uInt = cuint;
  uIntf = uInt;
  puIntf = ^uIntf;
  uLong = culong;
  uLongf = uLong;
  puLongf = ^uLongf;
  Bytef = cchar;
  pBytef = ^Bytef;

  alloc_func = function(opaque: Pointer; items: uInt; size: uInt): Pointer; cdecl;
  TAllocfunc = alloc_func;
  free_func = procedure(opaque: Pointer; address: Pointer); cdecl;
  TFreeFunc = free_func;

  { the library's own state: only pointed to }
  internal_state = record
    opaque: Pointer;
  end;
  internal_statep = ^internal_state;
  TInternalState = internal_state;
  PInternalState = internal_statep;

{$IFDEF WEB}
  z_off_t = Int64;    { (zlib's z_off_t is C's off_t there, and Emscripten's off_t is 64-bit) }
{$ELSE}
  z_off_t = coff_t;
{$ENDIF}

  { zlib.h's z_stream, field for field }
  z_stream = record
    next_in: pBytef;          { the next byte to read }
    avail_in: uInt;           { how many bytes there are at next_in }
    total_in: uLong;          { bytes read so far }
    next_out: pBytef;         { where the next byte goes }
    avail_out: uInt;          { how much room there is at next_out }
    total_out: uLong;         { bytes written so far }
    msg: pBytef;              { the last error's text, nil if none }
    state: internal_statep;   { the library's }
    zalloc: alloc_func;       { nil: the library's own allocation }
    zfree: free_func;
    opaque: Pointer;          { passed to zalloc and zfree }
    data_type: cint;          { text or binary (deflate's guess) }
    adler: uLong;             { the Adler-32 or CRC-32 of the data so far }
    reserved: uLong;
  end;
  z_streamp = ^z_stream;
  TZStreamRec = z_stream;
  TZStream = z_stream;
  PZStream = z_streamp;

  { a gzip header (RFC 1952), for deflateSetHeader and inflateGetHeader }
  gz_header = record
    text: cint;
    time: uLong;
    xflags: cint;
    os: cint;
    extra: pBytef;
    extra_len: uInt;
    extra_max: uInt;
    name: pBytef;
    name_max: uInt;
    comment: pBytef;
    comm_max: uInt;
    hcrc: cint;
    done: cint;
  end;
  gz_headerp = ^gz_header;

const
  { flush values }
  Z_NO_FLUSH = 0;
  Z_PARTIAL_FLUSH = 1;
  Z_SYNC_FLUSH = 2;
  Z_FULL_FLUSH = 3;
  Z_FINISH = 4;
  Z_BLOCK = 5;
  { results }
  Z_OK = 0;
  Z_STREAM_END = 1;
  Z_NEED_DICT = 2;
  Z_ERRNO = -1;
  Z_STREAM_ERROR = -2;
  Z_DATA_ERROR = -3;
  Z_MEM_ERROR = -4;
  Z_BUF_ERROR = -5;
  Z_VERSION_ERROR = -6;
  { levels }
  Z_NO_COMPRESSION = 0;
  Z_BEST_SPEED = 1;
  Z_BEST_COMPRESSION = 9;
  Z_DEFAULT_COMPRESSION = -1;
  { strategies }
  Z_FILTERED = 1;
  Z_HUFFMAN_ONLY = 2;
  Z_RLE = 3;
  Z_FIXED = 4;
  Z_DEFAULT_STRATEGY = 0;
  { data_type }
  Z_BINARY = 0;
  Z_TEXT = 1;
  Z_ASCII = Z_TEXT;
  Z_UNKNOWN = 2;
  { the one method }
  Z_DEFLATED = 8;
  Z_NULL = 0;
  { window bits and memory levels (zconf.h's) }
  MAX_WBITS = 15;
  MAX_MEM_LEVEL = 9;
  DEF_MEM_LEVEL = 8;

function zlibVersion: PChar; cdecl; external;

function deflateInit_(var strm: z_stream; level: cint; version: PChar; stream_size: cint): cint; cdecl; external;
function deflateInit(var strm: z_stream; level: cint): cint;
function deflate(var strm: z_stream; flush: cint): cint; cdecl; external;
function deflateEnd(var strm: z_stream): cint; cdecl; external;
function inflateInit_(var strm: z_stream; version: PChar; stream_size: cint): cint; cdecl; external;
function inflateInit(var strm: z_stream): cint;
function inflate(var strm: z_stream; flush: cint): cint; cdecl; external;
function inflateEnd(var strm: z_stream): cint; cdecl; external;
function deflateInit2_(var strm: z_stream; level, method, windowBits, memLevel, strategy: cint; version: PChar;
  stream_size: cint): cint; cdecl; external;
function deflateInit2(var strm: z_stream; level, method, windowBits, memLevel, strategy: cint): cint;
function deflateSetDictionary(var strm: z_stream; dictionary: pBytef; dictLength: uInt): cint; cdecl; external;
function deflateCopy(var dest, source: z_stream): cint; cdecl; external;
function deflateReset(var strm: z_stream): cint; cdecl; external;
function deflateParams(var strm: z_stream; level: cint; strategy: cint): cint; cdecl; external;
function deflateTune(var strm: z_stream; good_length, max_lazy, nice_length, max_chain: cint): cint; cdecl; external;
function deflateBound(var strm: z_stream; sourceLen: uLong): uLong; cdecl; external;
function deflatePrime(var strm: z_stream; bits, value: cint): cint; cdecl; external;
function deflateSetHeader(var strm: z_stream; var head: gz_header): cint; cdecl; external;
function inflateInit2_(var strm: z_stream; windowBits: cint; version: PChar; stream_size: cint): cint; cdecl; external;
function inflateInit2(var strm: z_stream; windowBits: cint): cint;
function inflateSetDictionary(var strm: z_stream; dictionary: pBytef; dictLength: uInt): cint; cdecl; external;
function inflateSync(var strm: z_stream): cint; cdecl; external;
function inflateCopy(var dest, source: z_stream): cint; cdecl; external;
function inflateReset(var strm: z_stream): cint; cdecl; external;
function inflatePrime(var strm: z_stream; bits, value: cint): cint; cdecl; external;
function inflateGetHeader(var strm: z_stream; var head: gz_header): cint; cdecl; external;

type
  in_func = function(in_desc: Pointer; var c: pcuchar): cuint; cdecl;
  out_func = function(out_desc: Pointer; c: pcuchar; i: cuint): cint; cdecl;

function inflateBackInit_(var strm: z_stream; windowBits: cint; window: Pointer; version: PChar;
  stream_size: cint): cint; cdecl; external;
function inflateBackInit(var strm: z_stream; windowBits: cint; window: Pointer): cint;
function inflateBack(var strm: z_stream; inf: in_func; in_desc: Pointer; outf: out_func; out_desc: Pointer): cint;
  cdecl; external;
function inflateBackEnd(var strm: z_stream): cint; cdecl; external;

{ in one call: compress (zlib format), compress2 (with a level), the most compress can make, uncompress }
function compress(dest: pBytef; destLen: puLongf; source: pBytef; sourceLen: uLong): cint; cdecl; external;
function compress2(dest: pBytef; destLen: puLongf; source: pBytef; sourceLen: uLong; level: cint): cint; cdecl;
  external;
function compressBound(sourceLen: uLong): uLong; cdecl; external;
function uncompress(dest: pBytef; destLen: puLongf; source: pBytef; sourceLen: uLong): cint; cdecl; external;

{ .gz files }
type
  gzFile = Pointer;

function gzopen(path: PChar; mode: PChar): gzFile; cdecl; external;
function gzdopen(fd: cint; mode: PChar): gzFile; cdecl; external;
function gzsetparams(thefile: gzFile; level: cint; strategy: cint): cint; cdecl; external;
function gzread(thefile: gzFile; buf: Pointer; len: Cardinal): cint; cdecl; external;
function gzwrite(thefile: gzFile; buf: Pointer; len: Cardinal): cint; cdecl; external;
function gzputs(thefile: gzFile; s: pBytef): cint; cdecl; external;
function gzgets(thefile: gzFile; buf: pBytef; len: cint): pBytef; cdecl; external;
function gzputc(thefile: gzFile; c: cint): cint; cdecl; external;
function gzgetc(thefile: gzFile): cint; cdecl; external;
function gzflush(thefile: gzFile; flush: cint): cint; cdecl; external;
function gzseek(thefile: gzFile; offset: z_off_t; whence: cint): z_off_t; cdecl; external;
function gzrewind(thefile: gzFile): cint; cdecl; external;
function gztell(thefile: gzFile): z_off_t; cdecl; external;
function gzeof(thefile: gzFile): LongBool; cdecl; external;
function gzclose(thefile: gzFile): cint; cdecl; external;
function gzerror(thefile: gzFile; var errnum: cint): pBytef; cdecl; external;
procedure gzclearerr(thefile: gzFile); cdecl; external;

{ checksums: adler32(0, nil, 0) and crc32(0, nil, 0) give the value to start from }
function adler32(adler: uLong; buf: pBytef; len: uInt): uLong; cdecl; external;
function adler32_combine(adler1, adler2: uLong; len2: z_off_t): uLong; cdecl; external;
function crc32(crc: uLong; buf: pBytef; len: uInt): uLong; cdecl; external;
function crc32_combine(crc1, crc2: uLong; len2: z_off_t): uLong; cdecl; external;

function zError(err: cint): PChar; cdecl; external;
function inflateSyncPoint(var z: z_stream): cint; cdecl; external;
function get_crc_table: Pointer; cdecl; external;

{ allocation functions for zalloc and zfree that use Pascal's heap }
function zlibAllocMem(AppData: Pointer; Items, Size: uInt): Pointer; cdecl;
procedure zlibFreeMem(AppData, Block: Pointer); cdecl;

implementation

function deflateInit(var strm: z_stream; level: cint): cint;
begin
  Result := deflateInit_(strm, level, ZLIB_VERSION, SizeOf(z_stream));
end;

function inflateInit(var strm: z_stream): cint;
begin
  Result := inflateInit_(strm, ZLIB_VERSION, SizeOf(z_stream));
end;

function deflateInit2(var strm: z_stream; level, method, windowBits, memLevel, strategy: cint): cint;
begin
  Result := deflateInit2_(strm, level, method, windowBits, memLevel, strategy, ZLIB_VERSION, SizeOf(z_stream));
end;

function inflateInit2(var strm: z_stream; windowBits: cint): cint;
begin
  Result := inflateInit2_(strm, windowBits, ZLIB_VERSION, SizeOf(z_stream));
end;

function inflateBackInit(var strm: z_stream; windowBits: cint; window: Pointer): cint;
begin
  Result := inflateBackInit_(strm, windowBits, window, ZLIB_VERSION, SizeOf(z_stream));
end;

function zlibAllocMem(AppData: Pointer; Items, Size: uInt): Pointer; cdecl;
var
  N: PtrUInt;
begin
  N := PtrUInt(Items) * PtrUInt(Size);
  GetMem(Result, N);
  FillChar(Result^, N, 0);
end;

procedure zlibFreeMem(AppData, Block: Pointer); cdecl;
begin
  FreeMem(Block);
end;

end.
