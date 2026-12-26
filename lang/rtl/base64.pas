unit base64;

{ gxPascal's RTL: Free Pascal's base64 unit. EncodeStringBase64 and DecodeStringBase64, and the streams
  TBase64EncodingStream (what is written goes to Source as base64; Flush or Free ends it with its '='s) and
  TBase64DecodingStream (what is read comes from Source's base64). Decoding is RFC 3548's in bdmStrict (a
  character outside the alphabet, an '=' before the end or a length not a multiple of 4 raises
  EBase64DecodingException) and RFC 2045's in bdmMIME (other characters skipped, the first '=' the end).
  Written from Free Pascal's documentation and RFC 4648. }

{$MODE OBJFPC}

interface

uses
  Classes, SysUtils;

type
  TBase64EncodingStream = class(TOwnerStream)
  protected
    TotalBytesProcessed, BytesWritten: LongWord;
    Buf: array[0..2] of Byte;
    BufSize: Integer;
  public
    destructor Destroy; override;
    function Flush: Boolean;
    function Read(var Buffer; Count: Longint): Longint; override;
    function Write(const Buffer; Count: Longint): Longint; override;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; override;
  end;

  TBase64DecodingMode = (bdmStrict, bdmMIME);

  TBase64DecodingStream = class(TOwnerStream)
  private
    FMode: TBase64DecodingMode;
    procedure SetMode(const AValue: TBase64DecodingMode);
    function DecodeBlock: Boolean;
  protected
    CurPos: Int64;
    DecodedSize: Int64;
    ReadBase64ByteCount: Int64;
    Buf: array[0..2] of Byte;
    BufLen: Integer;
    BufPos: Integer;
    FEOF: Boolean;
    function GetSize: Int64; override;
  public
    constructor Create(ASource: TStream); overload;
    constructor Create(ASource: TStream; AMode: TBase64DecodingMode); overload;
    procedure Reset;
    function Read(var Buffer; Count: Longint): Longint; override;
    function Write(const Buffer; Count: Longint): Longint; override;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; override;
    property EOF: Boolean read FEOF;
    property Mode: TBase64DecodingMode read FMode write SetMode;
  end;

  EBase64DecodingException = class(Exception);

function EncodeStringBase64(const s: string): string;
function DecodeStringBase64(const s: string; strict: Boolean = False): string;

implementation

const
  Alphabet: string = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/';

{ a character's six bits; -1 not in the alphabet, -2 '=' }
function SixBits(C: Char): Integer;
begin
  case C of
    'A'..'Z': Result := Ord(C) - Ord('A');
    'a'..'z': Result := Ord(C) - Ord('a') + 26;
    '0'..'9': Result := Ord(C) - Ord('0') + 52;
    '+': Result := 62;
    '/': Result := 63;
    '=': Result := -2;
  else
    Result := -1;
  end;
end;

{ ---- encoding ---- }

destructor TBase64EncodingStream.Destroy;
begin
  Flush;
  inherited Destroy;
end;

function TBase64EncodingStream.Flush: Boolean;
var
  Out4: array[0..3] of Char;
begin
  Result := BufSize > 0;
  if BufSize = 0 then
    Exit;
  Out4[0] := Alphabet[Buf[0] shr 2 + 1];
  if BufSize = 1 then
  begin
    Out4[1] := Alphabet[(Buf[0] and 3) shl 4 + 1];
    Out4[2] := '=';
  end
  else
  begin
    Out4[1] := Alphabet[((Buf[0] and 3) shl 4) or (Buf[1] shr 4) + 1];
    Out4[2] := Alphabet[(Buf[1] and 15) shl 2 + 1];
  end;
  Out4[3] := '=';
  Source.WriteBuffer(Out4, 4);
  Inc(BytesWritten, 4);
  BufSize := 0;
end;

function TBase64EncodingStream.Read(var Buffer; Count: Longint): Longint;
begin
  raise EStreamError.Create('Invalid stream operation');
  Result := 0;
end;

function TBase64EncodingStream.Write(const Buffer; Count: Longint): Longint;
var
  P: PByte;
  Out4: array[0..3] of Char;
  I: Integer;
begin
  P := PByte(@Buffer);
  for I := 0 to Count - 1 do
  begin
    Buf[BufSize] := P[I];
    Inc(BufSize);
    if BufSize = 3 then
    begin
      Out4[0] := Alphabet[Buf[0] shr 2 + 1];
      Out4[1] := Alphabet[((Buf[0] and 3) shl 4) or (Buf[1] shr 4) + 1];
      Out4[2] := Alphabet[((Buf[1] and 15) shl 2) or (Buf[2] shr 6) + 1];
      Out4[3] := Alphabet[Buf[2] and 63 + 1];
      Source.WriteBuffer(Out4, 4);
      Inc(BytesWritten, 4);
      BufSize := 0;
    end;
  end;
  Inc(TotalBytesProcessed, Count);
  Result := Count;
end;

{ only where it is: Position and Size }
function TBase64EncodingStream.Seek(const Offset: Int64; Origin: TSeekOrigin): Int64;
begin
  if (Offset = 0) and (Origin in [soCurrent, soEnd]) then
    Result := TotalBytesProcessed
  else if (Offset = TotalBytesProcessed) and (Origin = soBeginning) then
    Result := TotalBytesProcessed
  else
  begin
    raise EStreamError.Create('Invalid stream operation');
    Result := 0;
  end;
end;

{ ---- decoding ---- }

constructor TBase64DecodingStream.Create(ASource: TStream);
begin
  Create(ASource, bdmMIME);
end;

constructor TBase64DecodingStream.Create(ASource: TStream; AMode: TBase64DecodingMode);
begin
  inherited Create(ASource);
  FMode := AMode;
  Reset;
end;

procedure TBase64DecodingStream.SetMode(const AValue: TBase64DecodingMode);
begin
  if FMode = AValue then
    Exit;
  FMode := AValue;
  DecodedSize := -1;
end;

procedure TBase64DecodingStream.Reset;
begin
  ReadBase64ByteCount := 0;
  CurPos := 0;
  BufLen := 0;
  BufPos := 0;
  FEOF := False;
  DecodedSize := -1;
end;

{ the next 4 characters' 3 bytes (fewer at the end) into Buf; False at the end }
function TBase64DecodingStream.DecodeBlock: Boolean;
var
  Q: array[0..3] of Integer;
  N, Pad, V: Integer;
  C: Char;
begin
  Result := False;
  BufLen := 0;
  BufPos := 0;
  if FEOF then
    Exit;
  N := 0;
  Pad := 0;
  while N < 4 do
  begin
    if Source.Read(C, 1) <> 1 then
      Break;
    V := SixBits(C);
    if FMode = bdmMIME then
    begin
      if V = -1 then
        Continue;
      if V = -2 then
      begin
        FEOF := True;
        Break;
      end;
    end
    else
    begin
      if V = -1 then
        raise EBase64DecodingException.CreateFmt('Non-valid Base64 Encoding character in input', []);
      if V = -2 then
      begin
        Inc(Pad);
        V := 0;
      end
      else if Pad > 0 then
        raise EBase64DecodingException.CreateFmt('Non-valid Base64 Encoding character in input', []);
    end;
    Q[N] := V;
    Inc(N);
    Inc(ReadBase64ByteCount);
  end;
  if FMode = bdmStrict then
  begin
    if N = 0 then
    begin
      FEOF := True;
      Exit;
    end;
    if (N < 4) or (Pad > 2) then
      raise EBase64DecodingException.CreateFmt('Input stream was truncated at non-4 byte boundary', []);
    if Pad > 0 then
      FEOF := True;
    N := 4 - Pad;
  end
  else if N < 4 then
    FEOF := True;
  if N >= 2 then
  begin
    Buf[0] := Byte((Q[0] shl 2) or (Q[1] shr 4));
    BufLen := 1;
  end;
  if N >= 3 then
  begin
    Buf[1] := Byte(((Q[1] and 15) shl 4) or (Q[2] shr 2));
    BufLen := 2;
  end;
  if N >= 4 then
  begin
    Buf[2] := Byte(((Q[2] and 3) shl 6) or Q[3]);
    BufLen := 3;
  end;
  Result := BufLen > 0;
end;

function TBase64DecodingStream.Read(var Buffer; Count: Longint): Longint;
var
  P: PByte;
begin
  Result := 0;
  P := PByte(@Buffer);
  while Result < Count do
  begin
    if BufPos >= BufLen then
      if not DecodeBlock then
        Break;
    P[Result] := Buf[BufPos];
    Inc(BufPos);
    Inc(Result);
  end;
  Inc(CurPos, Result);
end;

function TBase64DecodingStream.Write(const Buffer; Count: Longint): Longint;
begin
  raise EStreamError.Create('Invalid stream operation');
  Result := 0;
end;

{ the decoded size: Source read to the end, then back (strict: from its length) }
function TBase64DecodingStream.GetSize: Int64;
var
  Keep: Int64;
  Tmp: array[0..255] of Byte;
  Pos0: Int64;
  SaveBuf: array[0..2] of Byte;
  SaveLen, SavePos: Integer;
  SaveEOF: Boolean;
  SaveCount: Int64;
  N: Longint;
begin
  if DecodedSize >= 0 then
    Exit(DecodedSize);
  Keep := Source.Position;
  Pos0 := CurPos;
  SaveBuf := Buf;
  SaveLen := BufLen;
  SavePos := BufPos;
  SaveEOF := FEOF;
  SaveCount := ReadBase64ByteCount;
  Result := CurPos + (BufLen - BufPos);
  BufPos := BufLen;
  repeat
    N := Read(Tmp, SizeOf(Tmp));
    Inc(Result, N);
  until N = 0;
  DecodedSize := Result;
  Source.Position := Keep;
  CurPos := Pos0;
  Buf := SaveBuf;
  BufLen := SaveLen;
  BufPos := SavePos;
  FEOF := SaveEOF;
  ReadBase64ByteCount := SaveCount;
end;

{ forward only: Position, a skip ahead, a Reset with Seek(0, soBeginning) when Source can go back }
function TBase64DecodingStream.Seek(const Offset: Int64; Origin: TSeekOrigin): Int64;
var
  Target: Int64;
  Tmp: array[0..255] of Byte;
  N: Longint;
begin
  case Origin of
    soBeginning: Target := Offset;
    soCurrent: Target := CurPos + Offset;
  else
    Target := GetSize + Offset;
  end;
  if Target < CurPos then
  begin
    Source.Position := Source.Position - ReadBase64ByteCount;
    Reset;
  end;
  while CurPos < Target do
  begin
    N := Target - CurPos;
    if N > SizeOf(Tmp) then
      N := SizeOf(Tmp);
    if Read(Tmp, N) = 0 then
      Break;
  end;
  Result := CurPos;
end;

{ ---- strings ---- }

function EncodeStringBase64(const s: string): string;
var
  I, N, O: Integer;
  B0, B1, B2: Integer;
begin
  N := Length(s);
  SetLength(Result, ((N + 2) div 3) * 4);
  I := 1;
  O := 1;
  while I + 2 <= N do
  begin
    B0 := Ord(s[I]);
    B1 := Ord(s[I + 1]);
    B2 := Ord(s[I + 2]);
    Result[O] := Alphabet[B0 shr 2 + 1];
    Result[O + 1] := Alphabet[((B0 and 3) shl 4) or (B1 shr 4) + 1];
    Result[O + 2] := Alphabet[((B1 and 15) shl 2) or (B2 shr 6) + 1];
    Result[O + 3] := Alphabet[B2 and 63 + 1];
    Inc(I, 3);
    Inc(O, 4);
  end;
  if N - I = 0 then
  begin
    B0 := Ord(s[I]);
    Result[O] := Alphabet[B0 shr 2 + 1];
    Result[O + 1] := Alphabet[(B0 and 3) shl 4 + 1];
    Result[O + 2] := '=';
    Result[O + 3] := '=';
  end
  else if N - I = 1 then
  begin
    B0 := Ord(s[I]);
    B1 := Ord(s[I + 1]);
    Result[O] := Alphabet[B0 shr 2 + 1];
    Result[O + 1] := Alphabet[((B0 and 3) shl 4) or (B1 shr 4) + 1];
    Result[O + 2] := Alphabet[(B1 and 15) shl 2 + 1];
    Result[O + 3] := '=';
  end;
end;

function DecodeStringBase64(const s: string; strict: Boolean = False): string;
var
  Src: TStringStream;
  Dec: TBase64DecodingStream;
  Chunk: array[0..1023] of Char;
  N, L: Integer;
begin
  Result := '';
  Src := TStringStream.Create(s);
  try
    if strict then
      Dec := TBase64DecodingStream.Create(Src, bdmStrict)
    else
      Dec := TBase64DecodingStream.Create(Src, bdmMIME);
    try
      repeat
        N := Dec.Read(Chunk, SizeOf(Chunk));
        if N > 0 then
        begin
          L := Length(Result);
          SetLength(Result, L + N);
          Move(Chunk[0], Result[L + 1], N);
        end;
      until N = 0;
    finally
      Dec.Free;
    end;
  finally
    Src.Free;
  end;
end;

end.
