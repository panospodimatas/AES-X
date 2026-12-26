unit zstream;

{ gxPascal's RTL: Free Pascal's zstream unit -- streams that deflate what is written to them (TCompressionStream)
  or inflate what is read from them (TDecompressionStream), in the zlib format or, with ASkipHeader, as raw deflate
  data (RFC 1951) as zip files hold it; TGZFileStream reads or writes a .gz file. Over paszlib's functions, so the
  zlib C library in gxPascal's run time (zlib-ng) does the work: the data compresses to other bytes than Free
  Pascal's Pascal zlib makes, and decompresses to the same. A TDecompressionStream seeks forward by reading and
  backward by starting again from where its data began. Written from Free Pascal's documentation. }

{$MODE OBJFPC}
{$H+}

interface

uses
  SysUtils, Classes, zbase, paszlib;

type
  Tcompressionlevel = (
    clnone,         { stored: no compression }
    clfastest,      { fast, less compression }
    cldefault,      { the library's default }
    clmax           { the most compression }
  );

  Tgzopenmode = (
    gzopenread,
    gzopenwrite
  );

  Tcustomzlibstream = class(TOwnerStream)
  protected
    Fstream: z_stream;
    Fbuffer: Pointer;
    Fonprogress: TNotifyEvent;
    procedure progress(Sender: TObject);
    property OnProgress: TNotifyEvent read Fonprogress write Fonprogress;
  public
    constructor Create(stream: TStream);
    destructor Destroy; override;
    function Read(var buffer; count: Longint): Longint; override;
    function Write(const buffer; count: Longint): Longint; override;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; override;
  end;

  Tcompressionstream = class(Tcustomzlibstream)
  private
    procedure ClearOutBuffer;
  protected
    raw_written, compressed_written: Int64;
  public
    constructor Create(level: Tcompressionlevel; dest: TStream; Askipheader: Boolean = False);
    destructor Destroy; override;
    function Write(const buffer; count: Longint): Longint; override;
    procedure Flush;
    function get_compressionrate: Single;
    property CompressionRate: Single read get_compressionrate;
    property OnProgress;
  end;

  Tdecompressionstream = class(Tcustomzlibstream)
  protected
    raw_read, compressed_read: Int64;
    skipheader: Boolean;
    source_read: Int64;    { bytes taken from the source since the start (to go back by) }
    procedure reset;
  public
    constructor Create(Asource: TStream; Askipheader: Boolean = False);
    destructor Destroy; override;
    function Read(var buffer; count: Longint): Longint; override;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; override;
    function get_compressionrate: Single;
    property CompressionRate: Single read get_compressionrate;
    property OnProgress;
  end;

  TGZFileStream = class(TStream)
  protected
    Fgzfile: gzFile;
    Ffilemode: Tgzopenmode;
  public
    constructor Create(filename: AnsiString; filemode: Tgzopenmode);
    destructor Destroy; override;
    function Read(var buffer; count: Longint): Longint; override;
    function Write(const buffer; count: Longint): Longint; override;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; override;
  end;

  Ezliberror = class(EStreamError)
  end;

  Egzfileerror = class(Ezliberror)
  end;

  Ecompressionerror = class(Ezliberror)
  end;

  Edecompressionerror = class(Ezliberror)
  end;

implementation

const
  bufsize = 16384;    { the buffer between the zlib stream and the stream it reads or writes }

resourcestring
  Sgz_open_error = 'Could not open gzip compressed file %s.';
  Sgz_read_only = 'Gzip compressed file was opened for reading.';
  Sgz_write_only = 'Gzip compressed file was opened for writing.';
  Sseek_failed = 'Seek in deflate compressed stream failed.';
  Sno_reading = 'Reading from %s is not supported';
  Sno_writing = 'Writing to %s is not supported';
  Sno_seek = '%s.Seek not implemented';

{ ---- Tcustomzlibstream ---- }

constructor Tcustomzlibstream.Create(stream: TStream);
begin
  inherited Create(stream);
  GetMem(Fbuffer, bufsize);
end;

destructor Tcustomzlibstream.Destroy;
begin
  FreeMem(Fbuffer);
  inherited Destroy;
end;

procedure Tcustomzlibstream.progress(Sender: TObject);
begin
  if Assigned(Fonprogress) then
    Fonprogress(Sender);
end;

function Tcustomzlibstream.Read(var buffer; count: Longint): Longint;
begin
  raise EStreamError.CreateFmt(Sno_reading, [ClassName]);
end;

function Tcustomzlibstream.Write(const buffer; count: Longint): Longint;
begin
  raise EStreamError.CreateFmt(Sno_writing, [ClassName]);
end;

function Tcustomzlibstream.Seek(const Offset: Int64; Origin: TSeekOrigin): Int64;
begin
  raise EStreamError.CreateFmt(Sno_seek, [ClassName]);
end;

{ ---- Tcompressionstream ---- }

constructor Tcompressionstream.Create(level: Tcompressionlevel; dest: TStream; Askipheader: Boolean);
var
  err, l: LongInt;
begin
  inherited Create(dest);
  Fstream.next_out := Fbuffer;
  Fstream.avail_out := bufsize;
  case level of
    clnone: l := Z_NO_COMPRESSION;
    clfastest: l := Z_BEST_SPEED;
    clmax: l := Z_BEST_COMPRESSION;
  else
    l := Z_DEFAULT_COMPRESSION;
  end;
  if Askipheader then
    err := deflateInit2(Fstream, l, Z_DEFLATED, -MAX_WBITS, DEF_MEM_LEVEL, Z_DEFAULT_STRATEGY)
  else
    err := deflateInit(Fstream, l);
  if err <> Z_OK then
    raise Ecompressionerror.Create(zError(err));
end;

{ what the buffer holds to the destination, and the buffer emptied }
procedure Tcompressionstream.ClearOutBuffer;
var
  n: LongInt;
begin
  n := bufsize - LongInt(Fstream.avail_out);
  Source.WriteBuffer(Fbuffer^, n);
  Inc(compressed_written, n);
  progress(Self);
  Fstream.next_out := Fbuffer;
  Fstream.avail_out := bufsize;
end;

function Tcompressionstream.Write(const buffer; count: Longint): Longint;
var
  err: LongInt;
  lastavail: LongInt;
begin
  Fstream.next_in := @buffer;
  Fstream.avail_in := count;
  lastavail := count;
  while Fstream.avail_in <> 0 do
  begin
    if Fstream.avail_out = 0 then
      ClearOutBuffer;
    Inc(raw_written, lastavail - LongInt(Fstream.avail_in));
    lastavail := Fstream.avail_in;
    err := deflate(Fstream, Z_NO_FLUSH);
    if err <> Z_OK then
      raise Ecompressionerror.Create(zError(err));
  end;
  Inc(raw_written, lastavail - LongInt(Fstream.avail_in));
  Result := count;
end;

{ ends the compressed data: what zlib still holds is written out (more writes after it make no valid data) }
procedure Tcompressionstream.Flush;
var
  err: LongInt;
begin
  repeat
    if Fstream.avail_out = 0 then
      ClearOutBuffer;
    err := deflate(Fstream, Z_FINISH);
    if err = Z_STREAM_END then
      Break;
    if err <> Z_OK then
      raise Ecompressionerror.Create(zError(err));
  until False;
  if Fstream.avail_out < bufsize then
    ClearOutBuffer;
end;

function Tcompressionstream.get_compressionrate: Single;
begin
  Result := 100 * compressed_written / raw_written;
end;

destructor Tcompressionstream.Destroy;
begin
  try
    Flush;
  finally
    deflateEnd(Fstream);
    inherited Destroy;
  end;
end;

{ ---- Tdecompressionstream ---- }

constructor Tdecompressionstream.Create(Asource: TStream; Askipheader: Boolean);
var
  err: LongInt;
begin
  inherited Create(Asource);
  skipheader := Askipheader;
  if Askipheader then
    err := inflateInit2(Fstream, -MAX_WBITS)
  else
    err := inflateInit(Fstream);
  if err <> Z_OK then
    raise Edecompressionerror.Create(zError(err));
end;

function Tdecompressionstream.Read(var buffer; count: Longint): Longint;
var
  err: LongInt;
  lastavail: LongInt;
begin
  err := Z_OK;
  Fstream.next_out := @buffer;
  Fstream.avail_out := count;
  lastavail := count;
  while Fstream.avail_out <> 0 do
  begin
    if Fstream.avail_in = 0 then
    begin
      { the buffer refilled from the source }
      Fstream.next_in := Fbuffer;
      Fstream.avail_in := Source.Read(Fbuffer^, bufsize);
      Inc(compressed_read, Fstream.avail_in);
      Inc(source_read, Fstream.avail_in);
      Inc(raw_read, lastavail - LongInt(Fstream.avail_out));
      lastavail := Fstream.avail_out;
      progress(Self);
    end;
    err := inflate(Fstream, Z_NO_FLUSH);
    if err = Z_STREAM_END then
      Break;
    if err <> Z_OK then
      raise Edecompressionerror.Create(zError(err));
  end;
  if err = Z_STREAM_END then
    Dec(compressed_read, Fstream.avail_in);
  Inc(raw_read, lastavail - LongInt(Fstream.avail_out));
  Result := count - LongInt(Fstream.avail_out);
end;

{ back to where the compressed data began, the zlib stream started again }
procedure Tdecompressionstream.reset;
var
  err: LongInt;
begin
  Source.Seek(-source_read, soCurrent);
  raw_read := 0;
  compressed_read := 0;
  source_read := 0;
  inflateEnd(Fstream);
  Fstream.next_in := nil;
  Fstream.avail_in := 0;
  if skipheader then
    err := inflateInit2(Fstream, -MAX_WBITS)
  else
    err := inflateInit(Fstream);
  if err <> Z_OK then
    raise Edecompressionerror.Create(zError(err));
end;

{ forward: the data between read and dropped (into a buffer of its own: Fbuffer holds the input) }
function Tdecompressionstream.Seek(const Offset: Int64; Origin: TSeekOrigin): Int64;
var
  c, off: Int64;
  skip: Pointer;
begin
  off := Offset;
  if Origin = soCurrent then
    Inc(off, raw_read);
  if (Origin = soEnd) or (off < 0) then
    raise Edecompressionerror.Create(Sseek_failed);
  Result := off;
  if off < raw_read then
    reset
  else
    Dec(off, raw_read);
  if off <= 0 then
    Exit;
  GetMem(skip, bufsize);
  try
    while off > 0 do
    begin
      c := off;
      if c > bufsize then
        c := bufsize;
      if Read(skip^, c) <> c then
        raise Edecompressionerror.Create(Sseek_failed);
      Dec(off, c);
    end;
  finally
    FreeMem(skip);
  end;
end;

function Tdecompressionstream.get_compressionrate: Single;
begin
  Result := 100 * compressed_read / raw_read;
end;

destructor Tdecompressionstream.Destroy;
begin
  inflateEnd(Fstream);
  inherited Destroy;
end;

{ ---- TGZFileStream ---- }

constructor TGZFileStream.Create(filename: AnsiString; filemode: Tgzopenmode);
begin
  inherited Create;
  if filemode = gzopenread then
    Fgzfile := gzopen(PChar(filename), 'rb')
  else
    Fgzfile := gzopen(PChar(filename), 'wb');
  Ffilemode := filemode;
  if Fgzfile = nil then
    raise Egzfileerror.CreateFmt(Sgz_open_error, [filename]);
end;

function TGZFileStream.Read(var buffer; count: Longint): Longint;
begin
  if Ffilemode = gzopenwrite then
    raise Egzfileerror.Create(Sgz_write_only);
  Result := gzread(Fgzfile, @buffer, count);
end;

function TGZFileStream.Write(const buffer; count: Longint): Longint;
begin
  if Ffilemode = gzopenread then
    raise Egzfileerror.Create(Sgz_read_only);
  Result := gzwrite(Fgzfile, @buffer, count);
end;

function TGZFileStream.Seek(const Offset: Int64; Origin: TSeekOrigin): Int64;
begin
  Result := gzseek(Fgzfile, LongInt(Offset), Ord(Origin));
  if Result = -1 then
    raise Egzfileerror.Create(Sseek_failed);
end;

destructor TGZFileStream.Destroy;
begin
  if Fgzfile <> nil then
    gzclose(Fgzfile);
  inherited Destroy;
end;

end.
