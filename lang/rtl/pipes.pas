unit pipes;

{ gxPascal's RTL: Free Pascal's Pipes unit -- an anonymous pipe as two streams: TOutputPipeStream writes into it,
  TInputPipeStream reads what was written (NumBytesAvailable: how much a read gets without waiting). Neither
  seeks: an input pipe "seeks" forward only, by reading. The handles are SysUtils file handles, made by nprt's
  npproc.c (Windows: CreatePipe, the ends as C library descriptors; Linux, BSD, GemX: pipe). The web page and the
  Atari have no pipes: CreatePipeHandles is False there. Written from Free Pascal's documentation and
  declarations. }

{$MODE OBJFPC}
{$H+}

interface

uses
  SysUtils, Classes;

type
  EPipeError = class(EStreamError);
  EPipeSeek = class(EPipeError);
  EPipeCreation = class(EPipeError);

  { The end of a pipe that is read }
  TInputPipeStream = class(THandleStream)
  private
    FPos: Int64;
    function GetNumBytesAvailable: DWord;
  protected
    function GetPosition: Int64;
    procedure InvalidSeek; virtual;
  public
    destructor Destroy; override;
    function Write(const Buffer; Count: Longint): Longint; override;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; override;
    function Read(var Buffer; Count: Longint): Longint; override;
    property NumBytesAvailable: DWord read GetNumBytesAvailable;
  end;

  { The end of a pipe that is written }
  TOutputPipeStream = class(THandleStream)
  protected
    procedure InvalidSeek; virtual;
  public
    destructor Destroy; override;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; override;
    function Read(var Buffer; Count: Longint): Longint; override;
  end;

function CreatePipeHandles(var InHandle, OutHandle: THandle; APipeBufferSize: Cardinal = 1024): Boolean;
procedure CreatePipeStreams(var InPipe: TInputPipeStream; var OutPipe: TOutputPipeStream);

const
  EPipeMsg = 'Failed to create pipe.';
  ENoSeekMsg = 'Cannot seek on pipes';

implementation

function np_pipe_create(Fds: Pointer; BufSize: LongInt): LongInt; external;
function np_pipe_avail(Fd: PtrInt): LongInt; external;

function CreatePipeHandles(var InHandle, OutHandle: THandle; APipeBufferSize: Cardinal): Boolean;
var
  Fds: array[0..1] of PtrInt;
begin
  Fds[0] := -1;
  Fds[1] := -1;
  Result := np_pipe_create(@Fds[0], LongInt(APipeBufferSize)) <> 0;
  if Result then
  begin
    InHandle := THandle(Fds[0]);
    OutHandle := THandle(Fds[1]);
  end;
end;

procedure CreatePipeStreams(var InPipe: TInputPipeStream; var OutPipe: TOutputPipeStream);
var
  R, W: THandle;
begin
  R := 0;
  W := 0;
  if not CreatePipeHandles(R, W) then
    raise EPipeCreation.Create(EPipeMsg);
  InPipe := TInputPipeStream.Create(R);
  OutPipe := TOutputPipeStream.Create(W);
end;

{ ---- TInputPipeStream ---- }

destructor TInputPipeStream.Destroy;
begin
  FileClose(Handle);
  inherited Destroy;
end;

function TInputPipeStream.GetNumBytesAvailable: DWord;
var
  N: LongInt;
begin
  N := np_pipe_avail(PtrInt(Handle));
  if N < 0 then
    N := 0;
  Result := DWord(N);
end;

function TInputPipeStream.GetPosition: Int64;
begin
  Result := FPos;
end;

procedure TInputPipeStream.InvalidSeek;
begin
  raise EPipeSeek.Create(ENoSeekMsg);
end;

function TInputPipeStream.Write(const Buffer; Count: Longint): Longint;
begin
  raise EStreamError.CreateFmt('Writing to %s is not supported', [ClassName]);
  Result := 0;
end;

function TInputPipeStream.Read(var Buffer; Count: Longint): Longint;
begin
  Result := inherited Read(Buffer, Count);
  Inc(FPos, Result);
end;

function TInputPipeStream.Seek(const Offset: Int64; Origin: TSeekOrigin): Int64;
var
  Skip: Int64;
  Buf: array[0..1023] of Byte;
  N, Got: Longint;
begin
  { forward from where the reading is: what is skipped is read and dropped }
  Skip := Offset;
  if Origin = soBeginning then
    Skip := Offset - FPos;
  if (Skip < 0) or (Origin = soEnd) then
    InvalidSeek;
  while Skip > 0 do
  begin
    if Skip > SizeOf(Buf) then
      N := SizeOf(Buf)
    else
      N := Longint(Skip);
    Got := Read(Buf, N);
    if Got <= 0 then
      raise EReadError.Create('Stream read error');
    Dec(Skip, Got);
  end;
  Result := FPos;
end;

{ ---- TOutputPipeStream ---- }

destructor TOutputPipeStream.Destroy;
begin
  FileClose(Handle);
  inherited Destroy;
end;

procedure TOutputPipeStream.InvalidSeek;
begin
  { (Free Pascal's: TStream's, which this one doesn't override) }
  raise EStreamError.CreateFmt('Invalid stream operation %s.Seek', [ClassName]);
end;

function TOutputPipeStream.Read(var Buffer; Count: Longint): Longint;
begin
  raise EStreamError.CreateFmt('Reading from %s is not supported', [ClassName]);
  Result := 0;
end;

function TOutputPipeStream.Seek(const Offset: Int64; Origin: TSeekOrigin): Int64;
begin
  InvalidSeek;
  Result := 0;
end;

end.
