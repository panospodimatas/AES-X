unit RegexEngine;
{ gxPascal's own: the engine behind RegularExpressions' TRegEx and RegularExpressionsCore's TPerlRegEx.  A pattern (Perl's
  language: PCRE's, which Delphi uses) is read into a tree, the tree made into instructions, and these run over UTF-8
  text with a stack of the ways not tried yet.  Places are offsets in bytes, from 0.

  \d \w \s \b know ASCII's characters only, as PCRE without its Unicode option; \pL, \p with Lu in braces ... and ignoring case
  know all of Unicode's. }

{$MODE DELPHI}
{$Q-}
{$R-}

interface

uses
  SysUtils, Character;

type
  ERegexError = class(Exception)
  public
    { where in the pattern, from 1 }
    Offset: Integer;
  end;

  TRegexFlag = (rfxIgnoreCase, rfxMultiLine, rfxDotAll, rfxExtended, rfxNoCapture, rfxUngreedy, rfxAnchored, rfxNotEmpty);
  TRegexFlags = set of TRegexFlag;

  { the pairs of each group's start and end, -1 where it took no part; 0 is the whole match }
  TRegexSpans = array of Integer;

  TRegexClassPart = record
    Neg: Boolean;
    Kinds: TUnicodeCategorySet;
    Script: Integer;
  end;
  TRegexClass = record
    Low: array[0..3] of LongWord;
    High: array of LongInt;
    Parts: array of TRegexClassPart;
    { what is no ASCII: in (\D, \W, \S) }
    AllHigh: Boolean;
    Neg: Boolean;
    Fold: Boolean;
  end;

  TRegexNode = record
    Kind: Integer;
    A, B, C: Integer;
    First, Next: Integer;
  end;
  TRegexInst = record
    Op: Integer;
    A, B, C, D: Integer;
  end;
  TRegexTry = record
    Kind, A, B, C: Integer;
  end;

  TRegexProgram = class
  private
    FPattern: string;
    FFlags: TRegexFlags;
    FNodes: array of TRegexNode;
    FNodeCount: Integer;
    FCode: array of TRegexInst;
    FCodeCount: Integer;
    FClasses: array of TRegexClass;
    FTexts: array of string;
    FNames: array of string;
    FNameRefs: array of string;
    FGroups: Integer;
    FGroupCode: array of Integer;
    FLoops: Integer;
    { the pattern's reading }
    FAt: Integer;
    { the match }
    FText: PByte;
    FLen: Integer;
    FFrom: Integer;
    FRegs: array of Integer;
    FStack: array of TRegexTry;
    FTop: Integer;
    FSteps: Int64;
    FDepth: Integer;
    procedure Fail(const Msg: string; At: Integer = 0);
    function NewNode(Kind: Integer; A: Integer = 0; B: Integer = 0; C: Integer = 0): Integer;
    function NewClass: Integer;
    procedure ClassAdd(K: Integer; A, B: LongInt; Fold: Boolean);
    procedure ClassShort(K: Integer; C: Char);
    procedure ClassProperty(K: Integer; Neg: Boolean);
    function NextCode: LongInt;
    function ReadEscape(C: Char): LongInt;
    function ReadClass(const Flags: TRegexFlags): Integer;
    function ReadName(Close: Char): string;
    function NameRef(const Name: string): Integer;
    function ReadAlternatives(var Flags: TRegexFlags): Integer;
    function ReadSequence(var Flags: TRegexFlags): Integer;
    function ReadAtom(var Flags: TRegexFlags): Integer;
    function ReadGroup(var Flags: TRegexFlags): Integer;
    function ReadRepeat(Atom: Integer; const Flags: TRegexFlags): Integer;
    procedure SkipExtended(const Flags: TRegexFlags);
    function Emit(Op: Integer; A: Integer = 0; B: Integer = 0; C: Integer = 0; D: Integer = 0): Integer;
    procedure EmitNode(N: Integer);
    procedure Lengths(N: Integer; out Min, Max: Integer; Depth: Integer = 0);
    function GroupByRef(A: Integer): Integer;
    function CharAt(P: Integer; out N: Integer): LongInt;
    function Before(P: Integer): Integer;
    function InClass(const K: TRegexClass; C: LongInt): Boolean;
    function One(const I: TRegexInst; P: Integer): Integer;
    procedure Push(Kind, A, B, C: Integer);
    procedure SetReg(R, V: Integer);
    procedure Undo(Base: Integer);
    procedure Keep(Base: Integer);
    function Run(Pc, P, Stop, Base: Integer): Integer;
    function WordAt(P: Integer): Boolean;
    function Holds(What, P: Integer): Boolean;
  public
    constructor Create(const Pattern: string; Flags: TRegexFlags);
    { the first match in Len bytes at Text that starts at From or after; nothing looks before Text or after Len }
    function Find(Text: PChar; Len, From: Integer; out Spans: TRegexSpans; NotEmpty: Boolean = False): Boolean;
    { a group's number, -1: none has the name }
    function GroupIndex(const Name: string): Integer;
    function GroupName(Index: Integer): string;
    { how many groups, without the whole match }
    property GroupCount: Integer read FGroups;
    property Pattern: string read FPattern;
  end;

{ after an empty match at P: where the next character starts }
function RegexAfter(const S: string; P: Integer): Integer;
{ S as a pattern that matches S itself }
function RegexEscape(const S: string): string;

implementation

const
  Endless = MaxInt;

  { the tree }
  nkEmpty = 0;
  nkChar = 1;       { A the character, B fold }
  nkAny = 2;        { A 1: newlines too }
  nkClass = 3;
  nkSeq = 4;
  nkAlt = 5;
  nkGroup = 6;      { A its number }
  nkRepeat = 7;     { A least, B most, C 0 greedy 1 lazy 2 possessive }
  nkAssert = 8;
  nkLook = 9;       { A 0 ahead 1 not ahead 2 behind 3 not behind }
  nkAtomic = 10;
  nkBack = 11;      { A the group or -1 - a name's number, B fold }
  nkCall = 12;
  nkCond = 13;      { A the group; its first child yes, the second no }
  nkKeep = 14;
  nkFail = 15;

  { the instructions }
  opText = 0;
  opFold = 1;
  opAny = 2;
  opAll = 3;
  opClass = 4;
  opJump = 5;
  opSplit = 6;
  opSave = 7;
  opMany = 8;       { the next instruction's character, C to D times, B how }
  opLoopStart = 9;
  opLoop = 10;
  opLook = 11;
  opAtomic = 12;
  opBack = 13;
  opCall = 14;
  opCond = 15;
  opAssert = 16;
  opFail = 17;
  opMatch = 18;
  opNop = 19;

  asLineStart = 0;
  asStart = 1;
  asLineEnd = 2;
  asEndNL = 3;
  asEnd = 4;
  asWord = 5;
  asNotWord = 6;
  asFrom = 7;

  { the ways not tried yet }
  tyBranch = 0;     { A the instruction, B the place }
  tyReg = 1;        { A the register, B what it was }
  tyGreedy = 2;     { A the instruction after, B the least place, C the place }
  tyLazy = 3;       { A the opMany, B the place, C how many so far }
  tyLoop = 4;       { A the opLoop: once more, B the place }

  { from one start (as PCRE's) }
  MaxSteps = 10000000;
  MaxTries = 8000000;
  MaxDepth = 400;

  kcLetter = [TUnicodeCategory.ucLowercaseLetter, TUnicodeCategory.ucModifierLetter, TUnicodeCategory.ucOtherLetter,
    TUnicodeCategory.ucTitlecaseLetter, TUnicodeCategory.ucUppercaseLetter];
  kcAll = [Low(TUnicodeCategory)..High(TUnicodeCategory)];

type
  TKindName = record
    Name: string;
    Kinds: TUnicodeCategorySet;
  end;

const
  KindNames: array[0..38] of TKindName = (
    (Name: 'Any'; Kinds: kcAll),
    (Name: 'L'; Kinds: kcLetter),
    (Name: 'L&'; Kinds: [TUnicodeCategory.ucLowercaseLetter, TUnicodeCategory.ucTitlecaseLetter, TUnicodeCategory.ucUppercaseLetter]),
    (Name: 'Lu'; Kinds: [TUnicodeCategory.ucUppercaseLetter]),
    (Name: 'Ll'; Kinds: [TUnicodeCategory.ucLowercaseLetter]),
    (Name: 'Lt'; Kinds: [TUnicodeCategory.ucTitlecaseLetter]),
    (Name: 'Lm'; Kinds: [TUnicodeCategory.ucModifierLetter]),
    (Name: 'Lo'; Kinds: [TUnicodeCategory.ucOtherLetter]),
    (Name: 'M'; Kinds: [TUnicodeCategory.ucCombiningMark, TUnicodeCategory.ucEnclosingMark, TUnicodeCategory.ucNonSpacingMark]),
    (Name: 'Mc'; Kinds: [TUnicodeCategory.ucCombiningMark]),
    (Name: 'Me'; Kinds: [TUnicodeCategory.ucEnclosingMark]),
    (Name: 'Mn'; Kinds: [TUnicodeCategory.ucNonSpacingMark]),
    (Name: 'N'; Kinds: [TUnicodeCategory.ucDecimalNumber, TUnicodeCategory.ucLetterNumber, TUnicodeCategory.ucOtherNumber]),
    (Name: 'Nd'; Kinds: [TUnicodeCategory.ucDecimalNumber]),
    (Name: 'Nl'; Kinds: [TUnicodeCategory.ucLetterNumber]),
    (Name: 'No'; Kinds: [TUnicodeCategory.ucOtherNumber]),
    (Name: 'P'; Kinds: [TUnicodeCategory.ucConnectPunctuation, TUnicodeCategory.ucDashPunctuation, TUnicodeCategory.ucClosePunctuation,
      TUnicodeCategory.ucFinalPunctuation, TUnicodeCategory.ucInitialPunctuation, TUnicodeCategory.ucOtherPunctuation,
      TUnicodeCategory.ucOpenPunctuation]),
    (Name: 'Pc'; Kinds: [TUnicodeCategory.ucConnectPunctuation]),
    (Name: 'Pd'; Kinds: [TUnicodeCategory.ucDashPunctuation]),
    (Name: 'Pe'; Kinds: [TUnicodeCategory.ucClosePunctuation]),
    (Name: 'Pf'; Kinds: [TUnicodeCategory.ucFinalPunctuation]),
    (Name: 'Pi'; Kinds: [TUnicodeCategory.ucInitialPunctuation]),
    (Name: 'Po'; Kinds: [TUnicodeCategory.ucOtherPunctuation]),
    (Name: 'Ps'; Kinds: [TUnicodeCategory.ucOpenPunctuation]),
    (Name: 'S'; Kinds: [TUnicodeCategory.ucCurrencySymbol, TUnicodeCategory.ucModifierSymbol, TUnicodeCategory.ucMathSymbol,
      TUnicodeCategory.ucOtherSymbol]),
    (Name: 'Sc'; Kinds: [TUnicodeCategory.ucCurrencySymbol]),
    (Name: 'Sk'; Kinds: [TUnicodeCategory.ucModifierSymbol]),
    (Name: 'Sm'; Kinds: [TUnicodeCategory.ucMathSymbol]),
    (Name: 'So'; Kinds: [TUnicodeCategory.ucOtherSymbol]),
    (Name: 'Z'; Kinds: [TUnicodeCategory.ucLineSeparator, TUnicodeCategory.ucParagraphSeparator, TUnicodeCategory.ucSpaceSeparator]),
    (Name: 'Zl'; Kinds: [TUnicodeCategory.ucLineSeparator]),
    (Name: 'Zp'; Kinds: [TUnicodeCategory.ucParagraphSeparator]),
    (Name: 'Zs'; Kinds: [TUnicodeCategory.ucSpaceSeparator]),
    (Name: 'C'; Kinds: [TUnicodeCategory.ucControl, TUnicodeCategory.ucFormat, TUnicodeCategory.ucUnassigned, TUnicodeCategory.ucPrivateUse,
      TUnicodeCategory.ucSurrogate]),
    (Name: 'Cc'; Kinds: [TUnicodeCategory.ucControl]),
    (Name: 'Cf'; Kinds: [TUnicodeCategory.ucFormat]),
    (Name: 'Cn'; Kinds: [TUnicodeCategory.ucUnassigned]),
    (Name: 'Co'; Kinds: [TUnicodeCategory.ucPrivateUse]),
    (Name: 'Cs'; Kinds: [TUnicodeCategory.ucSurrogate]));

  { the scripts known, and where their characters are (first, last ... of ScriptRuns; a script's number first) }
  ScriptNames: array[1..11] of string = ('Latin', 'Greek', 'Cyrillic', 'Hebrew', 'Arabic', 'Han', 'Hiragana', 'Katakana', 'Hangul',
    'Thai', 'Armenian');
  ScriptRuns: array[0..86, 0..2] of LongInt = (
    (1, $41, $5A), (1, $61, $7A), (1, $AA, $AA), (1, $BA, $BA), (1, $C0, $D6), (1, $D8, $F6), (1, $F8, $2B8), (1, $2E0, $2E4),
    (1, $1D00, $1D25), (1, $1D2C, $1D5C), (1, $1D62, $1D65), (1, $1D6B, $1D77), (1, $1D79, $1DBE), (1, $1E00, $1EFF), (1, $2071, $2071),
    (1, $207F, $207F), (1, $2090, $209C), (1, $212A, $212B), (1, $2132, $2132), (1, $214E, $214E), (1, $2160, $2188), (1, $2C60, $2C7F),
    (1, $A722, $A787), (1, $A78B, $A7FF), (1, $AB30, $AB5A), (1, $AB5C, $AB69), (1, $FB00, $FB06), (1, $FF21, $FF3A), (1, $FF41, $FF5A),
    (2, $370, $373), (2, $375, $377), (2, $37A, $37D), (2, $37F, $37F), (2, $384, $384), (2, $386, $386), (2, $388, $3E1),
    (2, $3F0, $3FF), (2, $1D26, $1D2A), (2, $1D5D, $1D61), (2, $1D66, $1D6A), (2, $1DBF, $1DBF), (2, $1F00, $1FFE), (2, $2126, $2126),
    (2, $AB65, $AB65), (2, $10140, $1018E),
    (3, $400, $484), (3, $487, $52F), (3, $1C80, $1C8A), (3, $1D2B, $1D2B), (3, $1D78, $1D78), (3, $2DE0, $2DFF), (3, $A640, $A69F),
    (3, $FE2E, $FE2F),
    (4, $591, $5F4), (4, $FB1D, $FB4F),
    (5, $600, $604), (5, $606, $60B), (5, $60D, $61A), (5, $61C, $61E), (5, $620, $63F), (5, $641, $64A), (5, $656, $66F), (5, $671, $6DC),
    (5, $6DE, $6FF), (5, $750, $77F), (5, $870, $8E1), (5, $8E3, $8FF), (5, $FB50, $FD3D), (5, $FD40, $FDFF), (5, $FE70, $FEFC),
    (6, $2E80, $2FD5), (6, $3005, $3005), (6, $3007, $3007), (6, $3021, $3029), (6, $3038, $303B), (6, $3400, $4DBF), (6, $4E00, $9FFF),
    (6, $F900, $FAD9), (6, $20000, $3347F),
    (7, $3041, $3096), (7, $309D, $309F),
    (8, $30A1, $30FF), (8, $FF66, $FF9D),
    (9, $1100, $11FF), (9, $3131, $D7FB),
    (10, $E01, $E5B), (11, $531, $58F));

function InScript(C: LongInt; Script: Integer): Boolean;
var
  I: Integer;
begin
  for I := 0 to High(ScriptRuns) do
    if (ScriptRuns[I, 0] = Script) and (C >= ScriptRuns[I, 1]) and (C <= ScriptRuns[I, 2]) then
    begin
      { (Hangul's second run has the signs of other scripts between its two parts) }
      if (Script = 9) and (C > $318E) and (C < $AC00) then
        Exit(False);
      Exit(CodeCategory(C) <> TUnicodeCategory.ucUnassigned);
    end;
  Result := False;
end;

function RegexAfter(const S: string; P: Integer): Integer;
var
  N: Integer;
begin
  if P >= Length(S) then
    Exit(P + 1);
  ConvertToUtf32(S, P + 1, N);
  Result := P + N;
end;

function RegexEscape(const S: string): string;
var
  I: Integer;
begin
  Result := '';
  for I := 1 to Length(S) do
    case S[I] of
      '\', '[', ']', '^', '$', '.', '|', '?', '*', '+', '-', '(', ')', '{', '}', '#', '&', '<', '>': Result := Result + '\' + S[I];
      #10: Result := Result + '\n';
      #13: Result := Result + '\r';
      #9: Result := Result + '\t';
    else
      Result := Result + S[I];
    end;
end;

{ the pattern's reading }

procedure TRegexProgram.Fail(const Msg: string; At: Integer);
var
  E: ERegexError;
begin
  if At = 0 then
    At := FAt;
  E := ERegexError.Create(Msg);
  E.Offset := At;
  raise E;
end;

function TRegexProgram.NewNode(Kind: Integer; A: Integer; B: Integer; C: Integer): Integer;
begin
  if FNodeCount = Length(FNodes) then
    SetLength(FNodes, FNodeCount * 2 + 32);
  Result := FNodeCount;
  FNodes[Result].Kind := Kind;
  FNodes[Result].A := A;
  FNodes[Result].B := B;
  FNodes[Result].C := C;
  FNodes[Result].First := -1;
  FNodes[Result].Next := -1;
  Inc(FNodeCount);
end;

function TRegexProgram.NewClass: Integer;
begin
  Result := Length(FClasses);
  SetLength(FClasses, Result + 1);
end;

procedure SetLow(var K: TRegexClass; C: Integer);
begin
  K.Low[C shr 5] := K.Low[C shr 5] or (LongWord(1) shl (C and 31));
end;

{ A to B into the class; in ASCII with their other case, the rest folds when it is looked up }
procedure TRegexProgram.ClassAdd(K: Integer; A, B: LongInt; Fold: Boolean);
var
  C, N: LongInt;
begin
  C := A;
  while (C <= B) and (C < 128) do
  begin
    SetLow(FClasses[K], C);
    if Fold then
    begin
      SetLow(FClasses[K], CodeLower(C));
      SetLow(FClasses[K], CodeUpper(C));
    end;
    Inc(C);
  end;
  if B >= 128 then
  begin
    if A < 128 then
      A := 128;
    N := Length(FClasses[K].High);
    SetLength(FClasses[K].High, N + 2);
    FClasses[K].High[N] := A;
    FClasses[K].High[N + 1] := B;
  end;
end;

{ \d, \W ... }
procedure TRegexProgram.ClassShort(K: Integer; C: Char);
var
  I: Integer;
  Yes: Boolean;
  L: Char;
begin
  L := LowerCase(C)[1];
  for I := 0 to 127 do
  begin
    case L of
      'd': Yes := Chr(I) in ['0'..'9'];
      'w': Yes := Chr(I) in ['0'..'9', 'A'..'Z', 'a'..'z', '_'];
      's': Yes := Chr(I) in [#9..#13, ' '];
      'h': Yes := Chr(I) in [#9, ' '];
    else
      Yes := Chr(I) in [#10..#13];
    end;
    if Yes <> (C <> L) then
      SetLow(FClasses[K], I);
  end;
  if C <> L then
  begin
    { (all but the few of \h and \v) }
    if L = 'h' then
    begin
      ClassAdd(K, $80, $9F, False);
      ClassAdd(K, $A1, $167F, False);
      ClassAdd(K, $1681, $1FFF, False);
      ClassAdd(K, $200B, $202E, False);
      ClassAdd(K, $2030, $205E, False);
      ClassAdd(K, $2060, $2FFF, False);
      ClassAdd(K, $3001, $10FFFF, False);
    end
    else if L = 'v' then
    begin
      ClassAdd(K, $80, $84, False);
      ClassAdd(K, $86, $2027, False);
      ClassAdd(K, $202A, $10FFFF, False);
    end
    else
      FClasses[K].AllHigh := True;
  end
  else if L = 'h' then
  begin
    ClassAdd(K, $A0, $A0, False);
    ClassAdd(K, $1680, $1680, False);
    ClassAdd(K, $2000, $200A, False);
    ClassAdd(K, $202F, $202F, False);
    ClassAdd(K, $205F, $205F, False);
    ClassAdd(K, $3000, $3000, False);
  end
  else if L = 'v' then
  begin
    ClassAdd(K, $85, $85, False);
    ClassAdd(K, $2028, $2029, False);
  end;
end;

{ after \p: L, or in braces Lu, ^Greek ... }
procedure TRegexProgram.ClassProperty(K: Integer; Neg: Boolean);
var
  Name: string;
  I, N: Integer;
  P: TRegexClassPart;
begin
  if FAt > Length(FPattern) then
    Fail('malformed \P or \p sequence');
  if FPattern[FAt] = '{' then
  begin
    I := FAt;
    while (I <= Length(FPattern)) and (FPattern[I] <> '}') do
      Inc(I);
    if I > Length(FPattern) then
      Fail('malformed \P or \p sequence');
    Name := Trim(Copy(FPattern, FAt + 1, I - FAt - 1));
    FAt := I + 1;
  end
  else
  begin
    Name := FPattern[FAt];
    Inc(FAt);
  end;
  if (Name <> '') and (Name[1] = '^') then
  begin
    Neg := not Neg;
    Delete(Name, 1, 1);
  end;
  P.Neg := Neg;
  P.Kinds := [];
  P.Script := 0;
  for I := 0 to High(KindNames) do
    if KindNames[I].Name = Name then
      P.Kinds := KindNames[I].Kinds;
  if P.Kinds = [] then
    for I := 1 to High(ScriptNames) do
      if SameText(ScriptNames[I], Name) then
        P.Script := I;
  if (P.Kinds = []) and (P.Script = 0) then
    Fail('unknown property name after \P or \p');
  N := Length(FClasses[K].Parts);
  SetLength(FClasses[K].Parts, N + 1);
  FClasses[K].Parts[N] := P;
end;

{ the pattern's character at FAt, which goes after it }
function TRegexProgram.NextCode: LongInt;
var
  N: Integer;
begin
  Result := LongInt(ConvertToUtf32(FPattern, FAt, N));
  Inc(FAt, N);
end;

function HexOf(C: Char): Integer;
begin
  case C of
    '0'..'9': Result := Ord(C) - 48;
    'A'..'F': Result := Ord(C) - 55;
    'a'..'f': Result := Ord(C) - 87;
  else
    Result := -1;
  end;
end;

{ \C (FAt after it) as one character; -1: it is none }
function TRegexProgram.ReadEscape(C: Char): LongInt;
var
  N: Integer;
begin
  case C of
    'a': Result := 7;
    'e': Result := 27;
    'f': Result := 12;
    'n': Result := 10;
    'r': Result := 13;
    't': Result := 9;
    'c':
      begin
        if FAt > Length(FPattern) then
          Fail('\c at end of pattern');
        Result := Ord(UpCase(FPattern[FAt])) xor 64;
        Inc(FAt);
      end;
    'x', 'u':
      begin
        Result := 0;
        N := 0;
        if (FAt <= Length(FPattern)) and (FPattern[FAt] = '{') then
        begin
          Inc(FAt);
          while (FAt <= Length(FPattern)) and (HexOf(FPattern[FAt]) >= 0) and (N < 8) do
          begin
            Result := Result * 16 + HexOf(FPattern[FAt]);
            Inc(FAt);
            Inc(N);
          end;
          if (N = 0) or (FAt > Length(FPattern)) or (FPattern[FAt] <> '}') then
            Fail('malformed \x{} sequence');
          Inc(FAt);
        end
        else
          while (FAt <= Length(FPattern)) and (HexOf(FPattern[FAt]) >= 0) and (N < 2 + 2 * Ord(C = 'u')) do
          begin
            Result := Result * 16 + HexOf(FPattern[FAt]);
            Inc(FAt);
            Inc(N);
          end;
        if (Result > $10FFFF) or (Result < 0) then
          Fail('character value in \x{} or \o{} is too large');
      end;
    '0'..'7':
      begin
        Result := Ord(C) - 48;
        N := 1;
        while (FAt <= Length(FPattern)) and (FPattern[FAt] in ['0'..'7']) and (N < 3) do
        begin
          Result := Result * 8 + Ord(FPattern[FAt]) - 48;
          Inc(FAt);
          Inc(N);
        end;
      end;
  else
    if C in ['A'..'Z', 'a'..'z', '8', '9'] then
      Result := -1
    else if Ord(C) >= 128 then
    begin
      Dec(FAt);
      Result := NextCode;
    end
    else
      Result := Ord(C);
  end;
end;

{ [...], FAt after the [ }
function TRegexProgram.ReadClass(const Flags: TRegexFlags): Integer;
const
  Posix: array[0..13] of string = ('alpha', 'digit', 'alnum', 'upper', 'lower', 'space', 'blank', 'punct', 'print', 'graph', 'cntrl',
    'xdigit', 'word', 'ascii');
var
  Fold, First, Single, PNeg, Yes: Boolean;
  C: Char;
  A, B: LongInt;
  K, I, J, Start, P: Integer;
  Name: string;

  { a class's one character, or a short one such as \d taken in whole (Single False) }
  function Item: LongInt;
  var
    E: Char;
  begin
    Single := True;
    if FPattern[FAt] <> '\' then
      Exit(NextCode);
    Inc(FAt);
    if FAt > Length(FPattern) then
      Fail('\ at end of pattern');
    E := FPattern[FAt];
    Inc(FAt);
    case E of
      'd', 'D', 'w', 'W', 's', 'S', 'h', 'H', 'v', 'V':
        begin
          ClassShort(K, E);
          Single := False;
        end;
      'p', 'P':
        begin
          ClassProperty(K, E = 'P');
          Single := False;
        end;
      'b': Result := 8;
    else
      Result := ReadEscape(E);
      if Result < 0 then
        Result := Ord(E);
    end;
  end;

begin
  Start := FAt - 1;
  Fold := rfxIgnoreCase in Flags;
  K := NewClass;
  FClasses[K].Fold := Fold;
  if (FAt <= Length(FPattern)) and (FPattern[FAt] = '^') then
  begin
    FClasses[K].Neg := True;
    Inc(FAt);
  end;
  First := True;
  while True do
  begin
    if FAt > Length(FPattern) then
      Fail('missing terminating ] for character class', Start);
    C := FPattern[FAt];
    if (C = ']') and not First then
      Break;
    First := False;
    if (C = '[') and (FAt < Length(FPattern)) and (FPattern[FAt + 1] = ':') then
    begin
      P := Pos(':]', Copy(FPattern, FAt + 2, 12));
      if P > 0 then
      begin
        Name := Copy(FPattern, FAt + 2, P - 1);
        PNeg := (Name <> '') and (Name[1] = '^');
        if PNeg then
          Delete(Name, 1, 1);
        J := -1;
        for I := 0 to High(Posix) do
          if Posix[I] = Name then
            J := I;
        if J < 0 then
          Fail('unknown POSIX class name');
        for I := 0 to 127 do
        begin
          C := Chr(I);
          case J of
            0: Yes := C in ['A'..'Z', 'a'..'z'];
            1: Yes := C in ['0'..'9'];
            2: Yes := C in ['0'..'9', 'A'..'Z', 'a'..'z'];
            3: Yes := (C in ['A'..'Z']) or (Fold and (C in ['a'..'z']));
            4: Yes := (C in ['a'..'z']) or (Fold and (C in ['A'..'Z']));
            5: Yes := C in [#9..#13, ' '];
            6: Yes := C in [#9, ' '];
            7: Yes := (C > ' ') and (C < #127) and not (C in ['0'..'9', 'A'..'Z', 'a'..'z']);
            8: Yes := (C >= ' ') and (C < #127);
            9: Yes := (C > ' ') and (C < #127);
            10: Yes := (C < ' ') or (C = #127);
            11: Yes := C in ['0'..'9', 'A'..'F', 'a'..'f'];
            12: Yes := C in ['0'..'9', 'A'..'Z', 'a'..'z', '_'];
          else
            Yes := True;
          end;
          if Yes <> PNeg then
            SetLow(FClasses[K], I);
        end;
        if PNeg then
          FClasses[K].AllHigh := True;
        Inc(FAt, P + 3);
        Continue;
      end;
    end;
    if (C = '\') and (FAt < Length(FPattern)) and (FPattern[FAt + 1] in ['Q', 'E']) then
    begin
      { \Q...\E: as it stands }
      Yes := FPattern[FAt + 1] = 'Q';
      Inc(FAt, 2);
      if Yes then
        while (FAt <= Length(FPattern)) and (Copy(FPattern, FAt, 2) <> '\E') do
        begin
          A := NextCode;
          ClassAdd(K, A, A, Fold);
        end;
      Continue;
    end;
    A := Item;
    if not Single then
      Continue;
    B := A;
    if (FAt < Length(FPattern)) and (FPattern[FAt] = '-') and (FPattern[FAt + 1] <> ']') then
    begin
      Start := FAt;
      Inc(FAt);
      B := Item;
      if not Single then
      begin
        { [a-\d]: the - is one of them }
        ClassAdd(K, Ord('-'), Ord('-'), False);
        B := A;
      end
      else if B < A then
        Fail('range out of order in character class', Start);
    end;
    ClassAdd(K, A, B, Fold);
  end;
  Inc(FAt);
  Result := K;
end;

function TRegexProgram.ReadName(Close: Char): string;
var
  I: Integer;
begin
  I := FAt;
  while (I <= Length(FPattern)) and ((FPattern[I] in ['0'..'9', 'A'..'Z', 'a'..'z', '_', '-', '+']) or (Ord(FPattern[I]) >= 128)) do
    Inc(I);
  if (I > Length(FPattern)) or (FPattern[I] <> Close) or (I = FAt) then
    Fail('syntax error in subpattern name (missing terminator)');
  Result := Copy(FPattern, FAt, I - FAt);
  FAt := I + 1;
end;

{ a group named before or after here: -1 - its place in FNameRefs; a number: the group's }
function TRegexProgram.NameRef(const Name: string): Integer;
var
  N: Integer;
begin
  if TryStrToInt(Name, N) then
  begin
    if Name[1] = '-' then
      N := FGroups + 1 + N
    else if Name[1] = '+' then
      N := FGroups + N;
    if N < 0 then
      Fail('reference to non-existent subpattern');
    Exit(N);
  end;
  Result := -1 - Length(FNameRefs);
  SetLength(FNameRefs, Length(FNameRefs) + 1);
  FNameRefs[High(FNameRefs)] := Name;
end;

{ (?x): blanks and # comments passed over; (?#...) always }
procedure TRegexProgram.SkipExtended(const Flags: TRegexFlags);
begin
  while FAt <= Length(FPattern) do
  begin
    if (rfxExtended in Flags) and (FPattern[FAt] in [#9..#13, ' ']) then
      Inc(FAt)
    else if (rfxExtended in Flags) and (FPattern[FAt] = '#') then
      while (FAt <= Length(FPattern)) and (FPattern[FAt] <> #10) do
        Inc(FAt)
    else if Copy(FPattern, FAt, 3) = '(?#' then
    begin
      while (FAt <= Length(FPattern)) and (FPattern[FAt] <> ')') do
        Inc(FAt);
      if FAt > Length(FPattern) then
        Fail('missing ) after comment');
      Inc(FAt);
    end
    else
      Break;
  end;
end;

function TRegexProgram.ReadAlternatives(var Flags: TRegexFlags): Integer;
var
  N, Last: Integer;
begin
  N := ReadSequence(Flags);
  if (FAt > Length(FPattern)) or (FPattern[FAt] <> '|') then
    Exit(N);
  Result := NewNode(nkAlt);
  FNodes[Result].First := N;
  Last := N;
  while (FAt <= Length(FPattern)) and (FPattern[FAt] = '|') do
  begin
    Inc(FAt);
    N := ReadSequence(Flags);
    FNodes[Last].Next := N;
    Last := N;
  end;
end;

function TRegexProgram.ReadSequence(var Flags: TRegexFlags): Integer;
var
  N, Last: Integer;
begin
  Result := NewNode(nkSeq);
  Last := -1;
  while True do
  begin
    SkipExtended(Flags);
    if (FAt > Length(FPattern)) or (FPattern[FAt] in ['|', ')']) then
      Exit;
    N := ReadAtom(Flags);
    if N < 0 then
      Continue;
    N := ReadRepeat(N, Flags);
    if Last < 0 then
      FNodes[Result].First := N
    else
      FNodes[Last].Next := N;
    Last := N;
  end;
end;

function TRegexProgram.ReadRepeat(Atom: Integer; const Flags: TRegexFlags): Integer;
var
  Min, Max, I, How: Integer;
  Lazy: Boolean;

  function Number(out V: Integer): Boolean;
  begin
    V := 0;
    Result := False;
    while (I <= Length(FPattern)) and (FPattern[I] in ['0'..'9']) do
    begin
      V := V * 10 + Ord(FPattern[I]) - 48;
      if V > 65535 then
        Fail('number too big in {} quantifier');
      Inc(I);
      Result := True;
    end;
  end;

begin
  Result := Atom;
  while True do
  begin
    SkipExtended(Flags);
    if FAt > Length(FPattern) then
      Exit;
    case FPattern[FAt] of
      '*':
        begin
          Min := 0;
          Max := Endless;
          Inc(FAt);
        end;
      '+':
        begin
          Min := 1;
          Max := Endless;
          Inc(FAt);
        end;
      '?':
        begin
          Min := 0;
          Max := 1;
          Inc(FAt);
        end;
      '{':
        begin
          I := FAt + 1;
          if not Number(Min) then
            Exit;
          Max := Min;
          if (I <= Length(FPattern)) and (FPattern[I] = ',') then
          begin
            Inc(I);
            if not Number(Max) then
              Max := Endless;
          end;
          if (I > Length(FPattern)) or (FPattern[I] <> '}') then
            Exit; { a { as it stands }
          if Max < Min then
            Fail('numbers out of order in {} quantifier');
          FAt := I + 1;
        end;
    else
      Exit;
    end;
    Lazy := rfxUngreedy in Flags;
    How := Ord(Lazy);
    if FAt <= Length(FPattern) then
      if FPattern[FAt] = '?' then
      begin
        How := Ord(not Lazy);
        Inc(FAt);
      end
      else if FPattern[FAt] = '+' then
      begin
        How := 2;
        Inc(FAt);
      end;
    I := NewNode(nkRepeat, Min, Max, How);
    FNodes[I].First := Result;
    Result := I;
  end;
end;

{ (..., FAt after the ( }
function TRegexProgram.ReadGroup(var Flags: TRegexFlags): Integer;
var
  Start, N, K: Integer;
  Inner: TRegexFlags;
  Name, S: string;
  On_: Boolean;
  Q: Char;

  procedure Close;
  begin
    if (FAt > Length(FPattern)) or (FPattern[FAt] <> ')') then
      Fail('missing closing parenthesis', Start);
    Inc(FAt);
  end;

  function Sub(Kind, A: Integer): Integer;
  begin
    Result := NewNode(Kind, A);
    K := ReadAlternatives(Inner);
    FNodes[Result].First := K;
    Close;
  end;

  function Capture(const AName: string): Integer;
  var
    G, I: Integer;
  begin
    Inc(FGroups);
    G := FGroups;
    SetLength(FNames, G + 1);
    if AName <> '' then
      for I := 1 to G - 1 do
        if FNames[I] = AName then
          Fail('two named subpatterns have the same name');
    FNames[G] := AName;
    Result := Sub(nkGroup, G);
  end;

begin
  Start := FAt - 1;
  Inner := Flags;
  if (FAt <= Length(FPattern)) and (FPattern[FAt] = '*') then
  begin
    { (*FAIL), (*F) }
    K := Pos(')', Copy(FPattern, FAt, 20));
    Name := Copy(FPattern, FAt + 1, K - 2);
    if (Name <> 'FAIL') and (Name <> 'F') then
      Fail('(*VERB) not recognized or malformed');
    Inc(FAt, K);
    Exit(NewNode(nkFail));
  end;
  if (FAt > Length(FPattern)) or (FPattern[FAt] <> '?') then
  begin
    if rfxNoCapture in Flags then
      Exit(Sub(nkSeq, 0));
    Exit(Capture(''));
  end;
  Inc(FAt);
  S := Copy(FPattern, FAt, 2);
  Q := #0;
  if S <> '' then
    Q := S[1];
  case Q of
    ':':
      begin
        Inc(FAt);
        Exit(Sub(nkSeq, 0));
      end;
    '|':
      Fail('(?| is not supported');
    '=':
      begin
        Inc(FAt);
        Exit(Sub(nkLook, 0));
      end;
    '!':
      begin
        Inc(FAt);
        Exit(Sub(nkLook, 1));
      end;
    '>':
      begin
        Inc(FAt);
        Exit(Sub(nkAtomic, 0));
      end;
    '<':
      begin
        if S = '<=' then
        begin
          Inc(FAt, 2);
          Exit(Sub(nkLook, 2));
        end;
        if S = '<!' then
        begin
          Inc(FAt, 2);
          Exit(Sub(nkLook, 3));
        end;
        Inc(FAt);
        Name := ReadName('>');
        Exit(Capture(Name));
      end;
    '''':
      begin
        Inc(FAt);
        Name := ReadName('''');
        Exit(Capture(Name));
      end;
    'P':
      begin
        Inc(FAt, 2);
        if S = 'P<' then
        begin
          Name := ReadName('>');
          Exit(Capture(Name));
        end;
        if S = 'P=' then
          Exit(NewNode(nkBack, NameRef(ReadName(')')), Ord(rfxIgnoreCase in Flags)));
        if S = 'P>' then
          Exit(NewNode(nkCall, NameRef(ReadName(')'))));
        Fail('unrecognized character after (?P');
      end;
    '&':
      begin
        Inc(FAt);
        Exit(NewNode(nkCall, NameRef(ReadName(')'))));
      end;
    'R':
      begin
        Inc(FAt);
        Close;
        Exit(NewNode(nkCall, 0));
      end;
    '0'..'9', '+':
      Exit(NewNode(nkCall, NameRef(ReadName(')'))));
    '(':
      begin
        { a condition: a group's number or name }
        Inc(FAt);
        if (FAt <= Length(FPattern)) and (FPattern[FAt] = '<') then
        begin
          Inc(FAt);
          Name := ReadName('>');
          Close;
        end
        else if (FAt <= Length(FPattern)) and (FPattern[FAt] = '''') then
        begin
          Inc(FAt);
          Name := ReadName('''');
          Close;
        end
        else if (FAt <= Length(FPattern)) and (FPattern[FAt] = '?') then
          Fail('assertions as conditions are not supported')
        else
          Name := ReadName(')');
        Result := NewNode(nkCond, NameRef(Name));
        N := ReadSequence(Inner);
        FNodes[Result].First := N;
        if (FAt <= Length(FPattern)) and (FPattern[FAt] = '|') then
        begin
          Inc(FAt);
          K := ReadSequence(Inner);
          FNodes[N].Next := K;
          if (FAt <= Length(FPattern)) and (FPattern[FAt] = '|') then
            Fail('conditional group contains more than two branches');
        end;
        Close;
        Exit;
      end;
  end;
  if (Q = '-') and (Length(S) = 2) and (S[2] in ['0'..'9']) then
    Exit(NewNode(nkCall, NameRef(ReadName(')'))));
  { (?i), (?i-s:...) }
  On_ := True;
  while FAt <= Length(FPattern) do
  begin
    Q := FPattern[FAt];
    Inc(FAt);
    case Q of
      '-': On_ := False;
      '^': Inner := Inner - [rfxIgnoreCase, rfxMultiLine, rfxDotAll, rfxExtended, rfxNoCapture];
      'i': if On_ then Include(Inner, rfxIgnoreCase) else Exclude(Inner, rfxIgnoreCase);
      'm': if On_ then Include(Inner, rfxMultiLine) else Exclude(Inner, rfxMultiLine);
      's': if On_ then Include(Inner, rfxDotAll) else Exclude(Inner, rfxDotAll);
      'x': if On_ then Include(Inner, rfxExtended) else Exclude(Inner, rfxExtended);
      'n': if On_ then Include(Inner, rfxNoCapture) else Exclude(Inner, rfxNoCapture);
      'U': if On_ then Include(Inner, rfxUngreedy) else Exclude(Inner, rfxUngreedy);
      ')':
        begin
          { to the end of the group this is in }
          Flags := Inner;
          Exit(-1);
        end;
      ':': Exit(Sub(nkSeq, 0));
    else
      Fail('unrecognized character after (? or (?-', FAt - 1);
    end;
  end;
  Fail('missing closing parenthesis', Start);
  Result := -1;
end;

function TRegexProgram.ReadAtom(var Flags: TRegexFlags): Integer;
var
  C, Q: Char;
  Fold, N, K, V, Save: Integer;
  Code: LongInt;
  Name: string;

  function Character_(Code: LongInt): Integer;
  begin
    { (one that has no other case needs no folding) }
    if (Fold <> 0) and (CodeLower(Code) = Code) and (CodeUpper(Code) = Code) then
      Result := NewNode(nkChar, Code, 0)
    else if Fold <> 0 then
      Result := NewNode(nkChar, CodeLower(Code), 1)
    else
      Result := NewNode(nkChar, Code, 0);
  end;

begin
  Fold := Ord(rfxIgnoreCase in Flags);
  C := FPattern[FAt];
  case C of
    '(':
      begin
        Inc(FAt);
        Exit(ReadGroup(Flags));
      end;
    '[':
      begin
        Inc(FAt);
        Exit(NewNode(nkClass, ReadClass(Flags)));
      end;
    '.':
      begin
        Inc(FAt);
        Exit(NewNode(nkAny, Ord(rfxDotAll in Flags)));
      end;
    '^':
      begin
        Inc(FAt);
        if rfxMultiLine in Flags then
          Exit(NewNode(nkAssert, asLineStart));
        Exit(NewNode(nkAssert, asStart));
      end;
    '$':
      begin
        Inc(FAt);
        if rfxMultiLine in Flags then
          Exit(NewNode(nkAssert, asLineEnd));
        Exit(NewNode(nkAssert, asEndNL));
      end;
    '*', '+', '?':
      Fail('nothing to repeat');
  end;
  if C <> '\' then
    Exit(Character_(NextCode));
  Inc(FAt);
  if FAt > Length(FPattern) then
    Fail('\ at end of pattern');
  C := FPattern[FAt];
  Inc(FAt);
  case C of
    'd', 'D', 'w', 'W', 's', 'S', 'h', 'H', 'v', 'V':
      begin
        K := NewClass;
        ClassShort(K, C);
        Exit(NewNode(nkClass, K));
      end;
    'p', 'P':
      begin
        K := NewClass;
        FClasses[K].Fold := Fold <> 0;
        ClassProperty(K, C = 'P');
        Exit(NewNode(nkClass, K));
      end;
    'N': Exit(NewNode(nkAny, 0));
    'A': Exit(NewNode(nkAssert, asStart));
    'Z': Exit(NewNode(nkAssert, asEndNL));
    'z': Exit(NewNode(nkAssert, asEnd));
    'G': Exit(NewNode(nkAssert, asFrom));
    'b': Exit(NewNode(nkAssert, asWord));
    'B': Exit(NewNode(nkAssert, asNotWord));
    'K': Exit(NewNode(nkKeep));
    'R':
      begin
        { a line's end, CR LF as one }
        K := NewClass;
        ClassShort(K, 'v');
        Result := NewNode(nkAtomic);
        N := NewNode(nkAlt);
        FNodes[Result].First := N;
        V := NewNode(nkSeq);
        FNodes[N].First := V;
        N := NewNode(nkChar, 13);
        FNodes[V].First := N;
        K := NewNode(nkClass, K);
        FNodes[V].Next := K;
        K := NewNode(nkChar, 10);
        FNodes[N].Next := K;
        Exit;
      end;
    'X':
      begin
        { a character and the marks on it }
        Result := NewNode(nkAtomic);
        N := NewNode(nkSeq);
        FNodes[Result].First := N;
        V := NewNode(nkAny, 1);
        FNodes[N].First := V;
        K := NewClass;
        SetLength(FClasses[K].Parts, 1);
        FClasses[K].Parts[0].Kinds := [TUnicodeCategory.ucCombiningMark, TUnicodeCategory.ucEnclosingMark, TUnicodeCategory.ucNonSpacingMark];
        N := NewNode(nkRepeat, 0, Endless, 0);
        FNodes[V].Next := N;
        K := NewNode(nkClass, K);
        FNodes[N].First := K;
        Exit;
      end;
    'Q':
      begin
        { as it stands, to \E }
        Result := NewNode(nkSeq);
        V := -1;
        while (FAt <= Length(FPattern)) and (Copy(FPattern, FAt, 2) <> '\E') do
        begin
          N := Character_(NextCode);
          if V < 0 then
            FNodes[Result].First := N
          else
            FNodes[V].Next := N;
          V := N;
        end;
        Inc(FAt, 2);
        { (a repetition after it is its last character's) }
        if (V >= 0) and (FAt <= Length(FPattern)) then
        begin
          K := NewNode(nkEmpty);
          FNodes[K] := FNodes[V];
          Save := ReadRepeat(K, Flags);
          if Save <> K then
            FNodes[V] := FNodes[Save];
        end;
        Exit;
      end;
    'E': Exit(-1);
    'k', 'g':
      begin
        if FAt > Length(FPattern) then
          Fail('\k is not followed by a braced, angle-bracketed, or quoted name');
        Q := FPattern[FAt];
        if (C = 'g') and (Q in ['0'..'9', '-']) then
        begin
          N := FAt;
          Inc(FAt);
          while (FAt <= Length(FPattern)) and (FPattern[FAt] in ['0'..'9']) do
            Inc(FAt);
          Exit(NewNode(nkBack, NameRef(Copy(FPattern, N, FAt - N)), Fold));
        end;
        Inc(FAt);
        case Q of
          '{': Name := ReadName('}');
          '<': Name := ReadName('>');
          '''': Name := ReadName('''');
        else
          Fail('\k is not followed by a braced, angle-bracketed, or quoted name');
        end;
        { \g<name> calls the group; with braces it is what the group took }
        if (C = 'g') and (Q <> '{') then
          Exit(NewNode(nkCall, NameRef(Name)));
        Exit(NewNode(nkBack, NameRef(Name), Fold));
      end;
    '1'..'9':
      begin
        Save := FAt;
        V := Ord(C) - 48;
        while (FAt <= Length(FPattern)) and (FPattern[FAt] in ['0'..'9']) and (V < 1000) do
        begin
          V := V * 10 + Ord(FPattern[FAt]) - 48;
          Inc(FAt);
        end;
        if (V < 10) or (V <= FGroups) then
          Exit(NewNode(nkBack, V, Fold));
        FAt := Save;
      end;
  end;
  Code := ReadEscape(C);
  if Code < 0 then
    Fail('unrecognized character follows \', FAt - 1);
  Result := Character_(Code);
end;

{ the tree as instructions }

function TRegexProgram.Emit(Op: Integer; A: Integer; B: Integer; C: Integer; D: Integer): Integer;
begin
  if FCodeCount = Length(FCode) then
    SetLength(FCode, FCodeCount * 2 + 32);
  Result := FCodeCount;
  FCode[Result].Op := Op;
  FCode[Result].A := A;
  FCode[Result].B := B;
  FCode[Result].C := C;
  FCode[Result].D := D;
  Inc(FCodeCount);
end;

function TRegexProgram.GroupByRef(A: Integer): Integer;
begin
  Result := A;
  if A < 0 then
    Result := GroupIndex(FNameRefs[-1 - A]);
  if (Result < 0) or (Result > FGroups) then
    Fail('reference to non-existent subpattern', Length(FPattern));
end;

{ how many characters a node takes, at least and at most }
procedure TRegexProgram.Lengths(N: Integer; out Min, Max: Integer; Depth: Integer);
var
  C, A, B: Integer;
begin
  Min := 0;
  Max := 0;
  if Depth > 200 then
  begin
    Max := Endless;
    Exit;
  end;
  case FNodes[N].Kind of
    nkChar, nkAny, nkClass:
      begin
        Min := 1;
        Max := 1;
      end;
    nkSeq, nkGroup, nkAtomic:
      begin
        C := FNodes[N].First;
        while C >= 0 do
        begin
          Lengths(C, A, B, Depth + 1);
          Min := Min + A;
          if (B = Endless) or (Max = Endless) then
            Max := Endless
          else
            Max := Max + B;
          C := FNodes[C].Next;
        end;
      end;
    nkAlt, nkCond:
      begin
        C := FNodes[N].First;
        Min := Endless;
        while C >= 0 do
        begin
          Lengths(C, A, B, Depth + 1);
          if A < Min then
            Min := A;
          if B > Max then
            Max := B;
          C := FNodes[C].Next;
        end;
        if (FNodes[N].Kind = nkCond) and (FNodes[FNodes[N].First].Next < 0) then
          Min := 0;
      end;
    nkRepeat:
      begin
        Lengths(FNodes[N].First, A, B, Depth + 1);
        Min := A * FNodes[N].A;
        if (B = Endless) or ((FNodes[N].B = Endless) and (B > 0)) then
          Max := Endless
        else if B > 0 then
          Max := B * FNodes[N].B;
      end;
    nkBack, nkCall:
      Max := Endless;
  end;
end;

procedure TRegexProgram.EmitNode(N: Integer);
var
  K, C, P, Q, R, Min, Max: Integer;
  Jumps: array of Integer;
  S: string;
begin
  while (FNodes[N].Kind = nkSeq) and (FNodes[N].First >= 0) and (FNodes[FNodes[N].First].Next < 0) do
    N := FNodes[N].First;
  K := FNodes[N].Kind;
  case K of
    nkChar:
      if FNodes[N].B <> 0 then
        Emit(opFold, FNodes[N].A)
      else
      begin
        S := ConvertFromUtf32(UCS4Char(FNodes[N].A));
        SetLength(FTexts, Length(FTexts) + 1);
        FTexts[High(FTexts)] := S;
        Emit(opText, High(FTexts), Length(S));
      end;
    nkAny:
      if FNodes[N].A <> 0 then
        Emit(opAll)
      else
        Emit(opAny);
    nkClass: Emit(opClass, FNodes[N].A);
    nkSeq:
      begin
        C := FNodes[N].First;
        while C >= 0 do
        begin
          { characters side by side: one text }
          if (FNodes[C].Kind = nkChar) and (FNodes[C].B = 0) then
          begin
            S := '';
            while (C >= 0) and (FNodes[C].Kind = nkChar) and (FNodes[C].B = 0) do
            begin
              S := S + ConvertFromUtf32(UCS4Char(FNodes[C].A));
              C := FNodes[C].Next;
            end;
            SetLength(FTexts, Length(FTexts) + 1);
            FTexts[High(FTexts)] := S;
            Emit(opText, High(FTexts), Length(S));
            Continue;
          end;
          EmitNode(C);
          C := FNodes[C].Next;
        end;
      end;
    nkAlt:
      begin
        Jumps := nil;
        C := FNodes[N].First;
        while C >= 0 do
        begin
          P := -1;
          if FNodes[C].Next >= 0 then
            P := Emit(opSplit);
          EmitNode(C);
          if P >= 0 then
          begin
            SetLength(Jumps, Length(Jumps) + 1);
            Jumps[High(Jumps)] := Emit(opJump);
            FCode[P].A := P + 1;
            FCode[P].B := FCodeCount;
          end;
          C := FNodes[C].Next;
        end;
        for P in Jumps do
          FCode[P].A := FCodeCount;
      end;
    nkGroup:
      begin
        P := Emit(opSave, FNodes[N].A * 2);
        FGroupCode[FNodes[N].A] := P;
        EmitNode(FNodes[N].First);
        Emit(opSave, FNodes[N].A * 2 + 1);
        { where a call of the group ends }
        FCode[P].B := FCodeCount;
      end;
    nkRepeat:
      begin
        C := FNodes[N].First;
        while (FNodes[C].Kind = nkSeq) and (FNodes[C].First >= 0) and (FNodes[FNodes[C].First].Next < 0) do
          C := FNodes[C].First;
        if FNodes[C].Kind in [nkChar, nkAny, nkClass] then
        begin
          Emit(opMany, 0, FNodes[N].C, FNodes[N].A, FNodes[N].B);
          EmitNode(C);
          Exit;
        end;
        P := -1;
        if FNodes[N].C = 2 then
          P := Emit(opAtomic);
        if (FNodes[N].A = 0) and (FNodes[N].B = 1) then
        begin
          Q := Emit(opSplit);
          EmitNode(C);
          if FNodes[N].C = 1 then
          begin
            FCode[Q].A := FCodeCount;
            FCode[Q].B := Q + 1;
          end
          else
          begin
            FCode[Q].A := Q + 1;
            FCode[Q].B := FCodeCount;
          end;
        end
        else if FNodes[N].B > 0 then
        begin
          R := FLoops;
          Inc(FLoops, 2);
          Emit(opLoopStart, R);
          Q := Emit(opLoop, R, FNodes[N].C, FNodes[N].A, FNodes[N].B);
          { where it goes on afterwards }
          R := Emit(opNop);
          EmitNode(C);
          Emit(opJump, Q);
          FCode[R].A := FCodeCount;
        end;
        if P >= 0 then
          FCode[P].B := FCodeCount;
      end;
    nkAssert: Emit(opAssert, FNodes[N].A);
    nkLook:
      begin
        Min := 0;
        Max := 0;
        if FNodes[N].A >= 2 then
          Lengths(FNodes[N].First, Min, Max);
        P := Emit(opLook, FNodes[N].A, 0, Min, Max);
        EmitNode(FNodes[N].First);
        FCode[P].B := FCodeCount;
        Emit(opNop);
      end;
    nkAtomic:
      begin
        P := Emit(opAtomic);
        EmitNode(FNodes[N].First);
        FCode[P].B := FCodeCount;
        Emit(opNop);
      end;
    nkBack: Emit(opBack, GroupByRef(FNodes[N].A), FNodes[N].B);
    nkCall: Emit(opCall, GroupByRef(FNodes[N].A));
    nkCond:
      begin
        P := Emit(opCond, GroupByRef(FNodes[N].A));
        C := FNodes[N].First;
        EmitNode(C);
        Q := Emit(opJump);
        FCode[P].B := FCodeCount;
        if FNodes[C].Next >= 0 then
          EmitNode(FNodes[C].Next);
        FCode[Q].A := FCodeCount;
      end;
    nkKeep: Emit(opSave, 0);
    nkFail: Emit(opFail);
  end;
end;

constructor TRegexProgram.Create(const Pattern: string; Flags: TRegexFlags);
var
  Root: Integer;
  F: TRegexFlags;
begin
  inherited Create;
  FPattern := Pattern;
  FFlags := Flags;
  SetLength(FNames, 1);
  FAt := 1;
  F := Flags;
  Root := ReadAlternatives(F);
  if FAt <= Length(FPattern) then
    Fail('unmatched closing parenthesis');
  SetLength(FGroupCode, FGroups + 1);
  FLoops := (FGroups + 1) * 2;
  EmitNode(Root);
  Emit(opMatch);
  SetLength(FRegs, FLoops);
  { the tree is done with }
  FNodes := nil;
end;

function TRegexProgram.GroupIndex(const Name: string): Integer;
var
  I: Integer;
begin
  for I := 1 to FGroups do
    if FNames[I] = Name then
      Exit(I);
  Result := -1;
end;

function TRegexProgram.GroupName(Index: Integer): string;
begin
  if (Index >= 1) and (Index <= FGroups) then
    Result := FNames[Index]
  else
    Result := '';
end;

{ the match }

{ the character at P, N bytes long; what is no UTF-8 is a character of its own (above Unicode's) }
function TRegexProgram.CharAt(P: Integer; out N: Integer): LongInt;
var
  B: LongInt;
  I: Integer;
begin
  B := FText[P];
  N := 1;
  if B < $80 then
    Exit(B);
  if (B >= $C2) and (B < $E0) then
  begin
    N := 2;
    Result := B and $1F;
  end
  else if (B >= $E0) and (B < $F0) then
  begin
    N := 3;
    Result := B and $0F;
  end
  else if (B >= $F0) and (B < $F5) then
  begin
    N := 4;
    Result := B and 7;
  end
  else
    Exit($110000 + B);
  if P + N > FLen then
  begin
    N := 1;
    Exit($110000 + B);
  end;
  for I := 1 to N - 1 do
  begin
    if FText[P + I] and $C0 <> $80 then
    begin
      N := 1;
      Exit($110000 + B);
    end;
    Result := (Result shl 6) or (FText[P + I] and $3F);
  end;
end;

{ where the character before P starts }
function TRegexProgram.Before(P: Integer): Integer;
var
  N: Integer;
begin
  Result := P - 1;
  while (Result > 0) and (P - Result < 4) and (FText[Result] and $C0 = $80) do
    Dec(Result);
  CharAt(Result, N);
  if Result + N <> P then
    Result := P - 1;
end;

function TRegexProgram.InClass(const K: TRegexClass; C: LongInt): Boolean;

  function Has(C: LongInt): Boolean;
  var
    I: Integer;
    Yes: Boolean;
  begin
    if C < 128 then
    begin
      if K.Low[C shr 5] and (LongWord(1) shl (C and 31)) <> 0 then
        Exit(True);
    end
    else
    begin
      if K.AllHigh then
        Exit(True);
      I := 0;
      while I < Length(K.High) do
      begin
        if (C >= K.High[I]) and (C <= K.High[I + 1]) then
          Exit(True);
        Inc(I, 2);
      end;
    end;
    for I := 0 to High(K.Parts) do
    begin
      if K.Parts[I].Script > 0 then
        Yes := InScript(C, K.Parts[I].Script)
      else
        Yes := CodeIn(C, K.Parts[I].Kinds);
      if Yes <> K.Parts[I].Neg then
        Exit(True);
    end;
    Result := False;
  end;

var
  D: LongInt;
begin
  if (C < 128) and (Length(K.Parts) = 0) and not (K.Fold and (Length(K.High) > 0)) then
    Exit((K.Low[C shr 5] and (LongWord(1) shl (C and 31)) <> 0) <> K.Neg);
  Result := Has(C);
  if not Result and K.Fold then
  begin
    D := CodeLower(C);
    if D <> C then
      Result := Has(D);
    if not Result then
    begin
      D := CodeUpper(C);
      if D <> C then
        Result := Has(D);
    end;
  end;
  Result := Result <> K.Neg;
end;

{ one character by the instruction I at P: the place after it, or -1 }
function TRegexProgram.One(const I: TRegexInst; P: Integer): Integer;
var
  N, K: Integer;
  C: LongInt;
  T: PByte;
begin
  if P >= FLen then
    Exit(-1);
  case I.Op of
    opText:
      begin
        if P + I.B > FLen then
          Exit(-1);
        T := PByte(PChar(FTexts[I.A]));
        for K := 0 to I.B - 1 do
          if FText[P + K] <> T[K] then
            Exit(-1);
        Result := P + I.B;
      end;
    opAny:
      begin
        if FText[P] = 10 then
          Exit(-1);
        if FText[P] < 128 then
          Exit(P + 1);
        CharAt(P, N);
        Result := P + N;
      end;
    opAll:
      begin
        if FText[P] < 128 then
          Exit(P + 1);
        CharAt(P, N);
        Result := P + N;
      end;
    opClass:
      begin
        C := CharAt(P, N);
        if not InClass(FClasses[I.A], C) then
          Exit(-1);
        Result := P + N;
      end;
  else
    { opFold }
    C := CharAt(P, N);
    if (C = I.A) or (CodeLower(C) = I.A) or (CodeUpper(C) = I.A) or ((C >= 128) and (CodeLower(CodeUpper(C)) = I.A)) then
      Result := P + N
    else
      Result := -1;
  end;
end;

procedure TRegexProgram.Push(Kind, A, B, C: Integer);
begin
  if FTop = Length(FStack) then
  begin
    if FTop >= MaxTries then
      raise ERegexError.Create('match limit exceeded');
    SetLength(FStack, FTop * 2 + 64);
  end;
  FStack[FTop].Kind := Kind;
  FStack[FTop].A := A;
  FStack[FTop].B := B;
  FStack[FTop].C := C;
  Inc(FTop);
end;

procedure TRegexProgram.SetReg(R, V: Integer);
begin
  Push(tyReg, R, FRegs[R], 0);
  FRegs[R] := V;
end;

{ back to how it was when the stack was Base high }
procedure TRegexProgram.Undo(Base: Integer);
begin
  while FTop > Base do
  begin
    Dec(FTop);
    if FStack[FTop].Kind = tyReg then
      FRegs[FStack[FTop].A] := FStack[FTop].B;
  end;
end;

{ the other ways above Base given up, the registers' old values kept }
procedure TRegexProgram.Keep(Base: Integer);
var
  I, N: Integer;
begin
  N := Base;
  for I := Base to FTop - 1 do
    if FStack[I].Kind = tyReg then
    begin
      FStack[N] := FStack[I];
      Inc(N);
    end;
  FTop := N;
end;

function TRegexProgram.WordAt(P: Integer): Boolean;
begin
  Result := (P >= 0) and (P < FLen) and (Chr(FText[P]) in ['0'..'9', 'A'..'Z', 'a'..'z', '_']);
end;

function TRegexProgram.Holds(What, P: Integer): Boolean;
begin
  case What of
    asLineStart: Result := (P = 0) or ((FText[P - 1] = 10) and (P < FLen));
    asStart: Result := P = 0;
    asLineEnd: Result := (P = FLen) or (FText[P] = 10);
    asEndNL: Result := (P = FLen) or ((P = FLen - 1) and (FText[P] = 10));
    asEnd: Result := P = FLen;
    asWord: Result := WordAt(P - 1) <> WordAt(P);
    asNotWord: Result := WordAt(P - 1) = WordAt(P);
  else
    Result := P = FFrom;
  end;
end;

{ from the instruction Pc at P until the instruction Stop is reached: the place there, or -1.  The ways not tried yet are
  those above Base on the stack; Pc -1: the next of them (the last result would not do) }
function TRegexProgram.Run(Pc, P, Stop, Base: Integer): Integer;
var
  N, K, Q, Count, A, B: Integer;
  Ok: Boolean;
  Old: array of Integer;
  T: TRegexTry;
  C, D: LongInt;
begin
  Inc(FDepth);
  if FDepth > MaxDepth then
  begin
    FDepth := 0;
    raise ERegexError.Create('recursion limit exceeded');
  end;
  while True do
  begin
    if Pc = Stop then
    begin
      Dec(FDepth);
      Exit(P);
    end;
    Inc(FSteps);
    if FSteps > MaxSteps then
      raise ERegexError.Create('match limit exceeded');
    Ok := Pc >= 0;
    if Ok then
    case FCode[Pc].Op of
      opText, opFold, opAny, opAll, opClass:
        begin
          P := One(FCode[Pc], P);
          Ok := P >= 0;
          Inc(Pc);
        end;
      opJump: Pc := FCode[Pc].A;
      opNop: Inc(Pc);
      opSplit:
        begin
          Push(tyBranch, FCode[Pc].B, P, 0);
          Pc := FCode[Pc].A;
        end;
      opSave:
        begin
          SetReg(FCode[Pc].A, P);
          Inc(Pc);
        end;
      opMany:
        begin
          Count := 0;
          K := FCode[Pc].D;
          if FCode[Pc].B = 1 then
            K := FCode[Pc].C;
          Q := P;
          N := P;
          while Count < K do
          begin
            A := One(FCode[Pc + 1], P);
            if A < 0 then
              Break;
            P := A;
            Inc(Count);
            if Count = FCode[Pc].C then
              Q := P;
          end;
          Ok := Count >= FCode[Pc].C;
          if Ok then
          begin
            if FCode[Pc].B = 1 then
            begin
              if Count < FCode[Pc].D then
                Push(tyLazy, Pc, P, Count);
            end
            else if (FCode[Pc].B = 0) and (P > Q) then
              Push(tyGreedy, Pc + 2, Q, P);
            Inc(Pc, 2);
          end;
        end;
      opLoopStart:
        begin
          SetReg(FCode[Pc].A, 0);
          SetReg(FCode[Pc].A + 1, -1);
          Inc(Pc);
        end;
      opLoop:
        begin
          A := FCode[Pc].A;
          Count := FRegs[A];
          if Count < FCode[Pc].C then
          begin
            { (a round that takes nothing: the rest would too) }
            if (Count > 0) and (FRegs[A + 1] = P) then
              Pc := FCode[Pc + 1].A
            else
            begin
              SetReg(A, Count + 1);
              SetReg(A + 1, P);
              Inc(Pc, 2);
            end;
          end
          else if (Count >= FCode[Pc].D) or ((Count > 0) and (FRegs[A + 1] = P)) then
            Pc := FCode[Pc + 1].A
          else if FCode[Pc].B = 1 then
          begin
            Push(tyLoop, Pc, P, 0);
            Pc := FCode[Pc + 1].A;
          end
          else
          begin
            Push(tyBranch, FCode[Pc + 1].A, P, 0);
            SetReg(A, Count + 1);
            SetReg(A + 1, P);
            Inc(Pc, 2);
          end;
        end;
      opAtomic:
        begin
          K := FTop;
          P := Run(Pc + 1, P, FCode[Pc].B, K);
          Ok := P >= 0;
          if Ok then
          begin
            Keep(K);
            Pc := FCode[Pc].B;
          end;
        end;
      opLook:
        begin
          K := FTop;
          A := FCode[Pc].A;
          if A < 2 then
            Q := Run(Pc + 1, P, FCode[Pc].B, K)
          else
          begin
            { behind: from each place it could start at, as long as it ends here }
            Q := -1;
            N := P;
            Count := 0;
            while (Count < FCode[Pc].C) and (N > 0) do
            begin
              N := Before(N);
              Inc(Count);
            end;
            while Count >= FCode[Pc].C do
            begin
              Q := Run(Pc + 1, N, FCode[Pc].B, K);
              while (Q >= 0) and (Q <> P) do
                Q := Run(-1, 0, FCode[Pc].B, K);
              if (Q = P) or (N = 0) or (Count >= FCode[Pc].D) then
                Break;
              Undo(K);
              N := Before(N);
              Inc(Count);
            end;
          end;
          Ok := (Q >= 0) = not Odd(A);
          if Odd(A) or not Ok then
            Undo(K)
          else
            Keep(K);
          if Ok then
            Pc := FCode[Pc].B + 1;
        end;
      opBack:
        begin
          A := FRegs[FCode[Pc].A * 2];
          B := FRegs[FCode[Pc].A * 2 + 1];
          Ok := (A >= 0) and (B >= A);
          if Ok then
            if FCode[Pc].B = 0 then
            begin
              Ok := P + B - A <= FLen;
              while Ok and (A < B) do
              begin
                Ok := FText[A] = FText[P];
                Inc(A);
                Inc(P);
              end;
            end
            else
              while Ok and (A < B) do
              begin
                Ok := P < FLen;
                if Ok then
                begin
                  C := CharAt(A, N);
                  Inc(A, N);
                  D := CharAt(P, N);
                  Inc(P, N);
                  Ok := (C = D) or (CodeLower(C) = CodeLower(D)) or (CodeUpper(C) = CodeUpper(D));
                end;
              end;
          Inc(Pc);
        end;
      opCall:
        begin
          { the group's (or the whole) pattern here; what it notes is forgotten }
          Old := Copy(FRegs);
          K := FTop;
          A := FCode[Pc].A;
          if A = 0 then
            P := Run(0, P, FCodeCount - 1, K)
          else
            P := Run(FGroupCode[A], P, FCode[FGroupCode[A]].B, K);
          FTop := K;
          for N := 0 to High(Old) do
            FRegs[N] := Old[N];
          Ok := P >= 0;
          Inc(Pc);
        end;
      opCond:
        if FRegs[FCode[Pc].A * 2 + 1] >= 0 then
          Inc(Pc)
        else
          Pc := FCode[Pc].B;
      opAssert:
        begin
          Ok := Holds(FCode[Pc].A, P);
          Inc(Pc);
        end;
    else
      Ok := False;
    end;
    { back to the last way not tried }
    while not Ok do
    begin
      if FTop = Base then
      begin
        Dec(FDepth);
        Exit(-1);
      end;
      Dec(FTop);
      T := FStack[FTop];
      case T.Kind of
        tyReg: FRegs[T.A] := T.B;
        tyBranch:
          begin
            Pc := T.A;
            P := T.B;
            Ok := True;
          end;
        tyGreedy:
          begin
            { one character fewer; where a text follows, to where it may start }
            P := Before(T.C);
            if FCode[T.A].Op = opText then
            begin
              N := Ord(FTexts[FCode[T.A].A][1]);
              while (P > T.B) and (FText[P] <> N) do
                P := Before(P);
            end;
            if P > T.B then
              Push(tyGreedy, T.A, T.B, P);
            if P >= T.B then
            begin
              Pc := T.A;
              Ok := True;
            end;
          end;
        tyLazy:
          begin
            P := One(FCode[T.A + 1], T.B);
            if P >= 0 then
            begin
              if T.C + 1 < FCode[T.A].D then
                Push(tyLazy, T.A, P, T.C + 1);
              Pc := T.A + 2;
              Ok := True;
            end;
          end;
        tyLoop:
          begin
            A := FCode[T.A].A;
            P := T.B;
            SetReg(A, FRegs[A] + 1);
            SetReg(A + 1, P);
            Pc := T.A + 2;
            Ok := True;
          end;
      end;
    end;
  end;
end;

function TRegexProgram.Find(Text: PChar; Len, From: Integer; out Spans: TRegexSpans; NotEmpty: Boolean): Boolean;
var
  P, I, N, E: Integer;
  First: Integer;
begin
  Result := False;
  Spans := nil;
  if (From < 0) or (From > Len) then
    Exit;
  FText := PByte(Text);
  FLen := Len;
  FFrom := From;
  NotEmpty := NotEmpty or (rfxNotEmpty in FFlags);
  { a pattern that starts with a text: only where its first byte is }
  First := -1;
  if FCode[0].Op = opText then
    First := Ord(FTexts[FCode[0].A][1]);
  P := From;
  while P <= Len do
  begin
    if First >= 0 then
    begin
      while (P < Len) and (FText[P] <> First) do
        Inc(P);
      if P >= Len then
        Exit;
      if (rfxAnchored in FFlags) and (P > From) then
        Exit;
    end;
    for I := 0 to High(FRegs) do
      FRegs[I] := -1;
    FSteps := 0;
    FTop := 0;
    FDepth := 0;
    FRegs[0] := P;
    E := Run(0, P, FCodeCount - 1, 0);
    while (E >= 0) and NotEmpty and (E = FRegs[0]) do
      { an empty one: the next way }
      E := Run(-1, 0, FCodeCount - 1, 0);
    if E >= 0 then
    begin
      FRegs[1] := E;
      SetLength(Spans, (FGroups + 1) * 2);
      for I := 0 to FGroups do
        if FRegs[I * 2 + 1] >= 0 then
        begin
          Spans[I * 2] := FRegs[I * 2];
          Spans[I * 2 + 1] := FRegs[I * 2 + 1];
        end
        else
        begin
          Spans[I * 2] := -1;
          Spans[I * 2 + 1] := -1;
        end;
      Exit(True);
    end;
    if (rfxAnchored in FFlags) or (FCode[0].Op = opAssert) and (FCode[0].A = asStart) then
      Exit;
    if P = Len then
      Exit;
    CharAt(P, N);
    Inc(P, N);
  end;
end;

end.
