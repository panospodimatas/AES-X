{
  gxPascal: the FPImgCmn unit (Free Pascal's names, our own code): what the units that read and write images share --
  numbers with their bytes the other way round, and PNG's CRC-32.
}
unit FPImgCmn;

{$MODE OBJFPC}{$H+}

interface

function Swap(This: QWord): QWord; overload;
function Swap(This: Int64): Int64; overload;
function Swap(This: LongWord): LongWord; overload;
function Swap(This: Integer): Integer; overload;
function Swap(This: Word): Word; overload;
function CalculateCRC(var Data; ALength: Integer): LongWord; overload;
{ goes on from CRC; it starts, and is stored, inverted }
function CalculateCRC(CRC: LongWord; var Data; ALength: Integer): LongWord; overload;

implementation

uses
  CRC;

function Swap(This: Word): Word;
begin
  Result := Word(This shl 8) or (This shr 8);
end;

function Swap(This: LongWord): LongWord;
begin
  Result := (This shl 24) or ((This and $FF00) shl 8) or ((This shr 8) and $FF00) or (This shr 24);
end;

function Swap(This: Integer): Integer;
begin
  Result := Integer(Swap(LongWord(This)));
end;

function Swap(This: QWord): QWord;
begin
  Result := (QWord(Swap(LongWord(This and $FFFFFFFF))) shl 32) or Swap(LongWord(This shr 32));
end;

function Swap(This: Int64): Int64;
begin
  Result := Int64(Swap(QWord(This)));
end;

function CalculateCRC(CRC: LongWord; var Data; ALength: Integer): LongWord;
begin
  if ALength <= 0 then
    Exit(CRC);
  Result := not crc32(not CRC, @Data, ALength);
end;

function CalculateCRC(var Data; ALength: Integer): LongWord;
begin
  Result := not CalculateCRC($FFFFFFFF, Data, ALength);
end;

end.
