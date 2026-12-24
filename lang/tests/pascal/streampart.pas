program streampart;

{ TStream over one that gives and takes a few bytes at a time (as a pipe or a socket does): ReadBuffer and
  WriteBuffer go on until all is there; the end before it is an error. ReadByte ... WriteQWord }

uses
  SysUtils, Classes;

type
  TDrops = class(TMemoryStream)
  public
    Calls: Integer;
    Full: Boolean;
    function Read(var Buffer; Count: LongInt): LongInt; override;
    function Write(const Buffer; Count: LongInt): LongInt; override;
  end;

function TDrops.Read(var Buffer; Count: LongInt): LongInt;
begin
  Inc(Calls);
  if Count > 3 then
    Count := 3;
  Result := inherited Read(Buffer, Count);
end;

function TDrops.Write(const Buffer; Count: LongInt): LongInt;
begin
  Inc(Calls);
  if Full then
    Count := 0
  else if Count > 5 then
    Count := 5;
  Result := inherited Write(Buffer, Count);
end;

var
  S: TDrops;
  M: TMemoryStream;
  B: array[0..99] of Byte;
  I, Good: Integer;
begin
  S := TDrops.Create;
  for I := 0 to 99 do
    B[I] := I * 3;
  S.WriteBuffer(B, 100);
  WriteLn(S.Size, ' ', S.Calls);
  FillChar(B, SizeOf(B), 0);
  S.Position := 0;
  S.Calls := 0;
  S.ReadBuffer(B, 100);
  Good := 0;
  for I := 0 to 99 do
    if B[I] = Byte(I * 3) then
      Inc(Good);
  WriteLn(S.Calls, ' ', Good);
  S.ReadBuffer(B, 0);
  S.Position := 95;
  try
    S.ReadBuffer(B, 6);
    WriteLn('?');
  except
    on E: EReadError do
      WriteLn('EReadError ', S.Position);
  end;
  M := TMemoryStream.Create;
  S.Position := 10;
  WriteLn(M.CopyFrom(S, 50), ' ', M.Size, ' ', S.Position);
  WriteLn(S.CopyFrom(M, 0), ' ', S.Size, ' ', M.Position);
  S.Full := True;
  try
    S.WriteBuffer(B, 6);
    WriteLn('?');
  except
    on E: EWriteError do
      WriteLn('EWriteError');
  end;
  S.Free;
  M.Clear;
  M.WriteByte(200);
  M.WriteWord(60000);
  M.WriteDWord(4000000000);
  M.WriteQWord(High(QWord) - 5);
  M.WriteAnsiString('text');
  M.WriteAnsiString('');
  WriteLn(M.Size);
  M.Position := 0;
  WriteLn(M.ReadByte, ' ', M.ReadWord, ' ', M.ReadDWord, ' ', M.ReadQWord = High(QWord) - 5, ' "', M.ReadAnsiString,
    '" "', M.ReadAnsiString, '"');
  M.Free;
end.
