unit jsonscanner;

{ gxPascal's RTL: Free Pascal's jsonscanner unit -- JSON text as tokens. TJSONScanner.FetchToken returns the
  next one (CurToken, CurTokenString; CurRow and CurColumn say where); the options allow single quotes,
  identifiers, comments and trailing commas unless joStrict. Errors raise EScannerError with Free Pascal's
  texts and positions. \u escapes become UTF-8 (whatever joUTF8 says: strings are UTF-8 here).
  Written from Free Pascal's documentation and the behaviour of its fcl-json. }

{$MODE OBJFPC}{$H+}

interface

uses
  SysUtils, Classes;

resourcestring
  SErrInvalidCharacter = 'Invalid character at line %d, pos %d: ''%s''';
  SUnterminatedComment = 'Unterminated comment at line %d, pos %d: ''%s''';
  SErrOpenString = 'string exceeds end of line %d';

type
  TJSONToken = (tkEOF, tkWhitespace, tkString, tkNumber, tkTrue, tkFalse, tkNull, tkComma, tkColon,
    tkCurlyBraceOpen, tkCurlyBraceClose, tkSquaredBraceOpen, tkSquaredBraceClose, tkIdentifier, tkComment,
    tkUnknown);

  EScannerError = class(EParserError);

  TJSONOption = (joUTF8, joStrict, joComments, joIgnoreTrailingComma, joIgnoreDuplicates, joBOMCheck);
  TJSONOptions = set of TJSONOption;

const
  DefaultOptions = [joUTF8];

type
  TJSONScanner = class
  private
    { the text and a #0 after it; positions are indexes in it, 0 none }
    FSource: RawByteString;
    FCurPos: Integer;
    FCurRow: Integer;
    FCurToken: TJSONToken;
    FCurTokenString: string;
    FCurLine: Integer;
    FTokenStr: Integer;
    FEOL: Integer;
    FOptions: TJSONOptions;
    function GetCurColumn: Integer;
    function GetCurLine: string;
    function GetStrict: Boolean;
    procedure SetStrict(AValue: Boolean);
    function GetUseUTF8: Boolean;
    procedure SetUseUTF8(AValue: Boolean);
    function Ch(P: Integer): Char;
    function FetchLine: Boolean;
  protected
    procedure Error(const Msg: string); overload;
    procedure Error(const Msg: string; const Args: array of const); overload;
  public
    constructor Create(Source: TStream; AUseUTF8: Boolean = True); overload;
    constructor Create(Source: TStream; AOptions: TJSONOptions); overload;
    constructor Create(const aSource: RawByteString; AUseUTF8: Boolean = True); overload;
    constructor Create(const aSource: RawByteString; AOptions: TJSONOptions); overload;
    function FetchToken: TJSONToken;
    property CurLine: string read GetCurLine;
    property CurRow: Integer read FCurRow;
    property CurColumn: Integer read GetCurColumn;
    property CurToken: TJSONToken read FCurToken;
    property CurTokenString: string read FCurTokenString;
    property Strict: Boolean read GetStrict write SetStrict;
    property UseUTF8: Boolean read GetUseUTF8 write SetUseUTF8;
    property Options: TJSONOptions read FOptions write FOptions;
  end;

const
  TokenInfos: array[TJSONToken] of string = ('EOF', 'Whitespace', 'String', 'Number', 'True', 'False', 'Null',
    ',', ':', '{', '}', '[', ']', 'identifier', 'comment', '');

implementation

constructor TJSONScanner.Create(Source: TStream; AUseUTF8: Boolean = True);
var
  O: TJSONOptions;
begin
  O := DefaultOptions;
  if AUseUTF8 then
    Include(O, joUTF8)
  else
    Exclude(O, joUTF8);
  Create(Source, O);
end;

constructor TJSONScanner.Create(Source: TStream; AOptions: TJSONOptions);
var
  S: RawByteString;
  Start: Int64;
  Head: array[0..2] of Byte;
begin
  if joBOMCheck in AOptions then
  begin
    { a UTF-8 byte order mark is skipped }
    Start := Source.Position;
    if not ((Source.Read(Head, 3) = 3) and (Head[0] = $EF) and (Head[1] = $BB) and (Head[2] = $BF)) then
      Source.Position := Start;
  end;
  S := '';
  SetLength(S, Source.Size - Source.Position);
  if Length(S) > 0 then
    Source.ReadBuffer(PChar(S)^, Length(S));
  Create(S, AOptions);
end;

constructor TJSONScanner.Create(const aSource: RawByteString; AUseUTF8: Boolean = True);
var
  O: TJSONOptions;
begin
  O := DefaultOptions;
  if AUseUTF8 then
    Include(O, joUTF8)
  else
    Exclude(O, joUTF8);
  Create(aSource, O);
end;

constructor TJSONScanner.Create(const aSource: RawByteString; AOptions: TJSONOptions);
begin
  FSource := aSource + #0;
  FCurPos := 1;
  FCurRow := 1;
  FOptions := AOptions;
end;

function TJSONScanner.Ch(P: Integer): Char;
begin
  if (P >= 1) and (P <= Length(FSource)) then
    Result := FSource[P]
  else
    Result := #0;
end;

function TJSONScanner.GetCurColumn: Integer;
begin
  Result := FTokenStr - FCurLine;
end;

function TJSONScanner.GetCurLine: string;
begin
  Result := '';
  if FCurLine <> 0 then
    Result := Copy(FSource, FCurLine, FEOL - FCurLine);
end;

function TJSONScanner.GetStrict: Boolean;
begin
  Result := joStrict in FOptions;
end;

procedure TJSONScanner.SetStrict(AValue: Boolean);
begin
  if AValue then
    Include(FOptions, joStrict)
  else
    Exclude(FOptions, joStrict);
end;

function TJSONScanner.GetUseUTF8: Boolean;
begin
  Result := joUTF8 in FOptions;
end;

procedure TJSONScanner.SetUseUTF8(AValue: Boolean);
begin
  if AValue then
    Include(FOptions, joUTF8)
  else
    Exclude(FOptions, joUTF8);
end;

procedure TJSONScanner.Error(const Msg: string);
begin
  raise EScannerError.Create(Msg);
end;

procedure TJSONScanner.Error(const Msg: string; const Args: array of const);
begin
  raise EScannerError.CreateFmt(Msg, Args);
end;

{ the next line: FCurLine and FTokenStr its start, FEOL its end; FCurPos and FCurRow past its line break }
function TJSONScanner.FetchLine: Boolean;
begin
  Result := (FCurPos <> 0) and (Ch(FCurPos) <> #0);
  if Result then
  begin
    FCurLine := FCurPos;
    FTokenStr := FCurPos;
    while not (Ch(FCurPos) in [#0, #10, #13]) do
      Inc(FCurPos);
    FEOL := FCurPos;
    if Ch(FCurPos) <> #0 then
    begin
      if (Ch(FCurPos) = #13) and (Ch(FCurPos + 1) = #10) then
        Inc(FCurPos);
      Inc(FCurPos);
      Inc(FCurRow);
    end;
  end
  else
  begin
    FCurLine := 0;
    FTokenStr := 0;
  end;
end;

{ UTF-16 units as UTF-8: a high and a low surrogate one character; a surrogate alone nothing }
function UnitsToUTF8(U1, U2: Integer): string;

  function One(C: LongWord): string;
  begin
    if C < $80 then
      Result := Chr(C)
    else if C < $800 then
      Result := Chr($C0 or (C shr 6)) + Chr($80 or (C and $3F))
    else if C < $10000 then
      Result := Chr($E0 or (C shr 12)) + Chr($80 or ((C shr 6) and $3F)) + Chr($80 or (C and $3F))
    else
      Result := Chr($F0 or (C shr 18)) + Chr($80 or ((C shr 12) and $3F)) + Chr($80 or ((C shr 6) and $3F)) +
        Chr($80 or (C and $3F));
  end;

begin
  Result := '';
  if (U1 >= $D800) and (U1 <= $DBFF) and (U2 >= $DC00) and (U2 <= $DFFF) then
    Exit(One($10000 + ((LongWord(U1) - $D800) shl 10) + (LongWord(U2) - $DC00)));
  if (U1 >= 0) and not ((U1 >= $D800) and (U1 <= $DFFF)) then
    Result := One(U1);
  if (U2 >= 0) and not ((U2 >= $D800) and (U2 <= $DFFF)) then
    Result := Result + One(U2);
end;

function TJSONScanner.FetchToken: TJSONToken;
var
  TokenStart, SectionLength, OldLength, I, U1, U2, TRow, TCol, Digit: Integer;
  C: Char;
  S, Line: string;
  It: TJSONToken;
  IsStar, EOC: Boolean;

  { a \u waiting for a second one goes in as it is }
  procedure FlushPending;
  begin
    if U1 <> 0 then
    begin
      FCurTokenString := FCurTokenString + UnitsToUTF8(U1, -1);
      OldLength := Length(FCurTokenString);
      U1 := 0;
    end;
  end;

  procedure Bad;
  begin
    Error(SErrInvalidCharacter, [CurRow, CurColumn, Ch(FTokenStr)]);
  end;

begin
  if (FTokenStr = 0) or (FTokenStr = FEOL) then
    if not FetchLine then
    begin
      Result := tkEOF;
      FCurToken := Result;
      Exit;
    end;
  FCurTokenString := '';
  case Ch(FTokenStr) of
    #0:
      begin
        FetchLine;
        Result := tkWhitespace;
      end;
    #9, ' ', #10, #13:
      begin
        Result := tkWhitespace;
        repeat
          if FTokenStr = FEOL then
          begin
            if not FetchLine then
            begin
              FCurToken := Result;
              Exit;
            end;
          end
          else
            Inc(FTokenStr);
        until not (Ch(FTokenStr) in [#9, ' ']);
      end;
    '"', '''':
      begin
        C := Ch(FTokenStr);
        if (C = '''') and (joStrict in FOptions) then
          Bad;
        Inc(FTokenStr);
        TokenStart := FTokenStr;
        OldLength := 0;
        FCurTokenString := '';
        U1 := 0;
        while (Ch(FTokenStr) <> #0) and (Ch(FTokenStr) <> C) do
        begin
          if Ch(FTokenStr) = '\' then
          begin
            SectionLength := FTokenStr - TokenStart;
            Inc(FTokenStr);
            case Ch(FTokenStr) of
              '"': S := '"';
              '''': S := '''';
              't': S := #9;
              'b': S := #8;
              'n': S := #10;
              'r': S := #13;
              'f': S := #12;
              '\': S := '\';
              '/': S := '/';
              'u':
                begin
                  U2 := 0;
                  for I := 1 to 4 do
                  begin
                    Inc(FTokenStr);
                    case Ch(FTokenStr) of
                      '0'..'9': Digit := Ord(Ch(FTokenStr)) - Ord('0');
                      'A'..'F': Digit := Ord(Ch(FTokenStr)) - Ord('A') + 10;
                      'a'..'f': Digit := Ord(Ch(FTokenStr)) - Ord('a') + 10;
                    else
                      Bad;
                    end;
                    U2 := U2 * 16 + Digit;
                  end;
                  if U1 <> 0 then
                  begin
                    S := UnitsToUTF8(U1, U2);
                    U1 := 0;
                  end
                  else
                  begin
                    S := '';
                    U1 := U2;
                  end;
                end;
              #0: Error(SErrOpenString, [FCurRow]);
            else
              Bad;
            end;
            I := Length(S);
            if SectionLength + I > 0 then
            begin
              { a one-character escape after a waiting \u: the \u first }
              if (I = 1) and (U1 <> 0) then
                FlushPending;
              FCurTokenString := Copy(FCurTokenString, 1, OldLength) + Copy(FSource, TokenStart, SectionLength) + S;
              Inc(OldLength, SectionLength + I);
            end;
            TokenStart := FTokenStr + 1;
          end
          else if U1 <> 0 then
            FlushPending;
          if Ch(FTokenStr) < #$20 then
          begin
            if Ch(FTokenStr) = #0 then
              Error(SErrOpenString, [FCurRow])
            else if joStrict in FOptions then
              Bad;
          end;
          Inc(FTokenStr);
        end;
        if Ch(FTokenStr) = #0 then
          Error(SErrOpenString, [FCurRow]);
        if U1 <> 0 then
          FlushPending;
        SectionLength := FTokenStr - TokenStart;
        FCurTokenString := Copy(FCurTokenString, 1, OldLength) + Copy(FSource, TokenStart, SectionLength);
        Inc(FTokenStr);
        Result := tkString;
      end;
    ',':
      begin
        Inc(FTokenStr);
        Result := tkComma;
      end;
    '0'..'9', '.', '-':
      begin
        TokenStart := FTokenStr;
        if Ch(FTokenStr) = '-' then
          Inc(FTokenStr);
        case Ch(FTokenStr) of
          '1'..'9': Inc(FTokenStr);
          '0':
            begin
              Inc(FTokenStr);
              if (joStrict in FOptions) and (Ch(FTokenStr) in ['0'..'9']) then
                Bad;
            end;
          '.':
            if joStrict in FOptions then
              Bad;
        else
          Bad;
        end;
        while True do
        begin
          case Ch(FTokenStr) of
            '0'..'9': Inc(FTokenStr);
            '.':
              begin
                case Ch(FTokenStr + 1) of
                  '0'..'9': Inc(FTokenStr, 2);
                  'e', 'E':
                    begin
                      if joStrict in FOptions then
                        Bad;
                      Inc(FTokenStr);
                    end;
                else
                  Bad;
                end;
                while Ch(FTokenStr) in ['0'..'9'] do
                  Inc(FTokenStr);
                Break;
              end;
          else
            Break;
          end;
        end;
        if Ch(FTokenStr) in ['e', 'E'] then
        begin
          Inc(FTokenStr);
          if Ch(FTokenStr) in ['-', '+'] then
            Inc(FTokenStr);
          if not (Ch(FTokenStr) in ['0'..'9']) then
            Bad;
          repeat
            Inc(FTokenStr);
          until not (Ch(FTokenStr) in ['0'..'9']);
        end;
        if not (Ch(FTokenStr) in [#13, #10, #0, '}', ']', ',', #9, ' ']) then
          Bad;
        FCurTokenString := Copy(FSource, TokenStart, FTokenStr - TokenStart);
        if FCurTokenString[1] = '.' then
          FCurTokenString := '0' + FCurTokenString;
        Result := tkNumber;
      end;
    ':':
      begin
        Inc(FTokenStr);
        Result := tkColon;
      end;
    '{':
      begin
        Inc(FTokenStr);
        Result := tkCurlyBraceOpen;
      end;
    '}':
      begin
        Inc(FTokenStr);
        Result := tkCurlyBraceClose;
      end;
    '[':
      begin
        Inc(FTokenStr);
        Result := tkSquaredBraceOpen;
      end;
    ']':
      begin
        Inc(FTokenStr);
        Result := tkSquaredBraceClose;
      end;
    '/':
      begin
        if not (joComments in FOptions) then
          Bad;
        Inc(FTokenStr);
        case Ch(FTokenStr) of
          '/':
            begin
              Inc(FTokenStr);
              FCurTokenString := Copy(FSource, FTokenStr, FEOL - FTokenStr);
              FetchLine;
            end;
          '*':
            begin
              Inc(FTokenStr);
              TokenStart := FTokenStr;
              repeat
                while FTokenStr = FEOL do
                begin
                  Line := Copy(FSource, TokenStart, FTokenStr - TokenStart);
                  FCurTokenString := FCurTokenString + Line + sLineBreak;
                  if not FetchLine then
                    Error(SUnterminatedComment, [CurRow, CurColumn, Ch(FTokenStr)]);
                  TokenStart := FTokenStr;
                end;
                IsStar := Ch(FTokenStr) = '*';
                Inc(FTokenStr);
                EOC := IsStar and (Ch(FTokenStr) = '/');
              until EOC;
              Line := Copy(FSource, TokenStart, FTokenStr - TokenStart - 1);
              FCurTokenString := FCurTokenString + Line;
              Inc(FTokenStr);
            end;
        else
          Bad;
        end;
        Result := tkComment;
      end;
    'a'..'z', 'A'..'Z', '_':
      begin
        TRow := CurRow;
        TCol := CurColumn;
        TokenStart := FTokenStr;
        Result := tkIdentifier;
        case Ch(TokenStart) of
          't':
            if (Ch(TokenStart + 1) = 'r') and (Ch(TokenStart + 2) = 'u') and (Ch(TokenStart + 3) = 'e') then
              Result := tkTrue;
          'f':
            if (Ch(TokenStart + 1) = 'a') and (Ch(TokenStart + 2) = 'l') and (Ch(TokenStart + 3) = 's') and
              (Ch(TokenStart + 4) = 'e') then
              Result := tkFalse;
          'n':
            if (Ch(TokenStart + 1) = 'u') and (Ch(TokenStart + 2) = 'l') and (Ch(TokenStart + 3) = 'l') then
              Result := tkNull;
        end;
        if Result <> tkIdentifier then
          Inc(FTokenStr, Length(TokenInfos[Result]) - 1);
        repeat
          Inc(FTokenStr);
        until not (Ch(FTokenStr) in ['A'..'Z', 'a'..'z', '0'..'9', '_']);
        SectionLength := FTokenStr - TokenStart;
        FCurTokenString := Copy(FSource, TokenStart, SectionLength);
        if (Result = tkIdentifier) or (SectionLength <> Length(TokenInfos[Result])) then
        begin
          if joStrict in FOptions then
            Error(SErrInvalidCharacter, [TRow, TCol, Ch(TokenStart)]);
          { true, false and null in any case; (as Free Pascal's) "truex" stays tkTrue }
          for It := tkTrue to tkNull do
            if CompareText(FCurTokenString, TokenInfos[It]) = 0 then
            begin
              Result := It;
              FCurToken := Result;
              Exit;
            end;
        end;
      end;
  else
    Bad;
  end;
  FCurToken := Result;
end;

end.
