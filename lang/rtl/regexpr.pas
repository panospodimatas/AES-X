unit regexpr;

{ gxPascal's RTL: Free Pascal's regexpr unit -- TRegExpr (as in Free Pascal 3.2.2, TRegExpr 0.987) and
  ExecRegExpr, ReplaceRegExpr, SplitRegExpr, QuoteRegExprMetaChars and RegExprSubExpressions. A backtracking
  matcher over the string's bytes, as Free Pascal's AnsiString TRegExpr is: '.', [..] and \w see a UTF-8
  letter as its bytes, and MatchPos and MatchLen count bytes. Case-insensitive matching folds ASCII letters
  only. Written from Free Pascal's documentation and the behaviour of its unit. }

{$MODE OBJFPC}

interface

uses
  Classes, SysUtils;

type
  PRegExprChar = PChar;
  RegExprString = AnsiString;
  REChar = Char;
  TREOp = REChar;
  PREOp = ^TREOp;

  TRegExprInvertCaseFunction = function(const Ch: REChar): REChar of object;
  TRegExprCharset = set of Byte;

const
  EscChar = '\';

  RegExprModifierI: Boolean = False;
  RegExprModifierR: Boolean = True;
  RegExprModifierS: Boolean = True;
  RegExprModifierG: Boolean = True;
  RegExprModifierM: Boolean = False;
  RegExprModifierX: Boolean = False;

  RegExprSpaceChars: RegExprString = ' '#$9#$A#$D#$C;
  RegExprWordChars: RegExprString = '0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_';
  RegExprLineSeparators: RegExprString = #$d#$a#$b#$c;
  RegExprLinePairedSeparator: RegExprString = #$d#$a;
  RegExprHorzSeparators: RegExprString = #9#$20#$A0;

  NSUBEXP = 90;
  NSUBEXPMAX = 255;
  LoopStackMax = 10;

type
  TRegExprLoopStack = array[1..LoopStackMax] of Integer;

  TRegExprModifiers = record
    I: Boolean;  { case-insensitive }
    R: Boolean;  { Russian ranges in [] }
    S: Boolean;  { '.' matches line separators too }
    G: Boolean;  { greedy; off makes every operator lazy }
    M: Boolean;  { multi-line ^ and $ }
    X: Boolean;  { extended syntax: blanks and # comments }
  end;

function IsModifiersEqual(const A, B: TRegExprModifiers): Boolean;

type
  TRegExpr = class;
  TRegExprReplaceFunction = function(ARegExpr: TRegExpr): RegExprString of object;
  TRegExprCharChecker = function(ch: REChar): Boolean of object;

  TRENode = record
    Op: Integer;
    Next: Integer;   { next node, -1 for none }
    Body: Integer;   { operand: a branch's first node, a loop's or repeat's atom }
    Min, Max: Integer;
    Arg: Integer;    { group number, back reference, class index or literal start }
    Len: Integer;    { literal length }
  end;

  { a backtracking choice point }
  TREChoice = record
    Kind: Integer;
    Node: Integer;
    Save: Integer;  { input position }
    H: Integer;     { undo log height }
    No: Integer;    { loop level, or a repeat's count }
    Lim: Integer;   { a repeat's last count to try }
    LIdx: Integer;  { a repeat's loop level }
  end;

  TRegExpr = class
  private
    FExpression: RegExprString;
    FInputString: RegExprString;
    FInputLen: Integer;
    FLastError: Integer;
    FModifiers: TRegExprModifiers;
    FCompModifiers: TRegExprModifiers;
    FProgModifiers: TRegExprModifiers;
    FSpaceChars: RegExprString;
    FWordChars: RegExprString;
    FInvertCase: TRegExprInvertCaseFunction;
    FLineSeparators: RegExprString;
    FLineSepArray: array[0..255] of Boolean;
    FPairAssigned: Boolean;
    FPairHead, FPairTail: REChar;
    FReplaceLineEnd: RegExprString;
    FUseOsLineEndOnReplace: Boolean;
    FSlowChecksSizeMax: Integer;
    FEmptyInputRaisesError: Boolean;

    { the compiled expression }
    FCompiled: Boolean;
    FNodes: array of TRENode;
    FNodeCount: Integer;
    FLits: RegExprString;
    FClasses: array of TRegExprCharset;
    FClassMetas: array of Integer;
    FClassCount: Integer;
    FStartNode: Integer;
    FFirstSet: TRegExprCharset;
    GrpIndexes: array[0..NSUBEXP - 1] of Integer;
    GrpCount: Integer;

    { compiler state }
    FCompiling: Boolean;
    FParsePos: Integer;
    FParNo: Integer;

    { matcher state }
    FPos: Integer;
    StartP: array[0..NSUBEXP - 1] of Integer;
    EndP: array[0..NSUBEXP - 1] of Integer;
    FLoopStack: TRegExprLoopStack;
    FLoopIdx: Integer;
    FUndo: array of Integer;  { (slot, old value) pairs: what OPEN and CLOSE changed }
    FUndoTop: Integer;
    FStackBase: PtrUInt;
    FChoices: array of TREChoice;
    FChoiceTop: Integer;
    FLoopSaves: array of TRegExprLoopStack;  { the loop counters at each STAR choice point }
    FLoopSaveTop: Integer;

    procedure ClearMatches;
    procedure ClearInternalIndexes;
    procedure InvalidateProgramm;
    function IsProgrammOk: Boolean;
    procedure InitLineSepArray;
    function IsWordChar(C: REChar): Boolean;
    function IsSpaceChar(C: REChar): Boolean;
    function InvChar(C: REChar): REChar;

    procedure SetExpression(const AStr: RegExprString);
    function GetModifierStr: RegExprString;
    procedure SetModifierStr(const AStr: RegExprString);
    function GetModifierG: Boolean;
    function GetModifierI: Boolean;
    function GetModifierM: Boolean;
    function GetModifierR: Boolean;
    function GetModifierS: Boolean;
    function GetModifierX: Boolean;
    procedure SetModifierG(AValue: Boolean);
    procedure SetModifierI(AValue: Boolean);
    procedure SetModifierM(AValue: Boolean);
    procedure SetModifierR(AValue: Boolean);
    procedure SetModifierS(AValue: Boolean);
    procedure SetModifierX(AValue: Boolean);
    procedure SetUseOsLineEndOnReplace(AValue: Boolean);

    procedure Error(AErrorID: Integer); virtual;

    { compiler }
    procedure CompileRegExpr;
    function ExprCh(I: Integer): REChar;
    function NewNode(AOp: Integer): Integer;
    procedure Tail(P, Val: Integer);
    procedure OpTail(P, Val: Integer);
    function ParseReg(Paren: Boolean; var FlagP: Integer): Integer;
    function ParseBranch(var FlagP: Integer): Integer;
    function ParsePiece(var FlagP: Integer): Integer;
    function ParseAtom(var FlagP: Integer): Integer;
    function ParseNumber(AStart, AEnd: Integer): Integer;
    function HexDig(C: REChar): Integer;
    function UnQuoteChar(var P: Integer; AEnd: Integer; const S: RegExprString): REChar;
    procedure FillFirst(N: Integer);
    function ClassSet(AClass: Integer; AIgnoreCase: Boolean): TRegExprCharset;

    { matcher }
    function InCh(I: Integer): REChar;
    function InClass(AClass: Integer; C: REChar; AIgnoreCase: Boolean): Boolean;
    function RegRepeat(P, AMax: Integer): Integer;
    procedure SetCap(Slot, Value: Integer);
    procedure Rollback(H: Integer);
    procedure StackOverflow;
    procedure PushChoice(AKind, ANode, ASave, ANo: Integer);
    function StarNextCh(N: Integer): REChar;
    function StarSeek(var C: TREChoice; AFirst: Boolean): Boolean;
    function StartRepeat(N: Integer): Boolean;
    function MatchPrim(N: Integer): Boolean;
    function MatchAtOnePos(APos: Integer): Boolean;
    function ExecPrim(AOffset: Integer; ATryOnce, ABackward: Boolean): Boolean;

    function GetSubExprCount: Integer;
    function GetMatchPos(Idx: Integer): PtrInt;
    function GetMatchLen(Idx: Integer): PtrInt;
    function GetMatch(Idx: Integer): RegExprString;
    function GetCompilerErrorPos: PtrInt;
    procedure SetInputString(const AInputString: RegExprString);
    procedure SetLineSeparators(const AStr: RegExprString);
    procedure SetLinePairedSeparator(const AStr: RegExprString);
    function GetLinePairedSeparator: RegExprString;
  public
    constructor Create; overload;
    constructor Create(const AExpression: RegExprString); overload;
    destructor Destroy; override;

    class function VersionMajor: Integer;
    class function VersionMinor: Integer;

    function Exec(const AInputString: RegExprString): Boolean; overload;
    function Exec: Boolean; overload;
    function Exec(AOffset: Integer): Boolean; overload;
    function ExecNext: Boolean; overload;
    function ExecNext(ABackward: Boolean): Boolean; overload;
    function ExecPos(AOffset: Integer = 1): Boolean; overload;
    function ExecPos(AOffset: Integer; ATryOnce: Boolean): Boolean; overload;
    function ExecPos(AOffset: Integer; ATryOnce, ABackward: Boolean): Boolean; overload;

    function Substitute(const ATemplate: RegExprString): RegExprString;
    procedure Split(const AInputStr: RegExprString; APieces: TStrings);
    function Replace(const AInputStr: RegExprString; const AReplaceStr: RegExprString;
      AUseSubstitution: Boolean = False): RegExprString; overload;
    function Replace(const AInputStr: RegExprString; AReplaceFunc: TRegExprReplaceFunction): RegExprString; overload;
    function ReplaceEx(const AInputStr: RegExprString; AReplaceFunc: TRegExprReplaceFunction): RegExprString;

    function LastError: Integer;
    function ErrorMsg(AErrorID: Integer): RegExprString; virtual;
    class function InvertCaseFunction(const Ch: REChar): REChar;
    procedure Compile;

    property Expression: RegExprString read FExpression write SetExpression;
    property ModifierStr: RegExprString read GetModifierStr write SetModifierStr;
    property ModifierI: Boolean read GetModifierI write SetModifierI;
    property ModifierR: Boolean read GetModifierR write SetModifierR;
    property ModifierS: Boolean read GetModifierS write SetModifierS;
    property ModifierG: Boolean read GetModifierG write SetModifierG;
    property ModifierM: Boolean read GetModifierM write SetModifierM;
    property ModifierX: Boolean read GetModifierX write SetModifierX;
    property InputString: RegExprString read FInputString write SetInputString;
    property SubExprMatchCount: Integer read GetSubExprCount;
    property MatchPos[Idx: Integer]: PtrInt read GetMatchPos;
    property MatchLen[Idx: Integer]: PtrInt read GetMatchLen;
    property Match[Idx: Integer]: RegExprString read GetMatch;
    property CompilerErrorPos: PtrInt read GetCompilerErrorPos;
    property SpaceChars: RegExprString read FSpaceChars write FSpaceChars;
    property WordChars: RegExprString read FWordChars write FWordChars;
    property LineSeparators: RegExprString read FLineSeparators write SetLineSeparators;
    property LinePairedSeparator: RegExprString read GetLinePairedSeparator write SetLinePairedSeparator;
    property InvertCase: TRegExprInvertCaseFunction read FInvertCase write FInvertCase;
    property UseOsLineEndOnReplace: Boolean read FUseOsLineEndOnReplace write SetUseOsLineEndOnReplace;
    property SlowChecksSizeMax: Integer read FSlowChecksSizeMax write FSlowChecksSizeMax;
    property EmptyInputRaisesError: Boolean read FEmptyInputRaisesError write FEmptyInputRaisesError;
  end;

  ERegExpr = class(Exception)
  public
    ErrorCode: Integer;
    CompilerErrorPos: PtrInt;
  end;

var
  { nil: TRegExpr folds case with TRegExpr.InvertCaseFunction }
  RegExprInvertCaseFunction: TRegExprInvertCaseFunction;

function ExecRegExpr(const ARegExpr, AInputStr: RegExprString): Boolean;
procedure SplitRegExpr(const ARegExpr, AInputStr: RegExprString; APieces: TStrings);
function ReplaceRegExpr(const ARegExpr, AInputStr, AReplaceStr: RegExprString;
  AUseSubstitution: Boolean = False): RegExprString; overload;

type
  TRegexReplaceOption = (rroModifierI, rroModifierR, rroModifierS, rroModifierG, rroModifierM, rroModifierX,
    rroUseSubstitution, rroUseOsLineEnd);
  TRegexReplaceOptions = set of TRegexReplaceOption;

function ReplaceRegExpr(const ARegExpr, AInputStr, AReplaceStr: RegExprString;
  Options: TRegexReplaceOptions): RegExprString; overload;
function QuoteRegExprMetaChars(const AStr: RegExprString): RegExprString;
function RegExprSubExpressions(const ARegExpr: string; ASubExprs: TStrings;
  AExtendedSyntax: Boolean = False): Integer;

implementation

const
  REVersionMajor = 0;
  REVersionMinor = 987;
  MaxBracesArg = $7FFFFFFF - 1;
  MatchStackBudget = 512 * 1024;
  MatchChoiceLimit = 4 * 1024 * 1024;

  { choice point kinds }
  ckBranch = 1; ckLoopEntry = 2; ckLoopMore = 3; ckLazyNext = 4; ckLazyMore = 5; ckLoopMin = 6;
  ckStarG = 7; ckStarL = 8;

  { node kinds }
  opEnd = 0; opBol = 1; opEol = 2; opAny = 3; opAnyOf = 4; opAnyBut = 5; opBranch = 6; opBack = 7;
  opExactly = 8; opNothing = 9; opStar = 10; opPlus = 11; opAnyDigit = 12; opNotDigit = 13;
  opAnyLetter = 14; opNotLetter = 15; opAnySpace = 16; opNotSpace = 17; opBraces = 18; opComment = 19;
  opExactlyCI = 20; opAnyOfCI = 21; opAnyButCI = 22; opLoopEntry = 23; opLoop = 24; opBSubExp = 28;
  opBSubExpCI = 29; opStarNG = 30; opPlusNG = 31; opBracesNG = 32; opLoopNG = 33; opBolML = 34;
  opEolML = 35; opAnyML = 36; opBound = 37; opNotBound = 38; opAnyHorzSep = 39; opNotHorzSep = 40;
  opAnyVertSep = 41; opNotVertSep = 42; opOpen = 43; opClose = 44;

  { what a piece can be }
  flHasWidth = 1;   { never matches the empty string }
  flSimple = 2;     { one character: can be a STAR, PLUS or BRACES operand }
  flSpecStart = 4;  { starts with * or + }
  flWorst = 0;

  { \w \W \s \S \d \D \v \V \h \H inside [] }
  mcWord = 0; mcNotWord = 1; mcSpace = 2; mcNotSpace = 3; mcDigit = 4; mcNotDigit = 5;
  mcVert = 6; mcNotVert = 7; mcHorz = 8; mcNotHorz = 9;

  { error codes }
  reeOk = 0;
  reeCompNullArgument = 100;
  reeCompParseRegTooManyBrackets = 102;
  reeCompParseRegUnmatchedBrackets = 103;
  reeCompParseRegUnmatchedBrackets2 = 104;
  reeCompParseRegJunkOnEnd = 105;
  reePlusStarOperandCouldBeEmpty = 106;
  reeNestedSQP = 107;
  reeBadHexDigit = 108;
  reeInvalidRange = 109;
  reeParseAtomTrailingBackSlash = 110;
  reeNoHexCodeAfterBSlashX = 111;
  reeHexCodeAfterBSlashXTooBig = 112;
  reeUnmatchedSqBrackets = 113;
  reeInternalUrp = 114;
  reeQPSBFollowsNothing = 115;
  reeTrailingBackSlash = 116;
  reeNoLetterAfterBSlashC = 117;
  reeMetaCharAfterMinusInRange = 118;
  reeRarseAtomInternalDisaster = 119;
  reeIncorrectBraces = 121;
  reeBRACESArgTooBig = 122;
  reeUnknownOpcodeInFillFirst = 123;
  reeBracesMinParamGreaterMax = 124;
  reeUnclosedComment = 125;
  reeComplexBracesNotImplemented = 126;
  reeUnrecognizedModifier = 127;
  reeBadLinePairedSeparator = 128;
  reeRegRepeatCalledInappropriately = 1000;
  reeMatchPrimMemoryCorruption = 1001;
  reeMatchPrimCorruptedPointers = 1002;
  reeNoExpression = 1003;
  reeCorruptedProgram = 1004;
  reeNoInputStringSpecified = 1005;
  reeOffsetMustBePositive = 1006;
  reeExecNextWithoutExec = 1007;
  reeBadOpcodeInCharClass = 1008;
  reeDumpCorruptedOpcode = 1011;
  reeModifierUnsupported = 1013;
  reeLoopStackExceeded = 1014;
  reeLoopWithoutEntry = 1015;

function IsDigitChar(C: REChar): Boolean;
begin
  Result := (C >= '0') and (C <= '9');
end;

function IsIgnoredChar(C: REChar): Boolean;
begin
  Result := (C = ' ') or (C = #9) or (C = #13) or (C = #10);
end;

function IsMetaClassChar(C: REChar): Boolean;
begin
  case C of
    'd', 'D', 's', 'S', 'w', 'W', 'v', 'V', 'h', 'H': Result := True;
  else
    Result := False;
  end;
end;

function IsLineSeparator(C: REChar): Boolean;
begin
  Result := (C = #13) or (C = #10) or (C = #11) or (C = #12);
end;

function IsHorzSeparator(C: REChar): Boolean;
begin
  Result := (C = #9) or (C = ' ') or (C = #$A0);
end;

{ the quantifier and group characters that end a run of literal characters }
function IsMetaSymbol1(C: REChar): Boolean;
begin
  case C of
    '^', '$', '.', '[', '(', ')', '|', '?', '+', '*', EscChar, '{': Result := True;
  else
    Result := False;
  end;
end;

function UpperCh(C: REChar): REChar;
begin
  if (C >= 'a') and (C <= 'z') then
    Result := Chr(Ord(C) - 32)
  else
    Result := C;
end;

function LowerCh(C: REChar): REChar;
begin
  if (C >= 'A') and (C <= 'Z') then
    Result := Chr(Ord(C) + 32)
  else
    Result := C;
end;

function IsModifiersEqual(const A, B: TRegExprModifiers): Boolean;
begin
  Result := (A.I = B.I) and (A.G = B.G) and (A.M = B.M) and (A.S = B.S) and (A.R = B.R) and (A.X = B.X);
end;

{ 'ismxrg-ismxrg' into AValue; False at the first other character (what came before it is kept) }
function ParseModifiers(const S: RegExprString; var AValue: TRegExprModifiers): Boolean;
var
  On: Boolean;
  I: Integer;
begin
  Result := True;
  On := True;
  for I := 1 to Length(S) do
    case S[I] of
      '-': On := False;
      'I', 'i': AValue.I := On;
      'R', 'r': AValue.R := On;
      'S', 's': AValue.S := On;
      'G', 'g': AValue.G := On;
      'M', 'm': AValue.M := On;
      'X', 'x': AValue.X := On;
    else
      begin
        Result := False;
        Exit;
      end;
    end;
end;

{ ---- stand-alone functions ---- }

function ExecRegExpr(const ARegExpr, AInputStr: RegExprString): Boolean;
var
  R: TRegExpr;
begin
  R := TRegExpr.Create;
  try
    R.Expression := ARegExpr;
    Result := R.Exec(AInputStr);
  finally
    R.Free;
  end;
end;

procedure SplitRegExpr(const ARegExpr, AInputStr: RegExprString; APieces: TStrings);
var
  R: TRegExpr;
begin
  APieces.Clear;
  R := TRegExpr.Create;
  try
    R.Expression := ARegExpr;
    R.Split(AInputStr, APieces);
  finally
    R.Free;
  end;
end;

function ReplaceRegExpr(const ARegExpr, AInputStr, AReplaceStr: RegExprString;
  AUseSubstitution: Boolean): RegExprString;
var
  R: TRegExpr;
begin
  R := TRegExpr.Create;
  try
    R.Expression := ARegExpr;
    Result := R.Replace(AInputStr, AReplaceStr, AUseSubstitution);
  finally
    R.Free;
  end;
end;

function ReplaceRegExpr(const ARegExpr, AInputStr, AReplaceStr: RegExprString;
  Options: TRegexReplaceOptions): RegExprString;
var
  R: TRegExpr;
begin
  R := TRegExpr.Create;
  try
    { every modifier comes from Options: one left out is off }
    R.ModifierI := rroModifierI in Options;
    R.ModifierR := rroModifierR in Options;
    R.ModifierS := rroModifierS in Options;
    R.ModifierG := rroModifierG in Options;
    R.ModifierM := rroModifierM in Options;
    R.ModifierX := rroModifierX in Options;
    R.Expression := ARegExpr;
    R.UseOsLineEndOnReplace := rroUseOsLineEnd in Options;
    Result := R.Replace(AInputStr, AReplaceStr, rroUseSubstitution in Options);
  finally
    R.Free;
  end;
end;

function QuoteRegExprMetaChars(const AStr: RegExprString): RegExprString;
var
  I: Integer;
begin
  Result := '';
  for I := 1 to Length(AStr) do
  begin
    case AStr[I] of
      '^', '$', '.', '[', '(', ')', '|', '?', '+', '*', EscChar, '{', ']', '}':
        Result := Result + EscChar;
    end;
    Result := Result + AStr[I];
  end;
end;

function RegExprSubExpressions(const ARegExpr: string; ASubExprs: TStrings; AExtendedSyntax: Boolean): Integer;
var
  Len, I, I0, SubLen, Top: Integer;
  Modif: TRegExprModifiers;
  StackIdx, StackPos: array of Integer;

  function At(K: Integer): Char;
  begin
    if (K >= 1) and (K <= Len) then
      Result := ARegExpr[K]
    else
      Result := #0;
  end;

begin
  Result := 0;
  Modif.I := False; Modif.R := False; Modif.S := False;
  Modif.G := False; Modif.M := False; Modif.X := False;
  ASubExprs.Clear;
  Len := Length(ARegExpr);
  SetLength(StackIdx, Len + 1);
  SetLength(StackPos, Len + 1);
  Top := 0;
  I := 1;
  while I <= Len do
  begin
    case ARegExpr[I] of
      '(':
        if (I < Len) and (ARegExpr[I + 1] = '?') then
        begin
          { (?...): not a subexpression; (?x) and (?-x) turn the extended syntax on and off }
          Inc(I, 2);
          I0 := I;
          while (I <= Len) and (ARegExpr[I] <> ')') do
            Inc(I);
          if I > Len then
            Result := -1
          else if ParseModifiers(Copy(ARegExpr, I0, I - I0), Modif) then
            AExtendedSyntax := Modif.X;
        end
        else
        begin
          ASubExprs.Add('');
          StackIdx[Top] := ASubExprs.Count - 1;
          StackPos[Top] := I;
          Inc(Top);
        end;
      ')':
        if Top = 0 then
          Result := I
        else
        begin
          Dec(Top);
          SubLen := I - StackPos[Top] + 1;
          ASubExprs.Objects[StackIdx[Top]] := TObject(PtrInt(StackPos[Top] or (SubLen shl 16)));
          ASubExprs[StackIdx[Top]] := Copy(ARegExpr, StackPos[Top] + 1, SubLen - 2);
        end;
      EscChar:
        Inc(I);
      '[':
        begin
          I0 := I;
          Inc(I);
          if At(I) = ']' then
            Inc(I);
          while (I <= Len) and (ARegExpr[I] <> ']') do
            if ARegExpr[I] = EscChar then
              Inc(I, 2)
            else
              Inc(I);
          if (I > Len) or (ARegExpr[I] <> ']') then
            Result := -(I0 + 1);
        end;
      '#':
        if AExtendedSyntax then
        begin
          while (I <= Len) and (ARegExpr[I] <> #13) and (ARegExpr[I] <> #10) do
            Inc(I);
          while (I + 1 <= Len) and ((ARegExpr[I + 1] = #13) or (ARegExpr[I + 1] = #10)) do
            Inc(I);
        end;
    end;
    Inc(I);
  end;
  if Top <> 0 then
    Result := -1;
  if (ASubExprs.Count = 0) or ((PtrInt(ASubExprs.Objects[0]) and $FFFF) <> 1)
    or (((PtrInt(ASubExprs.Objects[0]) shr 16) and $FFFF) <> Len) then
    ASubExprs.InsertObject(0, ARegExpr, TObject(PtrInt((Len shl 16) or 1)));
end;

{ ---- TRegExpr: errors ---- }

function TRegExpr.ErrorMsg(AErrorID: Integer): RegExprString;
begin
  case AErrorID of
    reeOk: Result := 'No errors';
    reeCompNullArgument: Result := 'TRegExpr compile: null argument';
    reeCompParseRegTooManyBrackets: Result := 'TRegExpr compile: ParseReg: too many ()';
    reeCompParseRegUnmatchedBrackets: Result := 'TRegExpr compile: ParseReg: unmatched ()';
    reeCompParseRegUnmatchedBrackets2: Result := 'TRegExpr compile: ParseReg: unmatched ()';
    reeCompParseRegJunkOnEnd: Result := 'TRegExpr compile: ParseReg: junk at end';
    reePlusStarOperandCouldBeEmpty: Result := 'TRegExpr compile: *+ operand could be empty';
    reeNestedSQP: Result := 'TRegExpr compile: nested *?+';
    reeBadHexDigit: Result := 'TRegExpr compile: bad hex digit';
    reeInvalidRange: Result := 'TRegExpr compile: invalid [] range';
    reeParseAtomTrailingBackSlash: Result := 'TRegExpr compile: parse atom trailing \';
    reeNoHexCodeAfterBSlashX: Result := 'TRegExpr compile: no hex code after \x';
    reeNoLetterAfterBSlashC: Result := 'TRegExpr compile: no letter "A".."Z" after \c';
    reeMetaCharAfterMinusInRange: Result := 'TRegExpr compile: metachar after "-" in [] range';
    reeHexCodeAfterBSlashXTooBig: Result := 'TRegExpr compile: hex code after \x is too big';
    reeUnmatchedSqBrackets: Result := 'TRegExpr compile: unmatched []';
    reeInternalUrp: Result := 'TRegExpr compile: internal fail on char "|", ")"';
    reeQPSBFollowsNothing: Result := 'TRegExpr compile: ?+*{ follows nothing';
    reeTrailingBackSlash: Result := 'TRegExpr compile: trailing \';
    reeRarseAtomInternalDisaster: Result := 'TRegExpr compile: RarseAtom internal disaster';
    reeIncorrectBraces: Result := 'TRegExpr compile: incorrect {} braces';
    reeBRACESArgTooBig: Result := 'TRegExpr compile: braces {} argument too big';
    reeUnknownOpcodeInFillFirst: Result := 'TRegExpr compile: unknown opcode in FillFirstCharSet (:END)';
    reeBracesMinParamGreaterMax: Result := 'TRegExpr compile: braces {} min param greater then max';
    reeUnclosedComment: Result := 'TRegExpr compile: unclosed (?#comment)';
    reeComplexBracesNotImplemented:
      Result := 'TRegExpr compile: if you use braces {} and non-greedy ops *?, +?, ?? for complex cases, enable {$DEFINE ComplexBraces}';
    reeUnrecognizedModifier: Result := 'TRegExpr compile: unrecognized modifier';
    reeBadLinePairedSeparator:
      Result := 'TRegExpr compile: LinePairedSeparator must countain two different chars or be empty';
    reeRegRepeatCalledInappropriately: Result := 'TRegExpr exec: RegRepeat called inappropriately';
    reeMatchPrimMemoryCorruption: Result := 'TRegExpr exec: MatchPrim memory corruption';
    reeMatchPrimCorruptedPointers: Result := 'TRegExpr exec: MatchPrim corrupted pointers';
    reeNoExpression: Result := 'TRegExpr exec: empty expression';
    reeCorruptedProgram: Result := 'TRegExpr exec: corrupted opcode (no magic byte)';
    reeNoInputStringSpecified: Result := 'TRegExpr exec: empty input string';
    reeOffsetMustBePositive: Result := 'TRegExpr exec: offset must be >0';
    reeExecNextWithoutExec: Result := 'TRegExpr exec: ExecNext without Exec(Pos)';
    reeBadOpcodeInCharClass: Result := 'TRegExpr exec: invalid opcode in char class';
    reeDumpCorruptedOpcode: Result := 'TRegExpr dump: corrupted opcode';
    reeLoopStackExceeded: Result := 'TRegExpr exec: loop stack exceeded';
    reeLoopWithoutEntry: Result := 'TRegExpr exec: loop without loop entry';
  else
    Result := 'Unknown error';
  end;
end;

procedure TRegExpr.Error(AErrorID: Integer);
var
  E: ERegExpr;
begin
  FLastError := AErrorID;
  if AErrorID < 1000 then
    E := ERegExpr.Create(ErrorMsg(AErrorID) + ' (pos ' + IntToStr(CompilerErrorPos) + ')')
  else
    E := ERegExpr.Create(ErrorMsg(AErrorID));
  E.ErrorCode := AErrorID;
  E.CompilerErrorPos := CompilerErrorPos;
  raise E;
end;

function TRegExpr.LastError: Integer;
begin
  Result := FLastError;
  FLastError := reeOk;
end;

function TRegExpr.GetCompilerErrorPos: PtrInt;
begin
  if FCompiling then
    Result := FParsePos
  else
    Result := 0;
end;

{ ---- TRegExpr: life and properties ---- }

class function TRegExpr.VersionMajor: Integer;
begin
  Result := REVersionMajor;
end;

class function TRegExpr.VersionMinor: Integer;
begin
  Result := REVersionMinor;
end;

constructor TRegExpr.Create;
var
  I: Integer;
begin
  inherited Create;
  for I := 0 to NSUBEXP - 1 do
  begin
    StartP[I] := -1;
    EndP[I] := -1;
    GrpIndexes[I] := 0;
  end;
  ModifierI := RegExprModifierI;
  ModifierR := RegExprModifierR;
  ModifierS := RegExprModifierS;
  ModifierG := RegExprModifierG;
  ModifierM := RegExprModifierM;
  ModifierX := RegExprModifierX;
  FSpaceChars := RegExprSpaceChars;
  FWordChars := RegExprWordChars;
  FInvertCase := RegExprInvertCaseFunction;
  FLineSeparators := RegExprLineSeparators;
  LinePairedSeparator := RegExprLinePairedSeparator;
  FUseOsLineEndOnReplace := True;
  FReplaceLineEnd := sLineBreak;
  FSlowChecksSizeMax := 2000;
  InitLineSepArray;
end;

constructor TRegExpr.Create(const AExpression: RegExprString);
begin
  Create;
  Expression := AExpression;
end;

destructor TRegExpr.Destroy;
begin
  InvalidateProgramm;
  inherited Destroy;
end;

class function TRegExpr.InvertCaseFunction(const Ch: REChar): REChar;
begin
  if (Ch >= 'a') and (Ch <= 'z') then
    Result := Chr(Ord(Ch) - 32)
  else if (Ch >= 'A') and (Ch <= 'Z') then
    Result := Chr(Ord(Ch) + 32)
  else
    Result := Ch;
end;

function TRegExpr.InvChar(C: REChar): REChar;
begin
  if Assigned(FInvertCase) then
    Result := FInvertCase(C)
  else
    Result := InvertCaseFunction(C);
end;

procedure TRegExpr.SetExpression(const AStr: RegExprString);
begin
  if (AStr <> FExpression) or not FCompiled then
  begin
    FExpression := AStr;
    InvalidateProgramm;
  end;
end;

procedure TRegExpr.InvalidateProgramm;
begin
  FCompiled := False;
  SetLength(FNodes, 0);
  SetLength(FClasses, 0);
  SetLength(FClassMetas, 0);
  FLits := '';
end;

function TRegExpr.IsProgrammOk: Boolean;
begin
  if not IsModifiersEqual(FModifiers, FProgModifiers) then
    InvalidateProgramm;
  if not FCompiled then
    Compile;
  Result := FCompiled;
end;

procedure TRegExpr.Compile;
begin
  if FExpression = '' then
  begin
    Error(reeNoExpression);
    Exit;
  end;
  CompileRegExpr;
end;

function TRegExpr.GetModifierStr: RegExprString;
begin
  Result := '-';
  if ModifierI then Result := 'i' + Result else Result := Result + 'i';
  if ModifierR then Result := 'r' + Result else Result := Result + 'r';
  if ModifierS then Result := 's' + Result else Result := Result + 's';
  if ModifierG then Result := 'g' + Result else Result := Result + 'g';
  if ModifierM then Result := 'm' + Result else Result := Result + 'm';
  if ModifierX then Result := 'x' + Result else Result := Result + 'x';
  if Result[Length(Result)] = '-' then
    Delete(Result, Length(Result), 1);
end;

procedure TRegExpr.SetModifierStr(const AStr: RegExprString);
begin
  if ParseModifiers(AStr, FModifiers) then
    InvalidateProgramm
  else
    Error(reeModifierUnsupported);
end;

function TRegExpr.GetModifierG: Boolean; begin Result := FModifiers.G; end;
function TRegExpr.GetModifierI: Boolean; begin Result := FModifiers.I; end;
function TRegExpr.GetModifierM: Boolean; begin Result := FModifiers.M; end;
function TRegExpr.GetModifierR: Boolean; begin Result := FModifiers.R; end;
function TRegExpr.GetModifierS: Boolean; begin Result := FModifiers.S; end;
function TRegExpr.GetModifierX: Boolean; begin Result := FModifiers.X; end;

procedure TRegExpr.SetModifierG(AValue: Boolean);
begin
  if FModifiers.G <> AValue then begin FModifiers.G := AValue; InvalidateProgramm; end;
end;

procedure TRegExpr.SetModifierI(AValue: Boolean);
begin
  if FModifiers.I <> AValue then begin FModifiers.I := AValue; InvalidateProgramm; end;
end;

procedure TRegExpr.SetModifierM(AValue: Boolean);
begin
  if FModifiers.M <> AValue then begin FModifiers.M := AValue; InvalidateProgramm; end;
end;

procedure TRegExpr.SetModifierR(AValue: Boolean);
begin
  if FModifiers.R <> AValue then begin FModifiers.R := AValue; InvalidateProgramm; end;
end;

procedure TRegExpr.SetModifierS(AValue: Boolean);
begin
  if FModifiers.S <> AValue then begin FModifiers.S := AValue; InvalidateProgramm; end;
end;

procedure TRegExpr.SetModifierX(AValue: Boolean);
begin
  if FModifiers.X <> AValue then begin FModifiers.X := AValue; InvalidateProgramm; end;
end;

procedure TRegExpr.SetUseOsLineEndOnReplace(AValue: Boolean);
begin
  if FUseOsLineEndOnReplace = AValue then
    Exit;
  FUseOsLineEndOnReplace := AValue;
  if AValue then
    FReplaceLineEnd := sLineBreak
  else
    FReplaceLineEnd := #10;
end;

procedure TRegExpr.InitLineSepArray;
var
  I: Integer;
begin
  for I := 0 to 255 do
    FLineSepArray[I] := False;
  for I := 1 to Length(FLineSeparators) do
    FLineSepArray[Ord(FLineSeparators[I])] := True;
end;

procedure TRegExpr.SetLineSeparators(const AStr: RegExprString);
begin
  if AStr <> FLineSeparators then
  begin
    FLineSeparators := AStr;
    InitLineSepArray;
    InvalidateProgramm;
  end;
end;

procedure TRegExpr.SetLinePairedSeparator(const AStr: RegExprString);
begin
  if Length(AStr) = 2 then
  begin
    if AStr[1] = AStr[2] then
    begin
      Error(reeBadLinePairedSeparator);
      Exit;
    end;
    if not FPairAssigned or (AStr[1] <> FPairHead) or (AStr[2] <> FPairTail) then
    begin
      FPairAssigned := True;
      FPairHead := AStr[1];
      FPairTail := AStr[2];
      InvalidateProgramm;
    end;
  end
  else if Length(AStr) = 0 then
  begin
    { the old pair stays in FPairHead and FPairTail, and ^ $ . in multi-line mode still look at it }
    if FPairAssigned then
    begin
      FPairAssigned := False;
      InvalidateProgramm;
    end;
  end
  else
    Error(reeBadLinePairedSeparator);
end;

function TRegExpr.GetLinePairedSeparator: RegExprString;
begin
  if FPairAssigned then
    Result := FPairHead + FPairTail
  else
    Result := '';
end;

procedure TRegExpr.SetInputString(const AInputString: RegExprString);
begin
  ClearMatches;
  FInputString := AInputString;
  FInputLen := Length(FInputString);
end;

procedure TRegExpr.ClearMatches;
var
  I: Integer;
begin
  for I := 0 to NSUBEXP - 1 do
  begin
    StartP[I] := -1;
    EndP[I] := -1;
  end;
end;

procedure TRegExpr.ClearInternalIndexes;
var
  I: Integer;
begin
  ClearMatches;
  for I := 0 to NSUBEXP - 1 do
    GrpIndexes[I] := -1;
  GrpIndexes[0] := 0;
  GrpCount := 0;
end;

function TRegExpr.IsWordChar(C: REChar): Boolean;
begin
  Result := Pos(C, FWordChars) > 0;
end;

function TRegExpr.IsSpaceChar(C: REChar): Boolean;
begin
  Result := Pos(C, FSpaceChars) > 0;
end;

function TRegExpr.GetSubExprCount: Integer;
begin
  if StartP[0] < 0 then
    Result := -1
  else
    Result := GrpCount;
end;

function TRegExpr.GetMatchPos(Idx: Integer): PtrInt;
begin
  Result := -1;
  if (Idx < 0) or (Idx >= NSUBEXP) then
    Exit;
  Idx := GrpIndexes[Idx];
  if (Idx >= 0) and (StartP[Idx] >= 0) then
    Result := StartP[Idx] + 1;
end;

function TRegExpr.GetMatchLen(Idx: Integer): PtrInt;
begin
  Result := -1;
  if (Idx < 0) or (Idx >= NSUBEXP) then
    Exit;
  Idx := GrpIndexes[Idx];
  if (Idx >= 0) and (StartP[Idx] >= 0) then
    Result := EndP[Idx] - StartP[Idx];
end;

function TRegExpr.GetMatch(Idx: Integer): RegExprString;
begin
  Result := '';
  if (Idx < 0) or (Idx >= NSUBEXP) then
    Exit;
  Idx := GrpIndexes[Idx];
  if (Idx >= 0) and (StartP[Idx] >= 0) and (EndP[Idx] > StartP[Idx]) then
    Result := Copy(FInputString, StartP[Idx] + 1, EndP[Idx] - StartP[Idx]);
end;

{ ---- the compiler ----
  The expression becomes a graph of nodes, each with a Next. A BRANCH's Body is its alternative; the BRANCHes
  of one choice are chained by Next, the last one's Next going past the choice. A one-character atom under
  * + ? and braces is the Body of a STAR, PLUS or BRACES node, matched by counting; anything bigger is a loop of
  BRANCH and BACK nodes (greedy * + ?) or a LOOPENTRY-LOOP pair (lazy ones and braces). }

function TRegExpr.ExprCh(I: Integer): REChar;
begin
  if (I >= 0) and (I < Length(FExpression)) then
    Result := FExpression[I + 1]
  else
    Result := #0;
end;

function TRegExpr.NewNode(AOp: Integer): Integer;
begin
  if FNodeCount >= Length(FNodes) then
    SetLength(FNodes, FNodeCount * 2 + 16);
  Result := FNodeCount;
  Inc(FNodeCount);
  FNodes[Result].Op := AOp;
  FNodes[Result].Next := -1;
  FNodes[Result].Body := -1;
  FNodes[Result].Min := 0;
  FNodes[Result].Max := 0;
  FNodes[Result].Arg := 0;
  FNodes[Result].Len := 0;
end;

{ point the last node of P's Next chain at Val }
procedure TRegExpr.Tail(P, Val: Integer);
begin
  if P < 0 then
    Exit;
  while FNodes[P].Next >= 0 do
    P := FNodes[P].Next;
  FNodes[P].Next := Val;
end;

{ Tail on a BRANCH's alternative }
procedure TRegExpr.OpTail(P, Val: Integer);
begin
  if (P < 0) or (FNodes[P].Op <> opBranch) then
    Exit;
  Tail(FNodes[P].Body, Val);
end;

procedure TRegExpr.CompileRegExpr;
var
  Flags, I: Integer;
  OK: Boolean;
begin
  OK := False;
  ClearInternalIndexes;
  FLastError := reeOk;
  InvalidateProgramm;
  FCompiling := True;
  FParsePos := 0;
  try
    FProgModifiers := FModifiers;
    FCompModifiers := FModifiers;
    FNodeCount := 0;
    FClassCount := 0;
    FParNo := 1;
    Flags := 0;
    FStartNode := ParseReg(False, Flags);
    FFirstSet := [];
    FStackBase := PtrUInt(@Flags);
    FillFirst(FStartNode);
    OK := True;
  finally
    FCompiling := False;
    if not OK then
      InvalidateProgramm;
    FCompiled := OK;
  end;
  if OK then
  begin
    I := FNodeCount;
    SetLength(FNodes, I);
  end;
end;

function TRegExpr.ParseReg(Paren: Boolean; var FlagP: Integer): Integer;
var
  Ret, Br, Ender, ParNo, Flags, N: Integer;
  Saved: TRegExprModifiers;
begin
  Flags := 0;
  FlagP := flHasWidth;
  ParNo := 0;
  Saved := FCompModifiers;
  if Paren then
  begin
    if FParNo >= NSUBEXP then
      Error(reeCompParseRegTooManyBrackets);
    ParNo := FParNo;
    Inc(FParNo);
    Ret := NewNode(opOpen);
    FNodes[Ret].Arg := ParNo;
  end
  else
    Ret := -1;

  Br := ParseBranch(Flags);
  if Ret >= 0 then
    Tail(Ret, Br)
  else
    Ret := Br;
  if (Flags and flHasWidth) = 0 then
    FlagP := FlagP and not flHasWidth;
  FlagP := FlagP or (Flags and flSpecStart);
  while ExprCh(FParsePos) = '|' do
  begin
    Inc(FParsePos);
    Br := ParseBranch(Flags);
    Tail(Ret, Br);
    if (Flags and flHasWidth) = 0 then
      FlagP := FlagP and not flHasWidth;
    FlagP := FlagP or (Flags and flSpecStart);
  end;

  if Paren then
  begin
    Ender := NewNode(opClose);
    FNodes[Ender].Arg := ParNo;
  end
  else
    Ender := NewNode(opEnd);
  Tail(Ret, Ender);
  N := Ret;
  while N >= 0 do
  begin
    OpTail(N, Ender);
    N := FNodes[N].Next;
  end;

  if Paren then
  begin
    if ExprCh(FParsePos) <> ')' then
      Error(reeCompParseRegUnmatchedBrackets);
    Inc(FParsePos);
  end
  else if FParsePos < Length(FExpression) then
  begin
    if ExprCh(FParsePos) = ')' then
      Error(reeCompParseRegUnmatchedBrackets2)
    else
      Error(reeCompParseRegJunkOnEnd);
  end;
  FCompModifiers := Saved;
  Result := Ret;
end;

function TRegExpr.ParseBranch(var FlagP: Integer): Integer;
var
  Chain, Latest, First, Flags: Integer;
  C: REChar;
begin
  Flags := 0;
  FlagP := flWorst;
  Result := NewNode(opBranch);
  Chain := -1;
  First := -1;
  while FParsePos < Length(FExpression) do
  begin
    C := ExprCh(FParsePos);
    if (C = '|') or (C = ')') then
      Break;
    Latest := ParsePiece(Flags);
    FlagP := FlagP or (Flags and flHasWidth);
    if Chain < 0 then
    begin
      FlagP := FlagP or (Flags and flSpecStart);
      First := Latest;
    end
    else
      Tail(Chain, Latest);
    Chain := Latest;
  end;
  if Chain < 0 then
    First := NewNode(opNothing);
  FNodes[Result].Body := First;
end;

function TRegExpr.ParseNumber(AStart, AEnd: Integer): Integer;
var
  V: Int64;
begin
  V := 0;
  if AEnd - AStart + 1 > 8 then
    Error(reeBRACESArgTooBig);
  while AStart <= AEnd do
  begin
    V := V * 10 + (Ord(ExprCh(AStart)) - Ord('0'));
    Inc(AStart);
  end;
  if (V > MaxBracesArg) or (V < 0) then
    Error(reeBRACESArgTooBig);
  Result := V;
end;

{ FlagP is the caller's: a braces quantifier with a minimum of 0 keeps what the piece before left in it,
  as Free Pascal's does }
function TRegExpr.ParsePiece(var FlagP: Integer): Integer;
var
  Flags, Atom, B1, B2, N, BMin, BMax, P0, Ret: Integer;
  Op: REChar;
  LazyCh, Lazy: Boolean;

  procedure ComplexBraces(AMin, AMax: Integer; ALazy: Boolean);
  var
    LE, LP: Integer;
  begin
    LE := NewNode(opLoopEntry);
    FNodes[LE].Body := Atom;
    if ALazy then
      LP := NewNode(opLoopNG)
    else
      LP := NewNode(opLoop);
    FNodes[LP].Min := AMin;
    FNodes[LP].Max := AMax;
    FNodes[LP].Body := Atom;
    Tail(LE, LP);
    Tail(Atom, LP);
    Ret := LE;
  end;

  procedure SimpleRepeat(AOp, AMin, AMax: Integer);
  begin
    Ret := NewNode(AOp);
    FNodes[Ret].Body := Atom;
    FNodes[Ret].Min := AMin;
    FNodes[Ret].Max := AMax;
  end;

begin
  Flags := 0;
  Atom := ParseAtom(Flags);
  Ret := Atom;
  Result := Atom;
  Op := ExprCh(FParsePos);
  if not ((Op = '*') or (Op = '+') or (Op = '?') or (Op = '{')) then
  begin
    FlagP := Flags;
    Exit;
  end;
  if ((Flags and flHasWidth) = 0) and (Op <> '?') then
    Error(reePlusStarOperandCouldBeEmpty);

  case Op of
    '*':
      begin
        FlagP := flWorst or flSpecStart;
        LazyCh := ExprCh(FParsePos + 1) = '?';
        Lazy := LazyCh or not FCompModifiers.G;
        if (Flags and flSimple) = 0 then
        begin
          if Lazy then
            ComplexBraces(0, MaxBracesArg, True)
          else
          begin
            { x* as a choice of (x, back to the choice) and nothing }
            B1 := NewNode(opBranch);
            FNodes[B1].Body := Atom;
            OpTail(B1, NewNode(opBack));
            OpTail(B1, B1);
            B2 := NewNode(opBranch);
            Tail(B1, B2);
            N := NewNode(opNothing);
            FNodes[B2].Body := N;
            Tail(B1, N);
            Ret := B1;
          end;
        end
        else if Lazy then
          SimpleRepeat(opStarNG, 0, MaxInt)
        else
          SimpleRepeat(opStar, 0, MaxInt);
        if LazyCh then
          Inc(FParsePos);
      end;
    '+':
      begin
        FlagP := flWorst or flSpecStart or flHasWidth;
        LazyCh := ExprCh(FParsePos + 1) = '?';
        Lazy := LazyCh or not FCompModifiers.G;
        if (Flags and flSimple) = 0 then
        begin
          if Lazy then
            ComplexBraces(1, MaxBracesArg, True)
          else
          begin
            { x+ as x then a choice of (back to x) and nothing }
            B1 := NewNode(opBranch);
            Tail(Atom, B1);
            N := NewNode(opBack);
            FNodes[B1].Body := N;
            Tail(N, Atom);
            B2 := NewNode(opBranch);
            Tail(B1, B2);
            N := NewNode(opNothing);
            FNodes[B2].Body := N;
            Tail(Atom, N);
            Ret := Atom;
          end;
        end
        else if Lazy then
          SimpleRepeat(opPlusNG, 1, MaxInt)
        else
          SimpleRepeat(opPlus, 1, MaxInt);
        if LazyCh then
          Inc(FParsePos);
      end;
    '?':
      begin
        FlagP := flWorst;
        LazyCh := ExprCh(FParsePos + 1) = '?';
        Lazy := LazyCh or not FCompModifiers.G;
        if Lazy then
        begin
          if (Flags and flSimple) = 0 then
            ComplexBraces(0, 1, True)
          else
            SimpleRepeat(opBracesNG, 0, 1);
        end
        else
        begin
          { x? as a choice of x and nothing }
          B1 := NewNode(opBranch);
          FNodes[B1].Body := Atom;
          B2 := NewNode(opBranch);
          Tail(B1, B2);
          N := NewNode(opNothing);
          FNodes[B2].Body := N;
          Tail(B1, N);
          OpTail(B1, N);
          Ret := B1;
        end;
        if LazyCh then
          Inc(FParsePos);
      end;
    '{':
      begin
        Inc(FParsePos);
        P0 := FParsePos;
        while IsDigitChar(ExprCh(FParsePos)) do
          Inc(FParsePos);
        if ((ExprCh(FParsePos) <> '}') and (ExprCh(FParsePos) <> ',')) or (P0 = FParsePos) then
          Error(reeIncorrectBraces);
        BMin := ParseNumber(P0, FParsePos - 1);
        if ExprCh(FParsePos) = ',' then
        begin
          Inc(FParsePos);
          P0 := FParsePos;
          while IsDigitChar(ExprCh(FParsePos)) do
            Inc(FParsePos);
          if ExprCh(FParsePos) <> '}' then
            Error(reeIncorrectBraces);
          if P0 = FParsePos then
            BMax := MaxBracesArg
          else
            BMax := ParseNumber(P0, FParsePos - 1);
        end
        else
          BMax := BMin;
        if BMin > BMax then
          Error(reeBracesMinParamGreaterMax);
        if BMin > 0 then
          FlagP := flWorst;
        if BMax > 0 then
          FlagP := FlagP or flHasWidth or flSpecStart;
        LazyCh := ExprCh(FParsePos + 1) = '?';
        Lazy := LazyCh or not FCompModifiers.G;
        if (Flags and flSimple) <> 0 then
        begin
          if Lazy then
            SimpleRepeat(opBracesNG, BMin, BMax)
          else
            SimpleRepeat(opBraces, BMin, BMax);
        end
        else
          ComplexBraces(BMin, BMax, Lazy);
        if LazyCh then
          Inc(FParsePos);
      end;
  end;

  Inc(FParsePos);
  Op := ExprCh(FParsePos);
  if (Op = '*') or (Op = '+') or (Op = '?') or (Op = '{') then
    Error(reeNestedSQP);
  Result := Ret;
end;

function TRegExpr.HexDig(C: REChar): Integer;
begin
  case C of
    '0'..'9': Result := Ord(C) - Ord('0');
    'a'..'f': Result := Ord(C) - Ord('a') + 10;
    'A'..'F': Result := Ord(C) - Ord('A') + 10;
  else
    begin
      Result := 0;
      Error(reeBadHexDigit);
    end;
  end;
end;

{ the character an escape stands for; P is on the character after the '\' and is left on the escape's
  last character }
function TRegExpr.UnQuoteChar(var P: Integer; AEnd: Integer; const S: RegExprString): REChar;
var
  V: Integer;

  function At(K: Integer): REChar;
  begin
    if (K >= 0) and (K < Length(S)) then
      Result := S[K + 1]
    else
      Result := #0;
  end;

begin
  case At(P) of
    't': Result := #9;
    'n': Result := #10;
    'r': Result := #13;
    'f': Result := #12;
    'a': Result := #7;
    'e': Result := #27;
    'c':
      begin
        Result := #0;
        Inc(P);
        if P >= AEnd then
          Error(reeNoLetterAfterBSlashC);
        case At(P) of
          'a'..'z': Result := Chr(Ord(At(P)) - Ord('a') + 1);
          'A'..'Z': Result := Chr(Ord(At(P)) - Ord('A') + 1);
        else
          Error(reeNoLetterAfterBSlashC);
        end;
      end;
    'x':
      begin
        Inc(P);
        if P >= AEnd then
          Error(reeNoHexCodeAfterBSlashX);
        V := 0;
        if At(P) = '{' then
        begin
          repeat
            Inc(P);
            if P >= AEnd then
              Error(reeNoHexCodeAfterBSlashX);
            if At(P) = '}' then
              Break;
            if (V shr 4) and $F <> 0 then
              Error(reeHexCodeAfterBSlashXTooBig);
            V := ((V shl 4) or HexDig(At(P))) and $FF;
          until False;
        end
        else
        begin
          V := HexDig(At(P));
          Inc(P);
          if P >= AEnd then
            Error(reeNoHexCodeAfterBSlashX);
          V := ((V shl 4) or HexDig(At(P))) and $FF;
        end;
        Result := Chr(V);
      end;
  else
    Result := At(P);
  end;
end;

function TRegExpr.ParseAtom(var FlagP: Integer): Integer;
var
  Ret, Flags, Len, Saved, Cls, Lit: Integer;
  C, RangeBeg, RangeEnd, TempChar, Ender: REChar;
  CanBeRange, DashForRange: Boolean;
  L: Integer;

  procedure AddRangeChar(Ch: REChar; AStartOfRange: Boolean);
  begin
    CanBeRange := AStartOfRange;
    if FCompModifiers.I then
      Ch := UpperCh(Ch);
    if AStartOfRange then
      RangeBeg := Ch  { held until the range's end is read }
    else
      Include(FClasses[Cls], Ord(Ch));
  end;

  procedure AddRange(Ch1, Ch2: REChar);
  var
    K: Integer;
  begin
    CanBeRange := False;
    if FCompModifiers.I then
    begin
      Ch1 := UpperCh(Ch1);
      Ch2 := UpperCh(Ch2);
    end;
    for K := Ord(Ch1) to Ord(Ch2) do
      Include(FClasses[Cls], K);
  end;

  procedure AddMeta(AMeta: Integer);
  begin
    CanBeRange := False;
    FClassMetas[Cls] := FClassMetas[Cls] or (1 shl AMeta);
  end;

  function Simple(AOp: Integer): Integer;
  begin
    Result := NewNode(AOp);
    FlagP := FlagP or flHasWidth or flSimple;
  end;

  procedure EmitExactly(Ch: REChar);
  begin
    if FCompModifiers.I then
      Ret := NewNode(opExactlyCI)
    else
      Ret := NewNode(opExactly);
    FNodes[Ret].Arg := Length(FLits) + 1;
    FNodes[Ret].Len := 1;
    FLits := FLits + Ch;
    FlagP := FlagP or flHasWidth or flSimple;
  end;

begin
  Flags := 0;
  FlagP := flWorst;
  Ret := -1;
  L := Length(FExpression);
  CanBeRange := False;
  RangeBeg := #0;
  Inc(FParsePos);
  C := ExprCh(FParsePos - 1);
  case C of
    '^':
      if not FCompModifiers.M or ((FLineSeparators = '') and not FPairAssigned) then
        Ret := NewNode(opBol)
      else
        Ret := NewNode(opBolML);
    '$':
      if not FCompModifiers.M or ((FLineSeparators = '') and not FPairAssigned) then
        Ret := NewNode(opEol)
      else
        Ret := NewNode(opEolML);
    '.':
      if FCompModifiers.S then
        Ret := Simple(opAny)
      else
      begin
        Ret := NewNode(opAnyML);
        FlagP := FlagP or flHasWidth;
      end;
    '[':
      begin
        if ExprCh(FParsePos) = '^' then
        begin
          if FCompModifiers.I then
            Ret := NewNode(opAnyButCI)
          else
            Ret := NewNode(opAnyBut);
          Inc(FParsePos);
        end
        else if FCompModifiers.I then
          Ret := NewNode(opAnyOfCI)
        else
          Ret := NewNode(opAnyOf);
        if FClassCount >= Length(FClasses) then
        begin
          SetLength(FClasses, FClassCount * 2 + 4);
          SetLength(FClassMetas, FClassCount * 2 + 4);
        end;
        Cls := FClassCount;
        Inc(FClassCount);
        FClasses[Cls] := [];
        FClassMetas[Cls] := 0;
        FNodes[Ret].Arg := Cls;

        if ExprCh(FParsePos) = ']' then
        begin
          { a ']' first is a plain character }
          AddRangeChar(']', ExprCh(FParsePos + 1) = '-');
          Inc(FParsePos);
        end;
        while (FParsePos < L) and (ExprCh(FParsePos) <> ']') do
        begin
          if (ExprCh(FParsePos) = '-') and (FParsePos + 1 < L) and (ExprCh(FParsePos + 1) = ']') then
          begin
            { a '-' last is a plain character }
            AddRangeChar('-', False);
            Inc(FParsePos);
            Break;
          end;
          if (ExprCh(FParsePos) = '-') and (FParsePos + 1 < L) and CanBeRange then
          begin
            Inc(FParsePos);
            RangeEnd := ExprCh(FParsePos);
            if RangeEnd = EscChar then
            begin
              if IsMetaClassChar(ExprCh(FParsePos + 1)) then
                Error(reeMetaCharAfterMinusInRange);
              Inc(FParsePos);
              RangeEnd := UnQuoteChar(FParsePos, L, FExpression);
            end;
            if FCompModifiers.R and (RangeBeg = #$E0) and (RangeEnd = #$DF) then
            begin
              { cp1251's a-YA: all the Russian letters }
              AddRange(#$E0, #$FF);
              AddRange(#$C0, #$DF);
            end
            else
            begin
              if RangeBeg > RangeEnd then
                Error(reeInvalidRange);
              AddRange(RangeBeg, RangeEnd);
            end;
            Inc(FParsePos);
          end
          else
          begin
            if ExprCh(FParsePos) = EscChar then
            begin
              Inc(FParsePos);
              if FParsePos >= L then
                Error(reeParseAtomTrailingBackSlash);
              case ExprCh(FParsePos) of
                'w': AddMeta(mcWord);
                'W': AddMeta(mcNotWord);
                's': AddMeta(mcSpace);
                'S': AddMeta(mcNotSpace);
                'd': AddMeta(mcDigit);
                'D': AddMeta(mcNotDigit);
                'v': AddMeta(mcVert);
                'V': AddMeta(mcNotVert);
                'h': AddMeta(mcHorz);
                'H': AddMeta(mcNotHorz);
              else
                begin
                  TempChar := UnQuoteChar(FParsePos, L, FExpression);
                  DashForRange := (FParsePos + 2 < L) and (ExprCh(FParsePos + 1) = '-')
                    and (ExprCh(FParsePos + 2) <> ']');
                  AddRangeChar(TempChar, DashForRange);
                end;
              end;
            end
            else
            begin
              DashForRange := (FParsePos + 2 < L) and (ExprCh(FParsePos + 1) = '-')
                and (ExprCh(FParsePos + 2) <> ']');
              AddRangeChar(ExprCh(FParsePos), DashForRange);
            end;
            Inc(FParsePos);
          end;
        end;
        if ExprCh(FParsePos) <> ']' then
          Error(reeUnmatchedSqBrackets);
        Inc(FParsePos);
        FlagP := FlagP or flHasWidth or flSimple;
      end;
    '(':
      begin
        if ExprCh(FParsePos) = '?' then
        begin
          if ExprCh(FParsePos + 1) = ':' then
          begin
            { (?:...) still takes a group number, which Match[] does not show }
            Inc(FParsePos, 2);
            Ret := ParseReg(True, Flags);
            FlagP := FlagP or (Flags and (flHasWidth or flSpecStart));
          end
          else if ExprCh(FParsePos + 1) = '#' then
          begin
            Inc(FParsePos, 2);
            while (FParsePos < L) and (ExprCh(FParsePos) <> ')') do
              Inc(FParsePos);
            if ExprCh(FParsePos) <> ')' then
              Error(reeUnclosedComment);
            Inc(FParsePos);
            Ret := NewNode(opComment);
          end
          else
          begin
            { (?ismxrg-ismxrg): the rest of the enclosing group }
            Inc(FParsePos);
            Saved := FParsePos;
            while (FParsePos < L) and (ExprCh(FParsePos) <> ')') do
              Inc(FParsePos);
            if (ExprCh(FParsePos) <> ')')
              or not ParseModifiers(Copy(FExpression, Saved + 1, FParsePos - Saved), FCompModifiers) then
              Error(reeUnrecognizedModifier);
            Inc(FParsePos);
            Ret := NewNode(opComment);
          end;
        end
        else
        begin
          if GrpCount < NSUBEXP - 1 then
          begin
            Inc(GrpCount);
            GrpIndexes[GrpCount] := FParNo;
          end;
          Ret := ParseReg(True, Flags);
          FlagP := FlagP or (Flags and (flHasWidth or flSpecStart));
        end;
      end;
    '|', ')':
      Error(reeInternalUrp);
    '?', '+', '*':
      Error(reeQPSBFollowsNothing);
    EscChar:
      begin
        if FParsePos >= L then
          Error(reeTrailingBackSlash);
        case ExprCh(FParsePos) of
          'b': Ret := NewNode(opBound);
          'B': Ret := NewNode(opNotBound);
          'A': Ret := NewNode(opBol);
          'Z': Ret := NewNode(opEol);
          'd': Ret := Simple(opAnyDigit);
          'D': Ret := Simple(opNotDigit);
          's': Ret := Simple(opAnySpace);
          'S': Ret := Simple(opNotSpace);
          'w': Ret := Simple(opAnyLetter);
          'W': Ret := Simple(opNotLetter);
          'v': Ret := Simple(opAnyVertSep);
          'V': Ret := Simple(opNotVertSep);
          'h': Ret := Simple(opAnyHorzSep);
          'H': Ret := Simple(opNotHorzSep);
          '1'..'9':
            begin
              if FCompModifiers.I then
                Ret := Simple(opBSubExpCI)
              else
                Ret := Simple(opBSubExp);
              FNodes[Ret].Arg := Ord(ExprCh(FParsePos)) - Ord('0');
            end;
        else
          EmitExactly(UnQuoteChar(FParsePos, L, FExpression));
        end;
        Inc(FParsePos);
      end;
  else
    begin
      Dec(FParsePos);
      C := ExprCh(FParsePos);
      if FCompModifiers.X and ((C = '#') or IsIgnoredChar(C)) then
      begin
        { extended syntax: blanks, and comments to the end of the line }
        if C = '#' then
        begin
          while (FParsePos < L) and (ExprCh(FParsePos) <> #13) and (ExprCh(FParsePos) <> #10) do
            Inc(FParsePos);
          while (ExprCh(FParsePos) = #13) or (ExprCh(FParsePos) = #10) do
            Inc(FParsePos);
        end
        else
          while IsIgnoredChar(ExprCh(FParsePos)) do
            Inc(FParsePos);
        Ret := NewNode(opComment);
      end
      else
      begin
        { a run of plain characters, less its last one if a quantifier follows }
        Len := 0;
        while (FParsePos + Len < L) and not IsMetaSymbol1(ExprCh(FParsePos + Len)) do
          Inc(Len);
        if Len <= 0 then
        begin
          if C <> '{' then
            Error(reeRarseAtomInternalDisaster);
          { a '{' that starts an atom is a plain character }
          Len := 1;
          while (FParsePos + Len < L) and not IsMetaSymbol1(ExprCh(FParsePos + Len)) do
            Inc(Len);
        end;
        Ender := ExprCh(FParsePos + Len);
        if (Len > 1) and ((Ender = '*') or (Ender = '+') or (Ender = '?') or (Ender = '{')) then
          Dec(Len);
        FlagP := FlagP or flHasWidth;
        if Len = 1 then
          FlagP := FlagP or flSimple;
        if FCompModifiers.I then
          Ret := NewNode(opExactlyCI)
        else
          Ret := NewNode(opExactly);
        Lit := Length(FLits) + 1;
        FNodes[Ret].Arg := Lit;
        while (Len > 0) and (not FCompModifiers.X or (ExprCh(FParsePos) <> '#')) do
        begin
          if not FCompModifiers.X or not IsIgnoredChar(ExprCh(FParsePos)) then
            FLits := FLits + ExprCh(FParsePos);
          Inc(FParsePos);
          Dec(Len);
        end;
        FNodes[Ret].Len := Length(FLits) + 1 - Lit;
      end;
    end;
  end;
  Result := Ret;
end;

{ the bytes a class can start with, as Free Pascal's first-character optimisation sees them }
function TRegExpr.ClassSet(AClass: Integer; AIgnoreCase: Boolean): TRegExprCharset;
var
  K, M: Integer;
  W: TRegExprCharset;
begin
  Result := FClasses[AClass];
  if AIgnoreCase then
    for K := 0 to 255 do
      if K in FClasses[AClass] then
        Include(Result, Ord(InvChar(Chr(K))));
  M := FClassMetas[AClass];
  if M = 0 then
    Exit;
  W := [];
  for K := 1 to Length(FWordChars) do
    Include(W, Ord(FWordChars[K]));
  if M and (1 shl mcWord) <> 0 then Result := Result + W;
  if M and (1 shl mcNotWord) <> 0 then Result := Result + ([0..255] - W);
  W := [];
  for K := 1 to Length(FSpaceChars) do
    Include(W, Ord(FSpaceChars[K]));
  if M and (1 shl mcSpace) <> 0 then Result := Result + W;
  if M and (1 shl mcNotSpace) <> 0 then Result := Result + ([0..255] - W);
  if M and (1 shl mcDigit) <> 0 then Result := Result + [48..57];
  if M and (1 shl mcNotDigit) <> 0 then Result := Result + ([0..255] - [48..57]);
  if M and (1 shl mcVert) <> 0 then Result := Result + [10..13];
  if M and (1 shl mcNotVert) <> 0 then Result := Result + ([0..255] - [10..13]);
  if M and (1 shl mcHorz) <> 0 then Result := Result + [9, 32, $A0];
  if M and (1 shl mcNotHorz) <> 0 then Result := Result + ([0..255] - [9, 32, $A0]);
end;

{ the bytes a match can start with; ExecPrim tries only the positions holding one (the end counts as #0) }
procedure TRegExpr.FillFirst(N: Integer);
var
  K, Nx: Integer;
  W: TRegExprCharset;
begin
  if FStackBase - PtrUInt(@K) > MatchStackBudget then
    StackOverflow;
  while N >= 0 do
  begin
    Nx := FNodes[N].Next;
    case FNodes[N].Op of
      opBSubExp, opBSubExpCI, opAny, opAnyML, opEnd:
        begin
          FFirstSet := [0..255];
          Exit;
        end;
      opBol, opBolML, opBound, opNotBound, opNothing, opComment, opBack:
        ;
      opEol, opEolML:
        begin
          Include(FFirstSet, 0);
          if ModifierM then
            for K := 1 to Length(FLineSeparators) do
              Include(FFirstSet, Ord(FLineSeparators[K]));
          Exit;
        end;
      opAnyDigit, opNotDigit, opAnyLetter, opNotLetter, opAnySpace, opNotSpace, opAnyVertSep, opNotVertSep,
      opAnyHorzSep, opNotHorzSep:
        begin
          W := [];
          case FNodes[N].Op of
            opAnyDigit, opNotDigit: W := [48..57];
            opAnyLetter, opNotLetter:
              for K := 1 to Length(FWordChars) do
                Include(W, Ord(FWordChars[K]));
            opAnySpace, opNotSpace:
              for K := 1 to Length(FSpaceChars) do
                Include(W, Ord(FSpaceChars[K]));
            opAnyVertSep, opNotVertSep: W := [10..13];
            opAnyHorzSep, opNotHorzSep: W := [9, 32, $A0];
          end;
          case FNodes[N].Op of
            opNotDigit, opNotLetter, opNotSpace, opNotVertSep, opNotHorzSep: W := [0..255] - W;
          end;
          FFirstSet := FFirstSet + W;
          Exit;
        end;
      opExactly, opExactlyCI:
        begin
          Include(FFirstSet, Ord(FLits[FNodes[N].Arg]));
          if FNodes[N].Op = opExactlyCI then
            Include(FFirstSet, Ord(InvChar(FLits[FNodes[N].Arg])));
          Exit;
        end;
      opAnyOf:
        begin
          FFirstSet := FFirstSet + ClassSet(FNodes[N].Arg, False);
          Exit;
        end;
      opAnyBut:
        begin
          FFirstSet := FFirstSet + ([0..255] - ClassSet(FNodes[N].Arg, False));
          Exit;
        end;
      opAnyOfCI:
        begin
          FFirstSet := FFirstSet + ClassSet(FNodes[N].Arg, True);
          Exit;
        end;
      opAnyButCI:
        begin
          FFirstSet := FFirstSet + ([0..255] - ClassSet(FNodes[N].Arg, True));
          Exit;
        end;
      opOpen, opClose, opLoopEntry:
        begin
          FillFirst(Nx);
          Exit;
        end;
      opBranch:
        if (Nx < 0) or (FNodes[Nx].Op <> opBranch) then
          Nx := FNodes[N].Body
        else
        begin
          repeat
            FillFirst(FNodes[N].Body);
            N := FNodes[N].Next;
          until (N < 0) or (FNodes[N].Op <> opBranch);
          Exit;
        end;
      opLoop, opLoopNG:
        begin
          FillFirst(FNodes[N].Body);
          if FNodes[N].Min = 0 then
            FillFirst(Nx);
          Exit;
        end;
      opStar, opStarNG:
        FillFirst(FNodes[N].Body);
      opPlus, opPlusNG:
        begin
          FillFirst(FNodes[N].Body);
          Exit;
        end;
      opBraces, opBracesNG:
        begin
          FillFirst(FNodes[N].Body);
          if FNodes[N].Min > 0 then
            Exit;
        end;
    else
      Error(reeUnknownOpcodeInFillFirst);
    end;
    N := Nx;
  end;
end;

{ ---- the matcher ---- }

function TRegExpr.InCh(I: Integer): REChar;
begin
  if (I >= 0) and (I < FInputLen) then
    Result := FInputString[I + 1]
  else
    Result := #0;
end;

function TRegExpr.InClass(AClass: Integer; C: REChar; AIgnoreCase: Boolean): Boolean;
var
  M: Integer;
begin
  if AIgnoreCase then
    C := UpperCh(C);
  Result := Ord(C) in FClasses[AClass];
  M := FClassMetas[AClass];
  if Result or (M = 0) then
    Exit;
  if (M and (1 shl mcWord) <> 0) and IsWordChar(C) then Result := True
  else if (M and (1 shl mcNotWord) <> 0) and not IsWordChar(C) then Result := True
  else if (M and (1 shl mcSpace) <> 0) and IsSpaceChar(C) then Result := True
  else if (M and (1 shl mcNotSpace) <> 0) and not IsSpaceChar(C) then Result := True
  else if (M and (1 shl mcDigit) <> 0) and IsDigitChar(C) then Result := True
  else if (M and (1 shl mcNotDigit) <> 0) and not IsDigitChar(C) then Result := True
  else if (M and (1 shl mcVert) <> 0) and IsLineSeparator(C) then Result := True
  else if (M and (1 shl mcNotVert) <> 0) and not IsLineSeparator(C) then Result := True
  else if (M and (1 shl mcHorz) <> 0) and IsHorzSeparator(C) then Result := True
  else if (M and (1 shl mcNotHorz) <> 0) and not IsHorzSeparator(C) then Result := True;
end;

{ how many times the one-character node P matches from FPos (at most AMax); FPos moves past them }
function TRegExpr.RegRepeat(P, AMax: Integer): Integer;
var
  Scan, TheMax, No, GS, GE, K: Integer;
  C, IC: REChar;
begin
  Result := 0;
  Scan := FPos;
  TheMax := FInputLen - Scan;
  if TheMax > AMax then
    TheMax := AMax;
  case FNodes[P].Op of
    opAny:
      begin
        Result := TheMax;
        Inc(Scan, Result);
      end;
    opExactly:
      begin
        C := FLits[FNodes[P].Arg];
        while (Result < TheMax) and (InCh(Scan) = C) do
        begin
          Inc(Result);
          Inc(Scan);
        end;
      end;
    opExactlyCI:
      begin
        C := FLits[FNodes[P].Arg];
        while (Result < TheMax) and (InCh(Scan) = C) do
        begin
          Inc(Result);
          Inc(Scan);
        end;
        if Result < TheMax then
        begin
          IC := InvChar(C);
          while (Result < TheMax) and ((InCh(Scan) = C) or (InCh(Scan) = IC)) do
          begin
            Inc(Result);
            Inc(Scan);
          end;
        end;
      end;
    opBSubExp, opBSubExpCI:
      begin
        { whole copies of the group, up to AMax; FPos follows each one }
        No := GrpIndexes[FNodes[P].Arg];
        if No < 0 then
          Exit;
        GS := StartP[No];
        GE := EndP[No];
        if (GS < 0) or (GE < 0) then
          Exit;
        if GE <= GS then
        begin
          Result := AMax;
          Exit;
        end;
        repeat
          for K := GS to GE - 1 do
          begin
            if Scan >= FInputLen then
              Exit;
            if (InCh(Scan) <> InCh(K)) and ((FNodes[P].Op = opBSubExp) or (InCh(Scan) <> InvChar(InCh(K)))) then
              Exit;
            Inc(Scan);
          end;
          Inc(Result);
          FPos := Scan;
        until Result >= AMax;
        Exit;
      end;
    opAnyDigit:
      while (Result < TheMax) and IsDigitChar(InCh(Scan)) do begin Inc(Result); Inc(Scan); end;
    opNotDigit:
      while (Result < TheMax) and not IsDigitChar(InCh(Scan)) do begin Inc(Result); Inc(Scan); end;
    opAnyLetter:
      while (Result < TheMax) and IsWordChar(InCh(Scan)) do begin Inc(Result); Inc(Scan); end;
    opNotLetter:
      while (Result < TheMax) and not IsWordChar(InCh(Scan)) do begin Inc(Result); Inc(Scan); end;
    opAnySpace:
      while (Result < TheMax) and IsSpaceChar(InCh(Scan)) do begin Inc(Result); Inc(Scan); end;
    opNotSpace:
      while (Result < TheMax) and not IsSpaceChar(InCh(Scan)) do begin Inc(Result); Inc(Scan); end;
    opAnyVertSep:
      while (Result < TheMax) and IsLineSeparator(InCh(Scan)) do begin Inc(Result); Inc(Scan); end;
    opNotVertSep:
      while (Result < TheMax) and not IsLineSeparator(InCh(Scan)) do begin Inc(Result); Inc(Scan); end;
    opAnyHorzSep:
      while (Result < TheMax) and IsHorzSeparator(InCh(Scan)) do begin Inc(Result); Inc(Scan); end;
    opNotHorzSep:
      while (Result < TheMax) and not IsHorzSeparator(InCh(Scan)) do begin Inc(Result); Inc(Scan); end;
    opAnyOf:
      while (Result < TheMax) and InClass(FNodes[P].Arg, InCh(Scan), False) do begin Inc(Result); Inc(Scan); end;
    opAnyBut:
      while (Result < TheMax) and not InClass(FNodes[P].Arg, InCh(Scan), False) do begin Inc(Result); Inc(Scan); end;
    opAnyOfCI:
      while (Result < TheMax) and InClass(FNodes[P].Arg, InCh(Scan), True) do begin Inc(Result); Inc(Scan); end;
    opAnyButCI:
      while (Result < TheMax) and not InClass(FNodes[P].Arg, InCh(Scan), True) do begin Inc(Result); Inc(Scan); end;
  else
    begin
      Error(reeRegRepeatCalledInappropriately);
      Exit;
    end;
  end;
  FPos := Scan;
end;

{ a group's start (Slot < NSUBEXP) or end, kept in the undo log so a failed path can be taken back }
procedure TRegExpr.SetCap(Slot, Value: Integer);
begin
  if FUndoTop + 2 > Length(FUndo) then
    SetLength(FUndo, FUndoTop * 2 + 64);
  FUndo[FUndoTop] := Slot;
  if Slot < NSUBEXP then
  begin
    FUndo[FUndoTop + 1] := StartP[Slot];
    StartP[Slot] := Value;
  end
  else
  begin
    FUndo[FUndoTop + 1] := EndP[Slot - NSUBEXP];
    EndP[Slot - NSUBEXP] := Value;
  end;
  Inc(FUndoTop, 2);
end;

procedure TRegExpr.Rollback(H: Integer);
var
  Slot: Integer;
begin
  while FUndoTop > H do
  begin
    Dec(FUndoTop, 2);
    Slot := FUndo[FUndoTop];
    if Slot < NSUBEXP then
      StartP[Slot] := FUndo[FUndoTop + 1]
    else
      EndP[Slot - NSUBEXP] := FUndo[FUndoTop + 1];
  end;
end;

{ Free Pascal's TRegExpr recurses until the stack runs out on an expression like (a?)?? or ^?? (in its
  first-character analysis) and raises EStackOverflow; this one stops at MatchStackBudget bytes of stack there,
  and at MatchChoiceLimit choice points in the matcher }
procedure TRegExpr.StackOverflow;
var
  E: ERegExpr;
begin
  E := ERegExpr.Create('Stack overflow');
  E.ErrorCode := 0;
  E.CompilerErrorPos := 0;
  raise E;
end;

{ push a choice point: what to do if the path taken after it fails }
procedure TRegExpr.PushChoice(AKind, ANode, ASave, ANo: Integer);
begin
  if FChoiceTop >= Length(FChoices) then
  begin
    if FChoiceTop >= MatchChoiceLimit then
      StackOverflow;
    SetLength(FChoices, FChoiceTop * 2 + 64);
  end;
  FChoices[FChoiceTop].Kind := AKind;
  FChoices[FChoiceTop].Node := ANode;
  FChoices[FChoiceTop].Save := ASave;
  FChoices[FChoiceTop].H := FUndoTop;
  FChoices[FChoiceTop].No := ANo;
  FChoices[FChoiceTop].Lim := 0;
  FChoices[FChoiceTop].LIdx := 0;
  Inc(FChoiceTop);
end;

function TRegExpr.StarNextCh(N: Integer): REChar;
var
  Nx: Integer;
begin
  Result := #0;
  Nx := FNodes[N].Next;
  if (Nx >= 0) and (FNodes[Nx].Op = opExactly) then
    Result := FLits[FNodes[Nx].Arg];
end;

{ the first count from C.No on (down to C.Lim for a greedy repeat, up to it for a lazy one) where what follows
  the repeat can start; FPos is left there }
function TRegExpr.StarSeek(var C: TREChoice; AFirst: Boolean): Boolean;
var
  NextCh: REChar;
begin
  Result := False;
  NextCh := StarNextCh(C.Node);
  if C.Kind = ckStarG then
  begin
    if not AFirst then
    begin
      Dec(C.No);
      FPos := C.Save + C.No;
    end;
    while C.No >= C.Lim do
    begin
      if (NextCh = #0) or (InCh(FPos) = NextCh) then
      begin
        Result := True;
        Exit;
      end;
      Dec(C.No);
      FPos := C.Save + C.No;
    end;
  end
  else
  begin
    if not AFirst then
      Inc(C.No);
    while C.No <= C.Lim do
    begin
      FPos := C.Save + C.No;
      if (NextCh = #0) or (InCh(FPos) = NextCh) then
      begin
        Result := True;
        Exit;
      end;
      Inc(C.No);
    end;
  end;
end;

{ STAR, PLUS and BRACES on a one-character atom: count how far it reaches, then try what follows at each count,
  most first (greedy) or fewest first (lazy) }
function TRegExpr.StartRepeat(N: Integer): Boolean;
var
  C: TREChoice;
  BMax: Integer;
begin
  C.Node := N;
  C.Save := FPos;
  C.H := FUndoTop;
  C.LIdx := FLoopIdx;
  BMax := RegRepeat(FNodes[N].Body, FNodes[N].Max);
  if (FNodes[N].Op = opStarNG) or (FNodes[N].Op = opPlusNG) or (FNodes[N].Op = opBracesNG) then
  begin
    C.Kind := ckStarL;
    C.No := FNodes[N].Min;
    C.Lim := BMax;
  end
  else
  begin
    C.Kind := ckStarG;
    C.No := BMax;
    C.Lim := FNodes[N].Min;
  end;
  Result := StarSeek(C, True);
  if not Result then
    Exit;
  PushChoice(C.Kind, N, C.Save, C.No);
  FChoices[FChoiceTop - 1].H := C.H;
  FChoices[FChoiceTop - 1].Lim := C.Lim;
  FChoices[FChoiceTop - 1].LIdx := C.LIdx;
  if FLoopSaveTop >= Length(FLoopSaves) then
    SetLength(FLoopSaves, FLoopSaveTop * 2 + 16);
  FLoopSaves[FLoopSaveTop] := FLoopStack;
  Inc(FLoopSaveTop);
end;

{ match from node N at FPos. Backtracking keeps its choice points in FChoices, not on the stack: a failure
  takes the newest one and does what Free Pascal's recursive matcher does when that call returns False }
function TRegExpr.MatchPrim(N: Integer): Boolean;
var
  Nx, K, No, Base: Integer;
  C: REChar;
  B1, B2, Failed, Resumed: Boolean;
begin
  Result := False;
  Base := FChoiceTop;
  while True do
  begin
    Failed := False;
    while not Failed do
    begin
      if N < 0 then
        Error(reeMatchPrimCorruptedPointers);
      Nx := FNodes[N].Next;
      case FNodes[N].Op of
        opBound, opNotBound:
          begin
            B1 := (FPos = 0) or not IsWordChar(InCh(FPos - 1));
            B2 := (FPos = FInputLen) or not IsWordChar(InCh(FPos));
            Failed := (FNodes[N].Op = opBound) xor (B1 <> B2);
          end;
        opBol:
          Failed := FPos <> 0;
        opEol:
          Failed := FPos < FInputLen;
        opBolML:
          if FPos > 0 then
          begin
            C := InCh(FPos - 1);
            if (C <> FPairTail) or (FPos - 1 <= 0) or (InCh(FPos - 2) <> FPairHead) then
              { not between the two of a pair }
              Failed := ((C = FPairHead) and (InCh(FPos) = FPairTail)) or not FLineSepArray[Ord(C)];
          end;
        opEolML:
          if FPos < FInputLen then
          begin
            C := InCh(FPos);
            if (C <> FPairHead) or (InCh(FPos + 1) <> FPairTail) then
              Failed := ((C = FPairTail) and (FPos > 0) and (InCh(FPos - 1) = FPairHead))
                or not FLineSepArray[Ord(C)];
          end;
        opAny:
          if FPos = FInputLen then Failed := True else Inc(FPos);
        opAnyML:
          if (FPos = FInputLen) or ((InCh(FPos) = FPairHead) and (InCh(FPos + 1) = FPairTail))
            or FLineSepArray[Ord(InCh(FPos))] then
            Failed := True
          else
            Inc(FPos);
        opAnyDigit:
          if (FPos = FInputLen) or not IsDigitChar(InCh(FPos)) then Failed := True else Inc(FPos);
        opNotDigit:
          if (FPos = FInputLen) or IsDigitChar(InCh(FPos)) then Failed := True else Inc(FPos);
        opAnyLetter:
          if (FPos = FInputLen) or not IsWordChar(InCh(FPos)) then Failed := True else Inc(FPos);
        opNotLetter:
          if (FPos = FInputLen) or IsWordChar(InCh(FPos)) then Failed := True else Inc(FPos);
        opAnySpace:
          if (FPos = FInputLen) or not IsSpaceChar(InCh(FPos)) then Failed := True else Inc(FPos);
        opNotSpace:
          if (FPos = FInputLen) or IsSpaceChar(InCh(FPos)) then Failed := True else Inc(FPos);
        opAnyVertSep:
          if (FPos = FInputLen) or not IsLineSeparator(InCh(FPos)) then Failed := True else Inc(FPos);
        opNotVertSep:
          if (FPos = FInputLen) or IsLineSeparator(InCh(FPos)) then Failed := True else Inc(FPos);
        opAnyHorzSep:
          if (FPos = FInputLen) or not IsHorzSeparator(InCh(FPos)) then Failed := True else Inc(FPos);
        opNotHorzSep:
          if (FPos = FInputLen) or IsHorzSeparator(InCh(FPos)) then Failed := True else Inc(FPos);
        opExactly:
          begin
            for K := 0 to FNodes[N].Len - 1 do
              if FLits[FNodes[N].Arg + K] <> InCh(FPos + K) then
              begin
                Failed := True;
                Break;
              end;
            if not Failed then
              Inc(FPos, FNodes[N].Len);
          end;
        opExactlyCI:
          begin
            for K := 0 to FNodes[N].Len - 1 do
            begin
              C := FLits[FNodes[N].Arg + K];
              if (C <> InCh(FPos + K)) and (InvChar(C) <> InCh(FPos + K)) then
              begin
                Failed := True;
                Break;
              end;
            end;
            if not Failed then
              Inc(FPos, FNodes[N].Len);
          end;
        opBSubExp, opBSubExpCI:
          begin
            No := GrpIndexes[FNodes[N].Arg];
            if (No < 0) or (StartP[No] < 0) or (EndP[No] < 0) then
              Failed := True
            else
            begin
              K := StartP[No];
              while K < EndP[No] do
              begin
                if (FPos >= FInputLen) or ((InCh(FPos) <> InCh(K))
                  and ((FNodes[N].Op = opBSubExp) or (InCh(FPos) <> InvChar(InCh(K))))) then
                begin
                  Failed := True;
                  Break;
                end;
                Inc(FPos);
                Inc(K);
              end;
            end;
          end;
        opAnyOf, opAnyOfCI:
          if (FPos = FInputLen) or not InClass(FNodes[N].Arg, InCh(FPos), FNodes[N].Op = opAnyOfCI) then
            Failed := True
          else
            Inc(FPos);
        opAnyBut, opAnyButCI:
          if (FPos = FInputLen) or InClass(FNodes[N].Arg, InCh(FPos), FNodes[N].Op = opAnyButCI) then
            Failed := True
          else
            Inc(FPos);
        opNothing, opComment, opBack:
          ;
        opOpen:
          SetCap(FNodes[N].Arg, FPos);
        opClose:
          SetCap(NSUBEXP + FNodes[N].Arg, FPos);
        opBranch:
          begin
            { a choice point unless it is the choice's last alternative }
            if (Nx >= 0) and (FNodes[Nx].Op = opBranch) then
              PushChoice(ckBranch, N, FPos, 0);
            Nx := FNodes[N].Body;
          end;
        opLoopEntry:
          begin
            No := FLoopIdx;
            Inc(FLoopIdx);
            if FLoopIdx > LoopStackMax then
              Error(reeLoopStackExceeded);
            PushChoice(ckLoopEntry, N, FPos, No);
            FLoopStack[FLoopIdx] := 0;
          end;
        opLoop, opLoopNG:
          begin
            if FLoopIdx <= 0 then
              Error(reeLoopWithoutEntry);
            if FLoopStack[FLoopIdx] >= FNodes[N].Min then
            begin
              if FNodes[N].Op = opLoop then
              begin
                { greedy: once more first, then what follows }
                if FLoopStack[FLoopIdx] < FNodes[N].Max then
                begin
                  Inc(FLoopStack[FLoopIdx]);
                  PushChoice(ckLoopMore, N, FPos, FLoopIdx);
                  Nx := FNodes[N].Body;
                end
                else
                  Dec(FLoopIdx);
              end
              else
                { lazy: what follows first, still at this loop's level }
                PushChoice(ckLazyNext, N, FPos, 0);
            end
            else
            begin
              { not at the minimum yet }
              Inc(FLoopStack[FLoopIdx]);
              PushChoice(ckLoopMin, N, FPos, FLoopIdx);
              Nx := FNodes[N].Body;
            end;
          end;
        opStar, opPlus, opBraces, opStarNG, opPlusNG, opBracesNG:
          Failed := not StartRepeat(N);
        opEnd:
          begin
            FChoiceTop := Base;
            Result := True;
            Exit;
          end;
      else
        Error(reeMatchPrimMemoryCorruption);
      end;
      N := Nx;
    end;

    { backtrack to the newest choice point that has something left to try }
    Resumed := False;
    repeat
      if FChoiceTop <= Base then
        Exit;
      K := FChoiceTop - 1;
      case FChoices[K].Kind of
        ckBranch:
          begin
            FPos := FChoices[K].Save;
            Rollback(FChoices[K].H);
            N := FNodes[FChoices[K].Node].Next;
            Nx := FNodes[N].Next;
            if (Nx >= 0) and (FNodes[Nx].Op = opBranch) then
              FChoices[K].Node := N
            else
              Dec(FChoiceTop);
            N := FNodes[N].Body;
            Resumed := True;
          end;
        ckLoopEntry:
          begin
            FLoopIdx := FChoices[K].No;
            FPos := FChoices[K].Save;
            Dec(FChoiceTop);
          end;
        ckLoopMore:
          begin
            FLoopIdx := FChoices[K].No;
            FPos := FChoices[K].Save;
            Rollback(FChoices[K].H);
            Dec(FLoopIdx);
            N := FNodes[FChoices[K].Node].Next;
            Dec(FChoiceTop);
            Resumed := True;
          end;
        ckLazyNext:
          begin
            FPos := FChoices[K].Save;
            Rollback(FChoices[K].H);
            N := FChoices[K].Node;
            if FLoopStack[FLoopIdx] < FNodes[N].Max then
            begin
              Inc(FLoopStack[FLoopIdx]);
              FChoices[K].Kind := ckLazyMore;
              FChoices[K].No := FLoopIdx;
              N := FNodes[N].Body;
              Resumed := True;
            end
            else
            begin
              Dec(FLoopIdx);
              Dec(FChoiceTop);
            end;
          end;
        ckLazyMore:
          begin
            FLoopIdx := FChoices[K].No;
            FPos := FChoices[K].Save;
            Dec(FLoopIdx);
            Dec(FChoiceTop);
          end;
        ckLoopMin:
          begin
            FLoopIdx := FChoices[K].No;
            Dec(FLoopStack[FLoopIdx]);
            FPos := FChoices[K].Save;
            Dec(FChoiceTop);
          end;
        ckStarG, ckStarL:
          begin
            Rollback(FChoices[K].H);
            FLoopStack := FLoopSaves[FLoopSaveTop - 1];
            FLoopIdx := FChoices[K].LIdx;
            if StarSeek(FChoices[K], False) then
            begin
              N := FNodes[FChoices[K].Node].Next;
              Resumed := True;
            end
            else
            begin
              Dec(FLoopSaveTop);
              Dec(FChoiceTop);
            end;
          end;
      end;
    until Resumed;
  end;
end;

function TRegExpr.MatchAtOnePos(APos: Integer): Boolean;
begin
  FPos := APos;
  FUndoTop := 0;
  FChoiceTop := 0;
  FLoopSaveTop := 0;
  Result := MatchPrim(FStartNode);
  if Result then
  begin
    StartP[0] := APos;
    EndP[0] := FPos;
  end
  else
    Rollback(0);
end;

function TRegExpr.ExecPrim(AOffset: Integer; ATryOnce, ABackward: Boolean): Boolean;
var
  P: Integer;
begin
  Result := False;
  ClearMatches;
  if not FCompiled then
  begin
    Compile;
    if not FCompiled then
      Exit;
  end;
  if FInputString = '' then
  begin
    { an empty input never matches, not even an empty expression match }
    if FEmptyInputRaisesError then
      Error(reeNoInputStringSpecified);
    Exit;
  end;
  if AOffset < 1 then
  begin
    Error(reeOffsetMustBePositive);
    Exit;
  end;
  if AOffset > FInputLen + 1 then
    Exit;
  P := AOffset - 1;
  FLoopIdx := 0;
  if ATryOnce then
  begin
    if Ord(InCh(P)) in FFirstSet then
      Result := MatchAtOnePos(P);
    Exit;
  end;
  if ABackward then
  begin
    { from the offset's next position back to the start, as Free Pascal's does }
    Inc(P);
    while P >= 0 do
    begin
      if (P <= FInputLen) and (Ord(InCh(P)) in FFirstSet) and MatchAtOnePos(P) then
      begin
        Result := True;
        Exit;
      end;
      Dec(P);
    end;
  end
  else
    while P <= FInputLen do
    begin
      if (Ord(InCh(P)) in FFirstSet) and MatchAtOnePos(P) then
      begin
        Result := True;
        Exit;
      end;
      Inc(P);
    end;
end;

function TRegExpr.Exec(const AInputString: RegExprString): Boolean;
begin
  InputString := AInputString;
  Result := ExecPrim(1, False, False);
end;

function TRegExpr.Exec: Boolean;
begin
  Result := ExecPrim(1, False, False);
end;

function TRegExpr.Exec(AOffset: Integer): Boolean;
begin
  Result := ExecPrim(AOffset, False, False);
end;

function TRegExpr.ExecPos(AOffset: Integer): Boolean;
begin
  Result := ExecPrim(AOffset, False, False);
end;

function TRegExpr.ExecPos(AOffset: Integer; ATryOnce: Boolean): Boolean;
begin
  Result := ExecPrim(AOffset, ATryOnce, False);
end;

function TRegExpr.ExecPos(AOffset: Integer; ATryOnce, ABackward: Boolean): Boolean;
begin
  Result := ExecPrim(AOffset, ATryOnce, ABackward);
end;

function TRegExpr.ExecNext: Boolean;
begin
  Result := ExecNext(False);
end;

function TRegExpr.ExecNext(ABackward: Boolean): Boolean;
var
  Offset: Integer;
begin
  Result := False;
  if (StartP[0] < 0) or (EndP[0] < 0) then
  begin
    Error(reeExecNextWithoutExec);
    Exit;
  end;
  Offset := EndP[0] + 1;
  if StartP[0] = EndP[0] then
    Inc(Offset);  { past an empty match }
  Result := ExecPrim(Offset, False, ABackward);
end;

{ ---- substitution, Replace, Split ---- }

function TRegExpr.Substitute(const ATemplate: RegExprString): RegExprString;
type
  TMode = (smNormal, smOneUpper, smOneLower, smAllUpper, smAllLower);
var
  Mode: TMode;
  P, TLen, N, K, P0, P1: Integer;
  Ch: REChar;
  Chunk: RegExprString;

  { $n, $&, or either in braces, at Q (after the '$'): the number, 0 for &, -1 if none (Q stays) }
  function ParseVarName(var Q: Integer): Integer;
  var
    R: Integer;
    Braced: Boolean;
  begin
    Result := 0;
    R := Q;
    Braced := (R <= TLen) and (ATemplate[R] = '{');
    if Braced then
      Inc(R);
    if (R <= TLen) and (ATemplate[R] = '&') then
      Inc(R)
    else
      while (R <= TLen) and IsDigitChar(ATemplate[R]) do
      begin
        Result := Result * 10 + (Ord(ATemplate[R]) - Ord('0'));
        Inc(R);
      end;
    if Braced then
    begin
      if (R <= TLen) and (ATemplate[R] = '}') then
        Inc(R)
      else
        R := Q;
    end;
    if R = Q then
      Result := -1;
    Q := R;
  end;

begin
  Result := '';
  if not IsProgrammOk then
    Exit;
  if FInputString = '' then
  begin
    if FEmptyInputRaisesError then
      Error(reeNoInputStringSpecified);
    Exit;
  end;
  TLen := Length(ATemplate);
  Mode := smNormal;
  P := 1;
  while P <= TLen do
  begin
    Ch := ATemplate[P];
    Inc(P);
    N := -1;
    Chunk := '';
    if Ch = '$' then
    begin
      N := ParseVarName(P);
      if (N >= 0) and (N < NSUBEXP) then
        N := GrpIndexes[N];
    end;
    if N >= 0 then
    begin
      if N < NSUBEXP then
      begin
        P0 := StartP[N];
        P1 := EndP[N];
        if (P0 >= 0) and (P1 > P0) then
          Chunk := Copy(FInputString, P0 + 1, P1 - P0);
      end;
    end
    else if (Ch = EscChar) and (P <= TLen) then
    begin
      Ch := ATemplate[P];
      Inc(P);
      case Ch of
        'n': Chunk := FReplaceLineEnd;
        'x', 't', 'r', 'f', 'a', 'e':
          begin
            K := P - 2;
            Chunk := UnQuoteChar(K, TLen, ATemplate);
            P := K + 2;
          end;
        'l': Mode := smOneLower;
        'L': Mode := smAllLower;
        'u': Mode := smOneUpper;
        'U': Mode := smAllUpper;
      else
        Chunk := Ch;
      end;
    end
    else
      Chunk := Ch;  { a '$' that names nothing stays, the digits after it go }
    if Chunk <> '' then
    begin
      for K := 1 to Length(Chunk) do
        case Mode of
          smOneLower:
            begin
              Chunk[K] := LowerCh(Chunk[K]);
              Mode := smNormal;
            end;
          smAllLower: Chunk[K] := LowerCh(Chunk[K]);
          smOneUpper:
            begin
              Chunk[K] := UpperCh(Chunk[K]);
              Mode := smNormal;
            end;
          smAllUpper: Chunk[K] := UpperCh(Chunk[K]);
        end;
      Result := Result + Chunk;
      Mode := smNormal;
    end;
  end;
end;

procedure TRegExpr.Split(const AInputStr: RegExprString; APieces: TStrings);
var
  PrevPos: PtrInt;
begin
  PrevPos := 1;
  if Exec(AInputStr) then
    repeat
      APieces.Add(Copy(AInputStr, PrevPos, MatchPos[0] - PrevPos));
      PrevPos := MatchPos[0] + MatchLen[0];
    until not ExecNext;
  APieces.Add(Copy(AInputStr, PrevPos, MaxInt));
end;

function TRegExpr.Replace(const AInputStr: RegExprString; const AReplaceStr: RegExprString;
  AUseSubstitution: Boolean): RegExprString;
var
  PrevPos: PtrInt;
begin
  Result := '';
  PrevPos := 1;
  if Exec(AInputStr) then
    repeat
      Result := Result + Copy(AInputStr, PrevPos, MatchPos[0] - PrevPos);
      if AUseSubstitution then
        Result := Result + Substitute(AReplaceStr)
      else
        Result := Result + AReplaceStr;
      PrevPos := MatchPos[0] + MatchLen[0];
    until not ExecNext;
  Result := Result + Copy(AInputStr, PrevPos, MaxInt);
end;

function TRegExpr.ReplaceEx(const AInputStr: RegExprString; AReplaceFunc: TRegExprReplaceFunction): RegExprString;
var
  PrevPos: PtrInt;
begin
  Result := '';
  PrevPos := 1;
  if Exec(AInputStr) then
    repeat
      Result := Result + Copy(AInputStr, PrevPos, MatchPos[0] - PrevPos) + AReplaceFunc(Self);
      PrevPos := MatchPos[0] + MatchLen[0];
    until not ExecNext;
  Result := Result + Copy(AInputStr, PrevPos, MaxInt);
end;

function TRegExpr.Replace(const AInputStr: RegExprString; AReplaceFunc: TRegExprReplaceFunction): RegExprString;
begin
  Result := ReplaceEx(AInputStr, AReplaceFunc);
end;

end.
