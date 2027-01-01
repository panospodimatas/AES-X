{ Classes' readers, writers and the resource stream (streamsx.inc) }

{ TTextReader }

function TTextReader.ReadBlock(var Buffer: TCharArray; Index, Count: Integer): Integer;
begin
  Result := Read(Buffer, Index, Count);
end;

{ a line from S at At (past it then: At is its next place) }
function LineOf(const S: string; var At: Integer): string;
var
  E: Integer;
begin
  E := At;
  while (E <= Length(S)) and (S[E] <> #13) and (S[E] <> #10) do
    Inc(E);
  Result := Copy(S, At, E - At);
  if E <= Length(S) then
  begin
    if (S[E] = #13) and (E < Length(S)) and (S[E + 1] = #10) then
      Inc(E);
    Inc(E);
  end;
  At := E;
end;

procedure CheckPart(Have, Index, Count: Integer);
begin
  if (Index < 0) or (Count < 0) or (Index + Count > Have) then
    raise EArgumentOutOfRangeException.Create('Argument out of range');
end;

function CharsOf(const Value: TCharArray; Index, Count: Integer): string;
begin
  CheckPart(Length(Value), Index, Count);
  SetLength(Result, Count);
  if Count > 0 then
    System.Move(Value[Index], Result[1], Count);
end;

{ TTextWriter }

procedure TTextWriter.Write(Value: Boolean);
begin
  Write(BoolToStr(Value, True));
end;

procedure TTextWriter.Write(Value: Char);
var
  S: string;
begin
  S := Value;
  Write(S);
end;

procedure TTextWriter.Write(const Value: TCharArray);
begin
  Write(CharsOf(Value, 0, Length(Value)));
end;

procedure TTextWriter.Write(Value: Double);
begin
  Write(FloatToStr(Value));
end;

procedure TTextWriter.Write(Value: Integer);
begin
  Write(IntToStr(Value));
end;

procedure TTextWriter.Write(Value: Int64);
begin
  Write(IntToStr(Value));
end;

procedure TTextWriter.Write(Value: Cardinal);
begin
  Write(IntToStr(Int64(Value)));
end;

procedure TTextWriter.Write(Value: UInt64);
begin
  Write(UIntToStr(Value));
end;

procedure TTextWriter.Write(Value: TObject);
begin
  if Value <> nil then
    Write(Value.ToString);
end;

procedure TTextWriter.Write(const AFormat: string; const Args: array of const);
begin
  Write(Format(AFormat, Args));
end;

procedure TTextWriter.Write(const Value: TCharArray; Index, Count: Integer);
begin
  Write(CharsOf(Value, Index, Count));
end;

procedure TTextWriter.WriteLine(Value: Boolean);
begin
  Write(Value);
  WriteLine;
end;

procedure TTextWriter.WriteLine(Value: Char);
begin
  Write(Value);
  WriteLine;
end;

procedure TTextWriter.WriteLine(const Value: TCharArray);
begin
  Write(Value);
  WriteLine;
end;

procedure TTextWriter.WriteLine(Value: Double);
begin
  Write(Value);
  WriteLine;
end;

procedure TTextWriter.WriteLine(Value: Integer);
begin
  Write(Value);
  WriteLine;
end;

procedure TTextWriter.WriteLine(Value: Int64);
begin
  Write(Value);
  WriteLine;
end;

procedure TTextWriter.WriteLine(Value: Cardinal);
begin
  Write(Value);
  WriteLine;
end;

procedure TTextWriter.WriteLine(Value: UInt64);
begin
  Write(Value);
  WriteLine;
end;

procedure TTextWriter.WriteLine(Value: TObject);
begin
  Write(Value);
  WriteLine;
end;

procedure TTextWriter.WriteLine(const Value: string);
begin
  Write(Value);
  WriteLine;
end;

procedure TTextWriter.WriteLine(const AFormat: string; const Args: array of const);
begin
  Write(Format(AFormat, Args));
  WriteLine;
end;

procedure TTextWriter.WriteLine(const Value: TCharArray; Index, Count: Integer);
begin
  Write(CharsOf(Value, Index, Count));
  WriteLine;
end;

{ TStringReader }

constructor TStringReader.Create(const S: string);
begin
  inherited Create;
  FText := S;
  FAt := 1;
end;

procedure TStringReader.Close;
begin
  FText := '';
  FAt := 1;
end;

function TStringReader.Peek: Integer;
begin
  Result := -1;
  if FAt <= Length(FText) then
    Result := Ord(FText[FAt]);
end;

function TStringReader.Read: Integer;
begin
  Result := Peek;
  if Result >= 0 then
    Inc(FAt);
end;

function TStringReader.Read(var Buffer: TCharArray; Index, Count: Integer): Integer;
begin
  CheckPart(Length(Buffer), Index, Count);
  Result := Length(FText) - FAt + 1;
  if Result > Count then
    Result := Count;
  if Result > 0 then
    System.Move(FText[FAt], Buffer[Index], Result);
  Inc(FAt, Result);
end;

function TStringReader.ReadLine: string;
begin
  Result := LineOf(FText, FAt);
end;

function TStringReader.ReadToEnd: string;
begin
  Result := Copy(FText, FAt, Length(FText));
  FAt := Length(FText) + 1;
end;

procedure TStringReader.Rewind;
begin
  FAt := 1;
end;

{ TStringWriter }

constructor TStringWriter.Create;
begin
  inherited Create;
  FBuilder := TStringBuilder.Create;
  FOwns := True;
end;

constructor TStringWriter.Create(Builder: TStringBuilder);
begin
  inherited Create;
  FBuilder := Builder;
end;

destructor TStringWriter.Destroy;
begin
  if FOwns then
    FBuilder.Free;
  inherited Destroy;
end;

procedure TStringWriter.Close;
begin
end;

procedure TStringWriter.Flush;
begin
end;

procedure TStringWriter.Write(const Value: string);
begin
  FBuilder.Append(Value);
end;

procedure TStringWriter.WriteLine;
begin
  FBuilder.Append(sLineBreak);
end;

function TStringWriter.ToString: string;
begin
  Result := FBuilder.ToString;
end;

{ TStreamReader }

procedure TStreamReader.Start(AStream: TStream; AEncoding: TEncoding; ADetect: Boolean; ASize: Integer);
begin
  FStream := AStream;
  FGiven := AEncoding;
  if FGiven = nil then
    FGiven := TEncoding.UTF8;
  FEncoding := FGiven;
  FDetect := ADetect;
  FBufferSize := ASize;
  if FBufferSize < 128 then
    FBufferSize := 128;
  FStart := AStream.Position;
  FAt := 1;
end;

constructor TStreamReader.Create(Stream: TStream);
begin
  inherited Create;
  Start(Stream, nil, True, 4096);
end;

constructor TStreamReader.Create(Stream: TStream; DetectBOM: Boolean);
begin
  inherited Create;
  Start(Stream, nil, DetectBOM, 4096);
end;

constructor TStreamReader.Create(Stream: TStream; Encoding: TEncoding; DetectBOM: Boolean = False; BufferSize: Integer = 4096);
begin
  inherited Create;
  Start(Stream, Encoding, DetectBOM, BufferSize);
end;

constructor TStreamReader.Create(const Filename: string);
begin
  Create(TFileStream.Create(Filename, fmOpenRead or fmShareDenyWrite));
  FOwns := True;
end;

constructor TStreamReader.Create(const Filename: string; DetectBOM: Boolean);
begin
  Create(TFileStream.Create(Filename, fmOpenRead or fmShareDenyWrite), DetectBOM);
  FOwns := True;
end;

constructor TStreamReader.Create(const Filename: string; Encoding: TEncoding; DetectBOM: Boolean = False; BufferSize: Integer = 4096);
begin
  Create(TFileStream.Create(Filename, fmOpenRead or fmShareDenyWrite), Encoding, DetectBOM, BufferSize);
  FOwns := True;
end;

destructor TStreamReader.Destroy;
begin
  Close;
  inherited Destroy;
end;

procedure TStreamReader.Close;
begin
  if FOwns then
    FStream.Free;
  FStream := nil;
  FText := '';
  FAt := 1;
  FRest := nil;
  FEnded := True;
end;

procedure TStreamReader.OwnStream;
begin
  FOwns := True;
end;

procedure TStreamReader.DiscardBufferedData;
begin
  FText := '';
  FAt := 1;
  FRest := nil;
  FEnded := FStream = nil;
end;

procedure TStreamReader.Rewind;
begin
  if FStream = nil then
    Exit;
  DiscardBufferedData;
  FStream.Position := FStart;
  FEncoding := FGiven;
  FStarted := False;
end;

{ how many of the N bytes at the end of B are a character's without its rest }
function Broken(const B: TBytes; N: Integer; Encoding: TEncoding): Integer;
var
  K, Need: Integer;
begin
  Result := 0;
  case Encoding.CodePage of
    1200, 1201:
      begin
        Result := N mod 2;
        K := N - Result - 2;
        if K >= 0 then
        begin
          if Encoding.CodePage = 1200 then
            Inc(K);
          { a high surrogate }
          if B[K] and $FC = $D8 then
            Inc(Result, 2);
        end;
      end;
    65001:
      for K := 1 to 3 do
      begin
        if K > N then
          Exit;
        if B[N - K] and $C0 = $80 then
          Continue;
        Need := 1;
        if B[N - K] >= $F0 then
          Need := 4
        else if B[N - K] >= $E0 then
          Need := 3
        else if B[N - K] >= $C0 then
          Need := 2;
        if Need > K then
          Result := K;
        Exit;
      end;
  end;
end;

{ more text; False there is none }
function TStreamReader.Fill: Boolean;
var
  B: TBytes;
  Old, N, Skip, Cut: Integer;
begin
  Result := False;
  while not FEnded do
  begin
    Old := Length(FRest);
    SetLength(B, Old + FBufferSize);
    if Old > 0 then
      System.Move(FRest[0], B[0], Old);
    FRest := nil;
    N := FStream.Read(B[Old], FBufferSize);
    { (a pipe gives what it has: a mark is three bytes) }
    while not FStarted and (N > 0) and (Old + N < 3) do
    begin
      Skip := FStream.Read(B[Old + N], 3 - Old - N);
      if Skip <= 0 then
        Break;
      Inc(N, Skip);
    end;
    if N <= 0 then
    begin
      N := 0;
      FEnded := True;
    end;
    Inc(N, Old);
    Skip := 0;
    if not FStarted then
    begin
      FStarted := True;
      SetLength(B, N);
      if FDetect then
      begin
        FEncoding := nil;
        Skip := TEncoding.GetBufferEncoding(B, FEncoding, FGiven);
      end
      else if (Length(FEncoding.GetPreamble) > 0) and (N >= Length(FEncoding.GetPreamble)) then
      begin
        { the given one's own mark is not text }
        Skip := Length(FEncoding.GetPreamble);
        for Cut := 0 to Skip - 1 do
          if B[Cut] <> FEncoding.GetPreamble[Cut] then
          begin
            Skip := 0;
            Break;
          end;
      end;
    end;
    Cut := 0;
    if not FEnded then
    begin
      Cut := Broken(B, N, FEncoding);
      if Cut > N - Skip then
        Cut := N - Skip;
      if Cut > 0 then
      begin
        SetLength(FRest, Cut);
        System.Move(B[N - Cut], FRest[0], Cut);
      end;
    end;
    if N - Skip - Cut > 0 then
    begin
      FText := Copy(FText, FAt, Length(FText)) + FEncoding.GetString(B, Skip, N - Skip - Cut);
      FAt := 1;
      Exit(True);
    end;
  end;
end;

function TStreamReader.GetEndOfStream: Boolean;
begin
  Result := (FAt > Length(FText)) and not Fill;
end;

function TStreamReader.Peek: Integer;
begin
  if GetEndOfStream then
    Result := -1
  else
    Result := Ord(FText[FAt]);
end;

function TStreamReader.Read: Integer;
begin
  Result := Peek;
  if Result >= 0 then
    Inc(FAt);
end;

function TStreamReader.Read(var Buffer: TCharArray; Index, Count: Integer): Integer;
var
  N: Integer;
begin
  CheckPart(Length(Buffer), Index, Count);
  Result := 0;
  while (Result < Count) and not GetEndOfStream do
  begin
    N := Length(FText) - FAt + 1;
    if N > Count - Result then
      N := Count - Result;
    System.Move(FText[FAt], Buffer[Index + Result], N);
    Inc(FAt, N);
    Inc(Result, N);
  end;
end;

function TStreamReader.ReadLine: string;
var
  E, Seen: Integer;
begin
  Seen := 0;
  repeat
    E := FAt + Seen;
    while (E <= Length(FText)) and (FText[E] <> #13) and (FText[E] <> #10) do
      Inc(E);
    { its end, and the character after a CR, are there }
    if (E < Length(FText)) or ((E = Length(FText)) and (FText[E] = #10)) then
      Break;
    Seen := E - FAt;
  until not Fill;
  Result := LineOf(FText, FAt);
end;

function TStreamReader.ReadToEnd: string;
begin
  while Fill do
    ;
  Result := Copy(FText, FAt, Length(FText));
  FText := '';
  FAt := 1;
end;

{ TStreamWriter }

procedure TStreamWriter.Start(AStream: TStream; AEncoding: TEncoding; ASize: Integer);
var
  B: TBytes;
begin
  FStream := AStream;
  FEncoding := AEncoding;
  if FEncoding = nil then
    FEncoding := TEncoding.UTF8;
  FNewLine := sLineBreak;
  FBufferSize := ASize;
  if FBufferSize < 128 then
    FBufferSize := 128;
  if (AEncoding <> nil) and (AStream.Position = 0) then
  begin
    B := AEncoding.GetPreamble;
    if Length(B) > 0 then
      AStream.WriteBuffer(B[0], Length(B));
  end;
end;

constructor TStreamWriter.Create(Stream: TStream);
begin
  inherited Create;
  Start(Stream, nil, 4096);
end;

constructor TStreamWriter.Create(Stream: TStream; Encoding: TEncoding; BufferSize: Integer = 4096);
begin
  inherited Create;
  Start(Stream, Encoding, BufferSize);
end;

{ a file to write to: at its end, or a new one }
function WriteTo(const Filename: string; Append: Boolean): TFileStream;
begin
  if Append and FileExists(Filename) then
  begin
    Result := TFileStream.Create(Filename, fmOpenWrite);
    Result.Seek(0, soEnd);
  end
  else
    Result := TFileStream.Create(Filename, fmCreate);
end;

constructor TStreamWriter.Create(const Filename: string; Append: Boolean = False);
begin
  Create(WriteTo(Filename, Append));
  FOwns := True;
end;

constructor TStreamWriter.Create(const Filename: string; Append: Boolean; Encoding: TEncoding; BufferSize: Integer = 4096);
begin
  Create(WriteTo(Filename, Append), Encoding, BufferSize);
  FOwns := True;
end;

destructor TStreamWriter.Destroy;
begin
  Close;
  inherited Destroy;
end;

procedure TStreamWriter.Close;
begin
  if FStream = nil then
    Exit;
  Flush;
  if FOwns then
    FStream.Free;
  FStream := nil;
end;

procedure TStreamWriter.OwnStream;
begin
  FOwns := True;
end;

procedure TStreamWriter.Flush;
var
  B: TBytes;
  S: string;
begin
  if (FLen = 0) or (FStream = nil) then
    Exit;
  S := Copy(FText, 1, FLen);
  FLen := 0;
  B := FEncoding.GetBytes(S);
  if Length(B) > 0 then
    FStream.WriteBuffer(B[0], Length(B));
end;

procedure TStreamWriter.Put(const S: string);
begin
  if S = '' then
    Exit;
  if FLen + Length(S) > Length(FText) then
    SetLength(FText, (FLen + Length(S)) * 2);
  System.Move(S[1], FText[FLen + 1], Length(S));
  Inc(FLen, Length(S));
end;

procedure TStreamWriter.Write(const Value: string);
begin
  Put(Value);
  { (not within a character: a Write(Char) of its first byte) }
  if (not FKeep or (FLen >= FBufferSize)) and ((FLen = 0) or (FText[FLen] < #$80) or (Length(Value) > 1)) then
    Flush;
end;

procedure TStreamWriter.WriteLine;
begin
  Write(FNewLine);
end;

function TStreamWriter.GetAutoFlush: Boolean;
begin
  Result := not FKeep;
end;

procedure TStreamWriter.SetAutoFlush(Value: Boolean);
begin
  FKeep := not Value;
  if Value then
    Flush;
end;

{ TBinaryReader }

constructor TBinaryReader.Create(Stream: TStream; AEncoding: TEncoding = nil; AOwnsStream: Boolean = False);
begin
  inherited Create;
  FStream := Stream;
  FEncoding := AEncoding;
  if FEncoding = nil then
    FEncoding := TEncoding.UTF8;
  FOwns := AOwnsStream;
end;

constructor TBinaryReader.Create(const Filename: string; Encoding: TEncoding = nil);
begin
  Create(TFileStream.Create(Filename, fmOpenRead or fmShareDenyWrite), Encoding, True);
end;

destructor TBinaryReader.Destroy;
begin
  Close;
  inherited Destroy;
end;

procedure TBinaryReader.Close;
begin
  if FOwns then
    FStream.Free;
  FStream := nil;
end;

{ one character's bytes, as text }
function TBinaryReader.Take(out Ch: string): Boolean;
var
  B: TBytes;
  N, Need: Integer;
begin
  Ch := '';
  SetLength(B, 4);
  Need := 1;
  if (FEncoding.CodePage = 1200) or (FEncoding.CodePage = 1201) then
    Need := 2;
  N := FStream.Read(B[0], Need);
  if N < Need then
    Exit(False);
  if Need = 2 then
  begin
    if B[Ord(FEncoding.CodePage = 1200)] and $FC = $D8 then
      Inc(N, FStream.Read(B[2], 2));
  end
  else if FEncoding.CodePage = 65001 then
    { gxPascal's Char is a byte of it }
  begin
    SetLength(Ch, 1);
    Ch[1] := Char(B[0]);
    Exit(True);
  end;
  Ch := FEncoding.GetString(B, 0, N);
  Result := True;
end;

function TBinaryReader.PeekChar: Integer;
var
  At: Int64;
begin
  At := FStream.Position;
  Result := Read;
  FStream.Position := At;
end;

function TBinaryReader.Read: Integer;
var
  Ch: string;
begin
  Result := -1;
  if Take(Ch) and (Ch <> '') then
    Result := Ord(Ch[1]);
end;

function TBinaryReader.Read(var Buffer: TCharArray; Index, Count: Integer): Integer;
var
  Ch: string;
begin
  CheckPart(Length(Buffer), Index, Count);
  Result := 0;
  while (Result < Count) and Take(Ch) do
    if (Ch <> '') and (Result + Length(Ch) <= Count) then
    begin
      System.Move(Ch[1], Buffer[Index + Result], Length(Ch));
      Inc(Result, Length(Ch));
    end;
end;

function TBinaryReader.Read(const Buffer: TBytes; Index, Count: Integer): Integer;
begin
  CheckPart(Length(Buffer), Index, Count);
  Result := 0;
  if Count > 0 then
    Result := FStream.Read(PByte(@Buffer[Index])^, Count);
end;

function TBinaryReader.ReadBoolean: Boolean;
begin
  Result := ReadByte <> 0;
end;

function TBinaryReader.ReadByte: Byte;
begin
  FStream.ReadBuffer(Result, 1);
end;

function TBinaryReader.ReadBytes(Count: Integer): TBytes;
var
  N, Got: Integer;
begin
  SetLength(Result, Count);
  Got := 0;
  while Got < Count do
  begin
    N := FStream.Read(Result[Got], Count - Got);
    if N <= 0 then
      Break;
    Inc(Got, N);
  end;
  SetLength(Result, Got);
end;

function TBinaryReader.ReadChar: Char;
var
  C: Integer;
begin
  C := Read;
  if C < 0 then
    raise EReadError.Create('Stream read error');
  Result := Char(C);
end;

function TBinaryReader.ReadChars(Count: Integer): TCharArray;
var
  N: Integer;
begin
  SetLength(Result, Count);
  N := Read(Result, 0, Count);
  SetLength(Result, N);
end;

function TBinaryReader.ReadDouble: Double;
var
  Q: UInt64;
begin
  Q := ReadUInt64;
  System.Move(Q, Result, 8);
end;

function TBinaryReader.ReadSingle: Single;
var
  C: Cardinal;
begin
  C := ReadCardinal;
  System.Move(C, Result, 4);
end;

function TBinaryReader.ReadSByte: ShortInt;
begin
  Result := ReadShortInt;
end;

function TBinaryReader.ReadShortInt: ShortInt;
begin
  Result := ShortInt(ReadByte);
end;

function TBinaryReader.ReadSmallInt: SmallInt;
begin
  Result := SmallInt(ReadWord);
end;

function TBinaryReader.ReadInt16: SmallInt;
begin
  Result := ReadSmallInt;
end;

function TBinaryReader.ReadInteger: Integer;
begin
  Result := Integer(ReadCardinal);
end;

function TBinaryReader.ReadInt32: Integer;
begin
  Result := ReadInteger;
end;

function TBinaryReader.ReadInt64: Int64;
begin
  Result := Int64(ReadUInt64);
end;

function TBinaryReader.ReadWord: Word;
begin
  FStream.ReadBuffer(Result, 2);
  Result := LEtoN(Result);
end;

function TBinaryReader.ReadUInt16: Word;
begin
  Result := ReadWord;
end;

function TBinaryReader.ReadCardinal: Cardinal;
begin
  FStream.ReadBuffer(Result, 4);
  Result := LEtoN(Result);
end;

function TBinaryReader.ReadUInt32: Cardinal;
begin
  Result := ReadCardinal;
end;

function TBinaryReader.ReadUInt64: UInt64;
begin
  FStream.ReadBuffer(Result, 8);
  Result := LEtoN(Result);
end;

function TBinaryReader.GetLength7: Integer;
var
  B: Byte;
  Shift: Integer;
begin
  Result := 0;
  Shift := 0;
  repeat
    if Shift >= 35 then
      raise EReadError.Create('Stream read error');
    B := ReadByte;
    Result := Result or (Integer(B and $7F) shl Shift);
    Inc(Shift, 7);
  until B and $80 = 0;
end;

function TBinaryReader.ReadString: string;
var
  N: Integer;
  B: TBytes;
begin
  Result := '';
  N := GetLength7;
  if N <= 0 then
    Exit;
  B := ReadBytes(N);
  if Length(B) < N then
    raise EReadError.Create('Stream read error');
  Result := FEncoding.GetString(B);
end;

{ TBinaryWriter }

constructor TBinaryWriter.Create(Stream: TStream);
begin
  Create(Stream, nil, False);
end;

constructor TBinaryWriter.Create(Stream: TStream; Encoding: TEncoding);
begin
  Create(Stream, Encoding, False);
end;

constructor TBinaryWriter.Create(Stream: TStream; Encoding: TEncoding; AOwnsStream: Boolean);
begin
  inherited Create;
  FStream := Stream;
  FEncoding := Encoding;
  if FEncoding = nil then
    FEncoding := TEncoding.UTF8;
  FOwns := AOwnsStream;
end;

constructor TBinaryWriter.Create(const Filename: string; Append: Boolean = False);
begin
  Create(WriteTo(Filename, Append), nil, True);
end;

constructor TBinaryWriter.Create(const Filename: string; Append: Boolean; Encoding: TEncoding);
begin
  Create(WriteTo(Filename, Append), Encoding, True);
end;

destructor TBinaryWriter.Destroy;
begin
  Close;
  inherited Destroy;
end;

procedure TBinaryWriter.Close;
begin
  if FOwns then
    FStream.Free;
  FStream := nil;
end;

function TBinaryWriter.Seek(const Offset: Int64; Origin: TSeekOrigin): Int64;
begin
  Result := FStream.Seek(Offset, Origin);
end;

procedure TBinaryWriter.Write(Value: Byte);
begin
  FStream.WriteBuffer(Value, 1);
end;

procedure TBinaryWriter.Write(Value: Boolean);
begin
  Write(Byte(Ord(Value)));
end;

procedure TBinaryWriter.Write(Value: Char);
var
  S: string;
  B: TBytes;
begin
  if FEncoding.CodePage = 65001 then
  begin
    Write(Byte(Ord(Value)));
    Exit;
  end;
  S := Value;
  B := FEncoding.GetBytes(S);
  Write(B);
end;

procedure TBinaryWriter.Write(const Value: TCharArray);
begin
  Write(Value, 0, Length(Value));
end;

procedure TBinaryWriter.Write(const Value: TCharArray; Index, Count: Integer);
var
  B: TBytes;
begin
  B := FEncoding.GetBytes(CharsOf(Value, Index, Count));
  Write(B);
end;

procedure TBinaryWriter.Write(const Value: TBytes);
begin
  if Length(Value) > 0 then
    FStream.WriteBuffer(Value[0], Length(Value));
end;

procedure TBinaryWriter.Write(const Value: TBytes; Index, Count: Integer);
begin
  CheckPart(Length(Value), Index, Count);
  if Count > 0 then
    FStream.WriteBuffer(Value[Index], Count);
end;

procedure TBinaryWriter.Write(Value: Double);
var
  Q: UInt64;
begin
  System.Move(Value, Q, 8);
  Write(Q);
end;

procedure TBinaryWriter.Write(Value: Single);
var
  C: Cardinal;
begin
  System.Move(Value, C, 4);
  Write(C);
end;

procedure TBinaryWriter.Write(Value: ShortInt);
begin
  Write(Byte(Value));
end;

procedure TBinaryWriter.Write(Value: SmallInt);
begin
  Write(Word(Value));
end;

procedure TBinaryWriter.Write(Value: Word);
begin
  Value := NtoLE(Value);
  FStream.WriteBuffer(Value, 2);
end;

procedure TBinaryWriter.Write(Value: Integer);
begin
  Write(Cardinal(Value));
end;

procedure TBinaryWriter.Write(Value: Cardinal);
begin
  Value := NtoLE(Value);
  FStream.WriteBuffer(Value, 4);
end;

procedure TBinaryWriter.Write(Value: Int64);
begin
  Write(UInt64(Value));
end;

procedure TBinaryWriter.Write(Value: UInt64);
begin
  Value := NtoLE(Value);
  FStream.WriteBuffer(Value, 8);
end;

procedure TBinaryWriter.Write(const Value: string);
var
  B: TBytes;
  N: Cardinal;
begin
  B := FEncoding.GetBytes(Value);
  N := Length(B);
  while N >= $80 do
  begin
    Write(Byte(N and $7F or $80));
    N := N shr 7;
  end;
  Write(Byte(N));
  Write(B);
end;

{ TResourceStream }

procedure TResourceStream.Find(Instance: THandle; Name, ResType: PChar);
var
  H: THandle;
  S: string;
begin
  H := FindResource(Instance, Name, ResType);
  if H = 0 then
  begin
    if PtrUInt(Name) < 65536 then
      S := '#' + IntToStr(PtrUInt(Name))
    else
      S := Name;
    raise EResNotFound.CreateFmt('Resource %s not found', [S]);
  end;
  SetPointer(LockResource(LoadResource(Instance, H)), SizeofResource(Instance, H));
end;

constructor TResourceStream.Create(Instance: THandle; const ResName: string; ResType: PChar);
begin
  inherited Create;
  Find(Instance, PChar(ResName), ResType);
end;

constructor TResourceStream.CreateFromID(Instance: THandle; ResID: Integer; ResType: PChar);
begin
  inherited Create;
  Find(Instance, PChar(PtrUInt(ResID and $FFFF)), ResType);
end;

function TResourceStream.Write(const Buffer; Count: Longint): Longint;
begin
  raise EStreamError.Create('A resource is not to be written to');
  Result := 0;
end;
