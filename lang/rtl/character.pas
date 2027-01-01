unit Character;
{ gxPascal's RTL: Delphi's and Free Pascal's Character unit -- a character's kind (IsLetter, IsDigit, IsUpper ...), its
  category and its case, from Unicode's tables (chartabs.inc), the same on every system.

  gxPascal's strings are UTF-8 and a Char is one of their bytes, so a Char from 128 up is a part of a letter: by itself
  it is none of these.  The functions with a string and an index read the whole character there (IsLetter(S, I)), those
  with a UnicodeChar or a UCS4Char the character itself.  Written from Delphi's and Free Pascal's documentation. }

{$MODE DELPHI}

interface

uses
  SysUtils;

type
{$SCOPEDENUMS ON}
  TUnicodeCategory = (ucControl, ucFormat, ucUnassigned, ucPrivateUse, ucSurrogate, ucLowercaseLetter, ucModifierLetter,
    ucOtherLetter, ucTitlecaseLetter, ucUppercaseLetter, ucCombiningMark, ucEnclosingMark, ucNonSpacingMark,
    ucDecimalNumber, ucLetterNumber, ucOtherNumber, ucConnectPunctuation, ucDashPunctuation, ucClosePunctuation,
    ucFinalPunctuation, ucInitialPunctuation, ucOtherPunctuation, ucOpenPunctuation, ucCurrencySymbol, ucModifierSymbol,
    ucMathSymbol, ucOtherSymbol, ucLineSeparator, ucParagraphSeparator, ucSpaceSeparator);
{$SCOPEDENUMS OFF}
  TUnicodeCategorySet = set of TUnicodeCategory;

  TCharacter = class sealed
  public
    constructor Create;
    class function ConvertFromUtf32(C: UCS4Char): string; static;
    class function ConvertToUtf32(const S: string; Index: Integer): UCS4Char; overload; static;
    class function ConvertToUtf32(const S: string; Index: Integer; out CharLength: Integer): UCS4Char; overload; static;
    class function ConvertToUtf32(const HighSurrogate, LowSurrogate: UnicodeChar): UCS4Char; overload; static;
    class function GetNumericValue(C: UCS4Char): Double; overload; static;
    class function GetNumericValue(C: UnicodeChar): Double; overload; static;
    class function GetNumericValue(const S: string; Index: Integer): Double; overload; static;
    class function GetUnicodeCategory(C: UCS4Char): TUnicodeCategory; overload; static;
    class function GetUnicodeCategory(C: UnicodeChar): TUnicodeCategory; overload; static;
    class function GetUnicodeCategory(const S: string; Index: Integer): TUnicodeCategory; overload; static;
    class function IsControl(C: UnicodeChar): Boolean; overload; static;
    class function IsControl(const S: string; Index: Integer): Boolean; overload; static;
    class function IsDefined(C: UnicodeChar): Boolean; overload; static;
    class function IsDefined(const S: string; Index: Integer): Boolean; overload; static;
    class function IsDigit(C: UnicodeChar): Boolean; overload; static;
    class function IsDigit(const S: string; Index: Integer): Boolean; overload; static;
    class function IsHighSurrogate(C: UnicodeChar): Boolean; static;
    class function IsLetter(C: UnicodeChar): Boolean; overload; static;
    class function IsLetter(const S: string; Index: Integer): Boolean; overload; static;
    class function IsLetterOrDigit(C: UnicodeChar): Boolean; overload; static;
    class function IsLetterOrDigit(const S: string; Index: Integer): Boolean; overload; static;
    class function IsLower(C: UnicodeChar): Boolean; overload; static;
    class function IsLower(const S: string; Index: Integer): Boolean; overload; static;
    class function IsLowSurrogate(C: UnicodeChar): Boolean; static;
    class function IsNumber(C: UnicodeChar): Boolean; overload; static;
    class function IsNumber(const S: string; Index: Integer): Boolean; overload; static;
    class function IsPunctuation(C: UnicodeChar): Boolean; overload; static;
    class function IsPunctuation(const S: string; Index: Integer): Boolean; overload; static;
    class function IsSeparator(C: UnicodeChar): Boolean; overload; static;
    class function IsSeparator(const S: string; Index: Integer): Boolean; overload; static;
    class function IsSurrogate(C: UnicodeChar): Boolean; static;
    class function IsSurrogatePair(const HighSurrogate, LowSurrogate: UnicodeChar): Boolean; static;
    class function IsSymbol(C: UnicodeChar): Boolean; overload; static;
    class function IsSymbol(const S: string; Index: Integer): Boolean; overload; static;
    class function IsUpper(C: UnicodeChar): Boolean; overload; static;
    class function IsUpper(const S: string; Index: Integer): Boolean; overload; static;
    class function IsWhiteSpace(C: UnicodeChar): Boolean; overload; static;
    class function IsWhiteSpace(const S: string; Index: Integer): Boolean; overload; static;
    class function ToLower(C: UnicodeChar): UnicodeChar; overload; static;
    class function ToLower(const S: string): string; overload; static;
    class function ToUpper(C: UnicodeChar): UnicodeChar; overload; static;
    class function ToUpper(const S: string): string; overload; static;
  end;

  { C.IsLetter, Char.IsDigit(C), C.IsInArray(['a', 'b']) }
  TCharHelper = type helper for Char
  public
    const MaxValue = #255;
    const MinValue = #0;
    class function ConvertFromUtf32(C: UCS4Char): string; static;
    class function ConvertToUtf32(const S: string; Index: Integer): UCS4Char; overload; static;
    class function ConvertToUtf32(const S: string; Index: Integer; out CharLength: Integer): UCS4Char; overload; static;
    class function GetNumericValue(const S: string; Index: Integer): Double; overload; static;
    class function GetUnicodeCategory(const S: string; Index: Integer): TUnicodeCategory; overload; static;
    class function IsControl(const S: string; Index: Integer): Boolean; overload; static;
    class function IsDefined(const S: string; Index: Integer): Boolean; overload; static;
    class function IsDigit(const S: string; Index: Integer): Boolean; overload; static;
    class function IsLetter(const S: string; Index: Integer): Boolean; overload; static;
    class function IsLetterOrDigit(const S: string; Index: Integer): Boolean; overload; static;
    class function IsLower(const S: string; Index: Integer): Boolean; overload; static;
    class function IsNumber(const S: string; Index: Integer): Boolean; overload; static;
    class function IsPunctuation(const S: string; Index: Integer): Boolean; overload; static;
    class function IsSeparator(const S: string; Index: Integer): Boolean; overload; static;
    class function IsSymbol(const S: string; Index: Integer): Boolean; overload; static;
    class function IsUpper(const S: string; Index: Integer): Boolean; overload; static;
    class function IsWhiteSpace(const S: string; Index: Integer): Boolean; overload; static;
    class function ToLower(const S: string): string; overload; static;
    class function ToUpper(const S: string): string; overload; static;
    function GetNumericValue: Double; overload;
    function GetUnicodeCategory: TUnicodeCategory; overload;
    function IsControl: Boolean; overload;
    function IsDefined: Boolean; overload;
    function IsDigit: Boolean; overload;
    function IsInArray(const SomeChars: array of Char): Boolean;
    function IsLetter: Boolean; overload;
    function IsLetterOrDigit: Boolean; overload;
    function IsLower: Boolean; overload;
    function IsNumber: Boolean; overload;
    function IsPunctuation: Boolean; overload;
    function IsSeparator: Boolean; overload;
    function IsSymbol: Boolean; overload;
    function IsUpper: Boolean; overload;
    function IsWhiteSpace: Boolean; overload;
    function ToLower: Char; overload;
    function ToUpper: Char; overload;
  end;

  TWideCharHelper = type helper for WideChar
  public
    function GetNumericValue: Double;
    function GetUnicodeCategory: TUnicodeCategory;
    function IsControl: Boolean;
    function IsDefined: Boolean;
    function IsDigit: Boolean;
    function IsHighSurrogate: Boolean;
    function IsInArray(const SomeChars: array of WideChar): Boolean;
    function IsLetter: Boolean;
    function IsLetterOrDigit: Boolean;
    function IsLower: Boolean;
    function IsLowSurrogate: Boolean;
    function IsNumber: Boolean;
    function IsPunctuation: Boolean;
    function IsSeparator: Boolean;
    function IsSurrogate: Boolean;
    function IsSymbol: Boolean;
    function IsUpper: Boolean;
    function IsWhiteSpace: Boolean;
    function ToLower: WideChar;
    function ToUpper: WideChar;
  end;

function ConvertFromUtf32(C: UCS4Char): string;
function ConvertToUtf32(const S: string; Index: Integer): UCS4Char; overload;
function ConvertToUtf32(const S: string; Index: Integer; out CharLength: Integer): UCS4Char; overload;
function ConvertToUtf32(const HighSurrogate, LowSurrogate: UnicodeChar): UCS4Char; overload;
function GetNumericValue(C: UnicodeChar): Double; overload;
function GetNumericValue(const S: string; Index: Integer): Double; overload;
function GetUnicodeCategory(C: UnicodeChar): TUnicodeCategory; overload;
function GetUnicodeCategory(const S: string; Index: Integer): TUnicodeCategory; overload;
function IsControl(C: UnicodeChar): Boolean; overload;
function IsControl(const S: string; Index: Integer): Boolean; overload;
function IsDefined(C: UnicodeChar): Boolean; overload;
function IsDefined(const S: string; Index: Integer): Boolean; overload;
function IsDigit(C: UnicodeChar): Boolean; overload;
function IsDigit(const S: string; Index: Integer): Boolean; overload;
function IsHighSurrogate(C: UnicodeChar): Boolean;
function IsLetter(C: UnicodeChar): Boolean; overload;
function IsLetter(const S: string; Index: Integer): Boolean; overload;
function IsLetterOrDigit(C: UnicodeChar): Boolean; overload;
function IsLetterOrDigit(const S: string; Index: Integer): Boolean; overload;
function IsLower(C: UnicodeChar): Boolean; overload;
function IsLower(const S: string; Index: Integer): Boolean; overload;
function IsLowSurrogate(C: UnicodeChar): Boolean;
function IsNumber(C: UnicodeChar): Boolean; overload;
function IsNumber(const S: string; Index: Integer): Boolean; overload;
function IsPunctuation(C: UnicodeChar): Boolean; overload;
function IsPunctuation(const S: string; Index: Integer): Boolean; overload;
function IsSeparator(C: UnicodeChar): Boolean; overload;
function IsSeparator(const S: string; Index: Integer): Boolean; overload;
function IsSurrogate(C: UnicodeChar): Boolean;
function IsSurrogatePair(const HighSurrogate, LowSurrogate: UnicodeChar): Boolean;
function IsSymbol(C: UnicodeChar): Boolean; overload;
function IsSymbol(const S: string; Index: Integer): Boolean; overload;
function IsUpper(C: UnicodeChar): Boolean; overload;
function IsUpper(const S: string; Index: Integer): Boolean; overload;
function IsWhiteSpace(C: UnicodeChar): Boolean; overload;
function IsWhiteSpace(const S: string; Index: Integer): Boolean; overload;
function ToLower(C: UnicodeChar): UnicodeChar; overload;
function ToLower(const S: string): string; overload;
function ToUpper(C: UnicodeChar): UnicodeChar; overload;
function ToUpper(const S: string): string; overload;

{ by the code point (gxPascal's: what the others, and RegularExpressions, use) }
function CodeCategory(C: LongInt): TUnicodeCategory;
function CodeLower(C: LongInt): LongInt;
function CodeUpper(C: LongInt): LongInt;
function CodeIn(C: LongInt; const Kinds: TUnicodeCategorySet): Boolean;
function CodeWhiteSpace(C: LongInt): Boolean;
function CodeNumber(C: LongInt): Double;

implementation

{$I chartabs.inc}

const
  Letters = [TUnicodeCategory.ucLowercaseLetter, TUnicodeCategory.ucModifierLetter, TUnicodeCategory.ucOtherLetter,
    TUnicodeCategory.ucTitlecaseLetter, TUnicodeCategory.ucUppercaseLetter];
  Numbers = [TUnicodeCategory.ucDecimalNumber, TUnicodeCategory.ucLetterNumber, TUnicodeCategory.ucOtherNumber];
  Punctuation = [TUnicodeCategory.ucConnectPunctuation, TUnicodeCategory.ucDashPunctuation,
    TUnicodeCategory.ucClosePunctuation, TUnicodeCategory.ucFinalPunctuation, TUnicodeCategory.ucInitialPunctuation,
    TUnicodeCategory.ucOtherPunctuation, TUnicodeCategory.ucOpenPunctuation];
  Symbols = [TUnicodeCategory.ucCurrencySymbol, TUnicodeCategory.ucModifierSymbol, TUnicodeCategory.ucMathSymbol,
    TUnicodeCategory.ucOtherSymbol];
  Separators = [TUnicodeCategory.ucLineSeparator, TUnicodeCategory.ucParagraphSeparator, TUnicodeCategory.ucSpaceSeparator];

{ by the code point }

{ the entry of CategoryStarts that C is in }
function CategoryAt(C: LongInt): Integer;
var
  Lo, Hi, M: Integer;
begin
  Lo := 0;
  Hi := High(CategoryStarts);
  while Lo < Hi do
  begin
    M := (Lo + Hi + 1) div 2;
    if CategoryStarts[M] shr 5 <= C then
      Lo := M
    else
      Hi := M - 1;
  end;
  Result := Lo;
end;

function CodeCategory(C: LongInt): TUnicodeCategory;
begin
  if (C < 0) or (C > $10FFFF) then
    Result := TUnicodeCategory.ucUnassigned
  else
    Result := TUnicodeCategory(CategoryStarts[CategoryAt(C)] and 31);
end;

function CodeIn(C: LongInt; const Kinds: TUnicodeCategorySet): Boolean;
begin
  Result := CodeCategory(C) in Kinds;
end;

{ C's other case by a table of runs (first, last, step, distance), in the order of their first }
function CaseBy(const Runs: array of LongInt; C: LongInt): LongInt;
var
  Lo, Hi, M: Integer;
begin
  Result := C;
  Lo := 0;
  Hi := Length(Runs) div 4 - 1;
  while Lo <= Hi do
  begin
    M := (Lo + Hi) div 2;
    if C < Runs[M * 4] then
      Hi := M - 1
    else if C > Runs[M * 4 + 1] then
      Lo := M + 1
    else
    begin
      if (C - Runs[M * 4]) mod Runs[M * 4 + 2] = 0 then
        Result := C + Runs[M * 4 + 3];
      Exit;
    end;
  end;
end;

function CodeLower(C: LongInt): LongInt;
begin
  if C < 128 then
  begin
    Result := C;
    if (C >= Ord('A')) and (C <= Ord('Z')) then
      Inc(Result, 32);
  end
  else
    Result := CaseBy(LowerRuns, C);
end;

function CodeUpper(C: LongInt): LongInt;
begin
  if C < 128 then
  begin
    Result := C;
    if (C >= Ord('a')) and (C <= Ord('z')) then
      Dec(Result, 32);
  end
  else
    Result := CaseBy(UpperRuns, C);
end;

function CodeWhiteSpace(C: LongInt): Boolean;
begin
  Result := ((C >= 9) and (C <= 13)) or (C = $85) or CodeIn(C, Separators);
end;

function CodeNumber(C: LongInt): Double;
var
  I, First: Integer;
begin
  Result := -1;
  if CodeCategory(C) = TUnicodeCategory.ucDecimalNumber then
  begin
    { the digits stand in tens, from their 0 up }
    First := CategoryStarts[CategoryAt(C)] shr 5;
    Exit((C - First) mod 10);
  end;
  I := 0;
  while I < High(NumberRuns) do
  begin
    if (C >= NumberRuns[I]) and (C < NumberRuns[I] + NumberRuns[I + 1]) then
      Exit((NumberRuns[I + 2] + Double(C - NumberRuns[I]) * NumberRuns[I + 4]) / NumberRuns[I + 3]);
    Inc(I, 5);
  end;
end;

{ strings }

function ConvertFromUtf32(C: UCS4Char): string;
var
  N: LongInt;
begin
  N := LongInt(C);
  if (N < 0) or (N > $10FFFF) or ((N >= $D800) and (N <= $DFFF)) then
    raise EArgumentOutOfRangeException.Create('Not a valid UTF32 character');
  if N < $80 then
    Result := Chr(N)
  else if N < $800 then
    Result := Chr($C0 or (N shr 6)) + Chr($80 or (N and $3F))
  else if N < $10000 then
    Result := Chr($E0 or (N shr 12)) + Chr($80 or ((N shr 6) and $3F)) + Chr($80 or (N and $3F))
  else
    Result := Chr($F0 or (N shr 18)) + Chr($80 or ((N shr 12) and $3F)) + Chr($80 or ((N shr 6) and $3F)) +
      Chr($80 or (N and $3F));
end;

function ConvertToUtf32(const S: string; Index: Integer; out CharLength: Integer): UCS4Char;
var
  B, N, I: Integer;
  C: LongInt;
begin
  if (Index < 1) or (Index > Length(S)) then
    raise EArgumentOutOfRangeException.CreateFmt('Index out of range (%d).  Must be >= 1 and <= %d', [Index, Length(S)]);
  B := Ord(S[Index]);
  CharLength := 1;
  if B < $80 then
    Exit(UCS4Char(B));
  if (B >= $C2) and (B < $E0) then
  begin
    N := 1;
    C := B and $1F;
  end
  else if (B >= $E0) and (B < $F0) then
  begin
    N := 2;
    C := B and $0F;
  end
  else if (B >= $F0) and (B < $F5) then
  begin
    N := 3;
    C := B and $07;
  end
  else
    { the middle of a character, or no UTF-8: no character of Unicode's }
    Exit(UCS4Char($FFFD));
  if Index + N > Length(S) then
    Exit(UCS4Char($FFFD));
  for I := 1 to N do
  begin
    B := Ord(S[Index + I]);
    if (B and $C0) <> $80 then
      Exit(UCS4Char($FFFD));
    C := (C shl 6) or (B and $3F);
  end;
  CharLength := N + 1;
  Result := UCS4Char(C);
end;

function ConvertToUtf32(const S: string; Index: Integer): UCS4Char;
var
  N: Integer;
begin
  Result := ConvertToUtf32(S, Index, N);
end;

function ConvertToUtf32(const HighSurrogate, LowSurrogate: UnicodeChar): UCS4Char;
begin
  if not IsHighSurrogate(HighSurrogate) or not IsLowSurrogate(LowSurrogate) then
    raise EArgumentOutOfRangeException.Create('Invalid surrogate pair');
  Result := UCS4Char($10000 + ((LongInt(Ord(HighSurrogate)) - $D800) shl 10) + (LongInt(Ord(LowSurrogate)) - $DC00));
end;

function CodeAt(const S: string; Index: Integer): LongInt;
begin
  Result := LongInt(ConvertToUtf32(S, Index));
end;

function GetNumericValue(C: UnicodeChar): Double;
begin
  Result := CodeNumber(Ord(C));
end;

function GetNumericValue(const S: string; Index: Integer): Double;
begin
  Result := CodeNumber(CodeAt(S, Index));
end;

function GetUnicodeCategory(C: UnicodeChar): TUnicodeCategory;
begin
  Result := CodeCategory(Ord(C));
end;

function GetUnicodeCategory(const S: string; Index: Integer): TUnicodeCategory;
begin
  Result := CodeCategory(CodeAt(S, Index));
end;

function IsControl(C: UnicodeChar): Boolean;
begin
  Result := CodeCategory(Ord(C)) = TUnicodeCategory.ucControl;
end;

function IsControl(const S: string; Index: Integer): Boolean;
begin
  Result := CodeCategory(CodeAt(S, Index)) = TUnicodeCategory.ucControl;
end;

function IsDefined(C: UnicodeChar): Boolean;
begin
  Result := CodeCategory(Ord(C)) <> TUnicodeCategory.ucUnassigned;
end;

function IsDefined(const S: string; Index: Integer): Boolean;
begin
  Result := CodeCategory(CodeAt(S, Index)) <> TUnicodeCategory.ucUnassigned;
end;

function IsDigit(C: UnicodeChar): Boolean;
begin
  Result := CodeCategory(Ord(C)) = TUnicodeCategory.ucDecimalNumber;
end;

function IsDigit(const S: string; Index: Integer): Boolean;
begin
  Result := CodeCategory(CodeAt(S, Index)) = TUnicodeCategory.ucDecimalNumber;
end;

function IsHighSurrogate(C: UnicodeChar): Boolean;
begin
  Result := (Ord(C) >= $D800) and (Ord(C) <= $DBFF);
end;

function IsLetter(C: UnicodeChar): Boolean;
begin
  Result := CodeIn(Ord(C), Letters);
end;

function IsLetter(const S: string; Index: Integer): Boolean;
begin
  Result := CodeIn(CodeAt(S, Index), Letters);
end;

function IsLetterOrDigit(C: UnicodeChar): Boolean;
begin
  Result := CodeIn(Ord(C), Letters + [TUnicodeCategory.ucDecimalNumber]);
end;

function IsLetterOrDigit(const S: string; Index: Integer): Boolean;
begin
  Result := CodeIn(CodeAt(S, Index), Letters + [TUnicodeCategory.ucDecimalNumber]);
end;

function IsLower(C: UnicodeChar): Boolean;
begin
  Result := CodeCategory(Ord(C)) = TUnicodeCategory.ucLowercaseLetter;
end;

function IsLower(const S: string; Index: Integer): Boolean;
begin
  Result := CodeCategory(CodeAt(S, Index)) = TUnicodeCategory.ucLowercaseLetter;
end;

function IsLowSurrogate(C: UnicodeChar): Boolean;
begin
  Result := (Ord(C) >= $DC00) and (Ord(C) <= $DFFF);
end;

function IsNumber(C: UnicodeChar): Boolean;
begin
  Result := CodeIn(Ord(C), Numbers);
end;

function IsNumber(const S: string; Index: Integer): Boolean;
begin
  Result := CodeIn(CodeAt(S, Index), Numbers);
end;

function IsPunctuation(C: UnicodeChar): Boolean;
begin
  Result := CodeIn(Ord(C), Punctuation);
end;

function IsPunctuation(const S: string; Index: Integer): Boolean;
begin
  Result := CodeIn(CodeAt(S, Index), Punctuation);
end;

function IsSeparator(C: UnicodeChar): Boolean;
begin
  Result := CodeIn(Ord(C), Separators);
end;

function IsSeparator(const S: string; Index: Integer): Boolean;
begin
  Result := CodeIn(CodeAt(S, Index), Separators);
end;

function IsSurrogate(C: UnicodeChar): Boolean;
begin
  Result := (Ord(C) >= $D800) and (Ord(C) <= $DFFF);
end;

function IsSurrogatePair(const HighSurrogate, LowSurrogate: UnicodeChar): Boolean;
begin
  Result := IsHighSurrogate(HighSurrogate) and IsLowSurrogate(LowSurrogate);
end;

function IsSymbol(C: UnicodeChar): Boolean;
begin
  Result := CodeIn(Ord(C), Symbols);
end;

function IsSymbol(const S: string; Index: Integer): Boolean;
begin
  Result := CodeIn(CodeAt(S, Index), Symbols);
end;

function IsUpper(C: UnicodeChar): Boolean;
begin
  Result := CodeCategory(Ord(C)) = TUnicodeCategory.ucUppercaseLetter;
end;

function IsUpper(const S: string; Index: Integer): Boolean;
begin
  Result := CodeCategory(CodeAt(S, Index)) = TUnicodeCategory.ucUppercaseLetter;
end;

function IsWhiteSpace(C: UnicodeChar): Boolean;
begin
  Result := CodeWhiteSpace(Ord(C));
end;

function IsWhiteSpace(const S: string; Index: Integer): Boolean;
begin
  Result := CodeWhiteSpace(CodeAt(S, Index));
end;

function ToLower(C: UnicodeChar): UnicodeChar;
begin
  Result := UnicodeChar(CodeLower(Ord(C)));
end;

function ToUpper(C: UnicodeChar): UnicodeChar;
begin
  Result := UnicodeChar(CodeUpper(Ord(C)));
end;

{ S with each character in its lower or upper case; bytes that are no UTF-8 stay }
function CaseOf(const S: string; Upper: Boolean): string;
var
  I, N, From: Integer;
  C, D: LongInt;
begin
  Result := '';
  I := 1;
  From := 1;
  while I <= Length(S) do
  begin
    C := LongInt(ConvertToUtf32(S, I, N));
    if Upper then
      D := CodeUpper(C)
    else
      D := CodeLower(C);
    if D <> C then
    begin
      Result := Result + Copy(S, From, I - From) + ConvertFromUtf32(UCS4Char(D));
      From := I + N;
    end;
    Inc(I, N);
  end;
  Result := Result + Copy(S, From, Length(S) - From + 1);
end;

function ToLower(const S: string): string;
begin
  Result := CaseOf(S, False);
end;

function ToUpper(const S: string): string;
begin
  Result := CaseOf(S, True);
end;

constructor TCharacter.Create;
begin
  raise ENoConstructException.Create('The class TCharacter has class functions only: no object of it can be made');
end;

{ a byte from 128 up is a part of a character: U+FFFF, which is none }
function ByteChar(C: Char): UnicodeChar;
begin
  if Ord(C) < 128 then
    Result := UnicodeChar(Ord(C))
  else
    Result := UnicodeChar($FFFF);
end;

{ TCharacter }

class function TCharacter.ConvertFromUtf32(C: UCS4Char): string;
begin
  Result := Character.ConvertFromUtf32(C);
end;

class function TCharacter.ConvertToUtf32(const S: string; Index: Integer): UCS4Char;
begin
  Result := Character.ConvertToUtf32(S, Index);
end;

class function TCharacter.ConvertToUtf32(const S: string; Index: Integer; out CharLength: Integer): UCS4Char;
begin
  Result := Character.ConvertToUtf32(S, Index, CharLength);
end;

class function TCharacter.ConvertToUtf32(const HighSurrogate, LowSurrogate: UnicodeChar): UCS4Char;
begin
  Result := Character.ConvertToUtf32(HighSurrogate, LowSurrogate);
end;

class function TCharacter.GetNumericValue(C: UCS4Char): Double;
begin
  Result := CodeNumber(LongInt(C));
end;

class function TCharacter.GetNumericValue(C: UnicodeChar): Double;
begin
  Result := Character.GetNumericValue(C);
end;

class function TCharacter.GetNumericValue(const S: string; Index: Integer): Double;
begin
  Result := Character.GetNumericValue(S, Index);
end;

class function TCharacter.GetUnicodeCategory(C: UCS4Char): TUnicodeCategory;
begin
  Result := CodeCategory(LongInt(C));
end;

class function TCharacter.GetUnicodeCategory(C: UnicodeChar): TUnicodeCategory;
begin
  Result := Character.GetUnicodeCategory(C);
end;

class function TCharacter.GetUnicodeCategory(const S: string; Index: Integer): TUnicodeCategory;
begin
  Result := Character.GetUnicodeCategory(S, Index);
end;

class function TCharacter.IsControl(C: UnicodeChar): Boolean;
begin
  Result := Character.IsControl(C);
end;

class function TCharacter.IsControl(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsControl(S, Index);
end;

class function TCharacter.IsDefined(C: UnicodeChar): Boolean;
begin
  Result := Character.IsDefined(C);
end;

class function TCharacter.IsDefined(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsDefined(S, Index);
end;

class function TCharacter.IsDigit(C: UnicodeChar): Boolean;
begin
  Result := Character.IsDigit(C);
end;

class function TCharacter.IsDigit(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsDigit(S, Index);
end;

class function TCharacter.IsHighSurrogate(C: UnicodeChar): Boolean;
begin
  Result := Character.IsHighSurrogate(C);
end;

class function TCharacter.IsLetter(C: UnicodeChar): Boolean;
begin
  Result := Character.IsLetter(C);
end;

class function TCharacter.IsLetter(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsLetter(S, Index);
end;

class function TCharacter.IsLetterOrDigit(C: UnicodeChar): Boolean;
begin
  Result := Character.IsLetterOrDigit(C);
end;

class function TCharacter.IsLetterOrDigit(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsLetterOrDigit(S, Index);
end;

class function TCharacter.IsLower(C: UnicodeChar): Boolean;
begin
  Result := Character.IsLower(C);
end;

class function TCharacter.IsLower(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsLower(S, Index);
end;

class function TCharacter.IsLowSurrogate(C: UnicodeChar): Boolean;
begin
  Result := Character.IsLowSurrogate(C);
end;

class function TCharacter.IsNumber(C: UnicodeChar): Boolean;
begin
  Result := Character.IsNumber(C);
end;

class function TCharacter.IsNumber(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsNumber(S, Index);
end;

class function TCharacter.IsPunctuation(C: UnicodeChar): Boolean;
begin
  Result := Character.IsPunctuation(C);
end;

class function TCharacter.IsPunctuation(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsPunctuation(S, Index);
end;

class function TCharacter.IsSeparator(C: UnicodeChar): Boolean;
begin
  Result := Character.IsSeparator(C);
end;

class function TCharacter.IsSeparator(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsSeparator(S, Index);
end;

class function TCharacter.IsSurrogate(C: UnicodeChar): Boolean;
begin
  Result := Character.IsSurrogate(C);
end;

class function TCharacter.IsSurrogatePair(const HighSurrogate, LowSurrogate: UnicodeChar): Boolean;
begin
  Result := Character.IsSurrogatePair(HighSurrogate, LowSurrogate);
end;

class function TCharacter.IsSymbol(C: UnicodeChar): Boolean;
begin
  Result := Character.IsSymbol(C);
end;

class function TCharacter.IsSymbol(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsSymbol(S, Index);
end;

class function TCharacter.IsUpper(C: UnicodeChar): Boolean;
begin
  Result := Character.IsUpper(C);
end;

class function TCharacter.IsUpper(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsUpper(S, Index);
end;

class function TCharacter.IsWhiteSpace(C: UnicodeChar): Boolean;
begin
  Result := Character.IsWhiteSpace(C);
end;

class function TCharacter.IsWhiteSpace(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsWhiteSpace(S, Index);
end;

class function TCharacter.ToLower(C: UnicodeChar): UnicodeChar;
begin
  Result := Character.ToLower(C);
end;

class function TCharacter.ToLower(const S: string): string;
begin
  Result := Character.ToLower(S);
end;

class function TCharacter.ToUpper(C: UnicodeChar): UnicodeChar;
begin
  Result := Character.ToUpper(C);
end;

class function TCharacter.ToUpper(const S: string): string;
begin
  Result := Character.ToUpper(S);
end;

{ TCharHelper }

class function TCharHelper.ConvertFromUtf32(C: UCS4Char): string;
begin
  Result := Character.ConvertFromUtf32(C);
end;

class function TCharHelper.ConvertToUtf32(const S: string; Index: Integer): UCS4Char;
begin
  Result := Character.ConvertToUtf32(S, Index);
end;

class function TCharHelper.ConvertToUtf32(const S: string; Index: Integer; out CharLength: Integer): UCS4Char;
begin
  Result := Character.ConvertToUtf32(S, Index, CharLength);
end;

class function TCharHelper.GetNumericValue(const S: string; Index: Integer): Double;
begin
  Result := Character.GetNumericValue(S, Index);
end;

class function TCharHelper.GetUnicodeCategory(const S: string; Index: Integer): TUnicodeCategory;
begin
  Result := Character.GetUnicodeCategory(S, Index);
end;

class function TCharHelper.IsControl(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsControl(S, Index);
end;

class function TCharHelper.IsDefined(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsDefined(S, Index);
end;

class function TCharHelper.IsDigit(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsDigit(S, Index);
end;

class function TCharHelper.IsLetter(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsLetter(S, Index);
end;

class function TCharHelper.IsLetterOrDigit(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsLetterOrDigit(S, Index);
end;

class function TCharHelper.IsLower(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsLower(S, Index);
end;

class function TCharHelper.IsNumber(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsNumber(S, Index);
end;

class function TCharHelper.IsPunctuation(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsPunctuation(S, Index);
end;

class function TCharHelper.IsSeparator(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsSeparator(S, Index);
end;

class function TCharHelper.IsSymbol(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsSymbol(S, Index);
end;

class function TCharHelper.IsUpper(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsUpper(S, Index);
end;

class function TCharHelper.IsWhiteSpace(const S: string; Index: Integer): Boolean;
begin
  Result := Character.IsWhiteSpace(S, Index);
end;

class function TCharHelper.ToLower(const S: string): string;
begin
  Result := Character.ToLower(S);
end;

class function TCharHelper.ToUpper(const S: string): string;
begin
  Result := Character.ToUpper(S);
end;

function TCharHelper.GetNumericValue: Double;
begin
  Result := Character.GetNumericValue(ByteChar(Self));
end;

function TCharHelper.GetUnicodeCategory: TUnicodeCategory;
begin
  Result := Character.GetUnicodeCategory(ByteChar(Self));
end;

function TCharHelper.IsControl: Boolean;
begin
  Result := Character.IsControl(ByteChar(Self));
end;

function TCharHelper.IsDefined: Boolean;
begin
  Result := Character.IsDefined(ByteChar(Self));
end;

function TCharHelper.IsDigit: Boolean;
begin
  Result := Character.IsDigit(ByteChar(Self));
end;

function TCharHelper.IsInArray(const SomeChars: array of Char): Boolean;
var
  I: Integer;
begin
  for I := 0 to High(SomeChars) do
    if SomeChars[I] = Self then
      Exit(True);
  Result := False;
end;

function TCharHelper.IsLetter: Boolean;
begin
  Result := Character.IsLetter(ByteChar(Self));
end;

function TCharHelper.IsLetterOrDigit: Boolean;
begin
  Result := Character.IsLetterOrDigit(ByteChar(Self));
end;

function TCharHelper.IsLower: Boolean;
begin
  Result := Character.IsLower(ByteChar(Self));
end;

function TCharHelper.IsNumber: Boolean;
begin
  Result := Character.IsNumber(ByteChar(Self));
end;

function TCharHelper.IsPunctuation: Boolean;
begin
  Result := Character.IsPunctuation(ByteChar(Self));
end;

function TCharHelper.IsSeparator: Boolean;
begin
  Result := Character.IsSeparator(ByteChar(Self));
end;

function TCharHelper.IsSymbol: Boolean;
begin
  Result := Character.IsSymbol(ByteChar(Self));
end;

function TCharHelper.IsUpper: Boolean;
begin
  Result := Character.IsUpper(ByteChar(Self));
end;

function TCharHelper.IsWhiteSpace: Boolean;
begin
  Result := Character.IsWhiteSpace(ByteChar(Self));
end;

function TCharHelper.ToLower: Char;
begin
  { (a byte of a longer character stays as it is) }
  Result := Self;
  if Ord(Self) < 128 then
    Result := Chr(CodeLower(Ord(Self)));
end;

function TCharHelper.ToUpper: Char;
begin
  { (a byte of a longer character stays as it is) }
  Result := Self;
  if Ord(Self) < 128 then
    Result := Chr(CodeUpper(Ord(Self)));
end;

{ TWideCharHelper }

function TWideCharHelper.GetNumericValue: Double;
begin
  Result := Character.GetNumericValue(Self);
end;

function TWideCharHelper.GetUnicodeCategory: TUnicodeCategory;
begin
  Result := Character.GetUnicodeCategory(Self);
end;

function TWideCharHelper.IsControl: Boolean;
begin
  Result := Character.IsControl(Self);
end;

function TWideCharHelper.IsDefined: Boolean;
begin
  Result := Character.IsDefined(Self);
end;

function TWideCharHelper.IsDigit: Boolean;
begin
  Result := Character.IsDigit(Self);
end;

function TWideCharHelper.IsHighSurrogate: Boolean;
begin
  Result := Character.IsHighSurrogate(Self);
end;

function TWideCharHelper.IsInArray(const SomeChars: array of WideChar): Boolean;
var
  I: Integer;
begin
  for I := 0 to High(SomeChars) do
    if SomeChars[I] = Self then
      Exit(True);
  Result := False;
end;

function TWideCharHelper.IsLetter: Boolean;
begin
  Result := Character.IsLetter(Self);
end;

function TWideCharHelper.IsLetterOrDigit: Boolean;
begin
  Result := Character.IsLetterOrDigit(Self);
end;

function TWideCharHelper.IsLower: Boolean;
begin
  Result := Character.IsLower(Self);
end;

function TWideCharHelper.IsLowSurrogate: Boolean;
begin
  Result := Character.IsLowSurrogate(Self);
end;

function TWideCharHelper.IsNumber: Boolean;
begin
  Result := Character.IsNumber(Self);
end;

function TWideCharHelper.IsPunctuation: Boolean;
begin
  Result := Character.IsPunctuation(Self);
end;

function TWideCharHelper.IsSeparator: Boolean;
begin
  Result := Character.IsSeparator(Self);
end;

function TWideCharHelper.IsSurrogate: Boolean;
begin
  Result := Character.IsSurrogate(Self);
end;

function TWideCharHelper.IsSymbol: Boolean;
begin
  Result := Character.IsSymbol(Self);
end;

function TWideCharHelper.IsUpper: Boolean;
begin
  Result := Character.IsUpper(Self);
end;

function TWideCharHelper.IsWhiteSpace: Boolean;
begin
  Result := Character.IsWhiteSpace(Self);
end;

function TWideCharHelper.ToLower: WideChar;
begin
  Result := Character.ToLower(Self);
end;

function TWideCharHelper.ToUpper: WideChar;
begin
  Result := Character.ToUpper(Self);
end;

end.
