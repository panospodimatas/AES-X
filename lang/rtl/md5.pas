unit md5;

{ gxPascal's RTL: Free Pascal's md5 unit -- MD2, MD4 and MD5 (RFC 1319, 1320, 1321). MDInit, MDUpdate, MDFinal
  and the MD5Init ... forms of them; MDString, MDBuffer, MDFile and MD5String ...; MDPrint (lower-case hex) and
  MDMatch. A string is hashed as its bytes (UTF-8). Written from the RFCs and Free Pascal's documentation. }

{$MODE OBJFPC}

interface

const
  MDDefBufSize = 1024;

type
  TMDVersion = (MD_VERSION_2, MD_VERSION_4, MD_VERSION_5);

  PMDDigest = ^TMDDigest;
  TMDDigest = array[0..15] of Byte;
  TMD2Digest = TMDDigest;
  TMD4Digest = TMDDigest;
  TMD5Digest = TMDDigest;
  PMD2Digset = PMDDigest;
  PMD4Digset = PMDDigest;
  PMD5Digset = PMDDigest;

  PMDContext = ^TMDContext;
  TMDContext = record
    Version: TMDVersion;
    State: array[0..3] of Cardinal;
    BufCnt: QWord;
    Buffer: array[0..63] of Byte;
    Length: QWord;
    Checksum: array[0..15] of Byte;   { MD2's }
    MD2X: array[0..47] of Byte;       { MD2's state }
  end;
  TMD2Context = TMDContext;
  TMD4Context = TMDContext;
  TMD5Context = TMDContext;
  PMD2Context = PMDContext;
  PMD4Context = PMDContext;
  PMD5Context = PMDContext;

procedure MDInit(out Context: TMDContext; const Version: TMDVersion);
procedure MDUpdate(var Context: TMDContext; var Buf; const BufLen: PtrUInt);
procedure MDFinal(var Context: TMDContext; out Digest: TMDDigest);

function MDString(const S: string; const Version: TMDVersion): TMDDigest;
function MDBuffer(var Buf; const BufLen: PtrUInt; const Version: TMDVersion): TMDDigest;
function MDFile(const Filename: string; const Version: TMDVersion; const Bufsize: PtrUInt = MDDefBufSize): TMDDigest;

function MDPrint(const Digest: TMDDigest): string;
function MDMatch(const Digest1, Digest2: TMDDigest): Boolean;

procedure MD2Init(out Context: TMD2Context);
procedure MD2Update(var Context: TMD2Context; var Buf; const BufLen: PtrUInt);
procedure MD2Final(var Context: TMD2Context; out Digest: TMD2Digest);
procedure MD4Init(out Context: TMD4Context);
procedure MD4Update(var Context: TMD4Context; var Buf; const BufLen: PtrUInt);
procedure MD4Final(var Context: TMD4Context; out Digest: TMD4Digest);
procedure MD5Init(out Context: TMD5Context);
procedure MD5Update(var Context: TMD5Context; var Buf; const BufLen: PtrUInt);
procedure MD5Final(var Context: TMD5Context; out Digest: TMD5Digest);

function MD2String(const S: string): TMD2Digest;
function MD2Buffer(var Buf; const BufLen: PtrUInt): TMD2Digest;
function MD2File(const Filename: string; const Bufsize: PtrUInt = MDDefBufSize): TMD2Digest;
function MD4String(const S: string): TMD4Digest;
function MD4Buffer(var Buf; const BufLen: PtrUInt): TMD4Digest;
function MD4File(const Filename: string; const Bufsize: PtrUInt = MDDefBufSize): TMD4Digest;
function MD5String(const S: string): TMD5Digest;
function MD5Buffer(var Buf; const BufLen: PtrUInt): TMD5Digest;
function MD5File(const Filename: string; const Bufsize: PtrUInt = MDDefBufSize): TMD5Digest;

function MD2Print(const Digest: TMD2Digest): string;
function MD2Match(const Digest1, Digest2: TMD2Digest): Boolean;
function MD4Print(const Digest: TMD4Digest): string;
function MD4Match(const Digest1, Digest2: TMD4Digest): Boolean;
function MD5Print(const Digest: TMD5Digest): string;
function MD5Match(const Digest1, Digest2: TMD5Digest): Boolean;

implementation

{ MD2's permutation of 0..255 from pi's digits (RFC 1319) }
const
  PiSubst: array[0..255] of Byte = (
    41, 46, 67, 201, 162, 216, 124, 1, 61, 54, 84, 161, 236, 240, 6, 19,
    98, 167, 5, 243, 192, 199, 115, 140, 152, 147, 43, 217, 188, 76, 130, 202,
    30, 155, 87, 60, 253, 212, 224, 22, 103, 66, 111, 24, 138, 23, 229, 18,
    190, 78, 196, 214, 218, 158, 222, 73, 160, 251, 245, 142, 187, 47, 238, 122,
    169, 104, 121, 145, 21, 178, 7, 63, 148, 194, 16, 137, 11, 34, 95, 33,
    128, 127, 93, 154, 90, 144, 50, 39, 53, 62, 204, 231, 191, 247, 151, 3,
    255, 25, 48, 179, 72, 165, 181, 209, 215, 94, 146, 42, 172, 86, 170, 198,
    79, 184, 56, 210, 150, 164, 125, 182, 118, 252, 107, 226, 156, 116, 4, 241,
    69, 157, 112, 89, 100, 113, 135, 32, 134, 91, 207, 101, 230, 45, 168, 2,
    27, 96, 37, 173, 174, 176, 185, 246, 28, 70, 97, 105, 52, 64, 126, 15,
    85, 71, 163, 35, 221, 81, 175, 58, 195, 92, 249, 206, 186, 197, 234, 38,
    44, 83, 13, 110, 133, 40, 132, 9, 211, 223, 205, 244, 65, 129, 77, 82,
    106, 220, 55, 200, 108, 193, 171, 250, 36, 225, 123, 8, 12, 189, 177, 74,
    120, 136, 149, 139, 227, 99, 232, 109, 233, 203, 213, 254, 59, 0, 29, 57,
    242, 239, 183, 14, 102, 88, 208, 228, 166, 119, 114, 248, 235, 117, 75, 10,
    49, 68, 80, 180, 143, 237, 31, 26, 219, 153, 141, 51, 159, 17, 131, 20);

  MD5S: array[0..63] of Byte = (
    7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
    5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
    4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
    6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21);

  { floor(abs(sin(i + 1)) * 2^32) }
  MD5K: array[0..63] of Cardinal = (
    $d76aa478, $e8c7b756, $242070db, $c1bdceee, $f57c0faf, $4787c62a, $a8304613, $fd469501,
    $698098d8, $8b44f7af, $ffff5bb1, $895cd7be, $6b901122, $fd987193, $a679438e, $49b40821,
    $f61e2562, $c040b340, $265e5a51, $e9b6c7aa, $d62f105d, $02441453, $d8a1e681, $e7d3fbc8,
    $21e1cde6, $c33707d6, $f4d50d87, $455a14ed, $a9e3e905, $fcefa3f8, $676f02d9, $8d2a4c8a,
    $fffa3942, $8771f681, $6d9d6122, $fde5380c, $a4beea44, $4bdecfa9, $f6bb4b60, $bebfbc70,
    $289b7ec6, $eaa127fa, $d4ef3085, $04881d05, $d9d4d039, $e6db99e5, $1fa27cf8, $c4ac5665,
    $f4292244, $432aff97, $ab9423a7, $fc93a039, $655b59c3, $8f0ccc92, $ffeff47d, $85845dd1,
    $6fa87e4f, $fe2ce6e0, $a3014314, $4e0811a1, $f7537e82, $bd3af235, $2ad7d2bb, $eb86d391);

function RolC(X: Cardinal; N: Integer): Cardinal; inline;
begin
  Result := (X shl N) or (X shr (32 - N));
end;

{ a 64-byte block's words, little-endian }
procedure Words(const Block: array of Byte; out W: array of Cardinal);
var
  I: Integer;
begin
  for I := 0 to 15 do
    W[I] := Cardinal(Block[I * 4]) or (Cardinal(Block[I * 4 + 1]) shl 8) or (Cardinal(Block[I * 4 + 2]) shl 16) or
      (Cardinal(Block[I * 4 + 3]) shl 24);
end;

procedure MD5Block(var C: TMDContext);
var
  W: array[0..15] of Cardinal;
  A, B, CC, D, F, T: Cardinal;
  I, G: Integer;
begin
  Words(C.Buffer, W);
  A := C.State[0];
  B := C.State[1];
  CC := C.State[2];
  D := C.State[3];
  for I := 0 to 63 do
  begin
    case I shr 4 of
      0: begin F := (B and CC) or ((not B) and D); G := I; end;
      1: begin F := (D and B) or ((not D) and CC); G := (5 * I + 1) and 15; end;
      2: begin F := B xor CC xor D; G := (3 * I + 5) and 15; end;
    else
      begin F := CC xor (B or (not D)); G := (7 * I) and 15; end;
    end;
    T := D;
    D := CC;
    CC := B;
    B := B + RolC(A + F + MD5K[I] + W[G], MD5S[I]);
    A := T;
  end;
  Inc(C.State[0], A);
  Inc(C.State[1], B);
  Inc(C.State[2], CC);
  Inc(C.State[3], D);
end;

procedure MD4Block(var C: TMDContext);
const
  R2: array[0..15] of Integer = (0, 4, 8, 12, 1, 5, 9, 13, 2, 6, 10, 14, 3, 7, 11, 15);
  R3: array[0..15] of Integer = (0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15);
  S1: array[0..3] of Integer = (3, 7, 11, 19);
  S2: array[0..3] of Integer = (3, 5, 9, 13);
  S3: array[0..3] of Integer = (3, 9, 11, 15);
var
  W: array[0..15] of Cardinal;
  X: array[0..3] of Cardinal;
  I, K: Integer;
  F: Cardinal;
begin
  Words(C.Buffer, W);
  for I := 0 to 3 do
    X[I] := C.State[I];
  { X[(4 - I mod 4) mod 4] is a, d, c, b in turn }
  for I := 0 to 15 do
  begin
    K := (4 - I mod 4) mod 4;
    F := (X[(K + 1) and 3] and X[(K + 2) and 3]) or ((not X[(K + 1) and 3]) and X[(K + 3) and 3]);
    X[K] := RolC(X[K] + F + W[I], S1[I mod 4]);
  end;
  for I := 0 to 15 do
  begin
    K := (4 - I mod 4) mod 4;
    F := (X[(K + 1) and 3] and X[(K + 2) and 3]) or (X[(K + 1) and 3] and X[(K + 3) and 3]) or
      (X[(K + 2) and 3] and X[(K + 3) and 3]);
    X[K] := RolC(X[K] + F + W[R2[I]] + $5A827999, S2[I mod 4]);
  end;
  for I := 0 to 15 do
  begin
    K := (4 - I mod 4) mod 4;
    F := X[(K + 1) and 3] xor X[(K + 2) and 3] xor X[(K + 3) and 3];
    X[K] := RolC(X[K] + F + W[R3[I]] + $6ED9EBA1, S3[I mod 4]);
  end;
  for I := 0 to 3 do
    Inc(C.State[I], X[I]);
end;

{ MD2's 16-byte block at Block (RFC 1319 3.2-3.4): the checksum, then the 48-byte state's 18 rounds }
procedure MD2Block(var C: TMDContext; const Block: array of Byte);
var
  I, J: Integer;
  T: Byte;
begin
  T := C.Checksum[15];
  for I := 0 to 15 do
  begin
    C.Checksum[I] := C.Checksum[I] xor PiSubst[Block[I] xor T];
    T := C.Checksum[I];
  end;
  for I := 0 to 15 do
  begin
    C.MD2X[16 + I] := Block[I];
    C.MD2X[32 + I] := C.MD2X[I] xor Block[I];
  end;
  T := 0;
  for J := 0 to 17 do
  begin
    for I := 0 to 47 do
    begin
      C.MD2X[I] := C.MD2X[I] xor PiSubst[T];
      T := C.MD2X[I];
    end;
    T := Byte(T + J);
  end;
end;

procedure MDInit(out Context: TMDContext; const Version: TMDVersion);
begin
  FillChar(Context, SizeOf(Context), 0);
  Context.Version := Version;
  Context.State[0] := $67452301;
  Context.State[1] := $efcdab89;
  Context.State[2] := $98badcfe;
  Context.State[3] := $10325476;
end;

procedure MDUpdate(var Context: TMDContext; var Buf; const BufLen: PtrUInt);
var
  P: PByte;
  I: PtrInt;
  Size: Integer;
begin
  if Context.Version = MD_VERSION_2 then
    Size := 16
  else
    Size := 64;
  P := PByte(@Buf);
  for I := 0 to PtrInt(BufLen) - 1 do
  begin
    Context.Buffer[Context.BufCnt] := P[I];
    Inc(Context.BufCnt);
    if Context.BufCnt = QWord(Size) then
    begin
      case Context.Version of
        MD_VERSION_2: MD2Block(Context, Context.Buffer);
        MD_VERSION_4: MD4Block(Context);
      else
        MD5Block(Context);
      end;
      Context.BufCnt := 0;
    end;
  end;
  Inc(Context.Length, BufLen);
end;

procedure MDFinal(var Context: TMDContext; out Digest: TMDDigest);
var
  Pad: array[0..71] of Byte;
  N, I: Integer;
  Bits: QWord;
  Sum: array[0..15] of Byte;
begin
  if Context.Version = MD_VERSION_2 then
  begin
    N := 16 - Integer(Context.BufCnt);
    for I := 0 to N - 1 do
      Pad[I] := Byte(N);
    MDUpdate(Context, Pad, N);
    for I := 0 to 15 do
      Sum[I] := Context.Checksum[I];
    MDUpdate(Context, Sum, 16);
    for I := 0 to 15 do
      Digest[I] := Context.MD2X[I];
  end
  else
  begin
    Bits := Context.Length * 8;
    FillChar(Pad, SizeOf(Pad), 0);
    Pad[0] := $80;
    if Context.BufCnt < 56 then
      N := 56 - Integer(Context.BufCnt)
    else
      N := 120 - Integer(Context.BufCnt);
    MDUpdate(Context, Pad, N);
    for I := 0 to 7 do
      Pad[I] := Byte(Bits shr (8 * I));
    MDUpdate(Context, Pad, 8);
    for I := 0 to 15 do
      Digest[I] := Byte(Context.State[I shr 2] shr (8 * (I and 3)));
  end;
  FillChar(Context, SizeOf(Context), 0);
end;

function MDBuffer(var Buf; const BufLen: PtrUInt; const Version: TMDVersion): TMDDigest;
var
  C: TMDContext;
begin
  MDInit(C, Version);
  MDUpdate(C, Buf, BufLen);
  MDFinal(C, Result);
end;

function MDString(const S: string; const Version: TMDVersion): TMDDigest;
var
  C: TMDContext;
  Dummy: Byte;
begin
  MDInit(C, Version);
  if Length(S) > 0 then
    MDUpdate(C, PChar(S)^, Length(S))
  else
    MDUpdate(C, Dummy, 0);
  MDFinal(C, Result);
end;

function MDFile(const Filename: string; const Version: TMDVersion; const Bufsize: PtrUInt = MDDefBufSize): TMDDigest;
var
  F: file;
  Buf: array of Byte;
  C: TMDContext;
  Count: Integer;
  OldMode: Integer;
begin
  MDInit(C, Version);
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
        MDUpdate(C, Buf[0], Count);
    until Count = 0;
    Close(F);
  end;
  MDFinal(C, Result);
end;

function MDPrint(const Digest: TMDDigest): string;
const
  Hex: string = '0123456789abcdef';
var
  I: Integer;
begin
  SetLength(Result, 32);
  for I := 0 to 15 do
  begin
    Result[I * 2 + 1] := Hex[Digest[I] shr 4 + 1];
    Result[I * 2 + 2] := Hex[Digest[I] and 15 + 1];
  end;
end;

function MDMatch(const Digest1, Digest2: TMDDigest): Boolean;
var
  I: Integer;
begin
  for I := 0 to 15 do
    if Digest1[I] <> Digest2[I] then
      Exit(False);
  Result := True;
end;

procedure MD2Init(out Context: TMD2Context); begin MDInit(Context, MD_VERSION_2); end;
procedure MD4Init(out Context: TMD4Context); begin MDInit(Context, MD_VERSION_4); end;
procedure MD5Init(out Context: TMD5Context); begin MDInit(Context, MD_VERSION_5); end;
procedure MD2Update(var Context: TMD2Context; var Buf; const BufLen: PtrUInt); begin MDUpdate(Context, Buf, BufLen); end;
procedure MD4Update(var Context: TMD4Context; var Buf; const BufLen: PtrUInt); begin MDUpdate(Context, Buf, BufLen); end;
procedure MD5Update(var Context: TMD5Context; var Buf; const BufLen: PtrUInt); begin MDUpdate(Context, Buf, BufLen); end;
procedure MD2Final(var Context: TMD2Context; out Digest: TMD2Digest); begin MDFinal(Context, Digest); end;
procedure MD4Final(var Context: TMD4Context; out Digest: TMD4Digest); begin MDFinal(Context, Digest); end;
procedure MD5Final(var Context: TMD5Context; out Digest: TMD5Digest); begin MDFinal(Context, Digest); end;

function MD2String(const S: string): TMD2Digest; begin Result := MDString(S, MD_VERSION_2); end;
function MD4String(const S: string): TMD4Digest; begin Result := MDString(S, MD_VERSION_4); end;
function MD5String(const S: string): TMD5Digest; begin Result := MDString(S, MD_VERSION_5); end;
function MD2Buffer(var Buf; const BufLen: PtrUInt): TMD2Digest; begin Result := MDBuffer(Buf, BufLen, MD_VERSION_2); end;
function MD4Buffer(var Buf; const BufLen: PtrUInt): TMD4Digest; begin Result := MDBuffer(Buf, BufLen, MD_VERSION_4); end;
function MD5Buffer(var Buf; const BufLen: PtrUInt): TMD5Digest; begin Result := MDBuffer(Buf, BufLen, MD_VERSION_5); end;
function MD2File(const Filename: string; const Bufsize: PtrUInt = MDDefBufSize): TMD2Digest;
begin
  Result := MDFile(Filename, MD_VERSION_2, Bufsize);
end;
function MD4File(const Filename: string; const Bufsize: PtrUInt = MDDefBufSize): TMD4Digest;
begin
  Result := MDFile(Filename, MD_VERSION_4, Bufsize);
end;
function MD5File(const Filename: string; const Bufsize: PtrUInt = MDDefBufSize): TMD5Digest;
begin
  Result := MDFile(Filename, MD_VERSION_5, Bufsize);
end;

function MD2Print(const Digest: TMD2Digest): string; begin Result := MDPrint(Digest); end;
function MD4Print(const Digest: TMD4Digest): string; begin Result := MDPrint(Digest); end;
function MD5Print(const Digest: TMD5Digest): string; begin Result := MDPrint(Digest); end;
function MD2Match(const Digest1, Digest2: TMD2Digest): Boolean; begin Result := MDMatch(Digest1, Digest2); end;
function MD4Match(const Digest1, Digest2: TMD4Digest): Boolean; begin Result := MDMatch(Digest1, Digest2); end;
function MD5Match(const Digest1, Digest2: TMD5Digest): Boolean; begin Result := MDMatch(Digest1, Digest2); end;

end.
