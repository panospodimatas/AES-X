{
  AESBuilder
  Strings: Turbo Pascal 7's (and Pure Pascal's, Free Pascal's) routines on PChar strings, #0 at
  their end.
}
unit Strings;

{$MODE FPC}

interface

function StrLen(Str: PChar): SizeInt;
function StrEnd(Str: PChar): PChar;
function StrMove(Dest, Source: PChar; Count: SizeInt): PChar;
function StrCopy(Dest, Source: PChar): PChar;
function StrECopy(Dest, Source: PChar): PChar;
function StrLCopy(Dest, Source: PChar; MaxLen: SizeInt): PChar;
function StrPCopy(Dest: PChar; const Source: ShortString): PChar;
function StrPLCopy(Dest: PChar; const Source: ShortString; MaxLen: SizeInt): PChar;
function StrCat(Dest, Source: PChar): PChar;
function StrLCat(Dest, Source: PChar; MaxLen: SizeInt): PChar;
function StrComp(Str1, Str2: PChar): SizeInt;
function StrIComp(Str1, Str2: PChar): SizeInt;
function StrLComp(Str1, Str2: PChar; MaxLen: SizeInt): SizeInt;
function StrLIComp(Str1, Str2: PChar; MaxLen: SizeInt): SizeInt;
function StrScan(Str: PChar; Chr: Char): PChar;
function StrRScan(Str: PChar; Chr: Char): PChar;
function StrPos(Str1, Str2: PChar): PChar;
function StrIPos(Str1, Str2: PChar): PChar;
function StrUpper(Str: PChar): PChar;
function StrLower(Str: PChar): PChar;
function StrPas(Str: PChar): ShortString;
function StrAlloc(Size: SizeInt): PChar;
function StrNew(Str: PChar): PChar;
procedure StrDispose(Str: PChar);

implementation

function StrLen(Str: PChar): SizeInt;
var
  N: SizeInt;
begin
  N := 0;
  if Str <> nil then
    while Str[N] <> #0 do
      Inc(N);
  StrLen := N;
end;

function StrEnd(Str: PChar): PChar;
begin
  StrEnd := Str + StrLen(Str);
end;

function StrMove(Dest, Source: PChar; Count: SizeInt): PChar;
begin
  if Count > 0 then
    Move(Source^, Dest^, Count);
  StrMove := Dest;
end;

function StrCopy(Dest, Source: PChar): PChar;
begin
  StrMove(Dest, Source, StrLen(Source) + 1);
  StrCopy := Dest;
end;

function StrECopy(Dest, Source: PChar): PChar;
var
  N: SizeInt;
begin
  N := StrLen(Source);
  StrMove(Dest, Source, N + 1);
  StrECopy := Dest + N;
end;

function StrLCopy(Dest, Source: PChar; MaxLen: SizeInt): PChar;
var
  N: SizeInt;
begin
  N := 0;
  while (N < MaxLen) and (Source[N] <> #0) do
  begin
    Dest[N] := Source[N];
    Inc(N);
  end;
  Dest[N] := #0;
  StrLCopy := Dest;
end;

function StrPCopy(Dest: PChar; const Source: ShortString): PChar;
begin
  StrPCopy := StrPLCopy(Dest, Source, 255);
end;

function StrPLCopy(Dest: PChar; const Source: ShortString; MaxLen: SizeInt): PChar;
var
  N: SizeInt;
begin
  N := Length(Source);
  if N > MaxLen then
    N := MaxLen;
  if N > 0 then
    Move(Source[1], Dest^, N);
  Dest[N] := #0;
  StrPLCopy := Dest;
end;

function StrCat(Dest, Source: PChar): PChar;
begin
  StrCopy(StrEnd(Dest), Source);
  StrCat := Dest;
end;

function StrLCat(Dest, Source: PChar; MaxLen: SizeInt): PChar;
var
  N: SizeInt;
begin
  N := StrLen(Dest);
  if N < MaxLen then
    StrLCopy(Dest + N, Source, MaxLen - N);
  StrLCat := Dest;
end;

function i_Lower(C: Char): Char;
begin
  if (C >= 'A') and (C <= 'Z') then
    i_Lower := Chr(Ord(C) + 32)
  else
    i_Lower := C;
end;

function i_Comp(Str1, Str2: PChar; MaxLen: SizeInt; NoCase: Boolean): SizeInt;
var
  N: SizeInt;
  A, B: Char;
begin
  N := 0;
  i_Comp := 0;
  while N < MaxLen do
  begin
    A := Str1[N];
    B := Str2[N];
    if NoCase then
    begin
      A := i_Lower(A);
      B := i_Lower(B);
    end;
    if A <> B then
    begin
      i_Comp := Ord(A) - Ord(B);
      Exit;
    end;
    if A = #0 then
      Exit;
    Inc(N);
  end;
end;

function StrComp(Str1, Str2: PChar): SizeInt;
begin
  StrComp := i_Comp(Str1, Str2, High(SizeInt), False);
end;

function StrIComp(Str1, Str2: PChar): SizeInt;
begin
  StrIComp := i_Comp(Str1, Str2, High(SizeInt), True);
end;

function StrLComp(Str1, Str2: PChar; MaxLen: SizeInt): SizeInt;
begin
  StrLComp := i_Comp(Str1, Str2, MaxLen, False);
end;

function StrLIComp(Str1, Str2: PChar; MaxLen: SizeInt): SizeInt;
begin
  StrLIComp := i_Comp(Str1, Str2, MaxLen, True);
end;

function StrScan(Str: PChar; Chr: Char): PChar;
var
  N: SizeInt;
begin
  StrScan := nil;
  N := 0;
  repeat
    if Str[N] = Chr then
    begin
      StrScan := Str + N;
      Exit;
    end;
    if Str[N] = #0 then
      Exit;
    Inc(N);
  until False;
end;

function StrRScan(Str: PChar; Chr: Char): PChar;
var
  N: SizeInt;
begin
  StrRScan := nil;
  N := StrLen(Str);
  repeat
    if Str[N] = Chr then
    begin
      StrRScan := Str + N;
      Exit;
    end;
    Dec(N);
  until N < 0;
end;

function i_Pos(Str1, Str2: PChar; NoCase: Boolean): PChar;
var
  N, L: SizeInt;
begin
  i_Pos := nil;
  { nil in either: nil, as Free Pascal's }
  if (Str1 = nil) or (Str2 = nil) then
    Exit;
  L := StrLen(Str2);
  N := 0;
  while Str1[N] <> #0 do
  begin
    if i_Comp(Str1 + N, Str2, L, NoCase) = 0 then
    begin
      i_Pos := Str1 + N;
      Exit;
    end;
    Inc(N);
  end;
  if L = 0 then
    i_Pos := Str1;
end;

function StrPos(Str1, Str2: PChar): PChar;
begin
  StrPos := i_Pos(Str1, Str2, False);
end;

function StrIPos(Str1, Str2: PChar): PChar;
begin
  StrIPos := i_Pos(Str1, Str2, True);
end;

function StrUpper(Str: PChar): PChar;
var
  N: SizeInt;
begin
  N := 0;
  while Str[N] <> #0 do
  begin
    if (Str[N] >= 'a') and (Str[N] <= 'z') then
      Str[N] := Chr(Ord(Str[N]) - 32);
    Inc(N);
  end;
  StrUpper := Str;
end;

function StrLower(Str: PChar): PChar;
var
  N: SizeInt;
begin
  N := 0;
  while Str[N] <> #0 do
  begin
    Str[N] := i_Lower(Str[N]);
    Inc(N);
  end;
  StrLower := Str;
end;

function StrPas(Str: PChar): ShortString;
var
  S: ShortString;
  N: SizeInt;
begin
  N := StrLen(Str);
  if N > 255 then
    N := 255;
  SetLength(S, N);
  if N > 0 then
    Move(Str^, S[1], N);
  StrPas := S;
end;

function StrAlloc(Size: SizeInt): PChar;
var
  P: PChar;
begin
  GetMem(P, Size);
  StrAlloc := P;
end;

function StrNew(Str: PChar): PChar;
var
  P: PChar;
  N: SizeInt;
begin
  StrNew := nil;
  if (Str = nil) or (Str^ = #0) then
    Exit;
  N := StrLen(Str) + 1;
  GetMem(P, N);
  Move(Str^, P^, N);
  StrNew := P;
end;

procedure StrDispose(Str: PChar);
begin
  if Str <> nil then
    FreeMem(Str);
end;

end.
