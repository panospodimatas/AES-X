{ Reads a PDF the program has made: checks where its objects are said to be, and shows it. }
function PdfNumber(const S: string; At: Integer): Integer;
begin
  while S[At] = ' ' do
    Inc(At);
  Result := 0;
  while S[At] in ['0'..'9'] do
  begin
    Result := 10 * Result + Ord(S[At]) - 48;
    Inc(At);
  end;
end;

function PosAfter(const What, S: string; From: Integer): Integer;
begin
  Result := Pos(What, S, From);
  if Result > 0 then
    Inc(Result, Length(What));
end;

{ the stream, inflated if it is compressed; its length must be what the object says }
function StreamText(const Dict, Data: string): string;
var
  Src, Dst: TStringStream;
  Z: TDecompressionStream;
begin
  if PdfNumber(Dict, PosAfter('/Length ', Dict, 1)) <> Length(Data) then
    WriteLn('wrong length ', Length(Data));
  Result := Data;
  if Pos('/FlateDecode', Dict) = 0 then
    Exit;
  Src := TStringStream.Create(Data);
  Dst := TStringStream.Create('');
  Z := TDecompressionStream.Create(Src);
  Dst.CopyFrom(Z, 0);
  Z.Free;
  Result := Dst.DataString;
  Dst.Free;
  Src.Free;
end;

{ its lines, other characters than ASCII's as #xx; or, not text, only its size }
procedure ShowStream(const Text: string);
var
  K: Integer;
  Shown: string;
begin
  Shown := '';
  for K := 1 to Length(Text) do
    case Text[K] of
      #13: ;
      #10, ' '..'~': Shown := Shown + Text[K];
      #127..#255: Shown := Shown + '#' + IntToHex(Ord(Text[K]), 2);
    else
      WriteLn('  ', Length(Text), ' bytes');
      Exit;
    end;
  WriteLn(Shown);
end;

{ Shows the objects that have one of Wanted in them ('': all) }
procedure ShowPdf(const S: string; const Wanted: array of string);
var
  Table, Count, I, K, At, Ends, Data: Integer;
  Obj, Text: string;
  Want: Boolean;
begin
  WriteLn(Copy(S, 1, 8), ' ', Pos('%%EOF', S) > Length(S) - 8);
  Table := PdfNumber(S, PosAfter('startxref'#13#10, S, 1)) + 1;
  Count := PdfNumber(S, Table + 8);
  WriteLn(Copy(S, Table, 4), ' ', Count);
  Table := Pos('0000000000 65535 f', S, Table);
  for I := 1 to Count - 1 do
  begin
    At := PdfNumber(S, Table + 20 * I) + 1;
    if Copy(S, At, Length(IntToStr(I)) + 8) <> IntToStr(I) + ' 0 obj'#13#10 then
      WriteLn('object ', I, ' is not there');
    Ends := Pos(#13#10'endobj', S, At);
    Data := PosAfter(#13#10'stream'#13#10, S, At);
    if (Data = 0) or (Data > Ends) then
      Data := 0
    else
      Ends := Pos(#13#10'endstream', S, Data);
    if Data = 0 then
      Obj := Copy(S, At, Ends - At)
    else
      Obj := Copy(S, At, Data - 10 - At);
    Want := False;
    for K := 0 to High(Wanted) do
      Want := Want or (Wanted[K] = '') or (Pos(Wanted[K], Obj) > 0);
    Text := '';
    if Data > 0 then
      Text := StreamText(Obj, Copy(S, Data, Ends - Data));
    if not Want then
      Continue;
    WriteLn(StringReplace(Obj, #13#10, ' ', [rfReplaceAll]));
    if Data > 0 then
      ShowStream(Text);
  end;
  I := Pos('trailer', S, Table);
  WriteLn(StringReplace(Copy(S, I, Pos('startxref', S, I) - I), #13#10, ' ', [rfReplaceAll]));
end;

function PdfText(D: TPDFDocument): string;
var
  T: TStringStream;
begin
  T := TStringStream.Create('');
  D.SaveToStream(T);
  Result := T.DataString;
  T.Free;
end;
