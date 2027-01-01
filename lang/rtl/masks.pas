unit Masks;
{ gxPascal's RTL: Delphi's System.Masks and Lazarus's Masks -- file name masks: * any characters, ? one, [a-z] one of
  these, [!a-z] one that is none of them; upper and lower case are the same, unless asked.  Written from their
  documentation. }

{$MODE DELPHI}

interface

uses
  SysUtils;

type
  EMaskException = class(Exception);

  TMask = class
  private
    FMask: string;
    FCase: Boolean;
    procedure Check;
  public
    constructor Create(const MaskValue: string; CaseSensitive: Boolean = False);
    function Matches(const Filename: string): Boolean;
    property MaskValue: string read FMask;
  end;

function MatchesMask(const Filename, Mask: string; CaseSensitive: Boolean = False): Boolean;
{ one of several: '*.pas;*.inc' }
function MatchesMaskList(const Filename, MaskList: string; Separator: Char = ';'; CaseSensitive: Boolean = False): Boolean;

implementation

uses
  Character;

{ the character at I of S (UTF-8), I after it }
function Take(const S: string; var I: Integer): LongInt;
var
  N: Integer;
begin
  Result := LongInt(ConvertToUtf32(S, I, N));
  { (a byte that is no UTF-8: itself, apart from every character) }
  if (Result = $FFFD) and (N = 1) then
    Result := $110000 + Ord(S[I]);
  Inc(I, N);
end;

{ C in the set that starts after M's [; I goes after its ] }
function InSet(const M: string; var I: Integer; C: LongInt): Boolean;
var
  Neg, First: Boolean;
  A, B, J: LongInt;
begin
  Result := False;
  Neg := (I <= Length(M)) and (M[I] = '!');
  if Neg then
    Inc(I);
  First := True;
  while (I <= Length(M)) and ((M[I] <> ']') or First) do
  begin
    First := False;
    A := Take(M, I);
    B := A;
    if (I < Length(M)) and (M[I] = '-') and (M[I + 1] <> ']') then
    begin
      J := I + 1;
      B := Take(M, J);
      I := J;
    end;
    if (C >= A) and (C <= B) then
      Result := True;
  end;
  Inc(I);
  Result := Result <> Neg;
end;

function Match(const S, M: string): Boolean;
var
  I, J, StarI, StarJ, K: Integer;
  C: LongInt;
  Ok: Boolean;
begin
  I := 1;
  J := 1;
  StarI := 0;
  StarJ := 0;
  while I <= Length(S) do
  begin
    Ok := False;
    if J <= Length(M) then
    begin
      if M[J] = '*' then
      begin
        Inc(J);
        StarJ := J;
        StarI := I;
        Continue;
      end;
      K := I;
      C := Take(S, K);
      if M[J] = '?' then
      begin
        Ok := True;
        Inc(J);
      end
      else if M[J] = '[' then
      begin
        Inc(J);
        Ok := InSet(M, J, C);
      end
      else
        Ok := Take(M, J) = C;
      if Ok then
        I := K;
    end;
    if not Ok then
    begin
      { the last * takes one character more }
      if StarJ = 0 then
        Exit(False);
      Take(S, StarI);
      I := StarI;
      J := StarJ;
    end;
  end;
  while (J <= Length(M)) and (M[J] = '*') do
    Inc(J);
  Result := J > Length(M);
end;

constructor TMask.Create(const MaskValue: string; CaseSensitive: Boolean);
begin
  inherited Create;
  FMask := MaskValue;
  FCase := CaseSensitive;
  Check;
  if not FCase then
    FMask := ToUpper(FMask);
end;

procedure TMask.Check;
var
  I, From: Integer;
begin
  I := 1;
  while I <= Length(FMask) do
  begin
    if FMask[I] = '[' then
    begin
      From := I;
      Inc(I);
      if (I <= Length(FMask)) and (FMask[I] = '!') then
        Inc(I);
      Inc(I);
      while (I <= Length(FMask)) and (FMask[I] <> ']') do
        Inc(I);
      if I > Length(FMask) then
        raise EMaskException.CreateFmt('''%s'' is an invalid mask at (%d)', [FMask, From]);
    end;
    Inc(I);
  end;
end;

function TMask.Matches(const Filename: string): Boolean;
begin
  if FCase then
    Result := Match(Filename, FMask)
  else
    Result := Match(ToUpper(Filename), FMask);
end;

function MatchesMask(const Filename, Mask: string; CaseSensitive: Boolean): Boolean;
var
  M: TMask;
begin
  M := TMask.Create(Mask, CaseSensitive);
  try
    Result := M.Matches(Filename);
  finally
    M.Free;
  end;
end;

function MatchesMaskList(const Filename, MaskList: string; Separator: Char; CaseSensitive: Boolean): Boolean;
var
  Rest, One: string;
  P: Integer;
begin
  Result := False;
  Rest := MaskList;
  while (Rest <> '') and not Result do
  begin
    P := Pos(Separator, Rest);
    if P = 0 then
      P := Length(Rest) + 1;
    One := Trim(Copy(Rest, 1, P - 1));
    Delete(Rest, 1, P);
    if One <> '' then
      Result := MatchesMask(Filename, One, CaseSensitive);
  end;
end;

end.
