unit Hash;
{ gxPascal's RTL: Delphi's System.Hash -- MD5, SHA-1, SHA-2 (224 to 512 bits) and their HMACs, Bob Jenkins' hash and
  FNV-1a, of strings (their UTF-8 bytes), bytes, streams and files.  Written from Delphi's documentation, RFC 1321,
  RFC 2104, FIPS 180-4 and lookup3's and FNV's published descriptions. }

{$MODE DELPHI}
{$Q-}
{$R-}

interface

uses
  SysUtils, Classes;

type
  { which one a THashState makes, its block so far and its words (gxPascal's own) }
  THashKind = (hkMD5, hkSHA1, hkSHA224, hkSHA256, hkSHA384, hkSHA512, hkSHA512_224, hkSHA512_256);
  THashState = record
    Kind: THashKind;
    Used: Integer;
    Total: QWord;
    Block: array[0..127] of Byte;
    A: array[0..7] of LongWord;
    B: array[0..7] of QWord;
  end;

  THash = record
    class function DigestAsInteger(const ADigest: TBytes): Integer; static;
    { its bytes as hexadecimal digits, in lower case }
    class function DigestAsString(const ADigest: TBytes): string; static;
    class function DigestAsStringGUID(const ADigest: TBytes): string; static;
    class function GetRandomString(const ALen: Integer = 10): string; static;
    class function ToBigEndian(AValue: Cardinal): Cardinal; overload; static;
    class function ToBigEndian(AValue: UInt64): UInt64; overload; static;
  end;

  THashMD5 = record
  private
    FState: THashState;
  public
    class function Create: THashMD5; static;
    procedure Reset;
    procedure Update(const AData; ALength: Cardinal); overload;
    procedure Update(const AData: TBytes; ALength: Cardinal = 0); overload;
    procedure Update(const Input: string); overload;
    function GetBlockSize: Integer;
    function GetHashSize: Integer;
    function HashAsBytes: TBytes;
    function HashAsString: string;
    class function GetHashBytes(const AString: string): TBytes; overload; static;
    class function GetHashBytes(const AStream: TStream): TBytes; overload; static;
    class function GetHashBytesFromFile(const AFileName: TFileName): TBytes; static;
    class function GetHashString(const AString: string): string; overload; static;
    class function GetHashString(const AStream: TStream): string; overload; static;
    class function GetHashStringFromFile(const AFileName: TFileName): string; static;
    class function GetHMAC(const AData, AKey: string): string; static;
    class function GetHMACAsBytes(const AData: string; const AKey: string): TBytes; overload; static;
    class function GetHMACAsBytes(const AData: string; const AKey: TBytes): TBytes; overload; static;
    class function GetHMACAsBytes(const AData: TBytes; const AKey: string): TBytes; overload; static;
    class function GetHMACAsBytes(const AData: TBytes; const AKey: TBytes): TBytes; overload; static;
  end;

  THashSHA1 = record
  private
    FState: THashState;
  public
    class function Create: THashSHA1; static;
    procedure Reset;
    procedure Update(const AData; ALength: Cardinal); overload;
    procedure Update(const AData: TBytes; ALength: Cardinal = 0); overload;
    procedure Update(const Input: string); overload;
    function GetBlockSize: Integer;
    function GetHashSize: Integer;
    function HashAsBytes: TBytes;
    function HashAsString: string;
    class function GetHashBytes(const AString: string): TBytes; overload; static;
    class function GetHashBytes(const AStream: TStream): TBytes; overload; static;
    class function GetHashBytesFromFile(const AFileName: TFileName): TBytes; static;
    class function GetHashString(const AString: string): string; overload; static;
    class function GetHashString(const AStream: TStream): string; overload; static;
    class function GetHashStringFromFile(const AFileName: TFileName): string; static;
    class function GetHMAC(const AData, AKey: string): string; static;
    class function GetHMACAsBytes(const AData: string; const AKey: string): TBytes; overload; static;
    class function GetHMACAsBytes(const AData: string; const AKey: TBytes): TBytes; overload; static;
    class function GetHMACAsBytes(const AData: TBytes; const AKey: string): TBytes; overload; static;
    class function GetHMACAsBytes(const AData: TBytes; const AKey: TBytes): TBytes; overload; static;
  end;

  THashSHA2 = record
  private
    FState: THashState;
  public
{$SCOPEDENUMS ON}
  type
    TSHA2Version = (SHA224, SHA256, SHA384, SHA512, SHA512_224, SHA512_256);
{$SCOPEDENUMS OFF}
  public
    class function Create(AHashVersion: TSHA2Version = TSHA2Version.SHA256): THashSHA2; static;
    procedure Reset;
    procedure Update(const AData; ALength: Cardinal); overload;
    procedure Update(const AData: TBytes; ALength: Cardinal = 0); overload;
    procedure Update(const Input: string); overload;
    function GetBlockSize: Integer;
    function GetHashSize: Integer;
    function HashAsBytes: TBytes;
    function HashAsString: string;
    class function GetHashBytes(const AString: string; AHashVersion: TSHA2Version = TSHA2Version.SHA256): TBytes; overload; static;
    class function GetHashBytes(const AStream: TStream; AHashVersion: TSHA2Version = TSHA2Version.SHA256): TBytes; overload; static;
    class function GetHashBytesFromFile(const AFileName: TFileName; AHashVersion: TSHA2Version = TSHA2Version.SHA256): TBytes; static;
    class function GetHashString(const AString: string; AHashVersion: TSHA2Version = TSHA2Version.SHA256): string; overload; static;
    class function GetHashString(const AStream: TStream; AHashVersion: TSHA2Version = TSHA2Version.SHA256): string; overload; static;
    class function GetHashStringFromFile(const AFileName: TFileName; AHashVersion: TSHA2Version = TSHA2Version.SHA256): string; static;
    class function GetHMAC(const AData, AKey: string; AHashVersion: TSHA2Version = TSHA2Version.SHA256): string; static;
    class function GetHMACAsBytes(const AData: string; const AKey: string; AHashVersion: TSHA2Version = TSHA2Version.SHA256): TBytes; overload; static;
    class function GetHMACAsBytes(const AData: string; const AKey: TBytes; AHashVersion: TSHA2Version = TSHA2Version.SHA256): TBytes; overload; static;
    class function GetHMACAsBytes(const AData: TBytes; const AKey: string; AHashVersion: TSHA2Version = TSHA2Version.SHA256): TBytes; overload; static;
    class function GetHMACAsBytes(const AData: TBytes; const AKey: TBytes; AHashVersion: TSHA2Version = TSHA2Version.SHA256): TBytes; overload; static;
  end;

  THashBobJenkins = record
  private
    FHash: Integer;
    FData: TBytes;
    FStart: Integer;
  public
    class function Create: THashBobJenkins; static;
    procedure Reset(AInitialValue: Integer = 0);
    procedure Update(const AData; ALength: Cardinal); overload;
    procedure Update(const AData: TBytes; ALength: Cardinal = 0); overload;
    procedure Update(const Input: string); overload;
    function HashAsBytes: TBytes;
    function HashAsInteger: Integer;
    function HashAsString: string;
    class function GetHashBytes(const AData: string): TBytes; static;
    class function GetHashString(const AString: string): string; static;
    class function GetHashValue(const AData: string): Integer; overload; static;
    class function GetHashValue(const AData; ALength: Integer; AInitialValue: Integer = 0): Integer; overload; static;
  end;

  THashFNV1a32 = record
  private
    FValue: Cardinal;
  public const
    FNV_PRIME = $01000193;
    FNV_SEED = $811C9DC5;
  public
    class function Create: THashFNV1a32; static;
    procedure Reset(AInitialValue: Cardinal = FNV_SEED);
    procedure Update(const AData; ALength: Cardinal); overload;
    procedure Update(const AData: TBytes; ALength: Cardinal = 0); overload;
    procedure Update(const Input: string); overload;
    function HashAsBytes: TBytes;
    function HashAsInteger: Integer;
    function HashAsString: string;
    class function GetHashBytes(const AData: string): TBytes; static;
    class function GetHashString(const AString: string): string; static;
    class function GetHashValue(const AData: string): Integer; overload; static;
    class function GetHashValue(const AData; ALength: Cardinal; AInitialValue: Integer = Integer(FNV_SEED)): Integer; overload; static;
  end;

  THashFNV1a64 = record
  private
    FValue: UInt64;
  public
    class function Create: THashFNV1a64; static;
    procedure Reset;
    procedure Update(const AData; ALength: Cardinal); overload;
    procedure Update(const AData: TBytes; ALength: Cardinal = 0); overload;
    procedure Update(const Input: string); overload;
    function HashAsBytes: TBytes;
    function HashAsInteger: Int64;
    function HashAsString: string;
    class function GetHashBytes(const AData: string): TBytes; static;
    class function GetHashString(const AString: string): string; static;
    class function GetHashValue(const AData: string): Int64; overload; static;
    class function GetHashValue(const AData; ALength: Cardinal): Int64; overload; static;
  end;

implementation

const
  KMD5: array[0..63] of LongWord = (
    LongWord($D76AA478), LongWord($E8C7B756), LongWord($242070DB), LongWord($C1BDCEEE),
    LongWord($F57C0FAF), LongWord($4787C62A), LongWord($A8304613), LongWord($FD469501),
    LongWord($698098D8), LongWord($8B44F7AF), LongWord($FFFF5BB1), LongWord($895CD7BE),
    LongWord($6B901122), LongWord($FD987193), LongWord($A679438E), LongWord($49B40821),
    LongWord($F61E2562), LongWord($C040B340), LongWord($265E5A51), LongWord($E9B6C7AA),
    LongWord($D62F105D), LongWord($02441453), LongWord($D8A1E681), LongWord($E7D3FBC8),
    LongWord($21E1CDE6), LongWord($C33707D6), LongWord($F4D50D87), LongWord($455A14ED),
    LongWord($A9E3E905), LongWord($FCEFA3F8), LongWord($676F02D9), LongWord($8D2A4C8A),
    LongWord($FFFA3942), LongWord($8771F681), LongWord($6D9D6122), LongWord($FDE5380C),
    LongWord($A4BEEA44), LongWord($4BDECFA9), LongWord($F6BB4B60), LongWord($BEBFBC70),
    LongWord($289B7EC6), LongWord($EAA127FA), LongWord($D4EF3085), LongWord($04881D05),
    LongWord($D9D4D039), LongWord($E6DB99E5), LongWord($1FA27CF8), LongWord($C4AC5665),
    LongWord($F4292244), LongWord($432AFF97), LongWord($AB9423A7), LongWord($FC93A039),
    LongWord($655B59C3), LongWord($8F0CCC92), LongWord($FFEFF47D), LongWord($85845DD1),
    LongWord($6FA87E4F), LongWord($FE2CE6E0), LongWord($A3014314), LongWord($4E0811A1),
    LongWord($F7537E82), LongWord($BD3AF235), LongWord($2AD7D2BB), LongWord($EB86D391));
  K256: array[0..63] of LongWord = (
    LongWord($428A2F98), LongWord($71374491), LongWord($B5C0FBCF), LongWord($E9B5DBA5),
    LongWord($3956C25B), LongWord($59F111F1), LongWord($923F82A4), LongWord($AB1C5ED5),
    LongWord($D807AA98), LongWord($12835B01), LongWord($243185BE), LongWord($550C7DC3),
    LongWord($72BE5D74), LongWord($80DEB1FE), LongWord($9BDC06A7), LongWord($C19BF174),
    LongWord($E49B69C1), LongWord($EFBE4786), LongWord($0FC19DC6), LongWord($240CA1CC),
    LongWord($2DE92C6F), LongWord($4A7484AA), LongWord($5CB0A9DC), LongWord($76F988DA),
    LongWord($983E5152), LongWord($A831C66D), LongWord($B00327C8), LongWord($BF597FC7),
    LongWord($C6E00BF3), LongWord($D5A79147), LongWord($06CA6351), LongWord($14292967),
    LongWord($27B70A85), LongWord($2E1B2138), LongWord($4D2C6DFC), LongWord($53380D13),
    LongWord($650A7354), LongWord($766A0ABB), LongWord($81C2C92E), LongWord($92722C85),
    LongWord($A2BFE8A1), LongWord($A81A664B), LongWord($C24B8B70), LongWord($C76C51A3),
    LongWord($D192E819), LongWord($D6990624), LongWord($F40E3585), LongWord($106AA070),
    LongWord($19A4C116), LongWord($1E376C08), LongWord($2748774C), LongWord($34B0BCB5),
    LongWord($391C0CB3), LongWord($4ED8AA4A), LongWord($5B9CCA4F), LongWord($682E6FF3),
    LongWord($748F82EE), LongWord($78A5636F), LongWord($84C87814), LongWord($8CC70208),
    LongWord($90BEFFFA), LongWord($A4506CEB), LongWord($BEF9A3F7), LongWord($C67178F2));
  K512: array[0..79] of QWord = (
    QWord($428A2F98D728AE22), QWord($7137449123EF65CD), QWord($B5C0FBCFEC4D3B2F),
    QWord($E9B5DBA58189DBBC), QWord($3956C25BF348B538), QWord($59F111F1B605D019),
    QWord($923F82A4AF194F9B), QWord($AB1C5ED5DA6D8118), QWord($D807AA98A3030242),
    QWord($12835B0145706FBE), QWord($243185BE4EE4B28C), QWord($550C7DC3D5FFB4E2),
    QWord($72BE5D74F27B896F), QWord($80DEB1FE3B1696B1), QWord($9BDC06A725C71235),
    QWord($C19BF174CF692694), QWord($E49B69C19EF14AD2), QWord($EFBE4786384F25E3),
    QWord($0FC19DC68B8CD5B5), QWord($240CA1CC77AC9C65), QWord($2DE92C6F592B0275),
    QWord($4A7484AA6EA6E483), QWord($5CB0A9DCBD41FBD4), QWord($76F988DA831153B5),
    QWord($983E5152EE66DFAB), QWord($A831C66D2DB43210), QWord($B00327C898FB213F),
    QWord($BF597FC7BEEF0EE4), QWord($C6E00BF33DA88FC2), QWord($D5A79147930AA725),
    QWord($06CA6351E003826F), QWord($142929670A0E6E70), QWord($27B70A8546D22FFC),
    QWord($2E1B21385C26C926), QWord($4D2C6DFC5AC42AED), QWord($53380D139D95B3DF),
    QWord($650A73548BAF63DE), QWord($766A0ABB3C77B2A8), QWord($81C2C92E47EDAEE6),
    QWord($92722C851482353B), QWord($A2BFE8A14CF10364), QWord($A81A664BBC423001),
    QWord($C24B8B70D0F89791), QWord($C76C51A30654BE30), QWord($D192E819D6EF5218),
    QWord($D69906245565A910), QWord($F40E35855771202A), QWord($106AA07032BBD1B8),
    QWord($19A4C116B8D2D0C8), QWord($1E376C085141AB53), QWord($2748774CDF8EEB99),
    QWord($34B0BCB5E19B48A8), QWord($391C0CB3C5C95A63), QWord($4ED8AA4AE3418ACB),
    QWord($5B9CCA4F7763E373), QWord($682E6FF3D6B2B8A3), QWord($748F82EE5DEFB2FC),
    QWord($78A5636F43172F60), QWord($84C87814A1F0AB72), QWord($8CC702081A6439EC),
    QWord($90BEFFFA23631E28), QWord($A4506CEBDE82BDE9), QWord($BEF9A3F7B2C67915),
    QWord($C67178F2E372532B), QWord($CA273ECEEA26619C), QWord($D186B8C721C0C207),
    QWord($EADA7DD6CDE0EB1E), QWord($F57D4F7FEE6ED178), QWord($06F067AA72176FBA),
    QWord($0A637DC5A2C898A6), QWord($113F9804BEF90DAE), QWord($1B710B35131C471B),
    QWord($28DB77F523047D84), QWord($32CAAB7B40C72493), QWord($3C9EBE0A15C9BEBC),
    QWord($431D67C49C100D4C), QWord($4CC5D4BECB3E42B6), QWord($597F299CFC657E2A),
    QWord($5FCB6FAB3AD6FAEC), QWord($6C44198C4A475817));
  Start32: array[0..1, 0..7] of LongWord = (
    (LongWord($C1059ED8), LongWord($367CD507), LongWord($3070DD17), LongWord($F70E5939), LongWord($FFC00B31), LongWord($68581511), LongWord($64F98FA7), LongWord($BEFA4FA4)),
    (LongWord($6A09E667), LongWord($BB67AE85), LongWord($3C6EF372), LongWord($A54FF53A), LongWord($510E527F), LongWord($9B05688C), LongWord($1F83D9AB), LongWord($5BE0CD19)));
  Start64: array[0..3, 0..7] of QWord = (
    (QWord($CBBB9D5DC1059ED8), QWord($629A292A367CD507), QWord($9159015A3070DD17), QWord($152FECD8F70E5939), QWord($67332667FFC00B31), QWord($8EB44A8768581511), QWord($DB0C2E0D64F98FA7), QWord($47B5481DBEFA4FA4)),
    (QWord($6A09E667F3BCC908), QWord($BB67AE8584CAA73B), QWord($3C6EF372FE94F82B), QWord($A54FF53A5F1D36F1), QWord($510E527FADE682D1), QWord($9B05688C2B3E6C1F), QWord($1F83D9ABFB41BD6B), QWord($5BE0CD19137E2179)),
    (QWord($8C3D37C819544DA2), QWord($73E1996689DCD4D6), QWord($1DFAB7AE32FF9C82), QWord($679DD514582F9FCF), QWord($0F6D2B697BD44DA8), QWord($77E36F7304C48942), QWord($3F9D85A86A1D36C8), QWord($1112E6AD91D692A1)),
    (QWord($22312194FC2BF72C), QWord($9F555FA3C84C64C2), QWord($2393B86B6F53B151), QWord($963877195940EABD), QWord($96283EE2A88EFFE3), QWord($BE5E1E2553863992), QWord($2B0199FC2C85B8AA), QWord($0EB72DDC81C52CA2)));
  Sizes: array[THashKind] of Integer = (16, 20, 28, 32, 48, 64, 28, 32);
  ShiftMD5: array[0..3, 0..3] of Byte = ((7, 12, 17, 22), (5, 9, 14, 20), (4, 11, 16, 23), (6, 10, 15, 21));

function Rol(X: LongWord; N: Integer): LongWord; inline;
begin
  Result := (X shl N) or (X shr (32 - N));
end;

function Ror(X: LongWord; N: Integer): LongWord; inline;
begin
  Result := (X shr N) or (X shl (32 - N));
end;

function Ror64(X: QWord; N: Integer): QWord; inline;
begin
  Result := (X shr N) or (X shl (64 - N));
end;

function BlockOf(Kind: THashKind): Integer;
begin
  if Kind >= hkSHA384 then
    Result := 128
  else
    Result := 64;
end;

procedure Start(var S: THashState; Kind: THashKind);
var
  I: Integer;
begin
  FillChar(S, SizeOf(S), 0);
  S.Kind := Kind;
  case Kind of
    hkMD5, hkSHA1:
      begin
        S.A[0] := LongWord($67452301);
        S.A[1] := LongWord($EFCDAB89);
        S.A[2] := LongWord($98BADCFE);
        S.A[3] := LongWord($10325476);
        S.A[4] := LongWord($C3D2E1F0);
      end;
    hkSHA224, hkSHA256:
      for I := 0 to 7 do
        S.A[I] := Start32[Ord(Kind) - Ord(hkSHA224), I];
  else
    for I := 0 to 7 do
      S.B[I] := Start64[Ord(Kind) - Ord(hkSHA384), I];
  end;
end;

procedure RoundMD5(var S: THashState; P: PByte);
var
  W: array[0..15] of LongWord;
  A, B, C, D, F, T: LongWord;
  I, G: Integer;
begin
  for I := 0 to 15 do
    W[I] := LongWord(P[I * 4]) or (LongWord(P[I * 4 + 1]) shl 8) or (LongWord(P[I * 4 + 2]) shl 16) or (LongWord(P[I * 4 + 3]) shl 24);
  A := S.A[0];
  B := S.A[1];
  C := S.A[2];
  D := S.A[3];
  for I := 0 to 63 do
  begin
    case I shr 4 of
      0:
        begin
          F := (B and C) or (not B and D);
          G := I;
        end;
      1:
        begin
          F := (D and B) or (not D and C);
          G := (5 * I + 1) and 15;
        end;
      2:
        begin
          F := B xor C xor D;
          G := (3 * I + 5) and 15;
        end;
    else
      F := C xor (B or not D);
      G := (7 * I) and 15;
    end;
    T := D;
    D := C;
    C := B;
    B := B + Rol(A + F + KMD5[I] + W[G], ShiftMD5[I shr 4, I and 3]);
    A := T;
  end;
  S.A[0] := S.A[0] + A;
  S.A[1] := S.A[1] + B;
  S.A[2] := S.A[2] + C;
  S.A[3] := S.A[3] + D;
end;

procedure RoundSHA1(var S: THashState; P: PByte);
var
  W: array[0..79] of LongWord;
  A, B, C, D, E, F, T: LongWord;
  I: Integer;
begin
  for I := 0 to 15 do
    W[I] := (LongWord(P[I * 4]) shl 24) or (LongWord(P[I * 4 + 1]) shl 16) or (LongWord(P[I * 4 + 2]) shl 8) or P[I * 4 + 3];
  for I := 16 to 79 do
    W[I] := Rol(W[I - 3] xor W[I - 8] xor W[I - 14] xor W[I - 16], 1);
  A := S.A[0];
  B := S.A[1];
  C := S.A[2];
  D := S.A[3];
  E := S.A[4];
  for I := 0 to 79 do
  begin
    if I < 20 then
      F := ((B and C) or (not B and D)) + LongWord($5A827999)
    else if I < 40 then
      F := (B xor C xor D) + LongWord($6ED9EBA1)
    else if I < 60 then
      F := ((B and C) or (B and D) or (C and D)) + LongWord($8F1BBCDC)
    else
      F := (B xor C xor D) + LongWord($CA62C1D6);
    T := Rol(A, 5) + F + E + W[I];
    E := D;
    D := C;
    C := Rol(B, 30);
    B := A;
    A := T;
  end;
  S.A[0] := S.A[0] + A;
  S.A[1] := S.A[1] + B;
  S.A[2] := S.A[2] + C;
  S.A[3] := S.A[3] + D;
  S.A[4] := S.A[4] + E;
end;

procedure Round256(var S: THashState; P: PByte);
var
  W: array[0..63] of LongWord;
  V: array[0..7] of LongWord;
  T, U: LongWord;
  I: Integer;
begin
  for I := 0 to 15 do
    W[I] := (LongWord(P[I * 4]) shl 24) or (LongWord(P[I * 4 + 1]) shl 16) or (LongWord(P[I * 4 + 2]) shl 8) or P[I * 4 + 3];
  for I := 16 to 63 do
  begin
    T := W[I - 15];
    U := W[I - 2];
    W[I] := W[I - 16] + (Ror(T, 7) xor Ror(T, 18) xor (T shr 3)) + W[I - 7] + (Ror(U, 17) xor Ror(U, 19) xor (U shr 10));
  end;
  for I := 0 to 7 do
    V[I] := S.A[I];
  for I := 0 to 63 do
  begin
    T := V[7] + (Ror(V[4], 6) xor Ror(V[4], 11) xor Ror(V[4], 25)) + ((V[4] and V[5]) xor (not V[4] and V[6])) + K256[I] + W[I];
    U := (Ror(V[0], 2) xor Ror(V[0], 13) xor Ror(V[0], 22)) + ((V[0] and V[1]) xor (V[0] and V[2]) xor (V[1] and V[2]));
    V[7] := V[6];
    V[6] := V[5];
    V[5] := V[4];
    V[4] := V[3] + T;
    V[3] := V[2];
    V[2] := V[1];
    V[1] := V[0];
    V[0] := T + U;
  end;
  for I := 0 to 7 do
    S.A[I] := S.A[I] + V[I];
end;

procedure Round512(var S: THashState; P: PByte);
var
  W: array[0..79] of QWord;
  V: array[0..7] of QWord;
  T, U: QWord;
  I, J: Integer;
begin
  for I := 0 to 15 do
  begin
    T := 0;
    for J := 0 to 7 do
      T := (T shl 8) or P[I * 8 + J];
    W[I] := T;
  end;
  for I := 16 to 79 do
  begin
    T := W[I - 15];
    U := W[I - 2];
    W[I] := W[I - 16] + (Ror64(T, 1) xor Ror64(T, 8) xor (T shr 7)) + W[I - 7] + (Ror64(U, 19) xor Ror64(U, 61) xor (U shr 6));
  end;
  for I := 0 to 7 do
    V[I] := S.B[I];
  for I := 0 to 79 do
  begin
    T := V[7] + (Ror64(V[4], 14) xor Ror64(V[4], 18) xor Ror64(V[4], 41)) + ((V[4] and V[5]) xor (not V[4] and V[6])) + K512[I] + W[I];
    U := (Ror64(V[0], 28) xor Ror64(V[0], 34) xor Ror64(V[0], 39)) + ((V[0] and V[1]) xor (V[0] and V[2]) xor (V[1] and V[2]));
    V[7] := V[6];
    V[6] := V[5];
    V[5] := V[4];
    V[4] := V[3] + T;
    V[3] := V[2];
    V[2] := V[1];
    V[1] := V[0];
    V[0] := T + U;
  end;
  for I := 0 to 7 do
    S.B[I] := S.B[I] + V[I];
end;

procedure OneBlock(var S: THashState; P: PByte);
begin
  case S.Kind of
    hkMD5: RoundMD5(S, P);
    hkSHA1: RoundSHA1(S, P);
    hkSHA224, hkSHA256: Round256(S, P);
  else
    Round512(S, P);
  end;
end;

procedure More(var S: THashState; P: Pointer; N: NativeInt);
var
  D: PByte;
  Size, K: NativeInt;
begin
  D := P;
  Size := BlockOf(S.Kind);
  S.Total := S.Total + QWord(N);
  if S.Used > 0 then
  begin
    K := Size - S.Used;
    if K > N then
      K := N;
    if K > 0 then
      Move(D^, S.Block[S.Used], K);
    Inc(S.Used, K);
    Inc(D, K);
    Dec(N, K);
    if S.Used < Size then
      Exit;
    OneBlock(S, @S.Block[0]);
    S.Used := 0;
  end;
  while N >= Size do
  begin
    OneBlock(S, D);
    Inc(D, Size);
    Dec(N, Size);
  end;
  if N > 0 then
    Move(D^, S.Block[0], N);
  S.Used := N;
end;

{ the digest of what S has had (S itself may go on) }
function Done(S: THashState): TBytes;
var
  Size, Tail, I: Integer;
  Bits: QWord;
  One: Byte;
begin
  Size := BlockOf(S.Kind);
  if Size = 128 then
    Tail := 16
  else
    Tail := 8;
  Bits := S.Total * 8;
  One := $80;
  More(S, @One, 1);
  if S.Used > Size - Tail then
  begin
    FillChar(S.Block[S.Used], Size - S.Used, 0);
    OneBlock(S, @S.Block[0]);
    S.Used := 0;
  end;
  FillChar(S.Block[S.Used], Size - S.Used, 0);
  for I := 0 to 7 do
    if S.Kind = hkMD5 then
      S.Block[Size - 8 + I] := Byte(Bits shr (I * 8))
    else
      S.Block[Size - 1 - I] := Byte(Bits shr (I * 8));
  OneBlock(S, @S.Block[0]);
  SetLength(Result, Sizes[S.Kind]);
  for I := 0 to High(Result) do
    if S.Kind = hkMD5 then
      Result[I] := Byte(S.A[I shr 2] shr ((I and 3) * 8))
    else if Size = 64 then
      Result[I] := Byte(S.A[I shr 2] shr (24 - (I and 3) * 8))
    else
      Result[I] := Byte(S.B[I shr 3] shr (56 - (I and 7) * 8));
end;

procedure FromStream(var S: THashState; Stream: TStream);
var
  B: TBytes;
  N: Integer;
begin
  SetLength(B, 16384);
  repeat
    N := Stream.Read(B[0], Length(B));
    if N > 0 then
      More(S, @B[0], N);
  until N <= 0;
end;

procedure FromFile(var S: THashState; const Name: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(Name, fmOpenRead or fmShareDenyWrite);
  try
    FromStream(S, F);
  finally
    F.Free;
  end;
end;

function Hmac(Kind: THashKind; const Data, Key: TBytes): TBytes;
var
  S: THashState;
  K, I: TBytes;
  N, Size: Integer;
begin
  Size := BlockOf(Kind);
  K := Copy(Key);
  if Length(K) > Size then
  begin
    Start(S, Kind);
    More(S, @K[0], Length(K));
    K := Done(S);
  end;
  N := Length(K);
  SetLength(K, Size);
  while N < Size do
  begin
    K[N] := 0;
    Inc(N);
  end;
  for N := 0 to Size - 1 do
    K[N] := K[N] xor $36;
  Start(S, Kind);
  More(S, @K[0], Size);
  if Length(Data) > 0 then
    More(S, @Data[0], Length(Data));
  I := Done(S);
  for N := 0 to Size - 1 do
    K[N] := K[N] xor ($36 xor $5C);
  Start(S, Kind);
  More(S, @K[0], Size);
  More(S, @I[0], Length(I));
  Result := Done(S);
end;

function KindOf(V: THashSHA2.TSHA2Version): THashKind;
begin
  Result := THashKind(Ord(hkSHA224) + Ord(V));
end;

{ THash }

class function THash.DigestAsInteger(const ADigest: TBytes): Integer;
begin
  if Length(ADigest) <> 4 then
    raise Exception.Create('Digest size must be 4 to Generate a Integer');
  Result := Integer((LongWord(ADigest[0]) shl 24) or (LongWord(ADigest[1]) shl 16) or (LongWord(ADigest[2]) shl 8) or ADigest[3]);
end;

class function THash.DigestAsString(const ADigest: TBytes): string;
const
  Hex = '0123456789abcdef';
var
  I: Integer;
begin
  SetLength(Result, Length(ADigest) * 2);
  for I := 0 to High(ADigest) do
  begin
    Result[I * 2 + 1] := Hex[ADigest[I] shr 4 + 1];
    Result[I * 2 + 2] := Hex[ADigest[I] and 15 + 1];
  end;
end;

class function THash.DigestAsStringGUID(const ADigest: TBytes): string;
var
  S: string;
begin
  if Length(ADigest) < 16 then
    raise Exception.Create('Digest size must be at least 16 to Generate a GUID');
  S := UpperCase(DigestAsString(ADigest));
  Result := '{' + Copy(S, 1, 8) + '-' + Copy(S, 9, 4) + '-' + Copy(S, 13, 4) + '-' + Copy(S, 17, 4) + '-' + Copy(S, 21, 12) + '}';
end;

class function THash.GetRandomString(const ALen: Integer): string;
const
  Signs = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/';
var
  G: TGUID;
  B: TBytes;
  S: THashState;
  I: Integer;
begin
  Result := '';
  B := nil;
  for I := 0 to ALen - 1 do
  begin
    if I mod 32 = 0 then
    begin
      CreateGUID(G);
      Start(S, hkSHA256);
      More(S, @G, SizeOf(G));
      CreateGUID(G);
      More(S, @G, SizeOf(G));
      B := Done(S);
    end;
    Result := Result + Signs[B[I mod 32] and 63 + 1];
  end;
end;

class function THash.ToBigEndian(AValue: Cardinal): Cardinal;
begin
{$IFDEF ENDIAN_BIG}
  Result := AValue;
{$ELSE}
  Result := (AValue shr 24) or ((AValue shr 8) and $FF00) or ((AValue and $FF00) shl 8) or (AValue shl 24);
{$ENDIF}
end;

class function THash.ToBigEndian(AValue: UInt64): UInt64;
begin
{$IFDEF ENDIAN_BIG}
  Result := AValue;
{$ELSE}
  Result := (UInt64(ToBigEndian(Cardinal(AValue))) shl 32) or ToBigEndian(Cardinal(AValue shr 32));
{$ENDIF}
end;

{ THashMD5 }

class function THashMD5.Create: THashMD5;
begin
  Start(Result.FState, hkMD5);
end;

procedure THashMD5.Reset;
begin
  Start(FState, FState.Kind);
end;

procedure THashMD5.Update(const AData; ALength: Cardinal);
begin
  More(FState, @AData, ALength);
end;

procedure THashMD5.Update(const AData: TBytes; ALength: Cardinal);
begin
  if ALength = 0 then
    ALength := Length(AData);
  if ALength > 0 then
    More(FState, @AData[0], ALength);
end;

procedure THashMD5.Update(const Input: string);
begin
  More(FState, PChar(Input), Length(Input));
end;

function THashMD5.GetBlockSize: Integer;
begin
  Result := BlockOf(FState.Kind);
end;

function THashMD5.GetHashSize: Integer;
begin
  Result := Sizes[FState.Kind];
end;

function THashMD5.HashAsBytes: TBytes;
begin
  Result := Done(FState);
end;

function THashMD5.HashAsString: string;
begin
  Result := THash.DigestAsString(Done(FState));
end;

class function THashMD5.GetHashBytes(const AString: string): TBytes;
var
  H: THashMD5;
begin
  H := THashMD5.Create;
  H.Update(AString);
  Result := H.HashAsBytes;
end;

class function THashMD5.GetHashBytes(const AStream: TStream): TBytes;
var
  H: THashMD5;
begin
  H := THashMD5.Create;
  FromStream(H.FState, AStream);
  Result := H.HashAsBytes;
end;

class function THashMD5.GetHashBytesFromFile(const AFileName: TFileName): TBytes;
var
  H: THashMD5;
begin
  H := THashMD5.Create;
  FromFile(H.FState, AFileName);
  Result := H.HashAsBytes;
end;

class function THashMD5.GetHashString(const AString: string): string;
var
  H: THashMD5;
begin
  H := THashMD5.Create;
  H.Update(AString);
  Result := H.HashAsString;
end;

class function THashMD5.GetHashString(const AStream: TStream): string;
var
  H: THashMD5;
begin
  H := THashMD5.Create;
  FromStream(H.FState, AStream);
  Result := H.HashAsString;
end;

class function THashMD5.GetHashStringFromFile(const AFileName: TFileName): string;
var
  H: THashMD5;
begin
  H := THashMD5.Create;
  FromFile(H.FState, AFileName);
  Result := H.HashAsString;
end;

class function THashMD5.GetHMAC(const AData, AKey: string): string;
begin
  Result := THash.DigestAsString(Hmac(hkMD5, BytesOf(AData), BytesOf(AKey)));
end;

class function THashMD5.GetHMACAsBytes(const AData: string; const AKey: string): TBytes;
begin
  Result := Hmac(hkMD5, BytesOf(AData), BytesOf(AKey));
end;

class function THashMD5.GetHMACAsBytes(const AData: string; const AKey: TBytes): TBytes;
begin
  Result := Hmac(hkMD5, BytesOf(AData), AKey);
end;

class function THashMD5.GetHMACAsBytes(const AData: TBytes; const AKey: string): TBytes;
begin
  Result := Hmac(hkMD5, AData, BytesOf(AKey));
end;

class function THashMD5.GetHMACAsBytes(const AData: TBytes; const AKey: TBytes): TBytes;
begin
  Result := Hmac(hkMD5, AData, AKey);
end;

{ THashSHA1 }

class function THashSHA1.Create: THashSHA1;
begin
  Start(Result.FState, hkSHA1);
end;

procedure THashSHA1.Reset;
begin
  Start(FState, FState.Kind);
end;

procedure THashSHA1.Update(const AData; ALength: Cardinal);
begin
  More(FState, @AData, ALength);
end;

procedure THashSHA1.Update(const AData: TBytes; ALength: Cardinal);
begin
  if ALength = 0 then
    ALength := Length(AData);
  if ALength > 0 then
    More(FState, @AData[0], ALength);
end;

procedure THashSHA1.Update(const Input: string);
begin
  More(FState, PChar(Input), Length(Input));
end;

function THashSHA1.GetBlockSize: Integer;
begin
  Result := BlockOf(FState.Kind);
end;

function THashSHA1.GetHashSize: Integer;
begin
  Result := Sizes[FState.Kind];
end;

function THashSHA1.HashAsBytes: TBytes;
begin
  Result := Done(FState);
end;

function THashSHA1.HashAsString: string;
begin
  Result := THash.DigestAsString(Done(FState));
end;

class function THashSHA1.GetHashBytes(const AString: string): TBytes;
var
  H: THashSHA1;
begin
  H := THashSHA1.Create;
  H.Update(AString);
  Result := H.HashAsBytes;
end;

class function THashSHA1.GetHashBytes(const AStream: TStream): TBytes;
var
  H: THashSHA1;
begin
  H := THashSHA1.Create;
  FromStream(H.FState, AStream);
  Result := H.HashAsBytes;
end;

class function THashSHA1.GetHashBytesFromFile(const AFileName: TFileName): TBytes;
var
  H: THashSHA1;
begin
  H := THashSHA1.Create;
  FromFile(H.FState, AFileName);
  Result := H.HashAsBytes;
end;

class function THashSHA1.GetHashString(const AString: string): string;
var
  H: THashSHA1;
begin
  H := THashSHA1.Create;
  H.Update(AString);
  Result := H.HashAsString;
end;

class function THashSHA1.GetHashString(const AStream: TStream): string;
var
  H: THashSHA1;
begin
  H := THashSHA1.Create;
  FromStream(H.FState, AStream);
  Result := H.HashAsString;
end;

class function THashSHA1.GetHashStringFromFile(const AFileName: TFileName): string;
var
  H: THashSHA1;
begin
  H := THashSHA1.Create;
  FromFile(H.FState, AFileName);
  Result := H.HashAsString;
end;

class function THashSHA1.GetHMAC(const AData, AKey: string): string;
begin
  Result := THash.DigestAsString(Hmac(hkSHA1, BytesOf(AData), BytesOf(AKey)));
end;

class function THashSHA1.GetHMACAsBytes(const AData: string; const AKey: string): TBytes;
begin
  Result := Hmac(hkSHA1, BytesOf(AData), BytesOf(AKey));
end;

class function THashSHA1.GetHMACAsBytes(const AData: string; const AKey: TBytes): TBytes;
begin
  Result := Hmac(hkSHA1, BytesOf(AData), AKey);
end;

class function THashSHA1.GetHMACAsBytes(const AData: TBytes; const AKey: string): TBytes;
begin
  Result := Hmac(hkSHA1, AData, BytesOf(AKey));
end;

class function THashSHA1.GetHMACAsBytes(const AData: TBytes; const AKey: TBytes): TBytes;
begin
  Result := Hmac(hkSHA1, AData, AKey);
end;

{ THashSHA2 }

class function THashSHA2.Create(AHashVersion: TSHA2Version): THashSHA2;
begin
  Start(Result.FState, KindOf(AHashVersion));
end;

procedure THashSHA2.Reset;
begin
  Start(FState, FState.Kind);
end;

procedure THashSHA2.Update(const AData; ALength: Cardinal);
begin
  More(FState, @AData, ALength);
end;

procedure THashSHA2.Update(const AData: TBytes; ALength: Cardinal);
begin
  if ALength = 0 then
    ALength := Length(AData);
  if ALength > 0 then
    More(FState, @AData[0], ALength);
end;

procedure THashSHA2.Update(const Input: string);
begin
  More(FState, PChar(Input), Length(Input));
end;

function THashSHA2.GetBlockSize: Integer;
begin
  Result := BlockOf(FState.Kind);
end;

function THashSHA2.GetHashSize: Integer;
begin
  Result := Sizes[FState.Kind];
end;

function THashSHA2.HashAsBytes: TBytes;
begin
  Result := Done(FState);
end;

function THashSHA2.HashAsString: string;
begin
  Result := THash.DigestAsString(Done(FState));
end;

class function THashSHA2.GetHashBytes(const AString: string; AHashVersion: TSHA2Version): TBytes;
var
  H: THashSHA2;
begin
  H := THashSHA2.Create(AHashVersion);
  H.Update(AString);
  Result := H.HashAsBytes;
end;

class function THashSHA2.GetHashBytes(const AStream: TStream; AHashVersion: TSHA2Version): TBytes;
var
  H: THashSHA2;
begin
  H := THashSHA2.Create(AHashVersion);
  FromStream(H.FState, AStream);
  Result := H.HashAsBytes;
end;

class function THashSHA2.GetHashBytesFromFile(const AFileName: TFileName; AHashVersion: TSHA2Version): TBytes;
var
  H: THashSHA2;
begin
  H := THashSHA2.Create(AHashVersion);
  FromFile(H.FState, AFileName);
  Result := H.HashAsBytes;
end;

class function THashSHA2.GetHashString(const AString: string; AHashVersion: TSHA2Version): string;
var
  H: THashSHA2;
begin
  H := THashSHA2.Create(AHashVersion);
  H.Update(AString);
  Result := H.HashAsString;
end;

class function THashSHA2.GetHashString(const AStream: TStream; AHashVersion: TSHA2Version): string;
var
  H: THashSHA2;
begin
  H := THashSHA2.Create(AHashVersion);
  FromStream(H.FState, AStream);
  Result := H.HashAsString;
end;

class function THashSHA2.GetHashStringFromFile(const AFileName: TFileName; AHashVersion: TSHA2Version): string;
var
  H: THashSHA2;
begin
  H := THashSHA2.Create(AHashVersion);
  FromFile(H.FState, AFileName);
  Result := H.HashAsString;
end;

class function THashSHA2.GetHMAC(const AData, AKey: string; AHashVersion: TSHA2Version): string;
begin
  Result := THash.DigestAsString(Hmac(KindOf(AHashVersion), BytesOf(AData), BytesOf(AKey)));
end;

class function THashSHA2.GetHMACAsBytes(const AData: string; const AKey: string; AHashVersion: TSHA2Version): TBytes;
begin
  Result := Hmac(KindOf(AHashVersion), BytesOf(AData), BytesOf(AKey));
end;

class function THashSHA2.GetHMACAsBytes(const AData: string; const AKey: TBytes; AHashVersion: TSHA2Version): TBytes;
begin
  Result := Hmac(KindOf(AHashVersion), BytesOf(AData), AKey);
end;

class function THashSHA2.GetHMACAsBytes(const AData: TBytes; const AKey: string; AHashVersion: TSHA2Version): TBytes;
begin
  Result := Hmac(KindOf(AHashVersion), AData, BytesOf(AKey));
end;

class function THashSHA2.GetHMACAsBytes(const AData: TBytes; const AKey: TBytes; AHashVersion: TSHA2Version): TBytes;
begin
  Result := Hmac(KindOf(AHashVersion), AData, AKey);
end;

{ a 32- or 64-bit value's bytes, the highest first }
function ValueBytes(V: UInt64; N: Integer): TBytes;
var
  I: Integer;
begin
  SetLength(Result, N);
  for I := 0 to N - 1 do
    Result[I] := Byte(V shr ((N - 1 - I) * 8));
end;

{ THashBobJenkins: lookup3's hashlittle }

function HashLittle(P: PByte; N: Integer; Init: LongWord): LongWord;
var
  A, B, C: LongWord;

  function W(K: Integer): LongWord;
  var
    I: Integer;
  begin
    Result := 0;
    for I := 3 downto 0 do
    begin
      Result := Result shl 8;
      if K * 4 + I < N then
        Result := Result or P[K * 4 + I];
    end;
  end;

begin
  A := LongWord($DEADBEEF) + LongWord(N) + Init;
  B := A;
  C := A;
  while N > 12 do
  begin
    A := A + W(0);
    B := B + W(1);
    C := C + W(2);
    A := (A - C) xor Rol(C, 4);
    C := C + B;
    B := (B - A) xor Rol(A, 6);
    A := A + C;
    C := (C - B) xor Rol(B, 8);
    B := B + A;
    A := (A - C) xor Rol(C, 16);
    C := C + B;
    B := (B - A) xor Rol(A, 19);
    A := A + C;
    C := (C - B) xor Rol(B, 4);
    B := B + A;
    Inc(P, 12);
    Dec(N, 12);
  end;
  if N > 0 then
  begin
    A := A + W(0);
    B := B + W(1);
    C := C + W(2);
    C := (C xor B) - Rol(B, 14);
    A := (A xor C) - Rol(C, 11);
    B := (B xor A) - Rol(A, 25);
    C := (C xor B) - Rol(B, 16);
    A := (A xor C) - Rol(C, 4);
    B := (B xor A) - Rol(A, 14);
    C := (C xor B) - Rol(B, 24);
  end;
  Result := C;
end;

class function THashBobJenkins.Create: THashBobJenkins;
begin
  Result.Reset(0);
end;

procedure THashBobJenkins.Reset(AInitialValue: Integer);
begin
  FHash := AInitialValue;
  FStart := AInitialValue;
  FData := nil;
end;

procedure THashBobJenkins.Update(const AData; ALength: Cardinal);
begin
  FHash := Integer(HashLittle(@AData, ALength, LongWord(FHash)));
end;

procedure THashBobJenkins.Update(const AData: TBytes; ALength: Cardinal);
begin
  if ALength = 0 then
    ALength := Length(AData);
  if ALength > 0 then
    FHash := Integer(HashLittle(@AData[0], ALength, LongWord(FHash)));
end;

procedure THashBobJenkins.Update(const Input: string);
begin
  FHash := Integer(HashLittle(PByte(PChar(Input)), Length(Input), LongWord(FHash)));
end;

function THashBobJenkins.HashAsBytes: TBytes;
begin
  Result := ValueBytes(LongWord(FHash), 4);
end;

function THashBobJenkins.HashAsInteger: Integer;
begin
  Result := FHash;
end;

function THashBobJenkins.HashAsString: string;
begin
  Result := THash.DigestAsString(HashAsBytes);
end;

class function THashBobJenkins.GetHashBytes(const AData: string): TBytes;
begin
  Result := ValueBytes(LongWord(GetHashValue(AData)), 4);
end;

class function THashBobJenkins.GetHashString(const AString: string): string;
begin
  Result := THash.DigestAsString(GetHashBytes(AString));
end;

class function THashBobJenkins.GetHashValue(const AData: string): Integer;
begin
  Result := Integer(HashLittle(PByte(PChar(AData)), Length(AData), 0));
end;

class function THashBobJenkins.GetHashValue(const AData; ALength: Integer; AInitialValue: Integer): Integer;
begin
  Result := Integer(HashLittle(@AData, ALength, LongWord(AInitialValue)));
end;

{ THashFNV1a32 and 64 }

function Fnv32(P: PByte; N: Integer; V: LongWord): LongWord;
begin
  while N > 0 do
  begin
    V := (V xor P^) * LongWord($01000193);
    Inc(P);
    Dec(N);
  end;
  Result := V;
end;

function Fnv64(P: PByte; N: Integer; V: QWord): QWord;
begin
  while N > 0 do
  begin
    V := (V xor P^) * QWord($00000100000001B3);
    Inc(P);
    Dec(N);
  end;
  Result := V;
end;

class function THashFNV1a32.Create: THashFNV1a32;
begin
  Result.Reset;
end;

procedure THashFNV1a32.Reset(AInitialValue: Cardinal);
begin
  FValue := AInitialValue;
end;

procedure THashFNV1a32.Update(const AData; ALength: Cardinal);
begin
  FValue := Fnv32(@AData, ALength, FValue);
end;

procedure THashFNV1a32.Update(const AData: TBytes; ALength: Cardinal);
begin
  if ALength = 0 then
    ALength := Length(AData);
  if ALength > 0 then
    FValue := Fnv32(@AData[0], ALength, FValue);
end;

procedure THashFNV1a32.Update(const Input: string);
begin
  FValue := Fnv32(PByte(PChar(Input)), Length(Input), FValue);
end;

function THashFNV1a32.HashAsBytes: TBytes;
begin
  Result := ValueBytes(FValue, 4);
end;

function THashFNV1a32.HashAsInteger: Integer;
begin
  Result := Integer(FValue);
end;

function THashFNV1a32.HashAsString: string;
begin
  Result := THash.DigestAsString(HashAsBytes);
end;

class function THashFNV1a32.GetHashBytes(const AData: string): TBytes;
begin
  Result := ValueBytes(Cardinal(GetHashValue(AData)), 4);
end;

class function THashFNV1a32.GetHashString(const AString: string): string;
begin
  Result := THash.DigestAsString(GetHashBytes(AString));
end;

class function THashFNV1a32.GetHashValue(const AData: string): Integer;
begin
  Result := Integer(Fnv32(PByte(PChar(AData)), Length(AData), FNV_SEED));
end;

class function THashFNV1a32.GetHashValue(const AData; ALength: Cardinal; AInitialValue: Integer): Integer;
begin
  Result := Integer(Fnv32(@AData, ALength, Cardinal(AInitialValue)));
end;

class function THashFNV1a64.Create: THashFNV1a64;
begin
  Result.Reset;
end;

procedure THashFNV1a64.Reset;
begin
  FValue := QWord($CBF29CE484222325);
end;

procedure THashFNV1a64.Update(const AData; ALength: Cardinal);
begin
  FValue := Fnv64(@AData, ALength, FValue);
end;

procedure THashFNV1a64.Update(const AData: TBytes; ALength: Cardinal);
begin
  if ALength = 0 then
    ALength := Length(AData);
  if ALength > 0 then
    FValue := Fnv64(@AData[0], ALength, FValue);
end;

procedure THashFNV1a64.Update(const Input: string);
begin
  FValue := Fnv64(PByte(PChar(Input)), Length(Input), FValue);
end;

function THashFNV1a64.HashAsBytes: TBytes;
begin
  Result := ValueBytes(FValue, 8);
end;

function THashFNV1a64.HashAsInteger: Int64;
begin
  Result := Int64(FValue);
end;

function THashFNV1a64.HashAsString: string;
begin
  Result := THash.DigestAsString(HashAsBytes);
end;

class function THashFNV1a64.GetHashBytes(const AData: string): TBytes;
begin
  Result := ValueBytes(UInt64(GetHashValue(AData)), 8);
end;

class function THashFNV1a64.GetHashString(const AString: string): string;
begin
  Result := THash.DigestAsString(GetHashBytes(AString));
end;

class function THashFNV1a64.GetHashValue(const AData: string): Int64;
begin
  Result := Int64(Fnv64(PByte(PChar(AData)), Length(AData), QWord($CBF29CE484222325)));
end;

class function THashFNV1a64.GetHashValue(const AData; ALength: Cardinal): Int64;
begin
  Result := Int64(Fnv64(@AData, ALength, QWord($CBF29CE484222325)));
end;

end.
