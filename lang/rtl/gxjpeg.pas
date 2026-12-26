{
  gxPascal: the GxJpeg unit, the JPEG decoder and encoder behind FPReadJPEG and FPWriteJPEG. Our own code, written from
  the standard (ITU-T T.81). Its transforms, upsampling and optimal Huffman codes are the algorithms of the Independent
  JPEG Group's library, with its precision, so that pictures and files come out as they do with Free Pascal:
  this software is based in part on the work of the Independent JPEG Group.

  Decoded: 8 bits a sample, Huffman coding, sequential and progressive, 1, 3 or 4 components, restarts. A file that is
  cut off or damaged gives what there is of the picture; the rest is grey.
}
unit GxJpeg;

{$MODE OBJFPC}{$H+}

interface

uses
  SysUtils, Classes, FPImage;

type
  TGxJpegBlock = array[0..63] of SmallInt;   { in rows, not in zigzag order }
  PGxJpegBlock = ^TGxJpegBlock;

  TGxHuffman = record
    Present: Boolean;
    Bits: array[0..16] of Byte;
    Values: array[0..255] of Byte;
    { for decoding, by a code's length }
    MaxCode: array[0..17] of Integer;
    Offset: array[0..17] of Integer;
    { by the next 8 bits: a short code's length * 256 + its value, else 0 }
    Quick: array[0..255] of Word;
    { for encoding, by value }
    Code: array[0..255] of Word;
    Size: array[0..255] of Byte;
  end;

  TGxJpegComponent = record
    Id, H, V, Quant, DC, AC: Integer;
    BlocksX, BlocksY: Integer;          { what the picture needs }
    StoredX, StoredY: Integer;          { with those that fill up the last MCUs }
    Coefs: PGxJpegBlock;
    Last: Integer;                      { the DC value before }
    HasTable: Boolean;
    Table: array[0..63] of Integer;     { its quantisation, latched at its first scan }
    Size: Integer;                      { a block gives Size * Size samples }
    Samples: PByte;
    Stride, Width, Height: Integer;
    Line: PByte;                        { upsampled }
  end;

  TGxJpegColors = (gjGray, gjRGB, gjYCC, gjCMYK, gjYCCK);

  { one that decodes: ReadHeader, Decode, then Line for each line }
  TGxJpegDecoder = class
  private
    FData: PByte;
    FPos, FSize: PtrInt;
    FMarker: Integer;                   { one that was found and not dealt with yet; 0: none }
    FBits: LongWord;
    FBitCount: Integer;
    FShort: Boolean;                    { the scan's data ended too soon }
    FQuants: array[0..3, 0..63] of Integer;
    FHasQuant: array[0..3] of Boolean;
    FDC, FAC: array[0..3] of TGxHuffman;
    FFrame, FProgressive: Boolean;
    FScan: array[0..3] of Integer;
    FScanCount, FSs, FSe, FAh, FAl: Integer;
    FRestart, FToGo, FNextRestart: Integer;
    FEobRun: Integer;
    FJFIF, FAdobe: Boolean;
    FAdobeTransform: Integer;
    FMinSize, FMaxH, FMaxV: Integer;
    FFast: Boolean;
    function NextByte: Integer;
    function Next2: Integer;
    procedure NextMarker;
    procedure Tables;
    procedure Quants(AEnd: PtrInt);
    procedure Huffmans(AEnd: PtrInt);
    procedure Frame;
    procedure ScanHeader;
    procedure Fill(N: Integer);
    function Bits(N: Integer): Integer;
    function Decode1(var T: TGxHuffman): Integer;
    procedure Sequential(var C: TGxJpegComponent; B: PGxJpegBlock);
    procedure DCFirst(var C: TGxJpegComponent; B: PGxJpegBlock);
    procedure ACFirst(var C: TGxJpegComponent; B: PGxJpegBlock);
    procedure ACRefine(var C: TGxJpegComponent; B: PGxJpegBlock);
    procedure DoRestart;
    procedure ScanData(Direct: Boolean);
    procedure Transform(var C: TGxJpegComponent; B: PGxJpegBlock; BX, BY: Integer);
    procedure Upsample(var C: TGxJpegComponent; Y: Integer);
  public
    Width, Height, Count: Integer;
    OutWidth, OutHeight: Integer;
    Colors: TGxJpegColors;
    Components: array[0..3] of TGxJpegComponent;
    constructor Create(AData: PByte; ASize: PtrInt);
    destructor Destroy; override;
    procedure ReadHeader;
    function MultipleScans: Boolean;
    { 1 / Scale of the size: 1, 2, 4 or 8. Fast: the quicker, less exact transform }
    procedure Decode(Scale: Integer; Fast: Boolean);
    { line Y: a byte grey, 3 RGB or 4 CMYK for each pixel; CMYK as Adobe's programs write it: 255 is no ink }
    procedure Line(Y: Integer; P: PByte);
  end;

  { one that encodes: PutLine for each line, then Finish }
  TGxJpegEncoder = class
  private
    FStream: TStream;
    FOut: array[0..4095] of Byte;
    FOutCount: Integer;
    FBits: LongWord;
    FBitCount: Integer;
    FGather: Boolean;                   { count the symbols, for the best codes }
    FCounts: array[0..1, 0..256] of Integer;
    FDC, FAC: array[0..1] of TGxHuffman;
    FQuants: array[0..1, 0..63] of Integer;
    FProgressive: Boolean;
    FWidth, FHeight, FCount: Integer;
    FMcusX, FMcusY, FMcuLines: Integer;
    FY, FRow: Integer;                  { the next line, and the MCU row it is in }
    FPair: array[0..1, 0..1] of PByte;  { Cb and Cr of two lines, not yet halved }
    FEobRun, FHeld: Integer;
    FHeldBits: array[0..1063] of Byte;
    FTable: Integer;
    C: array[0..2] of TGxJpegComponent;
    procedure Put(B: Integer);
    procedure Put2(W: Integer);
    procedure PutBits(V, N: Integer);
    procedure PutSymbol(IsAC: Boolean; T, V: Integer);
    procedure FlushBits;
    procedure FlushOut;
    procedure PutTable(IsAC: Boolean; T: Integer);
    procedure PutHeader;
    procedure PutScan(First, N, Ss, Se, Ah, Al: Integer);
    procedure Scan(First, N, Ss, Se, Ah, Al: Integer);
    procedure ScanBlocks(First, N, Ss, Se, Ah, Al: Integer);
    procedure PutDC(var K: TGxJpegComponent; V: Integer);
    procedure PutBlock(var K: TGxJpegComponent; B: PGxJpegBlock);
    procedure PutHeld(From, N: Integer);
    procedure PutEobRun;
    procedure PutACFirst(B: PGxJpegBlock; Ss, Se, Al: Integer);
    procedure PutACRefine(B: PGxJpegBlock; Ss, Se, Al: Integer);
    procedure FinishRow;
  public
    { Count: 1 (grey) or 3 (RGB) }
    constructor Create(AStream: TStream; AWidth, AHeight, ACount, AQuality: Integer; AProgressive: Boolean);
    destructor Destroy; override;
    procedure PutLine(P: PByte);
    procedure Finish;
  end;

implementation

const
  { where the coefficients of a file, which go diagonally, belong }
  ZigZag: array[0..63] of Byte = (
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63);

procedure Fail(const Why: string);
begin
  raise FPImageException.Create('JPEG error: ' + Why);
end;

function CeilDiv(A, B: Integer): Integer; inline;
begin
  Result := (A + B - 1) div B;
end;

{ V / 2^N, down }
function Down(V, N: Integer): Integer; inline;
begin
  Result := SarLongint(V, N);
end;

{ V / 2^N, to the nearest }
function Near(V, N: Integer): Integer; inline;
begin
  Result := SarLongint(V + (1 shl (N - 1)), N);
end;

function Clamp(V: Integer): Integer; inline;
begin
  if V < 0 then
    Result := 0
  else if V > 255 then
    Result := 255
  else
    Result := V;
end;

{ a transform's result as a sample }
function Sample(V: Integer): Byte; inline;
begin
  V := V and 1023;
  if V >= 512 then
    V := V - 1024;
  Result := Clamp(V + 128);
end;

{ the codes of a table's Bits and Values, for both directions }
procedure Derive(var T: TGxHuffman; IsDC: Boolean);
var
  L, I, K, Code, Fill, V: Integer;
begin
  K := 0;
  for L := 1 to 16 do
    K := K + T.Bits[L];
  if K > 256 then
    Fail('a damaged Huffman table');
  FillChar(T.Quick, SizeOf(T.Quick), 0);
  FillChar(T.Size, SizeOf(T.Size), 0);
  Code := 0;
  K := 0;
  for L := 1 to 16 do
  begin
    T.Offset[L] := K - Code;
    for I := 1 to T.Bits[L] do
    begin
      V := T.Values[K];
      if (Code >= 1 shl L) or (IsDC and (V > 15)) then
        Fail('a damaged Huffman table');
      T.Code[V] := Code;
      T.Size[V] := L;
      if L <= 8 then
        for Fill := Code shl (8 - L) to ((Code + 1) shl (8 - L)) - 1 do
          T.Quick[Fill] := L * 256 + V;
      Inc(Code);
      Inc(K);
    end;
    if T.Bits[L] > 0 then
      T.MaxCode[L] := Code - 1
    else
      T.MaxCode[L] := -1;
    Code := Code shl 1;
  end;
  T.MaxCode[17] := MaxInt;
end;

{ transforms: B's coefficients times Q, to Size * Size samples at P }

const
  F0298 = 2446;    { 0.298631336 * 8192, and so on }
  F0390 = 3196;
  F0541 = 4433;
  F0765 = 6270;
  F0899 = 7373;
  F1175 = 9633;
  F1501 = 12299;
  F1847 = 15137;
  F1961 = 16069;
  F2053 = 16819;
  F2562 = 20995;
  F3072 = 25172;

type
  TWork = array[0..63] of Integer;

procedure Inverse8(B: PGxJpegBlock; var Q: array of Integer; P: PByte; Stride: Integer);
var
  W: TWork;
  I, Pass, S, N: Integer;
  I0, I1, I2, I3, I4, I5, I6, I7: Integer;
  T0, T1, T2, T3, T10, T11, T12, T13, Z1, Z2, Z3, Z4, Z5: Integer;
begin
  for Pass := 1 to 2 do
    for I := 0 to 7 do
    begin
      if Pass = 1 then
      begin
        I0 := B^[I] * Q[I];
        I1 := B^[8 + I];
        I2 := B^[16 + I];
        I3 := B^[24 + I];
        I4 := B^[32 + I];
        I5 := B^[40 + I];
        I6 := B^[48 + I];
        I7 := B^[56 + I];
        if I1 or I2 or I3 or I4 or I5 or I6 or I7 = 0 then
        begin
          I0 := I0 * 4;
          for N := 0 to 7 do
            W[N * 8 + I] := I0;
          Continue;
        end;
        I1 := I1 * Q[8 + I];
        I2 := I2 * Q[16 + I];
        I3 := I3 * Q[24 + I];
        I4 := I4 * Q[32 + I];
        I5 := I5 * Q[40 + I];
        I6 := I6 * Q[48 + I];
        I7 := I7 * Q[56 + I];
      end
      else
      begin
        S := I * 8;
        I0 := W[S];
        I1 := W[S + 1];
        I2 := W[S + 2];
        I3 := W[S + 3];
        I4 := W[S + 4];
        I5 := W[S + 5];
        I6 := W[S + 6];
        I7 := W[S + 7];
      end;
      Z1 := (I2 + I6) * F0541;
      T2 := Z1 - I6 * F1847;
      T3 := Z1 + I2 * F0765;
      T0 := (I0 + I4) * 8192;
      T1 := (I0 - I4) * 8192;
      T10 := T0 + T3;
      T13 := T0 - T3;
      T11 := T1 + T2;
      T12 := T1 - T2;
      Z1 := I7 + I1;
      Z2 := I5 + I3;
      Z3 := I7 + I3;
      Z4 := I5 + I1;
      Z5 := (Z3 + Z4) * F1175;
      Z1 := -Z1 * F0899;
      Z2 := -Z2 * F2562;
      Z3 := Z5 - Z3 * F1961;
      Z4 := Z5 - Z4 * F0390;
      T0 := I7 * F0298 + Z1 + Z3;
      T1 := I5 * F2053 + Z2 + Z4;
      T2 := I3 * F3072 + Z2 + Z3;
      T3 := I1 * F1501 + Z1 + Z4;
      if Pass = 1 then
      begin
        W[I] := Near(T10 + T3, 11);
        W[56 + I] := Near(T10 - T3, 11);
        W[8 + I] := Near(T11 + T2, 11);
        W[48 + I] := Near(T11 - T2, 11);
        W[16 + I] := Near(T12 + T1, 11);
        W[40 + I] := Near(T12 - T1, 11);
        W[24 + I] := Near(T13 + T0, 11);
        W[32 + I] := Near(T13 - T0, 11);
      end
      else
      begin
        P[0] := Sample(Near(T10 + T3, 18));
        P[7] := Sample(Near(T10 - T3, 18));
        P[1] := Sample(Near(T11 + T2, 18));
        P[6] := Sample(Near(T11 - T2, 18));
        P[2] := Sample(Near(T12 + T1, 18));
        P[5] := Sample(Near(T12 - T1, 18));
        P[3] := Sample(Near(T13 + T0, 18));
        P[4] := Sample(Near(T13 - T0, 18));
        P := P + Stride;
      end;
    end;
end;

{ the quick one, after Arai, Agui and Nakajima: Q has part of the multiplications in it (FastTable) }

function Times(V, Factor: Integer): Integer; inline;
begin
  Result := (V * Factor) div 256;
end;

procedure InverseFast(B: PGxJpegBlock; var Q: array of Integer; P: PByte; Stride: Integer);
var
  W: TWork;
  I, Pass, S, N: Integer;
  I0, I1, I2, I3, I4, I5, I6, I7: Integer;
  T0, T1, T2, T3, T4, T5, T6, T7, T10, T11, T12, T13, Z5, Z10, Z11, Z12, Z13: Integer;
begin
  for Pass := 1 to 2 do
    for I := 0 to 7 do
    begin
      if Pass = 1 then
      begin
        I0 := B^[I] * Q[I];
        I1 := B^[8 + I];
        I2 := B^[16 + I];
        I3 := B^[24 + I];
        I4 := B^[32 + I];
        I5 := B^[40 + I];
        I6 := B^[48 + I];
        I7 := B^[56 + I];
        if I1 or I2 or I3 or I4 or I5 or I6 or I7 = 0 then
        begin
          for N := 0 to 7 do
            W[N * 8 + I] := I0;
          Continue;
        end;
        I1 := I1 * Q[8 + I];
        I2 := I2 * Q[16 + I];
        I3 := I3 * Q[24 + I];
        I4 := I4 * Q[32 + I];
        I5 := I5 * Q[40 + I];
        I6 := I6 * Q[48 + I];
        I7 := I7 * Q[56 + I];
      end
      else
      begin
        S := I * 8;
        I0 := W[S];
        I1 := W[S + 1];
        I2 := W[S + 2];
        I3 := W[S + 3];
        I4 := W[S + 4];
        I5 := W[S + 5];
        I6 := W[S + 6];
        I7 := W[S + 7];
      end;
      T10 := I0 + I4;
      T11 := I0 - I4;
      T13 := I2 + I6;
      T12 := Times(I2 - I6, 362) - T13;
      T0 := T10 + T13;
      T3 := T10 - T13;
      T1 := T11 + T12;
      T2 := T11 - T12;
      Z13 := I5 + I3;
      Z10 := I5 - I3;
      Z11 := I1 + I7;
      Z12 := I1 - I7;
      T7 := Z11 + Z13;
      T11 := Times(Z11 - Z13, 362);
      Z5 := Times(Z10 + Z12, 473);
      T10 := Times(Z12, 277) - Z5;
      T12 := Times(Z10, -669) + Z5;
      T6 := T12 - T7;
      T5 := T11 - T6;
      T4 := T10 + T5;
      if Pass = 1 then
      begin
        W[I] := T0 + T7;
        W[56 + I] := T0 - T7;
        W[8 + I] := T1 + T6;
        W[48 + I] := T1 - T6;
        W[16 + I] := T2 + T5;
        W[40 + I] := T2 - T5;
        W[32 + I] := T3 + T4;
        W[24 + I] := T3 - T4;
      end
      else
      begin
        P[0] := Sample(Near(T0 + T7, 5));
        P[7] := Sample(Near(T0 - T7, 5));
        P[1] := Sample(Near(T1 + T6, 5));
        P[6] := Sample(Near(T1 - T6, 5));
        P[2] := Sample(Near(T2 + T5, 5));
        P[5] := Sample(Near(T2 - T5, 5));
        P[4] := Sample(Near(T3 + T4, 5));
        P[3] := Sample(Near(T3 - T4, 5));
        P := P + Stride;
      end;
    end;
end;

procedure FastTable(var Q: array of Integer);
const
  { 1, then sqrt(2) * cos(K * pi / 16) }
  Factor: array[0..7] of Double = (1.0, 1.387039845, 1.306562965, 1.175875602, 1.0, 0.785694958, 0.541196100,
    0.275899379);
var
  I: Integer;
begin
  for I := 0 to 63 do
    Q[I] := Near(Q[I] * Integer(Round(16384 * Factor[I div 8] * Factor[I mod 8])), 12);
end;

{ smaller pictures: half, a quarter and an eighth of the size }

procedure Inverse4(B: PGxJpegBlock; var Q: array of Integer; P: PByte; Stride: Integer);
var
  W: TWork;
  I, Pass, S: Integer;
  I0, I1, I2, I3, I5, I6, I7, T0, T2, T10, T12: Integer;
begin
  for Pass := 1 to 2 do
    for I := 0 to 7 do
    begin
      if Pass = 1 then
      begin
        if I = 4 then
          Continue;
        I0 := B^[I] * Q[I];
        I1 := B^[8 + I] * Q[8 + I];
        I2 := B^[16 + I] * Q[16 + I];
        I3 := B^[24 + I] * Q[24 + I];
        I5 := B^[40 + I] * Q[40 + I];
        I6 := B^[48 + I] * Q[48 + I];
        I7 := B^[56 + I] * Q[56 + I];
      end
      else
      begin
        if I > 3 then
          Break;
        S := I * 8;
        I0 := W[S];
        I1 := W[S + 1];
        I2 := W[S + 2];
        I3 := W[S + 3];
        I5 := W[S + 5];
        I6 := W[S + 6];
        I7 := W[S + 7];
      end;
      T0 := I0 * 16384;
      T2 := I2 * 15137 - I6 * 6270;
      T10 := T0 + T2;
      T12 := T0 - T2;
      T0 := I5 * 11893 - I7 * 1730 - I3 * 17799 + I1 * 8697;
      T2 := I3 * 7373 - I7 * 4176 - I5 * 4926 + I1 * 20995;
      if Pass = 1 then
      begin
        W[I] := Near(T10 + T2, 12);
        W[24 + I] := Near(T10 - T2, 12);
        W[8 + I] := Near(T12 + T0, 12);
        W[16 + I] := Near(T12 - T0, 12);
      end
      else
      begin
        P[0] := Sample(Near(T10 + T2, 19));
        P[3] := Sample(Near(T10 - T2, 19));
        P[1] := Sample(Near(T12 + T0, 19));
        P[2] := Sample(Near(T12 - T0, 19));
        P := P + Stride;
      end;
    end;
end;

procedure Inverse2(B: PGxJpegBlock; var Q: array of Integer; P: PByte; Stride: Integer);
var
  W: TWork;
  I, T0, T10: Integer;
begin
  for I := 0 to 7 do
  begin
    if I in [2, 4, 6] then
      Continue;
    T10 := B^[I] * Q[I] * 32768;
    T0 := B^[40 + I] * Q[40 + I] * 6967 - B^[56 + I] * Q[56 + I] * 5906 - B^[24 + I] * Q[24 + I] * 10426
      + B^[8 + I] * Q[8 + I] * 29692;
    W[I] := Near(T10 + T0, 13);
    W[8 + I] := Near(T10 - T0, 13);
  end;
  for I := 0 to 1 do
  begin
    T10 := W[I * 8] * 32768;
    T0 := W[I * 8 + 5] * 6967 - W[I * 8 + 7] * 5906 - W[I * 8 + 3] * 10426 + W[I * 8 + 1] * 29692;
    P[0] := Sample(Near(T10 + T0, 20));
    P[1] := Sample(Near(T10 - T0, 20));
    P := P + Stride;
  end;
end;

{ samples (less 128) in W to coefficients, 8 times too large }
procedure Forward8(var W: TWork);
var
  Pass, I, S, N, Lost: Integer;
  T0, T1, T2, T3, T4, T5, T6, T7, T10, T11, T12, T13, Z1, Z2, Z3, Z4, Z5: Integer;
begin
  for Pass := 1 to 2 do
  begin
    if Pass = 1 then
    begin
      N := 1;
      Lost := 11;
    end
    else
    begin
      N := 8;
      Lost := 15;
    end;
    for I := 0 to 7 do
    begin
      S := I * (9 - N);
      if Pass = 1 then
        S := I * 8;
      T0 := W[S] + W[S + 7 * N];
      T7 := W[S] - W[S + 7 * N];
      T1 := W[S + N] + W[S + 6 * N];
      T6 := W[S + N] - W[S + 6 * N];
      T2 := W[S + 2 * N] + W[S + 5 * N];
      T5 := W[S + 2 * N] - W[S + 5 * N];
      T3 := W[S + 3 * N] + W[S + 4 * N];
      T4 := W[S + 3 * N] - W[S + 4 * N];
      T10 := T0 + T3;
      T13 := T0 - T3;
      T11 := T1 + T2;
      T12 := T1 - T2;
      if Pass = 1 then
      begin
        W[S] := (T10 + T11) * 4;
        W[S + 4 * N] := (T10 - T11) * 4;
      end
      else
      begin
        W[S] := Near(T10 + T11, 2);
        W[S + 4 * N] := Near(T10 - T11, 2);
      end;
      Z1 := (T12 + T13) * F0541;
      W[S + 2 * N] := Near(Z1 + T13 * F0765, Lost);
      W[S + 6 * N] := Near(Z1 - T12 * F1847, Lost);
      Z1 := T4 + T7;
      Z2 := T5 + T6;
      Z3 := T4 + T6;
      Z4 := T5 + T7;
      Z5 := (Z3 + Z4) * F1175;
      Z1 := -Z1 * F0899;
      Z2 := -Z2 * F2562;
      Z3 := Z5 - Z3 * F1961;
      Z4 := Z5 - Z4 * F0390;
      W[S + 7 * N] := Near(T4 * F0298 + Z1 + Z3, Lost);
      W[S + 5 * N] := Near(T5 * F2053 + Z2 + Z4, Lost);
      W[S + 3 * N] := Near(T6 * F3072 + Z2 + Z3, Lost);
      W[S + N] := Near(T7 * F1501 + Z1 + Z4, Lost);
    end;
  end;
end;

{ --- decoding --- }

constructor TGxJpegDecoder.Create(AData: PByte; ASize: PtrInt);
begin
  inherited Create;
  FData := AData;
  FSize := ASize;
end;

destructor TGxJpegDecoder.Destroy;
var
  I: Integer;
begin
  for I := 0 to 3 do
  begin
    FreeMem(Components[I].Coefs);
    FreeMem(Components[I].Samples);
    FreeMem(Components[I].Line);
  end;
  inherited Destroy;
end;

{ past the end there is an end-of-image marker, for ever }
function TGxJpegDecoder.NextByte: Integer;
begin
  if FPos < FSize then
    Result := FData[FPos]
  else if (FPos - FSize) and 1 = 0 then
    Result := $FF
  else
    Result := $D9;
  Inc(FPos);
end;

function TGxJpegDecoder.Next2: Integer;
begin
  Result := NextByte shl 8;
  Result := Result or NextByte;
end;

procedure TGxJpegDecoder.NextMarker;
var
  B: Integer;
begin
  repeat
    repeat
      B := NextByte;
    until B = $FF;
    repeat
      B := NextByte;
    until B <> $FF;
  until B <> 0;
  FMarker := B;
end;

procedure TGxJpegDecoder.Quants(AEnd: PtrInt);
var
  N, I, V: Integer;
begin
  while FPos < AEnd do
  begin
    N := NextByte;
    if N and 15 > 3 then
      Fail('a damaged quantisation table');
    for I := 0 to 63 do
    begin
      if N > 15 then
        V := Next2
      else
        V := NextByte;
      FQuants[N and 15, ZigZag[I]] := V;
    end;
    FHasQuant[N and 15] := True;
  end;
end;

procedure TGxJpegDecoder.Huffmans(AEnd: PtrInt);

  procedure One(var T: TGxHuffman);
  var
    I, N: Integer;
  begin
    N := 0;
    for I := 1 to 16 do
    begin
      T.Bits[I] := NextByte;
      N := N + T.Bits[I];
    end;
    if N > 256 then
      Fail('a damaged Huffman table');
    FillChar(T.Values, SizeOf(T.Values), 0);
    for I := 0 to N - 1 do
      T.Values[I] := NextByte;
    T.Present := True;
  end;

var
  N: Integer;
begin
  while FPos < AEnd do
  begin
    N := NextByte;
    if N and $EF > 3 then
      Fail('a damaged Huffman table');
    if N and 16 = 0 then
    begin
      One(FDC[N]);
      Derive(FDC[N], True);
    end
    else
    begin
      One(FAC[N and 3]);
      Derive(FAC[N and 3], False);
    end;
  end;
end;

procedure TGxJpegDecoder.Frame;
var
  I: Integer;
begin
  if FFrame then
    Fail('two pictures in one');
  if NextByte <> 8 then
    Fail('only 8 bits a sample can be read');
  Height := Next2;
  Width := Next2;
  Count := NextByte;
  if (Height = 0) or (Width = 0) or (Count = 0) then
    Fail('the picture has no size');
  if not (Count in [1, 3, 4]) then
    Fail('a picture with ' + IntToStr(Count) + ' components cannot be read');
  FMaxH := 1;
  FMaxV := 1;
  for I := 0 to Count - 1 do
  begin
    Components[I].Id := NextByte;
    Components[I].V := NextByte;
    Components[I].H := Components[I].V shr 4;
    Components[I].V := Components[I].V and 15;
    Components[I].Quant := NextByte;
    if not (Components[I].H in [1..4]) or not (Components[I].V in [1..4]) or (Components[I].Quant > 3) then
      Fail('a damaged header');
    if Components[I].H > FMaxH then
      FMaxH := Components[I].H;
    if Components[I].V > FMaxV then
      FMaxV := Components[I].V;
  end;
  FFrame := True;
end;

procedure TGxJpegDecoder.ScanHeader;
var
  I, J, Id, T: Integer;
begin
  if not FFrame then
    Fail('a scan without a header');
  FScanCount := NextByte;
  if not (FScanCount in [1..4]) or (FScanCount > Count) then
    Fail('a damaged scan');
  for I := 0 to FScanCount - 1 do
  begin
    Id := NextByte;
    T := NextByte;
    J := 0;
    while (J < Count) and (Components[J].Id <> Id) do
      Inc(J);
    if (J = Count) or (T shr 4 > 3) or (T and 15 > 3) then
      Fail('a damaged scan');
    FScan[I] := J;
    Components[J].DC := T shr 4;
    Components[J].AC := T and 15;
  end;
  FSs := NextByte;
  FSe := NextByte;
  FAl := NextByte;
  FAh := FAl shr 4;
  FAl := FAl and 15;
end;

{ markers, up to a scan or the end }
procedure TGxJpegDecoder.Tables;
var
  M, L, I: Integer;
  After: PtrInt;
  Tag: string;
begin
  repeat
    if FMarker = 0 then
      NextMarker;
    M := FMarker;
    if M = $D9 then
      Exit;
    FMarker := 0;
    if M in [$01, $D0..$D8] then
      Continue;
    After := FPos;
    L := Next2;
    After := After + L;
    if L < 2 then
      Fail('a damaged header');
    if After > FSize then
      After := FSize;
    case M of
      $C0, $C1, $C2:
        begin
          Frame;
          FProgressive := M = $C2;
        end;
      $C3, $C5..$C7, $C8..$CB, $CD..$CF:
        Fail('this kind of JPEG file cannot be read');
      $C4: Huffmans(After);
      $DB: Quants(After);
      $DD: FRestart := Next2;
      $DA:
        begin
          ScanHeader;
          FPos := After;
          FMarker := $DA;
          Exit;
        end;
      $E0, $EE:
        begin
          Tag := '';
          for I := 1 to 5 do
            if FPos < After then
              Tag := Tag + Chr(NextByte);
          if (M = $E0) and (Tag = 'JFIF'#0) then
            FJFIF := True;
          if (M = $EE) and (Tag = 'Adobe') and (After - FPos >= 7) then
          begin
            FAdobe := True;
            FAdobeTransform := FData[FPos + 6];
          end;
        end;
    end;
    FPos := After;
  until False;
end;

procedure TGxJpegDecoder.ReadHeader;
begin
  if (NextByte <> $FF) or (NextByte <> $D8) then
    Fail('not a JPEG file');
  Tables;
  if FMarker <> $DA then
    Fail('there is no picture in the file');
  FMarker := 0;
  case Count of
    1: Colors := gjGray;
    3:
      begin
        Colors := gjYCC;
        if not FJFIF then
          if FAdobe then
          begin
            if FAdobeTransform = 0 then
              Colors := gjRGB;
          end
          else if (Components[0].Id = Ord('R')) and (Components[1].Id = Ord('G')) and (Components[2].Id = Ord('B')) then
            Colors := gjRGB;
      end;
    4:
      begin
        Colors := gjCMYK;
        if FAdobe and (FAdobeTransform <> 0) then
          Colors := gjYCCK;
      end;
  end;
end;

function TGxJpegDecoder.MultipleScans: Boolean;
begin
  Result := FProgressive or (FScanCount < Count);
end;

{ bits }

procedure TGxJpegDecoder.Fill(N: Integer);
var
  B: Integer;
begin
  while (FBitCount <= 24) and (FMarker = 0) do
  begin
    B := NextByte;
    if B = $FF then
    begin
      repeat
        B := NextByte;
      until B <> $FF;
      if B <> 0 then
      begin
        FMarker := B;
        Break;
      end;
      B := $FF;
    end;
    FBits := (FBits shl 8) or LongWord(B);
    FBitCount := FBitCount + 8;
  end;
  if FBitCount < N then
  begin
    FShort := True;
    FBits := FBits shl (24 - FBitCount);
    FBitCount := 24;
  end;
end;

function TGxJpegDecoder.Bits(N: Integer): Integer;
begin
  if FBitCount < N then
    Fill(N);
  FBitCount := FBitCount - N;
  Result := (FBits shr FBitCount) and ((1 shl N) - 1);
end;

function TGxJpegDecoder.Decode1(var T: TGxHuffman): Integer;
var
  L: Integer;
begin
  if FBitCount < 8 then
    Fill(0);
  if FBitCount >= 8 then
  begin
    L := T.Quick[(FBits shr (FBitCount - 8)) and $FF];
    if L <> 0 then
    begin
      FBitCount := FBitCount - L shr 8;
      Exit(L and $FF);
    end;
    L := 9;
  end
  else
    L := 1;
  Result := Bits(L);
  while (L <= 16) and (Result > T.MaxCode[L]) do
  begin
    Result := (Result shl 1) or Bits(1);
    Inc(L);
  end;
  if L > 16 then
    Exit(0);
  Result := T.Values[(Result + T.Offset[L]) and $FF];
end;

{ N bits as a number that may be negative }
function Extend(V, N: Integer): Integer; inline;
begin
  if V < 1 shl (N - 1) then
    Result := V - (1 shl N) + 1
  else
    Result := V;
end;

procedure TGxJpegDecoder.Sequential(var C: TGxJpegComponent; B: PGxJpegBlock);
var
  K, S, R: Integer;
begin
  S := Decode1(FDC[C.DC]);
  if S > 0 then
    C.Last := C.Last + Extend(Bits(S), S);
  B^[0] := C.Last;
  K := 1;
  while K < 64 do
  begin
    S := Decode1(FAC[C.AC]);
    R := S shr 4;
    S := S and 15;
    if S = 0 then
    begin
      if R <> 15 then
        Break;
      K := K + 16;
      Continue;
    end;
    K := K + R;
    R := Extend(Bits(S), S);
    if K > 63 then
      B^[63] := R
    else
      B^[ZigZag[K]] := R;
    Inc(K);
  end;
end;

procedure TGxJpegDecoder.DCFirst(var C: TGxJpegComponent; B: PGxJpegBlock);
var
  S: Integer;
begin
  S := Decode1(FDC[C.DC]);
  if S > 0 then
    C.Last := C.Last + Extend(Bits(S), S);
  B^[0] := SmallInt(C.Last shl FAl);
end;

procedure TGxJpegDecoder.ACFirst(var C: TGxJpegComponent; B: PGxJpegBlock);
var
  K, S, R: Integer;
begin
  if FEobRun > 0 then
  begin
    Dec(FEobRun);
    Exit;
  end;
  K := FSs;
  while K <= FSe do
  begin
    S := Decode1(FAC[C.AC]);
    R := S shr 4;
    S := S and 15;
    if S = 0 then
    begin
      if R = 15 then
      begin
        K := K + 16;
        Continue;
      end;
      FEobRun := 1 shl R;
      if R > 0 then
        FEobRun := FEobRun + Bits(R);
      Dec(FEobRun);
      Break;
    end;
    K := K + R;
    R := Extend(Bits(S), S);
    if K > 63 then
      B^[63] := SmallInt(R shl FAl)
    else
      B^[ZigZag[K]] := SmallInt(R shl FAl);
    Inc(K);
  end;
end;

{ one more bit for those that have a value, and new ones between them }
procedure TGxJpegDecoder.ACRefine(var C: TGxJpegComponent; B: PGxJpegBlock);
var
  K, S, R, P1, V: Integer;

  procedure Refine(Z: Integer);
  begin
    V := B^[Z];
    if (Bits(1) = 1) and (Abs(V) and P1 = 0) then
      if V >= 0 then
        B^[Z] := V + P1
      else
        B^[Z] := V - P1;
  end;

begin
  P1 := 1 shl FAl;
  K := FSs;
  if FEobRun = 0 then
    while K <= FSe do
    begin
      S := Decode1(FAC[C.AC]);
      R := S shr 4;
      S := S and 15;
      if S <> 0 then
      begin
        if Bits(1) = 1 then
          S := P1
        else
          S := -P1;
      end
      else if R <> 15 then
      begin
        FEobRun := 1 shl R;
        if R > 0 then
          FEobRun := FEobRun + Bits(R);
        Break;
      end;
      { on to the place after R empty ones }
      while K <= FSe do
      begin
        if B^[ZigZag[K]] <> 0 then
          Refine(ZigZag[K])
        else
        begin
          Dec(R);
          if R < 0 then
            Break;
        end;
        Inc(K);
      end;
      if (S <> 0) and (K <= 63) then
        B^[ZigZag[K]] := S;
      Inc(K);
    end;
  if FEobRun > 0 then
  begin
    while K <= FSe do
    begin
      if B^[ZigZag[K]] <> 0 then
        Refine(ZigZag[K]);
      Inc(K);
    end;
    Dec(FEobRun);
  end;
end;

procedure TGxJpegDecoder.DoRestart;
var
  I, N: Integer;
begin
  FBitCount := 0;
  FBits := 0;
  if FMarker = 0 then
    NextMarker;
  repeat
    if FMarker < $C0 then
      NextMarker
    else if not (FMarker in [$D0..$D7]) then
      Break
    else
    begin
      N := (FMarker - $D0 - FNextRestart) and 7;
      if N in [1, 2] then
        Break   { some are missing: this one's turn comes }
      else if N in [6, 7] then
        NextMarker
      else
      begin
        FMarker := 0;
        Break;
      end;
    end;
  until False;
  FNextRestart := (FNextRestart + 1) and 7;
  for I := 0 to Count - 1 do
    Components[I].Last := 0;
  FEobRun := 0;
  FToGo := FRestart;
  if FMarker = 0 then
    FShort := False;
end;

{ a scan, to the coefficients, or straight to the samples (Direct) }
procedure TGxJpegDecoder.ScanData(Direct: Boolean);
var
  Block: TGxJpegBlock;
  AcrossX, AcrossY, X, Y, I, BX, BY: Integer;
  One: Boolean;

  procedure Do1(var C: TGxJpegComponent; BX, BY: Integer);
  var
    B: PGxJpegBlock;
  begin
    if Direct then
    begin
      B := @Block;
      FillChar(Block, SizeOf(Block), 0);
    end
    else
      B := C.Coefs + (PtrInt(BY) * C.StoredX + BX);
    if not FProgressive then
    begin
      if not FShort then
        Sequential(C, B);
    end
    else if FSs = 0 then
    begin
      if FAh <> 0 then
        B^[0] := B^[0] or SmallInt(Bits(1) shl FAl)
      else if not FShort then
        DCFirst(C, B);
    end
    else if not FShort then
      if FAh = 0 then
        ACFirst(C, B)
      else
        ACRefine(C, B);
    if Direct then
      Transform(C, B, BX, BY);
  end;

begin
  if FProgressive then
  begin
    if (FSs > FSe) or (FSe > 63) or ((FSs = 0) <> (FSe = 0)) or ((FSs > 0) and (FScanCount > 1)) or (FAl > 13) then
      Fail('a damaged scan');
  end;
  for I := 0 to FScanCount - 1 do
  begin
    if ((not FProgressive or ((FSs = 0) and (FAh = 0))) and not FDC[Components[FScan[I]].DC].Present)
      or ((not FProgressive or (FSs > 0)) and not FAC[Components[FScan[I]].AC].Present) then
      Fail('a Huffman table is missing');
    if not Components[FScan[I]].HasTable then
    begin
      if not FHasQuant[Components[FScan[I]].Quant] then
        Fail('a quantisation table is missing');
      Move(FQuants[Components[FScan[I]].Quant], Components[FScan[I]].Table, SizeOf(Components[0].Table));
      if FFast and (Components[FScan[I]].Size = 8) then
        FastTable(Components[FScan[I]].Table);
      Components[FScan[I]].HasTable := True;
    end;
    Components[FScan[I]].Last := 0;
  end;
  FMarker := 0;
  FBits := 0;
  FBitCount := 0;
  FShort := False;
  FEobRun := 0;
  FToGo := FRestart;
  FNextRestart := 0;
  One := FScanCount = 1;
  if One then
  begin
    AcrossX := Components[FScan[0]].BlocksX;
    AcrossY := Components[FScan[0]].BlocksY;
  end
  else
  begin
    AcrossX := CeilDiv(Width, FMaxH * 8);
    AcrossY := CeilDiv(Height, FMaxV * 8);
    I := 0;
    for X := 0 to FScanCount - 1 do
      I := I + Components[FScan[X]].H * Components[FScan[X]].V;
    if I > 10 then
      Fail('a damaged scan');
  end;
  for Y := 0 to AcrossY - 1 do
    for X := 0 to AcrossX - 1 do
    begin
      if FRestart > 0 then
      begin
        if FToGo = 0 then
          DoRestart;
        Dec(FToGo);
      end;
      if One then
        Do1(Components[FScan[0]], X, Y)
      else
        for I := 0 to FScanCount - 1 do
          for BY := 0 to Components[FScan[I]].V - 1 do
            for BX := 0 to Components[FScan[I]].H - 1 do
              Do1(Components[FScan[I]], X * Components[FScan[I]].H + BX, Y * Components[FScan[I]].V + BY);
    end;
end;

procedure TGxJpegDecoder.Transform(var C: TGxJpegComponent; B: PGxJpegBlock; BX, BY: Integer);
var
  P: PByte;
begin
  P := C.Samples + (PtrInt(BY) * C.Stride + BX) * C.Size;
  case C.Size of
    8:
      if FFast then
        InverseFast(B, C.Table, P, C.Stride)
      else
        Inverse8(B, C.Table, P, C.Stride);
    4: Inverse4(B, C.Table, P, C.Stride);
    2: Inverse2(B, C.Table, P, C.Stride);
  else
    P[0] := Sample(Near(B^[0] * C.Table[0], 3));
  end;
end;

procedure TGxJpegDecoder.Decode(Scale: Integer; Fast: Boolean);
var
  I, X, Y, Across, Down, S: Integer;
  Multiple: Boolean;
begin
  if not (Scale in [1, 2, 4, 8]) then
    Scale := 1;
  FMinSize := 8 div Scale;
  FFast := Fast;
  OutWidth := CeilDiv(Width, Scale);
  OutHeight := CeilDiv(Height, Scale);
  Multiple := MultipleScans;
  Across := CeilDiv(Width, FMaxH * 8);
  Down := CeilDiv(Height, FMaxV * 8);
  for I := 0 to Count - 1 do
  begin
    { a component with fewer samples need not be made as small }
    S := FMinSize;
    while (S < 8) and (FMaxH * FMinSize mod (Components[I].H * S * 2) = 0)
      and (FMaxV * FMinSize mod (Components[I].V * S * 2) = 0) do
      S := S * 2;
    Components[I].Size := S;
    if (FMaxH * FMinSize mod (Components[I].H * S) <> 0) or (FMaxV * FMinSize mod (Components[I].V * S) <> 0) then
      Fail('its components'' sizes do not fit each other');
    Components[I].BlocksX := CeilDiv(Width * Components[I].H, FMaxH * 8);
    Components[I].BlocksY := CeilDiv(Height * Components[I].V, FMaxV * 8);
    Components[I].StoredX := Across * Components[I].H;
    Components[I].StoredY := Down * Components[I].V;
    Components[I].Width := CeilDiv(Width * Components[I].H * S, FMaxH * 8);
    Components[I].Height := CeilDiv(Height * Components[I].V * S, FMaxV * 8);
    Components[I].Stride := Components[I].StoredX * S;
    if Int64(Components[I].Stride) * Components[I].StoredY * S > MaxInt div 2 then
      Fail('the picture is too large');
    Components[I].Samples := GetMem(PtrInt(Components[I].Stride) * Components[I].StoredY * S);
    FillChar(Components[I].Samples^, PtrInt(Components[I].Stride) * Components[I].StoredY * S, 128);
    Components[I].Line := AllocMem(OutWidth + 64);
    if Multiple then
      Components[I].Coefs := AllocMem(PtrInt(Components[I].StoredX) * Components[I].StoredY * SizeOf(TGxJpegBlock));
  end;
  if not Multiple then
    ScanData(True)
  else
  begin
    repeat
      ScanData(False);
      Tables;
    until FMarker <> $DA;
    for I := 0 to Count - 1 do
    begin
      if Components[I].HasTable then
        for Y := 0 to Components[I].BlocksY - 1 do
          for X := 0 to Components[I].BlocksX - 1 do
            Transform(Components[I], Components[I].Coefs + (PtrInt(Y) * Components[I].StoredX + X), X, Y);
      FreeMem(Components[I].Coefs);
      Components[I].Coefs := nil;
    end;
  end;
end;

{ line Y of C, as wide as the picture }
procedure TGxJpegDecoder.Upsample(var C: TGxJpegComponent; Y: Integer);
var
  EX, EY, X, I, This, Before, After, Beside: Integer;
  S, T, P: PByte;
begin
  EX := FMaxH * FMinSize div (C.H * C.Size);
  EY := FMaxV * FMinSize div (C.V * C.Size);
  S := C.Samples + PtrInt(Y div EY) * C.Stride;
  P := C.Line;
  if (EX = 2) and (EY <= 2) and (C.Width > 2) and (FMinSize > 1) then
  begin
    if EY = 1 then
    begin
      { between two samples: three parts of the nearer, one of the other }
      P[0] := S[0];
      P[1] := (S[0] * 3 + S[1] + 2) shr 2;
      for X := 1 to C.Width - 2 do
      begin
        This := S[X] * 3;
        P[X * 2] := (This + S[X - 1] + 1) shr 2;
        P[X * 2 + 1] := (This + S[X + 1] + 2) shr 2;
      end;
      X := C.Width - 1;
      P[X * 2] := (S[X] * 3 + S[X - 1] + 1) shr 2;
      P[X * 2 + 1] := S[X];
      Exit;
    end;
    { the same between lines }
    Beside := Y div 2 + (Y and 1) * 2 - 1;
    if Beside < 0 then
      Beside := 0;
    if Beside >= C.Height then
      Beside := C.Height - 1;
    T := C.Samples + PtrInt(Beside) * C.Stride;
    This := S[0] * 3 + T[0];
    Before := This;
    for X := 0 to C.Width - 1 do
    begin
      if X < C.Width - 1 then
        After := S[X + 1] * 3 + T[X + 1]
      else
        After := This;
      P[X * 2] := (This * 3 + Before + 8) shr 4;
      P[X * 2 + 1] := (This * 3 + After + 7) shr 4;
      Before := This;
      This := After;
    end;
    Exit;
  end;
  if EX = 1 then
  begin
    Move(S^, P^, OutWidth);
    Exit;
  end;
  X := 0;
  while X < OutWidth do
  begin
    for I := X to X + EX - 1 do
      P[I] := S^;
    X := X + EX;
    Inc(S);
  end;
end;

procedure TGxJpegDecoder.Line(Y: Integer; P: PByte);
var
  I, X, V, B, R, Red, Green, Blue: Integer;
  L0, L1, L2: PByte;
begin
  for I := 0 to Count - 1 do
    Upsample(Components[I], Y);
  if Colors in [gjGray, gjRGB, gjCMYK] then
  begin
    for I := 0 to Count - 1 do
    begin
      L0 := Components[I].Line;
      for X := 0 to OutWidth - 1 do
        P[X * Count + I] := L0[X];
    end;
    Exit;
  end;
  L0 := Components[0].Line;
  L1 := Components[1].Line;
  L2 := Components[2].Line;
  for X := 0 to OutWidth - 1 do
  begin
    V := L0[X];
    B := L1[X] - 128;
    R := L2[X] - 128;
    Red := V + Near(91881 * R, 16);
    Green := V + Down(-22554 * B - 46802 * R + 32768, 16);
    Blue := V + Near(116130 * B, 16);
    if Colors = gjYCCK then
    begin
      P[0] := Clamp(255 - Red);
      P[1] := Clamp(255 - Green);
      P[2] := Clamp(255 - Blue);
      P[3] := Components[3].Line[X];
      P := P + 4;
    end
    else
    begin
      P[0] := Clamp(Red);
      P[1] := Clamp(Green);
      P[2] := Clamp(Blue);
      P := P + 3;
    end;
  end;
end;

{ --- encoding --- }

const
  { the standard's tables (K.1 to K.6): quantisation at quality 50 for brightness and colour, and the Huffman codes }
  Quant50: array[0..1, 0..63] of Byte = ((
    16, 11, 10, 16, 24, 40, 51, 61,
    12, 12, 14, 19, 26, 58, 60, 55,
    14, 13, 16, 24, 40, 57, 69, 56,
    14, 17, 22, 29, 51, 87, 80, 62,
    18, 22, 37, 56, 68, 109, 103, 77,
    24, 35, 55, 64, 81, 104, 113, 92,
    49, 64, 78, 87, 103, 121, 120, 101,
    72, 92, 95, 98, 112, 100, 103, 99), (
    17, 18, 24, 47, 99, 99, 99, 99,
    18, 21, 26, 66, 99, 99, 99, 99,
    24, 26, 56, 99, 99, 99, 99, 99,
    47, 66, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99,
    99, 99, 99, 99, 99, 99, 99, 99));

  DCBits: array[0..1, 1..16] of Byte = (
    (0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0),
    (0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0));
  ACBits: array[0..1, 1..16] of Byte = (
    (0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, $7D),
    (0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, $77));
  ACValues: array[0..1, 0..161] of Byte = ((
    $01, $02, $03, $00, $04, $11, $05, $12, $21, $31, $41, $06, $13, $51, $61, $07,
    $22, $71, $14, $32, $81, $91, $A1, $08, $23, $42, $B1, $C1, $15, $52, $D1, $F0,
    $24, $33, $62, $72, $82, $09, $0A, $16, $17, $18, $19, $1A, $25, $26, $27, $28,
    $29, $2A, $34, $35, $36, $37, $38, $39, $3A, $43, $44, $45, $46, $47, $48, $49,
    $4A, $53, $54, $55, $56, $57, $58, $59, $5A, $63, $64, $65, $66, $67, $68, $69,
    $6A, $73, $74, $75, $76, $77, $78, $79, $7A, $83, $84, $85, $86, $87, $88, $89,
    $8A, $92, $93, $94, $95, $96, $97, $98, $99, $9A, $A2, $A3, $A4, $A5, $A6, $A7,
    $A8, $A9, $AA, $B2, $B3, $B4, $B5, $B6, $B7, $B8, $B9, $BA, $C2, $C3, $C4, $C5,
    $C6, $C7, $C8, $C9, $CA, $D2, $D3, $D4, $D5, $D6, $D7, $D8, $D9, $DA, $E1, $E2,
    $E3, $E4, $E5, $E6, $E7, $E8, $E9, $EA, $F1, $F2, $F3, $F4, $F5, $F6, $F7, $F8,
    $F9, $FA), (
    $00, $01, $02, $03, $11, $04, $05, $21, $31, $06, $12, $41, $51, $07, $61, $71,
    $13, $22, $32, $81, $08, $14, $42, $91, $A1, $B1, $C1, $09, $23, $33, $52, $F0,
    $15, $62, $72, $D1, $0A, $16, $24, $34, $E1, $25, $F1, $17, $18, $19, $1A, $26,
    $27, $28, $29, $2A, $35, $36, $37, $38, $39, $3A, $43, $44, $45, $46, $47, $48,
    $49, $4A, $53, $54, $55, $56, $57, $58, $59, $5A, $63, $64, $65, $66, $67, $68,
    $69, $6A, $73, $74, $75, $76, $77, $78, $79, $7A, $82, $83, $84, $85, $86, $87,
    $88, $89, $8A, $92, $93, $94, $95, $96, $97, $98, $99, $9A, $A2, $A3, $A4, $A5,
    $A6, $A7, $A8, $A9, $AA, $B2, $B3, $B4, $B5, $B6, $B7, $B8, $B9, $BA, $C2, $C3,
    $C4, $C5, $C6, $C7, $C8, $C9, $CA, $D2, $D3, $D4, $D5, $D6, $D7, $D8, $D9, $DA,
    $E2, $E3, $E4, $E5, $E6, $E7, $E8, $E9, $EA, $F2, $F3, $F4, $F5, $F6, $F7, $F8,
    $F9, $FA));

  MaxHeld = 1000;    { bits that wait for the end of a run of empty blocks }

{ the shortest codes, of 16 bits at most, for symbols that occur Counts times (the standard's K.2) }
procedure Best(var Counts: array of Integer; var T: TGxHuffman);
var
  Size, Other: array[0..256] of Integer;
  Bits: array[0..64] of Integer;
  I, J, A, B, Least, N: Integer;
begin
  Counts[256] := 1;   { (so that no code is all ones) }
  for I := 0 to 256 do
  begin
    Size[I] := 0;
    Other[I] := -1;
  end;
  for I := 0 to 64 do
    Bits[I] := 0;
  repeat
    A := -1;
    Least := MaxInt;
    for I := 0 to 256 do
      if (Counts[I] > 0) and (Counts[I] <= Least) then
      begin
        Least := Counts[I];
        A := I;
      end;
    B := -1;
    Least := MaxInt;
    for I := 0 to 256 do
      if (Counts[I] > 0) and (Counts[I] <= Least) and (I <> A) then
      begin
        Least := Counts[I];
        B := I;
      end;
    if B < 0 then
      Break;
    Counts[A] := Counts[A] + Counts[B];
    Counts[B] := 0;
    Inc(Size[A]);
    while Other[A] >= 0 do
    begin
      A := Other[A];
      Inc(Size[A]);
    end;
    Other[A] := B;
    Inc(Size[B]);
    while Other[B] >= 0 do
    begin
      B := Other[B];
      Inc(Size[B]);
    end;
  until False;
  for I := 0 to 256 do
    if Size[I] > 0 then
      Inc(Bits[Size[I]]);
  for I := 64 downto 17 do
    while Bits[I] > 0 do
    begin
      J := I - 2;
      while Bits[J] = 0 do
        Dec(J);
      Bits[I] := Bits[I] - 2;
      Inc(Bits[I - 1]);
      Bits[J + 1] := Bits[J + 1] + 2;
      Dec(Bits[J]);
    end;
  I := 16;
  while Bits[I] = 0 do
    Dec(I);
  Dec(Bits[I]);
  for I := 1 to 16 do
    T.Bits[I] := Bits[I];
  N := 0;
  for I := 1 to 64 do
    for J := 0 to 255 do
      if Size[J] = I then
      begin
        T.Values[N] := J;
        Inc(N);
      end;
  Derive(T, False);
end;

constructor TGxJpegEncoder.Create(AStream: TStream; AWidth, AHeight, ACount, AQuality: Integer; AProgressive: Boolean);
var
  I, J, N, Rows: Integer;
begin
  inherited Create;
  if (AWidth < 1) or (AHeight < 1) or (AWidth > 65500) or (AHeight > 65500) then
    Fail('a picture of this size cannot be written');
  FStream := AStream;
  FWidth := AWidth;
  FHeight := AHeight;
  FCount := ACount;
  FProgressive := AProgressive;
  if AQuality < 1 then
    AQuality := 1;
  if AQuality > 100 then
    AQuality := 100;
  if AQuality < 50 then
    AQuality := 5000 div AQuality
  else
    AQuality := 200 - AQuality * 2;
  for J := 0 to 1 do
  begin
    for I := 0 to 63 do
    begin
      N := (Quant50[J, I] * AQuality + 50) div 100;
      if N < 1 then
        N := 1;
      if N > 255 then
        N := 255;
      FQuants[J, I] := N;
    end;
    for I := 1 to 16 do
    begin
      FDC[J].Bits[I] := DCBits[J, I];
      FAC[J].Bits[I] := ACBits[J, I];
    end;
    for I := 0 to 11 do
      FDC[J].Values[I] := I;
    for I := 0 to 161 do
      FAC[J].Values[I] := ACValues[J, I];
    Derive(FDC[J], True);
    Derive(FAC[J], False);
  end;
  N := 1;
  if FCount = 3 then
    N := 2;
  FMcuLines := N * 8;
  FMcusX := CeilDiv(FWidth, FMcuLines);
  FMcusY := CeilDiv(FHeight, FMcuLines);
  Rows := 1;
  if FProgressive then
    Rows := FMcusY;
  for I := 0 to FCount - 1 do
  begin
    C[I].Id := I + 1;
    C[I].H := 1;
    if I = 0 then
      C[I].H := N;
    C[I].V := C[I].H;
    C[I].Quant := Ord(I > 0);
    C[I].BlocksX := CeilDiv(FWidth * C[I].H, FMcuLines);
    C[I].BlocksY := CeilDiv(FHeight * C[I].V, FMcuLines);
    C[I].StoredX := FMcusX * C[I].H;
    C[I].StoredY := FMcusY * C[I].V;
    C[I].Stride := C[I].StoredX * 8;
    C[I].Samples := AllocMem(C[I].Stride * C[I].V * 8);
    C[I].Coefs := AllocMem(PtrInt(C[I].StoredX) * C[I].V * Rows * SizeOf(TGxJpegBlock));
  end;
  if FCount = 3 then
    for I := 0 to 1 do
      for J := 0 to 1 do
        FPair[I, J] := AllocMem(FMcusX * 16);
  PutHeader;
end;

destructor TGxJpegEncoder.Destroy;
var
  I: Integer;
begin
  for I := 0 to 2 do
  begin
    FreeMem(C[I].Samples);
    FreeMem(C[I].Coefs);
  end;
  for I := 0 to 3 do
    FreeMem(FPair[I div 2, I mod 2]);
  inherited Destroy;
end;

procedure TGxJpegEncoder.FlushOut;
begin
  if FOutCount > 0 then
    FStream.WriteBuffer(FOut, FOutCount);
  FOutCount := 0;
end;

procedure TGxJpegEncoder.Put(B: Integer);
begin
  if FOutCount > High(FOut) then
    FlushOut;
  FOut[FOutCount] := B and $FF;
  Inc(FOutCount);
end;

procedure TGxJpegEncoder.Put2(W: Integer);
begin
  Put(W shr 8);
  Put(W);
end;

procedure TGxJpegEncoder.PutBits(V, N: Integer);
var
  B: Integer;
begin
  if FGather or (N = 0) then
    Exit;
  FBits := (FBits shl N) or LongWord(V and ((1 shl N) - 1));
  FBitCount := FBitCount + N;
  while FBitCount >= 8 do
  begin
    FBitCount := FBitCount - 8;
    B := (FBits shr FBitCount) and $FF;
    Put(B);
    if B = $FF then
      Put(0);
  end;
end;

procedure TGxJpegEncoder.PutSymbol(IsAC: Boolean; T, V: Integer);
begin
  if FGather then
    Inc(FCounts[T, V])
  else if IsAC then
    PutBits(FAC[T].Code[V], FAC[T].Size[V])
  else
    PutBits(FDC[T].Code[V], FDC[T].Size[V]);
end;

procedure TGxJpegEncoder.FlushBits;
begin
  PutBits($7F, 7);
  FBits := 0;
  FBitCount := 0;
end;

procedure TGxJpegEncoder.PutTable(IsAC: Boolean; T: Integer);

  procedure One(var H: TGxHuffman);
  var
    I, N: Integer;
  begin
    N := 0;
    for I := 1 to 16 do
      N := N + H.Bits[I];
    Put2($FFC4);
    Put2(19 + N);
    Put(Ord(IsAC) * 16 + T);
    for I := 1 to 16 do
      Put(H.Bits[I]);
    for I := 0 to N - 1 do
      Put(H.Values[I]);
  end;

begin
  if IsAC then
    One(FAC[T])
  else
    One(FDC[T]);
end;

procedure TGxJpegEncoder.PutHeader;
const
  JFIF: array[0..15] of Byte = (0, 16, $4A, $46, $49, $46, 0, 1, 1, 0, 0, 1, 0, 1, 0, 0);
var
  I, J: Integer;
begin
  Put2($FFD8);
  Put2($FFE0);
  for I := 0 to 15 do
    Put(JFIF[I]);
  for J := 0 to Ord(FCount > 1) do
  begin
    Put2($FFDB);
    Put2(67);
    Put(J);
    for I := 0 to 63 do
      Put(FQuants[J, ZigZag[I]]);
  end;
  Put2($FFC0 + Ord(FProgressive) * 2);
  Put2(8 + 3 * FCount);
  Put(8);
  Put2(FHeight);
  Put2(FWidth);
  Put(FCount);
  for I := 0 to FCount - 1 do
  begin
    Put(C[I].Id);
    Put(C[I].H * 16 + C[I].V);
    Put(C[I].Quant);
  end;
  if not FProgressive then
  begin
    for I := 0 to Ord(FCount > 1) do
    begin
      PutTable(False, I);
      PutTable(True, I);
    end;
    PutScan(0, FCount, 0, 63, 0, 0);
  end;
end;

procedure TGxJpegEncoder.PutScan(First, N, Ss, Se, Ah, Al: Integer);
var
  I, T: Integer;
begin
  Put2($FFDA);
  Put2(6 + 2 * N);
  Put(N);
  for I := First to First + N - 1 do
  begin
    Put(C[I].Id);
    T := C[I].Quant;
    if not FProgressive then
      Put(T * 17)
    else if Ss > 0 then
      Put(T)
    else if Ah = 0 then
      Put(T * 16)
    else
      Put(0);
  end;
  Put(Ss);
  Put(Se);
  Put(Ah * 16 + Al);
end;

{ how many bits V, which is not negative, needs }
function BitsOf(V: Integer): Integer; inline;
begin
  Result := 0;
  while V > 0 do
  begin
    Inc(Result);
    V := V shr 1;
  end;
end;

procedure TGxJpegEncoder.PutDC(var K: TGxJpegComponent; V: Integer);
var
  D, N: Integer;
begin
  D := V - K.Last;
  K.Last := V;
  N := BitsOf(Abs(D));
  if D < 0 then
    Dec(D);
  PutSymbol(False, K.Quant, N);
  PutBits(D, N);
end;

procedure TGxJpegEncoder.PutBlock(var K: TGxJpegComponent; B: PGxJpegBlock);
var
  I, V, N, Run: Integer;
begin
  PutDC(K, B^[0]);
  Run := 0;
  for I := 1 to 63 do
  begin
    V := B^[ZigZag[I]];
    if V = 0 then
    begin
      Inc(Run);
      Continue;
    end;
    while Run > 15 do
    begin
      PutSymbol(True, K.Quant, $F0);
      Run := Run - 16;
    end;
    N := BitsOf(Abs(V));
    if V < 0 then
      Dec(V);
    PutSymbol(True, K.Quant, Run * 16 + N);
    PutBits(V, N);
    Run := 0;
  end;
  if Run > 0 then
    PutSymbol(True, K.Quant, 0);
end;

{ progressive: a run of blocks that have no more, then the bits that belong to them }

procedure TGxJpegEncoder.PutHeld(From, N: Integer);
var
  I: Integer;
begin
  for I := From to From + N - 1 do
    PutBits(FHeldBits[I], 1);
end;

procedure TGxJpegEncoder.PutEobRun;
var
  N: Integer;
begin
  if FEobRun = 0 then
    Exit;
  N := BitsOf(FEobRun) - 1;
  PutSymbol(True, FTable, N * 16);
  PutBits(FEobRun, N);
  FEobRun := 0;
  PutHeld(0, FHeld);
  FHeld := 0;
end;

procedure TGxJpegEncoder.PutACFirst(B: PGxJpegBlock; Ss, Se, Al: Integer);
var
  I, V, A, N, Run: Integer;
begin
  Run := 0;
  for I := Ss to Se do
  begin
    V := B^[ZigZag[I]];
    A := Abs(V) shr Al;
    if A = 0 then
    begin
      Inc(Run);
      Continue;
    end;
    PutEobRun;
    while Run > 15 do
    begin
      PutSymbol(True, FTable, $F0);
      Run := Run - 16;
    end;
    N := BitsOf(A);
    PutSymbol(True, FTable, Run * 16 + N);
    if V < 0 then
      A := not A;
    PutBits(A, N);
    Run := 0;
  end;
  if Run > 0 then
  begin
    Inc(FEobRun);
    if FEobRun = $7FFF then
      PutEobRun;
  end;
end;

procedure TGxJpegEncoder.PutACRefine(B: PGxJpegBlock; Ss, Se, Al: Integer);
var
  I, A, Run, Last, From, N: Integer;
begin
  { the last one that is new }
  Last := 0;
  for I := Ss to Se do
    if Abs(B^[ZigZag[I]]) shr Al = 1 then
      Last := I;
  Run := 0;
  From := FHeld;
  N := 0;
  for I := Ss to Se do
  begin
    A := Abs(B^[ZigZag[I]]) shr Al;
    if A = 0 then
    begin
      Inc(Run);
      Continue;
    end;
    while (Run > 15) and (I <= Last) do
    begin
      PutEobRun;
      PutSymbol(True, FTable, $F0);
      Run := Run - 16;
      PutHeld(From, N);
      From := 0;
      N := 0;
    end;
    if A > 1 then
    begin
      FHeldBits[From + N] := A and 1;
      Inc(N);
      Continue;
    end;
    PutEobRun;
    PutSymbol(True, FTable, Run * 16 + 1);
    PutBits(Ord(B^[ZigZag[I]] > 0), 1);
    PutHeld(From, N);
    From := 0;
    N := 0;
    Run := 0;
  end;
  if (Run > 0) or (N > 0) then
  begin
    Inc(FEobRun);
    FHeld := FHeld + N;
    if (FEobRun = $7FFF) or (FHeld > MaxHeld - 63) then
      PutEobRun;
  end;
end;

procedure TGxJpegEncoder.ScanBlocks(First, N, Ss, Se, Ah, Al: Integer);
var
  X, Y, I, BX, BY: Integer;

  procedure One(var K: TGxJpegComponent; BX, BY: Integer);
  var
    B: PGxJpegBlock;
  begin
    B := K.Coefs + (PtrInt(BY) * K.StoredX + BX);
    if Ss = 0 then
    begin
      if Ah = 0 then
        PutDC(K, Down(B^[0], Al))
      else
        PutBits(Down(B^[0], Al), 1);
    end
    else if Ah = 0 then
      PutACFirst(B, Ss, Se, Al)
    else
      PutACRefine(B, Ss, Se, Al);
  end;

begin
  for I := 0 to FCount - 1 do
    C[I].Last := 0;
  FEobRun := 0;
  FHeld := 0;
  FTable := C[First].Quant;
  if N = 1 then
  begin
    for Y := 0 to C[First].BlocksY - 1 do
      for X := 0 to C[First].BlocksX - 1 do
        One(C[First], X, Y);
  end
  else
    for Y := 0 to FMcusY - 1 do
      for X := 0 to FMcusX - 1 do
        for I := First to First + N - 1 do
          for BY := 0 to C[I].V - 1 do
            for BX := 0 to C[I].H - 1 do
              One(C[I], X * C[I].H + BX, Y * C[I].V + BY);
  PutEobRun;
end;

{ one of a progressive file's scans, with the best codes for it }
procedure TGxJpegEncoder.Scan(First, N, Ss, Se, Ah, Al: Integer);
var
  I: Integer;
begin
  if (Ss > 0) or (Ah = 0) then
  begin
    FillChar(FCounts, SizeOf(FCounts), 0);
    FGather := True;
    ScanBlocks(First, N, Ss, Se, Ah, Al);
    FGather := False;
    if Ss > 0 then
    begin
      Best(FCounts[C[First].Quant], FAC[C[First].Quant]);
      PutTable(True, C[First].Quant);
    end
    else
      for I := 0 to Ord(N > 1) do
      begin
        Best(FCounts[I], FDC[I]);
        PutTable(False, I);
      end;
  end;
  PutScan(First, N, Ss, Se, Ah, Al);
  ScanBlocks(First, N, Ss, Se, Ah, Al);
  FlushBits;
end;

{ a row of MCUs is complete: to coefficients, and out }
procedure TGxJpegEncoder.FinishRow;
var
  W: TWork;
  I, X, Y, K, BX, BY, Base, Q, V: Integer;
  B, Before: PGxJpegBlock;
  P: PByte;
begin
  Base := 0;
  for I := 0 to FCount - 1 do
  begin
    if FProgressive then
      Base := FRow * C[I].V;
    for Y := 0 to C[I].V - 1 do
      for X := 0 to C[I].StoredX - 1 do
      begin
        B := C[I].Coefs + (PtrInt(Base + Y) * C[I].StoredX + X);
        if (X >= C[I].BlocksX) or (FRow * C[I].V + Y >= C[I].BlocksY) then
        begin
          { only there to fill up the MCU: nothing but the brightness of the block before it }
          FillChar(B^, SizeOf(B^), 0);
          if FRow * C[I].V + Y >= C[I].BlocksY then
            Before := C[I].Coefs + (PtrInt(Base + Y - 1) * C[I].StoredX + (X div C[I].H) * C[I].H + C[I].H - 1)
          else
            Before := B - 1;
          B^[0] := Before^[0];
          Continue;
        end;
        P := C[I].Samples + (PtrInt(Y) * C[I].Stride + X) * 8;
        for K := 0 to 63 do
          W[K] := P[(K shr 3) * C[I].Stride + (K and 7)] - 128;
        Forward8(W);
        for K := 0 to 63 do
        begin
          Q := FQuants[C[I].Quant, K] * 8;
          V := W[K];
          if V < 0 then
            B^[K] := -((Q shr 1 - V) div Q)
          else
            B^[K] := (Q shr 1 + V) div Q;
        end;
      end;
  end;
  if not FProgressive then
    for X := 0 to FMcusX - 1 do
      for I := 0 to FCount - 1 do
        for BY := 0 to C[I].V - 1 do
          for BX := 0 to C[I].H - 1 do
            PutBlock(C[I], C[I].Coefs + (PtrInt(BY) * C[I].StoredX + X * C[I].H + BX));
  Inc(FRow);
end;

procedure TGxJpegEncoder.PutLine(P: PByte);
var
  X, I, J, N, L, Red, Green, Blue: Integer;
  Y, B, R, S, T: PByte;
begin
  if FY >= FHeight then
    Exit;
  L := FY mod FMcuLines;
  Y := C[0].Samples + L * C[0].Stride;
  if FCount = 1 then
    Move(P^, Y^, FWidth)
  else
  begin
    B := FPair[0, FY and 1];
    R := FPair[1, FY and 1];
    for X := 0 to FWidth - 1 do
    begin
      Red := P[0];
      Green := P[1];
      Blue := P[2];
      P := P + 3;
      Y[X] := (19595 * Red + 38470 * Green + 7471 * Blue + 32768) shr 16;
      B[X] := (32768 * Blue - 11059 * Red - 21709 * Green + 8421375) shr 16;
      R[X] := (32768 * Red - 27439 * Green - 5329 * Blue + 8421375) shr 16;
    end;
    for X := FWidth to FMcusX * 16 - 1 do
    begin
      B[X] := B[FWidth - 1];
      R[X] := R[FWidth - 1];
    end;
  end;
  for X := FWidth to C[0].Stride - 1 do
    Y[X] := Y[FWidth - 1];
  Inc(FY);
  if (FCount = 3) and ((FY and 1 = 0) or (FY = FHeight)) then
    for I := 0 to 1 do
    begin
      { four to one, rounded up and down in turn }
      S := FPair[I, 0];
      T := FPair[I, FY and 1 xor 1];
      Y := C[I + 1].Samples + (L div 2) * C[I + 1].Stride;
      for X := 0 to C[I + 1].Stride - 1 do
        Y[X] := (S[X * 2] + S[X * 2 + 1] + T[X * 2] + T[X * 2 + 1] + 1 + X and 1) shr 2;
    end;
  if FY = FHeight then
    { the last line again, to the end of the MCU }
    for I := 0 to FCount - 1 do
    begin
      N := L * C[I].V * 8 div FMcuLines;
      Y := C[I].Samples + N * C[I].Stride;
      for J := N + 1 to C[I].V * 8 - 1 do
        Move(Y^, (Y + (J - N) * C[I].Stride)^, C[I].Stride);
    end;
  if (FY = FHeight) or (L = FMcuLines - 1) then
    FinishRow;
end;

procedure TGxJpegEncoder.Finish;
begin
  if FY < FHeight then
    Fail('lines are missing');
  if not FProgressive then
    FlushBits
  else if FCount = 3 then
  begin
    Scan(0, 3, 0, 0, 0, 1);
    Scan(0, 1, 1, 5, 0, 2);
    Scan(2, 1, 1, 63, 0, 1);
    Scan(1, 1, 1, 63, 0, 1);
    Scan(0, 1, 6, 63, 0, 2);
    Scan(0, 1, 1, 63, 2, 1);
    Scan(0, 3, 0, 0, 1, 0);
    Scan(2, 1, 1, 63, 1, 0);
    Scan(1, 1, 1, 63, 1, 0);
    Scan(0, 1, 1, 63, 1, 0);
  end
  else
  begin
    Scan(0, 1, 0, 0, 0, 1);
    Scan(0, 1, 1, 5, 0, 2);
    Scan(0, 1, 6, 63, 0, 2);
    Scan(0, 1, 1, 63, 2, 1);
    Scan(0, 1, 0, 0, 1, 0);
    Scan(0, 1, 1, 63, 1, 0);
  end;
  Put2($FFD9);
  FlushOut;
end;

end.
