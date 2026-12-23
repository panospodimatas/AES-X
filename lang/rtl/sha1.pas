unit sha1;

{ gxPascal's RTL: Free Pascal's sha1 unit (FIPS 180-4's SHA-1). SHA1Init, SHA1Update, SHA1Final; SHA1String,
  SHA1Buffer, SHA1File; SHA1Print (lower-case hex) and SHA1Match. A string is hashed as its bytes (UTF-8).
  Written from FIPS 180-4 and Free Pascal's documentation. }

{$MODE OBJFPC}

interface

type
  TSHA1Digest = array[0..19] of Byte;
  TSHA1Context = record
    State: array[0..4] of Cardinal;
    Buffer: array[0..63] of Byte;
    BufCnt: PtrUInt;
    Length: QWord;
  end;

procedure SHA1Init(out ctx: TSHA1Context);
procedure SHA1Update(var ctx: TSHA1Context; const Buf; BufLen: PtrUInt);
procedure SHA1Final(var ctx: TSHA1Context; out Digest: TSHA1Digest);
function SHA1String(const S: string): TSHA1Digest;
function SHA1Buffer(const Buf; BufLen: PtrUInt): TSHA1Digest;
function SHA1File(const Filename: string; const Bufsize: PtrUInt = 1024): TSHA1Digest;
function SHA1Print(const Digest: TSHA1Digest): string;
function SHA1Match(const Digest1, Digest2: TSHA1Digest): Boolean;

implementation

function RolC(X: Cardinal; N: Integer): Cardinal; inline;
begin
  Result := (X shl N) or (X shr (32 - N));
end;

procedure SHA1Block(var ctx: TSHA1Context);
var
  W: array[0..79] of Cardinal;
  A, B, C, D, E, F, K, T: Cardinal;
  I: Integer;
begin
  for I := 0 to 15 do
    W[I] := (Cardinal(ctx.Buffer[I * 4]) shl 24) or (Cardinal(ctx.Buffer[I * 4 + 1]) shl 16) or
      (Cardinal(ctx.Buffer[I * 4 + 2]) shl 8) or Cardinal(ctx.Buffer[I * 4 + 3]);
  for I := 16 to 79 do
    W[I] := RolC(W[I - 3] xor W[I - 8] xor W[I - 14] xor W[I - 16], 1);
  A := ctx.State[0];
  B := ctx.State[1];
  C := ctx.State[2];
  D := ctx.State[3];
  E := ctx.State[4];
  for I := 0 to 79 do
  begin
    if I < 20 then
    begin
      F := (B and C) or ((not B) and D);
      K := $5A827999;
    end
    else if I < 40 then
    begin
      F := B xor C xor D;
      K := $6ED9EBA1;
    end
    else if I < 60 then
    begin
      F := (B and C) or (B and D) or (C and D);
      K := $8F1BBCDC;
    end
    else
    begin
      F := B xor C xor D;
      K := $CA62C1D6;
    end;
    T := RolC(A, 5) + F + E + K + W[I];
    E := D;
    D := C;
    C := RolC(B, 30);
    B := A;
    A := T;
  end;
  Inc(ctx.State[0], A);
  Inc(ctx.State[1], B);
  Inc(ctx.State[2], C);
  Inc(ctx.State[3], D);
  Inc(ctx.State[4], E);
end;

procedure SHA1Init(out ctx: TSHA1Context);
begin
  FillChar(ctx, SizeOf(ctx), 0);
  ctx.State[0] := $67452301;
  ctx.State[1] := $EFCDAB89;
  ctx.State[2] := $98BADCFE;
  ctx.State[3] := $10325476;
  ctx.State[4] := $C3D2E1F0;
end;

procedure SHA1Update(var ctx: TSHA1Context; const Buf; BufLen: PtrUInt);
var
  P: PByte;
  I: PtrInt;
begin
  P := PByte(@Buf);
  for I := 0 to PtrInt(BufLen) - 1 do
  begin
    ctx.Buffer[ctx.BufCnt] := P[I];
    Inc(ctx.BufCnt);
    if ctx.BufCnt = 64 then
    begin
      SHA1Block(ctx);
      ctx.BufCnt := 0;
    end;
  end;
  Inc(ctx.Length, BufLen);
end;

procedure SHA1Final(var ctx: TSHA1Context; out Digest: TSHA1Digest);
var
  Pad: array[0..71] of Byte;
  N, I: Integer;
  Bits: QWord;
begin
  Bits := ctx.Length * 8;
  FillChar(Pad, SizeOf(Pad), 0);
  Pad[0] := $80;
  if ctx.BufCnt < 56 then
    N := 56 - Integer(ctx.BufCnt)
  else
    N := 120 - Integer(ctx.BufCnt);
  SHA1Update(ctx, Pad, N);
  for I := 0 to 7 do
    Pad[I] := Byte(Bits shr (8 * (7 - I)));
  SHA1Update(ctx, Pad, 8);
  for I := 0 to 19 do
    Digest[I] := Byte(ctx.State[I shr 2] shr (8 * (3 - (I and 3))));
  FillChar(ctx, SizeOf(ctx), 0);
end;

function SHA1String(const S: string): TSHA1Digest;
var
  ctx: TSHA1Context;
begin
  SHA1Init(ctx);
  if Length(S) > 0 then
    SHA1Update(ctx, PChar(S)^, Length(S));
  SHA1Final(ctx, Result);
end;

function SHA1Buffer(const Buf; BufLen: PtrUInt): TSHA1Digest;
var
  ctx: TSHA1Context;
begin
  SHA1Init(ctx);
  SHA1Update(ctx, Buf, BufLen);
  SHA1Final(ctx, Result);
end;

function SHA1File(const Filename: string; const Bufsize: PtrUInt = 1024): TSHA1Digest;
var
  F: file;
  Buf: array of Byte;
  ctx: TSHA1Context;
  Count: Integer;
  OldMode: Integer;
begin
  SHA1Init(ctx);
  SetLength(Buf, Bufsize);
  OldMode := FileMode;
  FileMode := 0;
  Assign(F, Filename);
  {$I-}
  Reset(F, 1);
  {$I+}
  FileMode := OldMode;
  if IOResult = 0 then
  begin
    repeat
      BlockRead(F, Buf[0], Bufsize, Count);
      if Count > 0 then
        SHA1Update(ctx, Buf[0], Count);
    until Count = 0;
    Close(F);
  end;
  SHA1Final(ctx, Result);
end;

function SHA1Print(const Digest: TSHA1Digest): string;
const
  Hex: string = '0123456789abcdef';
var
  I: Integer;
begin
  SetLength(Result, 40);
  for I := 0 to 19 do
  begin
    Result[I * 2 + 1] := Hex[Digest[I] shr 4 + 1];
    Result[I * 2 + 2] := Hex[Digest[I] and 15 + 1];
  end;
end;

function SHA1Match(const Digest1, Digest2: TSHA1Digest): Boolean;
var
  I: Integer;
begin
  for I := 0 to 19 do
    if Digest1[I] <> Digest2[I] then
      Exit(False);
  Result := True;
end;

end.
