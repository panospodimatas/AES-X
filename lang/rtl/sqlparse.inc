{ (SQLDB) formats, code pages, and reading what a statement is }

procedure FillFormatSettings;
begin
  with DefaultSQLFormatSettings do
  begin
    CurrencyFormat := 1;
    NegCurrFormat := 5;
    CurrencyDecimals := 2;
    CurrencyString := '$';
    DecimalSeparator := '.';
    ThousandSeparator := #0;
    DateSeparator := '-';
    TimeSeparator := ':';
    ListSeparator := ' ';
    ShortDateFormat := 'yyyy-mm-dd';
    LongDateFormat := '';
    ShortTimeFormat := 'hh:nn:ss';
    LongTimeFormat := 'hh:nn:ss.zzz';
    TimeAMString := '';
    TimePMString := '';
    TwoDigitYearCenturyWindow := 50;
  end;
end;

{ A time as a length of time: the hours may be more than 24 }
function TimeIntervalToString(Time: TDateTime): string;
var
  H, M, S, MS: Word;
begin
  DecodeTime(Time, H, M, S, MS);
  Result := Format('%.2d:%.2d:%.2d.%.3d', [H + Trunc(Time) * 24, M, S, MS]);
end;

{ A character set's code page: utf8, cp1253, win1253, windows-1253, iso-8859-7 ...; CP_ACP for others }
function CharSetToCodePage(const Name: string): TSystemCodePage;
const
  Prefixes: array[0..3] of string = ('windows-', 'win', 'cp', 'ibm');
var
  S: string;
  I, N: Integer;
begin
  Result := CP_ACP;
  S := LowerCase(Name);
  if (S = 'utf8') or (S = 'utf-8') or (S = 'utf8mb4') then
    Exit(CP_UTF8);
  if (S = 'latin1') or (S = 'iso8859_1') then
    Exit(1252);
  for I := 0 to High(Prefixes) do
    if (Copy(S, 1, Length(Prefixes[I])) = Prefixes[I]) and
      TryStrToInt(Copy(S, Length(Prefixes[I]) + 1, MaxInt), N) and (N > 0) and (N < 65536) then
      Exit(N);
  if (Copy(S, 1, 9) = 'iso-8859-') and TryStrToInt(Copy(S, 10, MaxInt), N) and (N in [1..16]) then
    Result := 28590 + N;
end;

{ --- the parts of a statement --- }

type
  TSQLWordKind = (swWord, swQuoted, swBrackets, swComma, swEnd);

  { Reads a statement word by word, over blanks and comments; what brackets hold is one word }
  TSQLWords = class
  private
    FStart, FNext: PChar;
    FSlash, FRepeat: Boolean;
    function Quote: Boolean;
  public
    Kind: TSQLWordKind;
    Text: string;
    { where it starts and where it ended, counted from 1 }
    First, After: Integer;
    { nothing between it and the word before }
    Joined: Boolean;
    constructor Create(const SQL: string; EscapeSlash, EscapeRepeat: Boolean);
    procedure Next;
    function IsOneOf(const Words: array of string): Boolean;
  end;

constructor TSQLWords.Create(const SQL: string; EscapeSlash, EscapeRepeat: Boolean);
begin
  inherited Create;
  FStart := PChar(SQL);
  FNext := FStart;
  FSlash := EscapeSlash;
  FRepeat := EscapeRepeat;
end;

{ Over a comment or a quoted text, when there is one }
function TSQLWords.Quote: Boolean;
begin
  Result := (FNext^ in ['''', '"', '`', '-', '/']) and SkipComments(FNext, FSlash, FRepeat);
end;

procedure TSQLWords.Next;
var
  P: PChar;
  Depth: Integer;
begin
  P := FNext;
  { blanks and comments }
  repeat
    while FNext^ in [#1..' '] do
      Inc(FNext);
  until not (FNext^ in ['-', '/']) or not Quote;
  Joined := (P = FNext) and (P <> FStart);
  P := FNext;
  case FNext^ of
    #0, ';': Kind := swEnd;
    ',':
      begin
        Kind := swComma;
        Inc(FNext);
      end;
    '(':
      begin
        Kind := swBrackets;
        Depth := 0;
        repeat
          if FNext^ = '(' then
            Inc(Depth)
          else if FNext^ = ')' then
            Dec(Depth);
          if not Quote then
            Inc(FNext);
        until (Depth = 0) or (FNext^ = #0);
      end;
  else
    if (FNext^ in ['"', '`', '''']) and Quote then
      Kind := swQuoted
    else
    begin
      Kind := swWord;
      repeat
        Inc(FNext);
      until (FNext^ in [#0..' ', ',', ';', '(', '"', '`', '''']) or
        ((FNext^ = '-') and (FNext[1] = '-')) or ((FNext^ = '/') and (FNext[1] = '*'));
    end;
  end;
  SetString(Text, P, FNext - P);
  First := P - FStart + 1;
  After := FNext - FStart + 1;
end;

function TSQLWords.IsOneOf(const Words: array of string): Boolean;
var
  I: Integer;
begin
  Result := False;
  if Kind = swWord then
    for I := 0 to High(Words) do
      if SameText(Text, Words[I]) then
        Exit(True);
end;

function TSQLConnection.GetStatementInfo(const ASQL: string): TSQLStatementInfo;
var
  W: TSQLWords;

  { WITH ... SELECT: the first of these outside brackets }
  procedure SkipWith;
  begin
    repeat
      W.Next;
    until (W.Kind = swEnd) or W.IsOneOf(['SELECT', 'INSERT', 'UPDATE', 'DELETE']);
    if W.Kind <> swEnd then
      Result.StatementType := StrToStatementType(W.Text);
  end;

  { The name after FROM: name, schema.name, "schema"."name" }
  procedure ReadTable;
  begin
    W.Next;
    if W.Kind in [swWord, swQuoted] then
    begin
      Result.Updateable := True;
      repeat
        Result.TableName := Result.TableName + W.Text;
        W.Next;
      until not W.Joined or not (W.Kind in [swWord, swQuoted]);
    end;
  end;

  { The rest up to what may follow the tables; more than one of them, or a function, can't be written to }
  procedure ReadTables;
  begin
    while (W.Kind <> swEnd) and not W.IsOneOf(['WHERE', 'GROUP', 'ORDER', 'LIMIT', 'ROWS']) do
    begin
      if (W.Kind in [swComma, swBrackets]) or W.IsOneOf(['JOIN', 'UNION', 'EXCEPT', 'INTERSECT']) then
      begin
        Result.TableName := '';
        Result.Updateable := False;
      end;
      W.Next;
    end;
  end;

  procedure ReadWhere;
  begin
    Result.WhereStartPos := W.After - 1;
    repeat
      W.Next;
      if W.IsOneOf(['UNION', 'EXCEPT', 'INTERSECT']) then
        Result.Updateable := False;
    until (W.Kind = swEnd) or W.IsOneOf(['GROUP', 'ORDER', 'LIMIT', 'ROWS', 'UNION', 'EXCEPT', 'INTERSECT']);
    Result.WhereStopPos := W.First;
  end;

begin
  Result.TableName := '';
  Result.Updateable := False;
  Result.WhereStartPos := 0;
  Result.WhereStopPos := 0;
  W := TSQLWords.Create(ASQL, sqEscapeSlash in ConnOptions, sqEscapeRepeat in ConnOptions);
  try
    W.Next;
    Result.StatementType := StrToStatementType(W.Text);
    if W.IsOneOf(['WITH']) then
      SkipWith;
    if W.IsOneOf(['SELECT']) then
    begin
      while (W.Kind <> swEnd) and not W.IsOneOf(['FROM']) do
        W.Next;
      if W.Kind <> swEnd then
      begin
        ReadTable;
        ReadTables;
        Result.WhereStartPos := W.First;
        if W.IsOneOf(['WHERE']) then
          ReadWhere;
      end;
    end;
  finally
    W.Free;
  end;
end;
