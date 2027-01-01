unit RegularExpressionsCore;
{ gxPascal's own: TPerlRegEx, a pattern and the text it is tried on in one object, and what RegularExpressions' TRegEx shares
  with it.  The engine is RegexEngine's.  Offsets are counted in bytes from 1, as everywhere in a string here. }

{$MODE DELPHI}

interface

uses
  SysUtils, Classes, RegexEngine;

type
  ERegularExpressionError = class(Exception);

  TPerlRegExOptions = set of (preCaseLess, preMultiLine, preSingleLine, preExtended, preAnchored, preUnGreedy, preNoAutoCapture);
  TPerlRegExState = set of (preNotBOL, preNotEOL, preNotEmpty);
  TPerlRegExReplaceEvent = procedure(Sender: TObject; var ReplaceWith: string) of object;

  { a pattern made ready, for as long as anything refers to it }
  IRegexProgram = interface
    function Find(const Subject: string; First, Last: Integer; out Spans: TRegexSpans; NotEmpty: Boolean): Boolean;
    function Names: TRegexProgram;
  end;

  TPerlRegEx = class
  private
    FProgram: IRegexProgram;
    FRegEx, FSubject, FReplacement: string;
    FOptions: TPerlRegExOptions;
    FState: TPerlRegExState;
    FStart, FStop: Integer;
    FSpans: TRegexSpans;
    FFound, FStudied: Boolean;
    FOnMatch: TNotifyEvent;
    FOnReplace: TPerlRegExReplaceEvent;
    procedure SetRegEx(const Value: string);
    procedure SetOptions(Value: TPerlRegExOptions);
    procedure SetSubject(const Value: string);
    procedure SetStart(Value: Integer);
    procedure SetStop(Value: Integer);
    function GetCompiled: Boolean;
    function GetFoundMatch: Boolean;
    function GetMatchedText: string;
    function GetMatchedLength: Integer;
    function GetMatchedOffset: Integer;
    function GetGroupCount: Integer;
    function GetGroups(Index: Integer): string;
    function GetGroupLengths(Index: Integer): Integer;
    function GetGroupOffsets(Index: Integer): Integer;
    function GetSubjectLeft: string;
    function GetSubjectRight: string;
    procedure NeedMatch;
    function Look: Boolean;
  public
    constructor Create;
    class function EscapeRegExChars(const S: string): string; static;
    procedure Compile;
    procedure Study;
    { the first match from Start on; MatchAgain: the next one }
    function Match: Boolean;
    function MatchAgain: Boolean;
    { what was matched becomes the Replacement; what went there is given back }
    function Replace: string;
    function ReplaceAll: Boolean;
    function ComputeReplacement: string;
    procedure StoreGroups;
    function NamedGroup(const Name: string): Integer;
    procedure Split(Strings: TStrings; Limit: Integer);
    procedure SplitCapture(Strings: TStrings; Limit: Integer); overload;
    procedure SplitCapture(Strings: TStrings; Limit, Offset: Integer); overload;
    property Compiled: Boolean read GetCompiled;
    property FoundMatch: Boolean read GetFoundMatch;
    property Studied: Boolean read FStudied;
    property MatchedText: string read GetMatchedText;
    property MatchedLength: Integer read GetMatchedLength;
    property MatchedOffset: Integer read GetMatchedOffset;
    property Start: Integer read FStart write SetStart;
    property Stop: Integer read FStop write SetStop;
    property State: TPerlRegExState read FState write FState;
    property GroupCount: Integer read GetGroupCount;
    property Groups[Index: Integer]: string read GetGroups;
    property GroupLengths[Index: Integer]: Integer read GetGroupLengths;
    property GroupOffsets[Index: Integer]: Integer read GetGroupOffsets;
    property Subject: string read FSubject write SetSubject;
    property SubjectLeft: string read GetSubjectLeft;
    property SubjectRight: string read GetSubjectRight;
    property Options: TPerlRegExOptions read FOptions write SetOptions;
    property RegEx: string read FRegEx write SetRegEx;
    property Replacement: string read FReplacement write FReplacement;
    property OnMatch: TNotifyEvent read FOnMatch write FOnMatch;
    property OnReplace: TPerlRegExReplaceEvent read FOnReplace write FOnReplace;
  end;

  { several patterns on one text: the match that starts first }
  TPerlRegExList = class
  private
    FList: TList;
    FSubject: string;
    FMatched: TPerlRegEx;
    FStart, FStop: Integer;
    function GetRegEx(Index: Integer): TPerlRegEx;
    procedure SetRegEx(Index: Integer; Value: TPerlRegEx);
    function GetCount: Integer;
    procedure SetSubject(const Value: string);
    procedure SetStart(Value: Integer);
    procedure SetStop(Value: Integer);
  public
    constructor Create;
    destructor Destroy; override;
    function Add(ARegEx: TPerlRegEx): Integer;
    procedure Clear;
    procedure Delete(Index: Integer);
    function IndexOf(ARegEx: TPerlRegEx): Integer;
    procedure Insert(Index: Integer; ARegEx: TPerlRegEx);
    function Match: Boolean;
    function MatchAgain: Boolean;
    property RegEx[Index: Integer]: TPerlRegEx read GetRegEx write SetRegEx;
    property Count: Integer read GetCount;
    property Subject: string read FSubject write SetSubject;
    property Start: Integer read FStart write SetStart;
    property Stop: Integer read FStop write SetStop;
    property MatchedRegEx: TPerlRegEx read FMatched;
  end;

function RegexCompile(const Pattern: string; Flags: TRegexFlags): IRegexProgram;
{ a replacement with its $1, $&, names ... filled in }
function RegexReplacement(const Prog: IRegexProgram; const Subject: string; const Spans: TRegexSpans; const Replacement: string): string;

implementation

type
  TProgramHolder = class(TInterfacedObject, IRegexProgram)
  private
    FProgram: TRegexProgram;
  public
    constructor Create(const Pattern: string; Flags: TRegexFlags);
    destructor Destroy; override;
    function Find(const Subject: string; First, Last: Integer; out Spans: TRegexSpans; NotEmpty: Boolean): Boolean;
    function Names: TRegexProgram;
  end;

constructor TProgramHolder.Create(const Pattern: string; Flags: TRegexFlags);
begin
  inherited Create;
  try
    FProgram := TRegexProgram.Create(Pattern, Flags);
  except
    on E: ERegexError do
      raise ERegularExpressionError.CreateFmt('Error in regular expression at offset %d: %s', [E.Offset - 1, E.Message]);
  end;
end;

destructor TProgramHolder.Destroy;
begin
  FProgram.Free;
  inherited Destroy;
end;

{ First and Last are places from 1; the match ends at Last or before }
function TProgramHolder.Find(const Subject: string; First, Last: Integer; out Spans: TRegexSpans; NotEmpty: Boolean): Boolean;
begin
  if Last > Length(Subject) then
    Last := Length(Subject);
  try
    Result := FProgram.Find(PChar(Subject), Last, First - 1, Spans, NotEmpty);
  except
    on E: ERegexError do
      raise ERegularExpressionError.Create('Error in regular expression: ' + E.Message);
  end;
end;

function TProgramHolder.Names: TRegexProgram;
begin
  Result := FProgram;
end;

function RegexCompile(const Pattern: string; Flags: TRegexFlags): IRegexProgram;
begin
  Result := TProgramHolder.Create(Pattern, Flags);
end;

function FirstUpper(const S: string): string;
var
  N: Integer;
begin
  N := RegexAfter(S, 0);
  Result := AnsiUpperCase(Copy(S, 1, N)) + AnsiLowerCase(Copy(S, N + 1, MaxInt));
end;

function InitialUpper(const S: string): string;
var
  I, J: Integer;
  W: Boolean;
begin
  Result := '';
  I := 1;
  while I <= Length(S) do
  begin
    J := I;
    W := (S[I] in ['0'..'9', 'A'..'Z', 'a'..'z', '_', '''']) or (Ord(S[I]) >= 128);
    while (J <= Length(S)) and (((S[J] in ['0'..'9', 'A'..'Z', 'a'..'z', '_', '''']) or (Ord(S[J]) >= 128)) = W) do
      Inc(J);
    if W then
      Result := Result + FirstUpper(Copy(S, I, J - I))
    else
      Result := Result + Copy(S, I, J - I);
    I := J;
  end;
end;

function RegexReplacement(const Prog: IRegexProgram; const Subject: string; const Spans: TRegexSpans; const Replacement: string): string;
var
  I, J, G, N, Last: Integer;
  Mode: Char;
  S: string;
  Ok: Boolean;
begin
  Result := '';
  N := Length(Replacement);
  I := 1;
  Last := Length(Spans) div 2 - 1;
  while I <= N do
  begin
    if not (Replacement[I] in ['\', '$']) or (I = N) then
    begin
      Result := Result + Replacement[I];
      Inc(I);
      Continue;
    end;
    J := I + 1;
    { \U1: in capitals, \L1 small, \F1 the first letter, \I1 each word's first letter }
    Mode := #0;
    if (Replacement[J] in ['U', 'u', 'L', 'l', 'F', 'f', 'I', 'i']) and (J < N) then
    begin
      Mode := UpCase(Replacement[J]);
      Inc(J);
    end;
    Ok := True;
    S := '';
    G := -1;
    case Replacement[J] of
      '$', '\':
        begin
          Ok := Mode = #0;
          S := Replacement[J];
          Inc(J);
        end;
      '0'..'9':
        begin
          G := Ord(Replacement[J]) - 48;
          Inc(J);
          { two digits where there is such a group }
          if (J <= N) and (Replacement[J] in ['0'..'9']) and (G * 10 + Ord(Replacement[J]) - 48 <= Last) then
          begin
            G := G * 10 + Ord(Replacement[J]) - 48;
            Inc(J);
          end;
        end;
      '&':
        begin
          G := 0;
          Inc(J);
        end;
      '+':
        begin
          { the last group that took part }
          G := Last;
          while (G > 0) and (Spans[G * 2] < 0) do
            Dec(G);
          Inc(J);
        end;
      '`':
        begin
          S := Copy(Subject, 1, Spans[0]);
          Inc(J);
        end;
      '''':
        begin
          S := Copy(Subject, Spans[1] + 1, MaxInt);
          Inc(J);
        end;
      '_':
        begin
          S := Subject;
          Inc(J);
        end;
      '{':
        begin
          G := J + 1;
          while (J <= N) and (Replacement[J] <> '}') do
            Inc(J);
          Ok := (J <= N) and (J > G);
          if Ok then
          begin
            S := Copy(Replacement, G, J - G);
            if not TryStrToInt(S, G) then
              G := Prog.Names.GroupIndex(S);
            S := '';
            Inc(J);
          end;
        end;
    else
      Ok := False;
    end;
    if not Ok then
    begin
      { (as it stands) }
      Result := Result + Replacement[I];
      Inc(I);
      Continue;
    end;
    if (G >= 0) and (G <= Last) and (Spans[G * 2] >= 0) then
      S := Copy(Subject, Spans[G * 2] + 1, Spans[G * 2 + 1] - Spans[G * 2]);
    case Mode of
      'U': S := AnsiUpperCase(S);
      'L': S := AnsiLowerCase(S);
      'F': S := FirstUpper(S);
      'I': S := InitialUpper(S);
    end;
    Result := Result + S;
    I := J;
  end;
end;

{ TPerlRegEx }

constructor TPerlRegEx.Create;
begin
  inherited Create;
  FState := [preNotEmpty];
  FStart := 1;
end;

class function TPerlRegEx.EscapeRegExChars(const S: string): string;
begin
  Result := RegexEscape(S);
end;

procedure TPerlRegEx.SetRegEx(const Value: string);
begin
  if Value <> FRegEx then
  begin
    FRegEx := Value;
    FProgram := nil;
    FFound := False;
  end;
end;

procedure TPerlRegEx.SetOptions(Value: TPerlRegExOptions);
begin
  if Value <> FOptions then
  begin
    FOptions := Value;
    FProgram := nil;
  end;
end;

procedure TPerlRegEx.SetSubject(const Value: string);
begin
  FSubject := Value;
  FStart := 1;
  FStop := Length(Value);
  FFound := False;
end;

procedure TPerlRegEx.SetStart(Value: Integer);
begin
  if Value < 1 then
    Value := 1;
  FStart := Value;
end;

procedure TPerlRegEx.SetStop(Value: Integer);
begin
  if Value > Length(FSubject) then
    Value := Length(FSubject);
  FStop := Value;
end;

function TPerlRegEx.GetCompiled: Boolean;
begin
  Result := FProgram <> nil;
end;

function TPerlRegEx.GetFoundMatch: Boolean;
begin
  Result := FFound;
end;

procedure TPerlRegEx.NeedMatch;
begin
  if not FFound then
    raise ERegularExpressionError.Create('Successful match required');
end;

function TPerlRegEx.GetMatchedText: string;
begin
  Result := GetGroups(0);
end;

function TPerlRegEx.GetMatchedLength: Integer;
begin
  Result := GetGroupLengths(0);
end;

function TPerlRegEx.GetMatchedOffset: Integer;
begin
  Result := GetGroupOffsets(0);
end;

{ the highest group that took part }
function TPerlRegEx.GetGroupCount: Integer;
begin
  NeedMatch;
  Result := Length(FSpans) div 2 - 1;
  while (Result > 0) and (FSpans[Result * 2] < 0) do
    Dec(Result);
end;

function TPerlRegEx.GetGroups(Index: Integer): string;
begin
  NeedMatch;
  if (Index < 0) or (Index * 2 >= Length(FSpans)) or (FSpans[Index * 2] < 0) then
    Result := ''
  else
    Result := Copy(FSubject, FSpans[Index * 2] + 1, FSpans[Index * 2 + 1] - FSpans[Index * 2]);
end;

function TPerlRegEx.GetGroupLengths(Index: Integer): Integer;
begin
  NeedMatch;
  if (Index < 0) or (Index * 2 >= Length(FSpans)) or (FSpans[Index * 2] < 0) then
    Result := -1
  else
    Result := FSpans[Index * 2 + 1] - FSpans[Index * 2];
end;

function TPerlRegEx.GetGroupOffsets(Index: Integer): Integer;
begin
  NeedMatch;
  if (Index < 0) or (Index * 2 >= Length(FSpans)) or (FSpans[Index * 2] < 0) then
    Result := -1
  else
    Result := FSpans[Index * 2] + 1;
end;

function TPerlRegEx.GetSubjectLeft: string;
begin
  Result := Copy(FSubject, 1, GetMatchedOffset - 1);
end;

function TPerlRegEx.GetSubjectRight: string;
begin
  Result := Copy(FSubject, GetMatchedOffset + GetMatchedLength, MaxInt);
end;

procedure TPerlRegEx.Compile;
var
  F: TRegexFlags;
begin
  if FRegEx = '' then
    raise ERegularExpressionError.Create('A regular expression specified in RegEx is required');
  F := [];
  if preCaseLess in FOptions then
    Include(F, rfxIgnoreCase);
  if preMultiLine in FOptions then
    Include(F, rfxMultiLine);
  if preSingleLine in FOptions then
    Include(F, rfxDotAll);
  if preExtended in FOptions then
    Include(F, rfxExtended);
  if preAnchored in FOptions then
    Include(F, rfxAnchored);
  if preUnGreedy in FOptions then
    Include(F, rfxUngreedy);
  if preNoAutoCapture in FOptions then
    Include(F, rfxNoCapture);
  FProgram := RegexCompile(FRegEx, F);
  FStudied := False;
end;

{ (nothing to gain here: every pattern is as ready as it gets) }
procedure TPerlRegEx.Study;
begin
  if FProgram = nil then
    Compile;
  FStudied := True;
end;

function TPerlRegEx.Look: Boolean;
begin
  if FProgram = nil then
    Compile;
  FFound := (FStart - 1 <= FStop) and FProgram.Find(FSubject, FStart, FStop, FSpans, preNotEmpty in FState);
  Result := FFound;
  if Result then
  begin
    FStart := FSpans[1] + 1;
    if FSpans[1] = FSpans[0] then
      FStart := RegexAfter(FSubject, FSpans[1]) + 1;
    if Assigned(FOnMatch) then
      FOnMatch(Self);
  end;
end;

function TPerlRegEx.Match: Boolean;
begin
  FStart := 1;
  Result := Look;
end;

function TPerlRegEx.MatchAgain: Boolean;
begin
  Result := Look;
end;

function TPerlRegEx.ComputeReplacement: string;
begin
  NeedMatch;
  Result := RegexReplacement(FProgram, FSubject, FSpans, FReplacement);
end;

function TPerlRegEx.Replace: string;
var
  N: Integer;
begin
  NeedMatch;
  Result := ComputeReplacement;
  if Assigned(FOnReplace) then
    FOnReplace(Self, Result);
  N := Length(Result) - (FSpans[1] - FSpans[0]);
  FSubject := Copy(FSubject, 1, FSpans[0]) + Result + Copy(FSubject, FSpans[1] + 1, MaxInt);
  Inc(FStart, N);
  Inc(FStop, N);
  FFound := False;
end;

function TPerlRegEx.ReplaceAll: Boolean;
var
  Text: string;
  S: string;
  At: Integer;
begin
  Result := False;
  Text := '';
  At := 1;
  if Match then
  begin
    Result := True;
    repeat
      S := ComputeReplacement;
      if Assigned(FOnReplace) then
        FOnReplace(Self, S);
      Text := Text + Copy(FSubject, At, FSpans[0] + 1 - At) + S;
      At := FSpans[1] + 1;
    until not MatchAgain;
    SetSubject(Text + Copy(FSubject, At, MaxInt));
  end;
end;

{ (they are kept in any case) }
procedure TPerlRegEx.StoreGroups;
begin
end;

function TPerlRegEx.NamedGroup(const Name: string): Integer;
begin
  if FProgram = nil then
    Compile;
  Result := FProgram.Names.GroupIndex(Name);
end;

procedure TPerlRegEx.Split(Strings: TStrings; Limit: Integer);
var
  At, N: Integer;
begin
  At := 1;
  N := 0;
  if (Limit <> 1) and Match then
    repeat
      Strings.Add(Copy(FSubject, At, FSpans[0] + 1 - At));
      At := FSpans[1] + 1;
      Inc(N);
    until ((Limit > 1) and (N >= Limit - 1)) or not MatchAgain;
  Strings.Add(Copy(FSubject, At, MaxInt));
end;

procedure TPerlRegEx.SplitCapture(Strings: TStrings; Limit: Integer);
begin
  SplitCapture(Strings, Limit, 1);
end;

procedure TPerlRegEx.SplitCapture(Strings: TStrings; Limit, Offset: Integer);
var
  At, N, I: Integer;
begin
  At := 1;
  N := 0;
  FStart := Offset;
  if (Limit <> 1) and Look then
    repeat
      Strings.Add(Copy(FSubject, At, FSpans[0] + 1 - At));
      for I := 1 to Length(FSpans) div 2 - 1 do
        if FSpans[I * 2] >= 0 then
          Strings.Add(GetGroups(I));
      At := FSpans[1] + 1;
      Inc(N);
    until ((Limit > 1) and (N >= Limit - 1)) or not MatchAgain;
  Strings.Add(Copy(FSubject, At, MaxInt));
end;

{ TPerlRegExList }

constructor TPerlRegExList.Create;
begin
  inherited Create;
  FList := TList.Create;
  FStart := 1;
end;

destructor TPerlRegExList.Destroy;
begin
  FList.Free;
  inherited Destroy;
end;

function TPerlRegExList.GetRegEx(Index: Integer): TPerlRegEx;
begin
  Result := TPerlRegEx(FList[Index]);
end;

procedure TPerlRegExList.SetRegEx(Index: Integer; Value: TPerlRegEx);
begin
  FList[Index] := Value;
end;

function TPerlRegExList.GetCount: Integer;
begin
  Result := FList.Count;
end;

procedure TPerlRegExList.SetSubject(const Value: string);
begin
  FSubject := Value;
  FStart := 1;
  FStop := Length(Value);
  FMatched := nil;
end;

procedure TPerlRegExList.SetStart(Value: Integer);
begin
  FStart := Value;
  FMatched := nil;
end;

procedure TPerlRegExList.SetStop(Value: Integer);
begin
  FStop := Value;
  FMatched := nil;
end;

function TPerlRegExList.Add(ARegEx: TPerlRegEx): Integer;
begin
  Result := FList.Add(ARegEx);
end;

procedure TPerlRegExList.Clear;
begin
  FList.Clear;
  FMatched := nil;
end;

procedure TPerlRegExList.Delete(Index: Integer);
begin
  if FList[Index] = Pointer(FMatched) then
    FMatched := nil;
  FList.Delete(Index);
end;

function TPerlRegExList.IndexOf(ARegEx: TPerlRegEx): Integer;
begin
  Result := FList.IndexOf(ARegEx);
end;

procedure TPerlRegExList.Insert(Index: Integer; ARegEx: TPerlRegEx);
begin
  FList.Insert(Index, ARegEx);
end;

function TPerlRegExList.Match: Boolean;
begin
  FStart := 1;
  Result := MatchAgain;
end;

function TPerlRegExList.MatchAgain: Boolean;
var
  I: Integer;
  R: TPerlRegEx;
begin
  FMatched := nil;
  for I := 0 to Count - 1 do
  begin
    R := RegEx[I];
    R.Subject := FSubject;
    R.Start := FStart;
    R.Stop := FStop;
    if R.MatchAgain and ((FMatched = nil) or (R.MatchedOffset < FMatched.MatchedOffset)) then
      FMatched := R;
  end;
  Result := FMatched <> nil;
  if Result then
    FStart := FMatched.Start;
end;

end.
