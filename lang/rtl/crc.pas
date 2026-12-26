unit crc;

{ gxPascal's RTL: Free Pascal's crc unit -- crc32 (zlib's: the polynomial $EDB88320, reflected, inverted before
  and after) and crc64 (Free Pascal's: the reflected polynomial $95AC9329AC4BC9B5, not inverted), with their tables.
  crc32(0, nil, 0) and crc64(0, nil, 0) give the value to start from (0, and $FFFFFFFFFFFFFFFF); each call goes
  on from the last. crc128 is not here. Written from Free Pascal's documentation and the polynomials. }

{$MODE OBJFPC}

interface

function crc32(crc: Cardinal; buf: PByte; len: Cardinal): Cardinal;
function get_crc32_table: PCardinal;
function get_crc_table: PCardinal;

function crc64(crc: QWord; buf: PByte; len: Cardinal): QWord;
function get_crc64_table: PQWord;

implementation

var
  Table32: array[0..255] of Cardinal;
  Table64: array[0..255] of QWord;
  Made: Boolean = False;

procedure MakeTables;
var
  I, J: Integer;
  C: Cardinal;
  Q: QWord;
begin
  for I := 0 to 255 do
  begin
    C := Cardinal(I);
    Q := QWord(I);
    for J := 0 to 7 do
    begin
      if (C and 1) <> 0 then
        C := (C shr 1) xor $EDB88320
      else
        C := C shr 1;
      if (Q and 1) <> 0 then
        Q := (Q shr 1) xor QWord($95AC9329AC4BC9B5)
      else
        Q := Q shr 1;
    end;
    Table32[I] := C;
    Table64[I] := Q;
  end;
  Made := True;
end;

function crc32(crc: Cardinal; buf: PByte; len: Cardinal): Cardinal;
var
  I: Cardinal;
begin
  if not Made then
    MakeTables;
  if buf = nil then
    Exit(0);
  crc := not crc;
  if len > 0 then
    for I := 0 to len - 1 do
      crc := Table32[(crc xor buf[I]) and $FF] xor (crc shr 8);
  Result := not crc;
end;

function get_crc32_table: PCardinal;
begin
  if not Made then
    MakeTables;
  Result := @Table32[0];
end;

function get_crc_table: PCardinal;
begin
  Result := get_crc32_table;
end;

function crc64(crc: QWord; buf: PByte; len: Cardinal): QWord;
var
  I: Cardinal;
begin
  if not Made then
    MakeTables;
  if buf = nil then
    Exit(QWord($FFFFFFFFFFFFFFFF));
  if len > 0 then
    for I := 0 to len - 1 do
      crc := Table64[(crc xor buf[I]) and $FF] xor (crc shr 8);
  Result := crc;
end;

function get_crc64_table: PQWord;
begin
  if not Made then
    MakeTables;
  Result := @Table64[0];
end;

end.
