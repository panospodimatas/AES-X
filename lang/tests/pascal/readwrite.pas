program readwrite;
{ Classes' readers and writers: text in an encoding and line by line, numbers and strings in binary }
uses
  SysUtils, Classes;

procedure Hex(M: TMemoryStream);
var
  I: Integer;
begin
  for I := 0 to M.Size - 1 do
    Write(IntToHex(PByte(M.Memory)[I], 2));
  WriteLn(' ', M.Size);
end;

procedure Texts;
var
  M: TMemoryStream;
  W: TStreamWriter;
  R: TStreamReader;
  S: string;
  I, N: Integer;
  C: TCharArray;
begin
  M := TMemoryStream.Create;
  W := TStreamWriter.Create(M);
  W.NewLine := #10;
  W.Write('a');
  W.Write(12);
  W.Write(True);
  W.WriteLine(1.5);
  W.WriteLine('%d of %s', [3, 'four']);
  W.WriteLine;
  W.Write('last');
  W.Free;
  Hex(M);
  M.Position := 0;
  R := TStreamReader.Create(M);
  while not R.EndOfStream do
    WriteLn('[', R.ReadLine, ']');
  WriteLn(R.Peek, ' ', R.Read, ' [', R.ReadLine, ']');
  R.Rewind;
  WriteLn(Char(R.Peek), Char(R.Read), Char(R.Read));
  SetLength(C, 6);
  N := R.Read(C, 1, 5);
  WriteLn(N, ' ', C[1], C[5], ' ', Length(R.ReadToEnd), ' ', R.EndOfStream);
  R.Free;
  { an encoding, with its mark }
  M.Clear;
  W := TStreamWriter.Create(M, TEncoding.Unicode);
  W.NewLine := #13#10;
  W.WriteLine('été €');
  W.Write('𝄞');
  W.Free;
  Hex(M);
  M.Position := 0;
  R := TStreamReader.Create(M, True);
  WriteLn(R.ReadLine, ' ', R.CurrentEncoding.CodePage, ' ', R.ReadToEnd);
  R.Free;
  M.Position := 0;
  R := TStreamReader.Create(M, TEncoding.Unicode);
  WriteLn(R.ReadLine);
  R.Free;
  { characters over the end of a piece read: 2 to 4 bytes each, pieces of 128 }
  for N := 0 to 1 do
  begin
    M.Clear;
    if N = 0 then
      W := TStreamWriter.Create(M, TEncoding.UTF8, 128)
    else
      W := TStreamWriter.Create(M, TEncoding.BigEndianUnicode, 128);
    W.AutoFlush := False;
    S := '';
    for I := 1 to 200 do
      S := S + 'xé€𝄞';
    W.WriteLine(S);
    W.WriteLine('end');
    W.Free;
    M.Position := 0;
    R := TStreamReader.Create(M, TEncoding.ANSI, True, 128);
    WriteLn(R.ReadLine = S, ' ', R.ReadLine, ' ', R.EndOfStream, ' ', R.CurrentEncoding.CodePage);
    R.Free;
  end;
  { CR LF over the end of a piece; a CR alone }
  M.Clear;
  S := StringOfChar('a', 127) + #13#10 + 'b'#13'c'#13;
  M.Write(S[1], Length(S));
  M.Position := 0;
  R := TStreamReader.Create(M, TEncoding.UTF8, False, 128);
  N := 0;
  while not R.EndOfStream do
  begin
    Write(Length(R.ReadLine), ' ');
    Inc(N);
  end;
  WriteLn(N);
  R.Free;
  M.Free;
end;

procedure Files;
var
  W: TStreamWriter;
  R: TStreamReader;
  Name: string;
begin
  Name := 'readwrit.txt';
  W := TStreamWriter.Create(Name);
  W.WriteLine('one');
  W.Free;
  W := TStreamWriter.Create(Name, True);
  W.WriteLine('two');
  W.Free;
  R := TStreamReader.Create(Name);
  WriteLn(R.ReadLine, ' ', R.ReadLine, ' ', R.EndOfStream);
  R.Free;
  WriteLn(DeleteFile(Name));
end;

procedure Strings;
var
  R: TStringReader;
  W: TStringWriter;
  T: TTextWriter;
begin
  R := TStringReader.Create('a b'#10'c'#13#10'd');
  WriteLn(Char(R.Read), R.ReadLine, '|', R.ReadLine, '|', R.ReadToEnd, '|', R.Peek);
  R.Free;
  W := TStringWriter.Create;
  T := W;
  T.Write('%s=%d', ['x', 5]);
  T.Write(';');
  T.Write(Int64(5000000000));
  T.Write(Cardinal(4000000000));
  WriteLn(W.ToString);
  W.Free;
end;

procedure Binary;
var
  M: TMemoryStream;
  W: TBinaryWriter;
  R: TBinaryReader;
  B: TBytes;
  S: string;
begin
  M := TMemoryStream.Create;
  W := TBinaryWriter.Create(M);
  W.Write(Byte(1));
  W.Write(SmallInt(-2));
  W.Write(Word($1234));
  W.Write(Integer($12345678));
  W.Write(Int64(-3));
  W.Write(UInt64(5));
  W.Write(Single(1.5));
  W.Write(Double(-0.25));
  W.Write(True);
  W.Write('Z');
  W.Write('été');
  SetLength(B, 3);
  B[0] := 7; B[1] := 8; B[2] := 9;
  W.Write(B, 1, 2);
  Hex(M);
  S := StringOfChar('q', 300);
  W.Write(S);
  W.Free;
  M.Position := 0;
  R := TBinaryReader.Create(M);
  WriteLn(R.ReadByte, ' ', R.ReadSmallInt, ' ', IntToHex(R.ReadWord, 4), ' ', IntToHex(R.ReadInteger, 8), ' ', R.ReadInt64, ' ',
    R.ReadUInt64, ' ', R.ReadSingle:0:2, ' ', R.ReadDouble:0:2, ' ', R.ReadBoolean);
  WriteLn(R.ReadChar, ' ', R.ReadString);
  B := R.ReadBytes(2);
  WriteLn(B[0], B[1], ' ', R.ReadString = S, ' ', R.PeekChar, ' ', Length(R.ReadBytes(5)));
  try
    R.ReadInteger;
  except
    on E: EReadError do WriteLn('at the end');
  end;
  R.Free;
  M.Free;
end;

begin
  DecimalSeparator := '.';
  Texts;
  Files;
  Strings;
  Binary;
end.
