{
  gxPascal: the PNGComn unit (Free Pascal's names, our own code): what FPReadPNG and FPWritePNG share -- the chunks a
  PNG file is made of, and the seven passes of an interlaced one.
}
unit PNGComn;

{$MODE OBJFPC}{$H+}

interface

uses
  SysUtils, FPImage, FPImgCmn;

type
  PNGImageException = class(FPImageException);

  TChunkTypes = (ctIHDR, ctcHRM, ctgAMA, ctsBIT, ctPLTE, ctbKGD, cthIST, cttRNS, ctoFFs, ctpHYs, ctIDAT, cttIME,
    ctsCAL, cttEXt, ctzTXt, ctIEND, ctsRGB, ctiCCP, ctiTXt, ctsPLT, ctUnknown);

  EightLong = array[0..7] of LongWord;
  TChunkCode = array[0..3] of Char;

  TChunk = record
    ACapacity, ALength, CRC: LongWord;
    ReadType: TChunkCode;
    Data: PByteArray;
    AType: TChunkTypes;
  end;

  TChunkHeader = record
    CLength: LongWord;
    CType: TChunkCode;
  end;

  THeaderChunk = record
    Width, Height: LongWord;
    BitDepth, ColorType, Compression, Filter, Interlace: Byte;
  end;

const
  Signature: array[0..7] of Byte = ($89, $50, $4E, $47, $0D, $0A, $1A, $0A);

  MaxChunkLength = $7FFFFFFF;
  All1Bits: LongWord = $FFFFFFFF;

  ChunkTypes: array[TChunkTypes] of TChunkCode = ('IHDR', 'cHRM', 'gAMA', 'sBIT', 'PLTE', 'bKGD', 'hIST', 'tRNS',
    'oFFs', 'pHYs', 'IDAT', 'tIME', 'sCAL', 'tEXt', 'zTXt', 'IEND', 'sRGB', 'iCCP', 'iTXt', 'sPLT', 'Unkn');

  ChunkAncillary = $10000000;
  ChunkPrivate = $00100000;
  ChunkReserved = $00001000;
  ChunkSafeCopy = $00000010;

  { by pass: 0 is an image that is not interlaced }
  StartRow: array[0..7] of Integer = (0, 0, 0, 4, 0, 2, 0, 1);
  StartCol: array[0..7] of Integer = (0, 0, 4, 0, 2, 0, 1, 0);
  RowInc: array[0..7] of Integer = (1, 8, 8, 8, 4, 4, 2, 2);
  ColInc: array[0..7] of Integer = (1, 8, 8, 4, 4, 2, 2, 1);
  BlockHght: array[0..7] of Integer = (1, 8, 8, 4, 4, 2, 2, 1);
  BlockWdth: array[0..7] of Integer = (1, 8, 4, 4, 2, 2, 1, 1);

{ which one Code is; ctUnknown if none }
function FindChunkType(const Code: TChunkCode): TChunkTypes;
{ a chunk's length and CRC, and a number of 16 bits, as the file has them: the high byte first }
function PNGLong(P: PByte): LongWord;
procedure SetPNGLong(P: PByte; V: LongWord);
{ what Paeth's filter expects from the bytes to the left, above, and above that one }
function PaethPredictor(Left, Up, UpLeft: Integer): Byte;

implementation

function FindChunkType(const Code: TChunkCode): TChunkTypes;
begin
  for Result := Low(TChunkTypes) to Pred(ctUnknown) do
    if (ChunkTypes[Result][0] = Code[0]) and (ChunkTypes[Result][1] = Code[1]) and (ChunkTypes[Result][2] = Code[2])
      and (ChunkTypes[Result][3] = Code[3]) then
      Exit;
  Result := ctUnknown;
end;

function PNGLong(P: PByte): LongWord;
begin
  Result := (LongWord(P[0]) shl 24) or (LongWord(P[1]) shl 16) or (LongWord(P[2]) shl 8) or P[3];
end;

procedure SetPNGLong(P: PByte; V: LongWord);
begin
  P[0] := V shr 24;
  P[1] := (V shr 16) and $FF;
  P[2] := (V shr 8) and $FF;
  P[3] := V and $FF;
end;

function PaethPredictor(Left, Up, UpLeft: Integer): Byte;
var
  Guess, DLeft, DUp, DUpLeft: Integer;
begin
  Guess := Left + Up - UpLeft;
  DLeft := Abs(Guess - Left);
  DUp := Abs(Guess - Up);
  DUpLeft := Abs(Guess - UpLeft);
  if (DLeft <= DUp) and (DLeft <= DUpLeft) then
    Result := Left
  else if DUp <= DUpLeft then
    Result := Up
  else
    Result := UpLeft;
end;

end.
