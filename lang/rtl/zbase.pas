unit zbase;

{ gxPascal's RTL: Free Pascal's zbase unit -- the types and constants of paszlib (Free Pascal's zlib written in
  Pascal), which zstream, zipper and programs using paszlib name: z_stream with its Pascal fields (msg a
  ShortString, 64-bit totals), the Z_* constants, MAX_WBITS and the memory levels, zError and zlibVersion.
  Here the work is done by the zlib C library in gxPascal's run time (zlib-ng): z_stream's state points to a
  C stream that paszlib's functions keep in step with the Pascal fields. The inflate and deflate internals of
  Free Pascal's zbase (inflate_huft, the block states ...) are not here. Written from Free Pascal's
  documentation and zlib.h. }

{$MODE OBJFPC}
{$H+}

interface

uses
  zlib;

const
  MAX_MEM_LEVEL = 9;
  DEF_MEM_LEVEL = 8;
  MAX_WBITS = 15;
  DEF_WBITS = MAX_WBITS;
  maxzbaseint = MaxLongint;

type
  Tbytearray = array[0..maxzbaseint div SizeOf(Byte) - 1] of Byte;
  Twordarray = array[0..maxzbaseint div SizeOf(Word) - 1] of Word;
  Tintegerarray = array[0..maxzbaseint div SizeOf(Integer) - 1] of Integer;
  Tcardinalarray = array[0..maxzbaseint div SizeOf(Cardinal) - 1] of Cardinal;
  Pbytearray = ^Tbytearray;
  Pwordarray = ^Twordarray;
  Pcardinalarray = ^Tcardinalarray;

  { what a stream's state points to: the C library's stream }
  internal_state = record
    strm: TZStreamRec;
    deflating: Boolean;
  end;
  pInternal_state = ^internal_state;

  check_func = function(check: Cardinal; buf: PByte; len: Cardinal): Cardinal;

  z_stream = record
    next_in: PByte;            { the next byte to read }
    avail_in: Cardinal;        { how many bytes there are at next_in }
    total_in: QWord;           { bytes read so far }
    next_out: PByte;           { where the next byte goes }
    avail_out: Cardinal;       { how much room there is at next_out }
    total_out: QWord;          { bytes written so far }
    msg: string[255];          { the last error's text, '' if none }
    state: pInternal_state;    { the library's (nil before an Init and after an End) }
    data_type: Integer;        { text or binary (deflate's guess) }
    adler: Cardinal;           { the Adler-32 (or CRC-32) of the data so far }
    reserved: Cardinal;
  end;
  z_streamp = ^z_stream;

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

  { deflate's block types, match lengths and the zlib header's dictionary flag }
  STORED_BLOCK = 0;
  STATIC_TREES = 1;
  DYN_TREES = 2;
  MIN_MATCH = 3;
  MAX_MATCH = 258;
  PRESET_DICT = $20;

  ZLIB_VERSION: string[10] = '1.1.2';
  z_verbose: LongInt = 1;

resourcestring
  Sneed_dict = 'need dictionary';
  Sstream_end = 'stream end';
  Sfile_error = 'file error';
  Sstream_error = 'stream error';
  Sdata_error = 'data error';
  Smem_error = 'insufficient memory';
  Sbuf_error = 'buffer error';
  Sversion_error = 'incompatible version';

{ debugging output (none here, as in a release build of Free Pascal's) }
procedure Trace(x: string);
procedure Tracev(x: string);
procedure Tracevv(x: string);
procedure Tracevvv(x: string);
procedure Tracec(c: Boolean; x: string);
procedure Tracecv(c: Boolean; x: string);

function zlibVersion: string;
function zError(err: Integer): string;

implementation

procedure Trace(x: string);
begin
end;

procedure Tracev(x: string);
begin
end;

procedure Tracevv(x: string);
begin
end;

procedure Tracevvv(x: string);
begin
end;

procedure Tracec(c: Boolean; x: string);
begin
end;

procedure Tracecv(c: Boolean; x: string);
begin
end;

function zlibVersion: string;
begin
  Result := ZLIB_VERSION;
end;

function zError(err: Integer): string;
begin
  case err of
    Z_NEED_DICT: Result := Sneed_dict;
    Z_STREAM_END: Result := Sstream_end;
    Z_OK: Result := '';
    Z_ERRNO: Result := Sfile_error;
    Z_STREAM_ERROR: Result := Sstream_error;
    Z_DATA_ERROR: Result := Sdata_error;
    Z_MEM_ERROR: Result := Smem_error;
    Z_BUF_ERROR: Result := Sbuf_error;
    Z_VERSION_ERROR: Result := Sversion_error;
  else
    Str(err, Result);
    Result := 'Unknown zlib error ' + Result;
  end;
end;

end.
