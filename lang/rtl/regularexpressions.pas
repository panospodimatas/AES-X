unit RegularExpressions;
{ gxPascal's own: TRegEx, a pattern in Perl's language, and the matches it finds.  A match's Index and Length count bytes,
  from 1, as everywhere in a string here. }

{$MODE DELPHI}

interface

uses
  SysUtils, Classes, RegexEngine, RegularExpressionsCore;

type
  ERegularExpressionError = RegularExpressionsCore.ERegularExpressionError;

  TRegExOption = (roNone, roIgnoreCase, roMultiLine, roExplicitCapture, roCompiled, roSingleLine, roIgnorePatternSpace, roNotEmpty);
  TRegExOptions = set of TRegExOption;

  TGroup = record
  private
    FIndex, FLength: Integer;
    FSuccess: Boolean;
    FValue, FName: string;
  public
    property Index: Integer read FIndex;
    property Length: Integer read FLength;
    property Success: Boolean read FSuccess;
    property Value: string read FValue;
    property Name: string read FName;
  end;

  TGroupCollectionEnumerator = class;

  TGroupCollection = record
  private
    FProgram: IRegexProgram;
    FInput: string;
    FSpans: TRegexSpans;
    function GetCount: Integer;
    function GetItem(const Index: Variant): TGroup;
    function At(Index: Integer): TGroup;
  public
    function GetEnumerator: TGroupCollectionEnumerator;
    function TryGetNamedGroup(const Name: string; out Group: TGroup): Boolean;
    property Count: Integer read GetCount;
    { by number, 0 is the whole match, or by name }
    property Item[const Index: Variant]: TGroup read GetItem; default;
  end;

  TGroupCollectionEnumerator = class
  private
    FGroups: TGroupCollection;
    FAt: Integer;
  public
    constructor Create(const Groups: TGroupCollection);
    function GetCurrent: TGroup;
    function MoveNext: Boolean;
    property Current: TGroup read GetCurrent;
  end;

  TMatch = record
  private
    FProgram: IRegexProgram;
    FInput: string;
    FSpans: TRegexSpans;
    FLast: Integer;
    FNotEmpty: Boolean;
    function GetIndex: Integer;
    function GetLength: Integer;
    function GetSuccess: Boolean;
    function GetValue: string;
    function GetGroups: TGroupCollection;
  public
    function NextMatch: TMatch;
    { a replacement pattern with this match's $1, $&, names ... filled in }
    function Result(const Pattern: string): string;
    property Groups: TGroupCollection read GetGroups;
    property Index: Integer read GetIndex;
    property Length: Integer read GetLength;
    property Success: Boolean read GetSuccess;
    property Value: string read GetValue;
  end;

  TMatchCollectionEnumerator = class;

  TMatchCollection = record
  private
    FList: array of TMatch;
    function GetCount: Integer;
    function GetItem(Index: Integer): TMatch;
  public
    function GetEnumerator: TMatchCollectionEnumerator;
    property Count: Integer read GetCount;
    property Item[Index: Integer]: TMatch read GetItem; default;
  end;

  TMatchCollectionEnumerator = class
  private
    FMatches: TMatchCollection;
    FAt: Integer;
  public
    constructor Create(const Matches: TMatchCollection);
    function GetCurrent: TMatch;
    function MoveNext: Boolean;
    property Current: TMatch read GetCurrent;
  end;

  TMatchEvaluator = function(const Match: TMatch): string of object;

  TRegEx = record
  private
    FProgram: IRegexProgram;
    FNotEmpty: Boolean;
    function Find(const Input: string; StartPos, Last: Integer): TMatch;
    function DoReplace(const Input, Replacement: string; Evaluator: TMatchEvaluator; Count: Integer): string;
  public
    constructor Create(const Pattern: string; Options: TRegExOptions = [roNotEmpty]);

    function IsMatch(const Input: string): Boolean; overload;
    function IsMatch(const Input: string; StartPos: Integer): Boolean; overload;
    class function IsMatch(const Input, Pattern: string): Boolean; overload; static;
    class function IsMatch(const Input, Pattern: string; Options: TRegExOptions): Boolean; overload; static;

    { Str as a pattern that matches itself; with UseWildCards \*, \? and \n stay a pattern's .*, .? and line end }
    class function Escape(const Str: string; UseWildCards: Boolean = False): string; static;

    function Match(const Input: string): TMatch; overload;
    function Match(const Input: string; StartPos: Integer): TMatch; overload;
    function Match(const Input: string; StartPos, Length: Integer): TMatch; overload;
    class function Match(const Input, Pattern: string): TMatch; overload; static;
    class function Match(const Input, Pattern: string; Options: TRegExOptions): TMatch; overload; static;

    function Matches(const Input: string): TMatchCollection; overload;
    function Matches(const Input: string; StartPos: Integer): TMatchCollection; overload;
    class function Matches(const Input, Pattern: string): TMatchCollection; overload; static;
    class function Matches(const Input, Pattern: string; Options: TRegExOptions): TMatchCollection; overload; static;

    function Replace(const Input, Replacement: string): string; overload;
    function Replace(const Input: string; Evaluator: TMatchEvaluator): string; overload;
    function Replace(const Input, Replacement: string; Count: Integer): string; overload;
    function Replace(const Input: string; Evaluator: TMatchEvaluator; Count: Integer): string; overload;
    class function Replace(const Input, Pattern, Replacement: string): string; overload; static;
    class function Replace(const Input, Pattern: string; Evaluator: TMatchEvaluator): string; overload; static;
    class function Replace(const Input, Pattern, Replacement: string; Options: TRegExOptions): string; overload; static;
    class function Replace(const Input, Pattern: string; Evaluator: TMatchEvaluator; Options: TRegExOptions): string; overload; static;

    { what the pattern's groups took comes between the pieces }
    function Split(const Input: string): TArray<string>; overload;
    function Split(const Input: string; Count: Integer): TArray<string>; overload;
    function Split(const Input: string; Count, StartPos: Integer): TArray<string>; overload;
    class function Split(const Input, Pattern: string): TArray<string>; overload; static;
    class function Split(const Input, Pattern: string; Options: TRegExOptions): TArray<string>; overload; static;
  end;

function RegExOptionsToPCREOptions(Value: TRegExOptions): TPerlRegExOptions;

implementation

function RegExOptionsToPCREOptions(Value: TRegExOptions): TPerlRegExOptions;
begin
  Result := [];
  if roIgnoreCase in Value then
    Include(Result, preCaseLess);
  if roMultiLine in Value then
    Include(Result, preMultiLine);
  if roExplicitCapture in Value then
    Include(Result, preNoAutoCapture);
  if roSingleLine in Value then
    Include(Result, preSingleLine);
  if roIgnorePatternSpace in Value then
    Include(Result, preExtended);
end;

{ TGroupCollection }

function TGroupCollection.GetCount: Integer;
begin
  Result := Length(FSpans) div 2;
end;

function TGroupCollection.At(Index: Integer): TGroup;
begin
  if (Index < 0) or (Index >= Count) then
    raise ERegularExpressionError.CreateFmt('Index out of bounds (%d)', [Index]);
  Result.FIndex := FSpans[Index * 2] + 1;
  Result.FSuccess := FSpans[Index * 2] >= 0;
  Result.FLength := FSpans[Index * 2 + 1] - FSpans[Index * 2];
  Result.FValue := Copy(FInput, Result.FIndex, Result.FLength);
  Result.FName := FProgram.Names.GroupName(Index);
end;

function TGroupCollection.GetItem(const Index: Variant): TGroup;
var
  N: Integer;
begin
  if VarIsStr(Index) then
  begin
    N := -1;
    if FProgram <> nil then
      N := FProgram.Names.GroupIndex(Index);
    if N < 0 then
      raise ERegularExpressionError.CreateFmt('Invalid group name (%s)', [string(Index)]);
  end
  else
    N := Index;
  Result := At(N);
end;

function TGroupCollection.TryGetNamedGroup(const Name: string; out Group: TGroup): Boolean;
var
  N: Integer;
begin
  N := -1;
  if FProgram <> nil then
    N := FProgram.Names.GroupIndex(Name);
  Result := (N >= 0) and (N < Count);
  if Result then
    Group := At(N);
end;

function TGroupCollection.GetEnumerator: TGroupCollectionEnumerator;
begin
  Result := TGroupCollectionEnumerator.Create(Self);
end;

constructor TGroupCollectionEnumerator.Create(const Groups: TGroupCollection);
begin
  inherited Create;
  FGroups := Groups;
  FAt := -1;
end;

function TGroupCollectionEnumerator.GetCurrent: TGroup;
begin
  Result := FGroups.At(FAt);
end;

function TGroupCollectionEnumerator.MoveNext: Boolean;
begin
  Inc(FAt);
  Result := FAt < FGroups.Count;
end;

{ TMatch }

function TMatch.GetSuccess: Boolean;
begin
  Exit(System.Length(FSpans) > 0);
end;

function TMatch.GetIndex: Integer;
begin
  if not GetSuccess then
    Exit(0);
  Exit(FSpans[0] + 1);
end;

function TMatch.GetLength: Integer;
begin
  if not GetSuccess then
    Exit(0);
  Exit(FSpans[1] - FSpans[0]);
end;

function TMatch.GetValue: string;
begin
  if not GetSuccess then
    Exit('');
  Exit(Copy(FInput, FSpans[0] + 1, FSpans[1] - FSpans[0]));
end;

function TMatch.GetGroups: TGroupCollection;
var
  G: TGroupCollection;
begin
  G.FProgram := FProgram;
  G.FInput := FInput;
  G.FSpans := FSpans;
  Exit(G);
end;

function TMatch.NextMatch: TMatch;
var
  M: TMatch;
  P: Integer;
begin
  M.FProgram := FProgram;
  M.FInput := FInput;
  M.FLast := FLast;
  M.FNotEmpty := FNotEmpty;
  if GetSuccess then
  begin
    P := FSpans[1];
    if P = FSpans[0] then
      P := RegexAfter(FInput, P);
    if P <= FLast then
      FProgram.Find(FInput, P + 1, FLast, M.FSpans, FNotEmpty);
  end;
  Exit(M);
end;

function TMatch.Result(const Pattern: string): string;
begin
  if not GetSuccess then
    raise ERegularExpressionError.Create('Successful match required');
  Exit(RegexReplacement(FProgram, FInput, FSpans, Pattern));
end;

{ TMatchCollection }

function TMatchCollection.GetCount: Integer;
begin
  Result := Length(FList);
end;

function TMatchCollection.GetItem(Index: Integer): TMatch;
begin
  if (Index < 0) or (Index >= Count) then
    raise ERegularExpressionError.CreateFmt('Index out of bounds (%d)', [Index]);
  Result := FList[Index];
end;

function TMatchCollection.GetEnumerator: TMatchCollectionEnumerator;
begin
  Result := TMatchCollectionEnumerator.Create(Self);
end;

constructor TMatchCollectionEnumerator.Create(const Matches: TMatchCollection);
begin
  inherited Create;
  FMatches := Matches;
  FAt := -1;
end;

function TMatchCollectionEnumerator.GetCurrent: TMatch;
begin
  Result := FMatches.GetItem(FAt);
end;

function TMatchCollectionEnumerator.MoveNext: Boolean;
begin
  Inc(FAt);
  Result := FAt < FMatches.Count;
end;

{ TRegEx }

constructor TRegEx.Create(const Pattern: string; Options: TRegExOptions);
var
  F: TRegexFlags;
begin
  F := [];
  if roIgnoreCase in Options then
    Include(F, rfxIgnoreCase);
  if roMultiLine in Options then
    Include(F, rfxMultiLine);
  if roExplicitCapture in Options then
    Include(F, rfxNoCapture);
  if roSingleLine in Options then
    Include(F, rfxDotAll);
  if roIgnorePatternSpace in Options then
    Include(F, rfxExtended);
  FNotEmpty := roNotEmpty in Options;
  FProgram := RegexCompile(Pattern, F);
end;

function TRegEx.Find(const Input: string; StartPos, Last: Integer): TMatch;
begin
  if FProgram = nil then
    raise ERegularExpressionError.Create('A regular expression specified in RegEx is required');
  Result.FProgram := FProgram;
  Result.FInput := Input;
  Result.FLast := Last;
  Result.FNotEmpty := FNotEmpty;
  Result.FSpans := nil;
  if StartPos < 1 then
    StartPos := 1;
  FProgram.Find(Input, StartPos, Last, Result.FSpans, FNotEmpty);
end;

function TRegEx.IsMatch(const Input: string): Boolean;
begin
  Result := Find(Input, 1, System.Length(Input)).Success;
end;

function TRegEx.IsMatch(const Input: string; StartPos: Integer): Boolean;
begin
  Result := Find(Input, StartPos, System.Length(Input)).Success;
end;

class function TRegEx.IsMatch(const Input, Pattern: string): Boolean;
var
  R: TRegEx;
begin
  R := TRegEx.Create(Pattern);
  Result := R.IsMatch(Input);
end;

class function TRegEx.IsMatch(const Input, Pattern: string; Options: TRegExOptions): Boolean;
var
  R: TRegEx;
begin
  R := TRegEx.Create(Pattern, Options);
  Result := R.IsMatch(Input);
end;

class function TRegEx.Escape(const Str: string; UseWildCards: Boolean): string;
begin
  Result := RegexEscape(Str);
  if UseWildCards then
  begin
    { a * or ? of Str's own after a \ stays one }
    Result := StringReplace(Result, '\\\*', #1, [rfReplaceAll]);
    Result := StringReplace(Result, '\\\?', #2, [rfReplaceAll]);
    Result := StringReplace(Result, '\*', '(.*)', [rfReplaceAll]);
    Result := StringReplace(Result, '\?', '(.)', [rfReplaceAll]);
    Result := StringReplace(Result, #1, '\*', [rfReplaceAll]);
    Result := StringReplace(Result, #2, '\?', [rfReplaceAll]);
  end;
end;

function TRegEx.Match(const Input: string): TMatch;
begin
  Result := Find(Input, 1, System.Length(Input));
end;

function TRegEx.Match(const Input: string; StartPos: Integer): TMatch;
begin
  Result := Find(Input, StartPos, System.Length(Input));
end;

function TRegEx.Match(const Input: string; StartPos, Length: Integer): TMatch;
begin
  if Length > System.Length(Input) - StartPos + 1 then
    Length := System.Length(Input) - StartPos + 1;
  Result := Find(Input, StartPos, StartPos + Length - 1);
end;

class function TRegEx.Match(const Input, Pattern: string): TMatch;
var
  R: TRegEx;
begin
  R := TRegEx.Create(Pattern);
  Result := R.Match(Input);
end;

class function TRegEx.Match(const Input, Pattern: string; Options: TRegExOptions): TMatch;
var
  R: TRegEx;
begin
  R := TRegEx.Create(Pattern, Options);
  Result := R.Match(Input);
end;

function TRegEx.Matches(const Input: string): TMatchCollection;
begin
  Result := Matches(Input, 1);
end;

function TRegEx.Matches(const Input: string; StartPos: Integer): TMatchCollection;
var
  M: TMatch;
  N: Integer;
begin
  N := 0;
  Result.FList := nil;
  M := Find(Input, StartPos, System.Length(Input));
  while M.Success do
  begin
    if N = Length(Result.FList) then
      SetLength(Result.FList, N * 2 + 4);
    Result.FList[N] := M;
    Inc(N);
    M := M.NextMatch;
  end;
  SetLength(Result.FList, N);
end;

class function TRegEx.Matches(const Input, Pattern: string): TMatchCollection;
var
  R: TRegEx;
begin
  R := TRegEx.Create(Pattern);
  Result := R.Matches(Input);
end;

class function TRegEx.Matches(const Input, Pattern: string; Options: TRegExOptions): TMatchCollection;
var
  R: TRegEx;
begin
  R := TRegEx.Create(Pattern, Options);
  Result := R.Matches(Input);
end;

{ Count -1: every match }
function TRegEx.DoReplace(const Input, Replacement: string; Evaluator: TMatchEvaluator; Count: Integer): string;
var
  M: TMatch;
  At: Integer;
  B: TStringBuilder;
begin
  At := 1;
  M := Find(Input, 1, System.Length(Input));
  if not M.Success or (Count = 0) then
    Exit(Input);
  B := TStringBuilder.Create;
  try
    while M.Success and (Count <> 0) do
    begin
      B.Append(Copy(Input, At, M.Index - At));
      if Assigned(Evaluator) then
        B.Append(Evaluator(M))
      else
        B.Append(M.Result(Replacement));
      At := M.Index + M.Length;
      if Count > 0 then
        Dec(Count);
      M := M.NextMatch;
    end;
    B.Append(Copy(Input, At, MaxInt));
    Result := B.ToString;
  finally
    B.Free;
  end;
end;

function TRegEx.Replace(const Input, Replacement: string): string;
begin
  Result := DoReplace(Input, Replacement, nil, -1);
end;

function TRegEx.Replace(const Input: string; Evaluator: TMatchEvaluator): string;
begin
  Result := DoReplace(Input, '', Evaluator, -1);
end;

function TRegEx.Replace(const Input, Replacement: string; Count: Integer): string;
begin
  Result := DoReplace(Input, Replacement, nil, Count);
end;

function TRegEx.Replace(const Input: string; Evaluator: TMatchEvaluator; Count: Integer): string;
begin
  Result := DoReplace(Input, '', Evaluator, Count);
end;

class function TRegEx.Replace(const Input, Pattern, Replacement: string): string;
var
  R: TRegEx;
begin
  R := TRegEx.Create(Pattern);
  Result := R.DoReplace(Input, Replacement, nil, -1);
end;

class function TRegEx.Replace(const Input, Pattern: string; Evaluator: TMatchEvaluator): string;
var
  R: TRegEx;
begin
  R := TRegEx.Create(Pattern);
  Result := R.DoReplace(Input, '', Evaluator, -1);
end;

class function TRegEx.Replace(const Input, Pattern, Replacement: string; Options: TRegExOptions): string;
var
  R: TRegEx;
begin
  R := TRegEx.Create(Pattern, Options);
  Result := R.DoReplace(Input, Replacement, nil, -1);
end;

class function TRegEx.Replace(const Input, Pattern: string; Evaluator: TMatchEvaluator; Options: TRegExOptions): string;
var
  R: TRegEx;
begin
  R := TRegEx.Create(Pattern, Options);
  Result := R.DoReplace(Input, '', Evaluator, -1);
end;

function TRegEx.Split(const Input: string): TArray<string>;
begin
  Result := Split(Input, 0, 1);
end;

function TRegEx.Split(const Input: string; Count: Integer): TArray<string>;
begin
  Result := Split(Input, Count, 1);
end;

function TRegEx.Split(const Input: string; Count, StartPos: Integer): TArray<string>;
var
  M: TMatch;
  At, N, I, Pieces: Integer;

  procedure Add(const S: string);
  begin
    if N = Length(Result) then
      SetLength(Result, N * 2 + 4);
    Result[N] := S;
    Inc(N);
  end;

begin
  Result := nil;
  if Input = '' then
    Exit;
  N := 0;
  At := 1;
  Pieces := 1;
  if Count <> 1 then
  begin
    M := Find(Input, StartPos, System.Length(Input));
    while M.Success and ((Count <= 0) or (Pieces < Count)) do
    begin
      Add(Copy(Input, At, M.Index - At));
      for I := 1 to Length(M.FSpans) div 2 - 1 do
        if M.FSpans[I * 2] >= 0 then
          Add(Copy(Input, M.FSpans[I * 2] + 1, M.FSpans[I * 2 + 1] - M.FSpans[I * 2]));
      At := M.Index + M.Length;
      Inc(Pieces);
      M := M.NextMatch;
    end;
  end;
  Add(Copy(Input, At, MaxInt));
  SetLength(Result, N);
end;

class function TRegEx.Split(const Input, Pattern: string): TArray<string>;
var
  R: TRegEx;
begin
  R := TRegEx.Create(Pattern);
  Result := R.Split(Input);
end;

class function TRegEx.Split(const Input, Pattern: string; Options: TRegExOptions): TArray<string>;
var
  R: TRegEx;
begin
  R := TRegEx.Create(Pattern, Options);
  Result := R.Split(Input);
end;

end.
