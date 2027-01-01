unit StrUtils;
{ gxPascal's StrUtils, from Delphi's and Free Pascal's documentation }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Types;

type
  TStringDynArray = Types.TStringDynArray;

function LeftStr(const S: string; Count: Integer): string;
function RightStr(const S: string; Count: Integer): string;
function MidStr(const S: string; Start, Count: Integer): string;
function ReverseString(const S: string): string;
function DupeString(const S: string; Count: Integer): string;
function StartsStr(const SubText, Text: string): Boolean;
function EndsStr(const SubText, Text: string): Boolean;
function StartsText(const SubText, Text: string): Boolean;
function EndsText(const SubText, Text: string): Boolean;
function ContainsStr(const Text, SubText: string): Boolean;
function ContainsText(const Text, SubText: string): Boolean;
function AnsiStartsStr(const SubText, Text: string): Boolean;
function AnsiEndsStr(const SubText, Text: string): Boolean;
function AnsiStartsText(const SubText, Text: string): Boolean;
function AnsiEndsText(const SubText, Text: string): Boolean;
function AnsiContainsStr(const Text, SubText: string): Boolean;
function AnsiContainsText(const Text, SubText: string): Boolean;
function ReplaceStr(const Text, FromText, ToText: string): string;
function ReplaceText(const Text, FromText, ToText: string): string;
function AnsiReplaceStr(const Text, FromText, ToText: string): string;
function AnsiReplaceText(const Text, FromText, ToText: string): string;
function PosEx(const SubStr, S: string; Offset: Integer = 1): Integer;
{ the last place (RPosEx: at or before Offset), 0 when there is none }
function RPos(C: Char; const S: string): Integer; overload;
function RPos(const SubStr, S: string): Integer; overload;
function RPosEx(C: Char; const S: string; Offset: Integer): Integer; overload;
function RPosEx(const SubStr, S: string; Offset: Integer): Integer; overload;
function IndexStr(const Text: string; const Values: array of string): Integer;
function IndexText(const Text: string; const Values: array of string): Integer;
function AnsiIndexStr(const Text: string; const Values: array of string): Integer;
function AnsiIndexText(const Text: string; const Values: array of string): Integer;
function MatchStr(const Text: string; const Values: array of string): Boolean;
function MatchText(const Text: string; const Values: array of string): Boolean;
function IfThen(Value: Boolean; const ATrue: string; const AFalse: string = ''): string;
function StuffString(const Text: string; Start, Length: Integer; const SubText: string): string;
function PadLeft(const S: string; Len: Integer; C: Char = ' '): string;
function PadRight(const S: string; Len: Integer; C: Char = ' '): string;
function SplitString(const S, Delimiters: string): TStringDynArray;

implementation

function LeftStr(const S: string; Count: Integer): string;
begin
  Result := Copy(S, 1, Count);
end;

function RightStr(const S: string; Count: Integer): string;
begin
  if Count >= Length(S) then
    Result := S
  else
    Result := Copy(S, Length(S) - Count + 1, Count);
end;

function MidStr(const S: string; Start, Count: Integer): string;
begin
  Result := Copy(S, Start, Count);
end;

function ReverseString(const S: string): string;
var
  I, N: Integer;
begin
  N := Length(S);
  SetLength(Result, N);
  for I := 1 to N do
    Result[I] := S[N - I + 1];
end;

function DupeString(const S: string; Count: Integer): string;
var
  I: Integer;
begin
  Result := '';
  for I := 1 to Count do
    Result := Result + S;
end;

function StartsStr(const SubText, Text: string): Boolean;
begin
  Result := Copy(Text, 1, Length(SubText)) = SubText;
end;

function EndsStr(const SubText, Text: string): Boolean;
begin
  Result := (Length(SubText) <= Length(Text)) and (Copy(Text, Length(Text) - Length(SubText) + 1, Length(SubText)) = SubText);
end;

function StartsText(const SubText, Text: string): Boolean;
begin
  Result := SameText(Copy(Text, 1, Length(SubText)), SubText);
end;

function EndsText(const SubText, Text: string): Boolean;
begin
  Result := (Length(SubText) <= Length(Text)) and SameText(Copy(Text, Length(Text) - Length(SubText) + 1, Length(SubText)), SubText);
end;

function ContainsStr(const Text, SubText: string): Boolean;
begin
  Result := Pos(SubText, Text) > 0;
end;

function ContainsText(const Text, SubText: string): Boolean;
begin
  Result := Pos(UpperCase(SubText), UpperCase(Text)) > 0;
end;

function AnsiStartsStr(const SubText, Text: string): Boolean;
begin
  Result := StartsStr(SubText, Text);
end;

function AnsiEndsStr(const SubText, Text: string): Boolean;
begin
  Result := EndsStr(SubText, Text);
end;

function AnsiStartsText(const SubText, Text: string): Boolean;
begin
  Result := StartsText(SubText, Text);
end;

function AnsiEndsText(const SubText, Text: string): Boolean;
begin
  Result := EndsText(SubText, Text);
end;

function AnsiContainsStr(const Text, SubText: string): Boolean;
begin
  Result := ContainsStr(Text, SubText);
end;

function AnsiContainsText(const Text, SubText: string): Boolean;
begin
  Result := ContainsText(Text, SubText);
end;

function ReplaceStr(const Text, FromText, ToText: string): string;
begin
  Result := StringReplace(Text, FromText, ToText, [rfReplaceAll]);
end;

function ReplaceText(const Text, FromText, ToText: string): string;
begin
  Result := StringReplace(Text, FromText, ToText, [rfReplaceAll, rfIgnoreCase]);
end;

function AnsiReplaceStr(const Text, FromText, ToText: string): string;
begin
  Result := ReplaceStr(Text, FromText, ToText);
end;

function AnsiReplaceText(const Text, FromText, ToText: string): string;
begin
  Result := ReplaceText(Text, FromText, ToText);
end;

function PosEx(const SubStr, S: string; Offset: Integer = 1): Integer;
begin
  Result := Pos(SubStr, S, Offset);
end;

function RPos(C: Char; const S: string): Integer;
begin
  Result := RPosEx(C, S, Length(S));
end;

function RPos(const SubStr, S: string): Integer;
begin
  Result := RPosEx(SubStr, S, Length(S));
end;

function RPosEx(C: Char; const S: string; Offset: Integer): Integer;
begin
  Result := Offset;
  if (Result < 0) or (Result > Length(S)) then
    Exit(0);
  while (Result > 0) and (S[Result] <> C) do
    Dec(Result);
end;

function RPosEx(const SubStr, S: string; Offset: Integer): Integer;
begin
  { the found text begins at or before Offset and ends by it }
  if Offset > Length(S) then
    Offset := Length(S);
  if SubStr = '' then
    Exit(0);
  for Result := Offset - Length(SubStr) + 1 downto 1 do
    if (S[Result] = SubStr[1]) and (Copy(S, Result, Length(SubStr)) = SubStr) then
      Exit;
  Result := 0;
end;

function IndexStr(const Text: string; const Values: array of string): Integer;
var
  I: Integer;
begin
  for I := 0 to High(Values) do
    if Values[I] = Text then
      Exit(I);
  Result := -1;
end;

function IndexText(const Text: string; const Values: array of string): Integer;
var
  I: Integer;
begin
  for I := 0 to High(Values) do
    if SameText(Values[I], Text) then
      Exit(I);
  Result := -1;
end;

function AnsiIndexStr(const Text: string; const Values: array of string): Integer;
begin
  Result := IndexStr(Text, Values);
end;

function AnsiIndexText(const Text: string; const Values: array of string): Integer;
begin
  Result := IndexText(Text, Values);
end;

function MatchStr(const Text: string; const Values: array of string): Boolean;
begin
  Result := IndexStr(Text, Values) >= 0;
end;

function MatchText(const Text: string; const Values: array of string): Boolean;
begin
  Result := IndexText(Text, Values) >= 0;
end;

function IfThen(Value: Boolean; const ATrue: string; const AFalse: string = ''): string;
begin
  if Value then
    Result := ATrue
  else
    Result := AFalse;
end;

function StuffString(const Text: string; Start, Length: Integer; const SubText: string): string;
begin
  Result := Copy(Text, 1, Start - 1) + SubText + Copy(Text, Start + Length, MaxInt);
end;

function PadLeft(const S: string; Len: Integer; C: Char = ' '): string;
begin
  Result := S;
  while System.Length(Result) < Len do
    Result := C + Result;
end;

function PadRight(const S: string; Len: Integer; C: Char = ' '): string;
begin
  Result := S;
  while System.Length(Result) < Len do
    Result := Result + C;
end;

function SplitString(const S, Delimiters: string): TStringDynArray;
var
  I, Start, N: Integer;
begin
  N := 0;
  SetLength(Result, 0);
  Start := 1;
  for I := 1 to Length(S) + 1 do
    if (I > Length(S)) or (Pos(S[I], Delimiters) > 0) then
    begin
      SetLength(Result, N + 1);
      Result[N] := Copy(S, Start, I - Start);
      Inc(N);
      Start := I + 1;
    end;
end;

end.
