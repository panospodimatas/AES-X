unit MaskUtils;
{ gxPascal's MaskUtils: text through an edit mask ('00/00/0000;1;_'), as Delphi's and Free Pascal's
  FormatMaskText does it. A mask is read into a list of places (TPlace): each takes the characters of
  a kind, or is a character of the mask's own. }

{$MODE DELPHI}
{$H+}

interface

uses
  SysUtils;

type
  TEditMask = type string;
  TMaskeditTrimType = (metTrimLeft, metTrimRight);

  TMaskUtils = class(TObject)
  private type
    { Takes: the characters it takes, besides a space where Need is False; []: it is Own }
    TPlace = record
      Takes: set of Char;
      Need: Boolean;
      Own: Char;
    end;
  private
    FRealMask: string;
    FPlaces: array of TPlace;
    FValue: string;
    FSave: Boolean;
    FSpaceChar: Char;
    FTrimType: TMaskeditTrimType;
    procedure AddPlace(Kind: Char; Upper, Lower: Boolean);
    procedure AddOwn(Ch: Char);
    procedure ReadMask(const Part: string);
    procedure SetMask(const AValue: string);
    function IsOwn(Index: Integer): Boolean;
    function BlankText(Blank: Char): string;
    function GetInputMask: string;
    function Spaced(const S: string): string;
    procedure Fill(var S: string; First, Last: Integer; const Part: string);
  protected
    function ApplyMaskToText(AValue: string): string;
  public
    { Value through the mask; without the mask's own characters where it says not to save them.
      ValidateInput raises an exception for a Value the mask doesn't take }
    function ValidateInput: string;
    function TryValidateInput(out ValidatedString: string): Boolean;
    property Mask: string read FRealMask write SetMask;
    property Value: string read FValue write FValue;
    property InputMask: string read GetInputMask;
  end;

var
  DefaultBlank: Char = '_';
  MaskFieldSeparator: Char = ';';
  MaskNoSave: Char = '0';

function FormatMaskText(const EditMask: string; const AValue: string): string;
function FormatMaskInput(const EditMask: string): string;
function MaskDoFormatText(const EditMask: string; const AValue: string; ASpaceChar: Char): string;

implementation

const
  SValidationFailed = 'TMaskUtils.ValidateInput failed.';

{ A mask's three parts: the mask, whether its own characters are saved, the blank's character. A
  part's ; doesn't count after a \ }
procedure SplitEditMask(const EditMask: string; out Part: string; out Save: Boolean; out Blank: Char);
var
  L: Integer;

  function EndsAt(P: Integer): Boolean;
  begin
    Result := (P >= 1) and (EditMask[P] = MaskFieldSeparator) and
      ((P = 1) or (EditMask[P - 1] <> '\'));
  end;

begin
  L := Length(EditMask);
  Part := EditMask;
  Save := True;
  Blank := DefaultBlank;
  if (L >= 4) and EndsAt(L - 1) and EndsAt(L - 3) then
  begin
    Blank := EditMask[L];
    Save := EditMask[L - 2] <> MaskNoSave;
    SetLength(Part, L - 4);
  end
  else if (L >= 2) and EndsAt(L - 1) then
  begin
    Save := EditMask[L] <> MaskNoSave;
    SetLength(Part, L - 2);
  end;
end;

procedure TMaskUtils.AddPlace(Kind: Char; Upper, Lower: Boolean);
var
  P: TPlace;
begin
  P.Own := #0;
  { a capital (or 0) wants a character, a small letter (or 9, #) takes a space for it }
  P.Need := Kind in ['L', 'A', 'C', '0'];
  P.Takes := [];
  if Kind in ['L', 'l', 'A', 'a'] then
  begin
    if not Lower then
      P.Takes := P.Takes + ['A'..'Z'];
    if not Upper then
      P.Takes := P.Takes + ['a'..'z'];
  end;
  if Kind in ['A', 'a', '0', '9', '#'] then
    P.Takes := P.Takes + ['0'..'9'];
  if Kind = '#' then
    P.Takes := P.Takes + ['+', '-'];
  if Kind in ['C', 'c'] then
    P.Takes := [#0..#255];
  SetLength(FPlaces, Length(FPlaces) + 1);
  FPlaces[High(FPlaces)] := P;
end;

procedure TMaskUtils.AddOwn(Ch: Char);
var
  P: TPlace;
begin
  P.Takes := [];
  P.Need := True;
  P.Own := Ch;
  SetLength(FPlaces, Length(FPlaces) + 1);
  FPlaces[High(FPlaces)] := P;
end;

procedure TMaskUtils.ReadMask(const Part: string);
var
  I: Integer;
  Upper, Lower: Boolean;
begin
  Upper := False;
  Lower := False;
  I := 1;
  while I <= Length(Part) do
  begin
    case Part[I] of
      '\':
        if I < Length(Part) then
        begin
          Inc(I);
          AddOwn(Part[I]);
        end;
      '>':
        begin
          { <> is neither }
          Upper := (I = 1) or (Part[I - 1] <> '<');
          Lower := False;
        end;
      '<':
        begin
          Upper := False;
          Lower := True;
        end;
      '!': FTrimType := metTrimLeft;
      ':': AddOwn(DefaultFormatSettings.TimeSeparator);
      '/': AddOwn(DefaultFormatSettings.DateSeparator);
      'l', 'L', 'a', 'A', 'c', 'C', '0', '9', '#': AddPlace(Part[I], Upper, Lower);
    else
      AddOwn(Part[I]);
    end;
    Inc(I);
  end;
end;

procedure TMaskUtils.SetMask(const AValue: string);
var
  Part: string;
begin
  if FRealMask = AValue then
    Exit;
  FRealMask := AValue;
  FPlaces := nil;
  FTrimType := metTrimRight;
  SplitEditMask(AValue, Part, FSave, FSpaceChar);
  ReadMask(Part);
end;

function TMaskUtils.IsOwn(Index: Integer): Boolean;
begin
  Result := FPlaces[Index - 1].Takes = [];
end;

{ The mask with nothing in it }
function TMaskUtils.BlankText(Blank: Char): string;
var
  I: Integer;
begin
  SetLength(Result, Length(FPlaces));
  for I := 1 to Length(FPlaces) do
    if IsOwn(I) then
      Result[I] := FPlaces[I - 1].Own
    else
      Result[I] := Blank;
end;

function TMaskUtils.GetInputMask: string;
begin
  Result := BlankText(' ');
end;

{ S with spaces for the blanks, but where the blank is a character of the mask's own }
function TMaskUtils.Spaced(const S: string): string;
var
  I: Integer;
begin
  Result := S;
  for I := 1 to Length(Result) do
    if (Result[I] = FSpaceChar) and ((I > Length(FPlaces)) or not IsOwn(I)) then
      Result[I] := ' ';
end;

{ Part into S's First..Last, from the left or, for metTrimLeft, from the right }
procedure TMaskUtils.Fill(var S: string; First, Last: Integer; const Part: string);
var
  I, K, Step: Integer;
begin
  K := 1;
  I := First;
  Step := 1;
  if FTrimType = metTrimLeft then
  begin
    K := Length(Part);
    I := Last;
    Step := -1;
  end;
  while (I >= First) and (I <= Last) and (K >= 1) and (K <= Length(Part)) do
  begin
    if Part[K] <> ' ' then
      S[I] := Part[K];
    Inc(I, Step);
    Inc(K, Step);
  end;
end;

function TMaskUtils.ApplyMaskToText(AValue: string): string;
var
  I, First, P, K: Integer;
begin
  Result := BlankText(FSpaceChar);
  if FSave then
  begin
    { AValue has the mask's own characters: what is between two of them goes between the same two }
    if (Length(FPlaces) > 0) and IsOwn(1) and (Copy(AValue, 1, 1) <> FPlaces[0].Own) then
      Exit;
    First := 1;
    for I := 1 to Length(FPlaces) do
      if IsOwn(I) then
      begin
        P := Pos(FPlaces[I - 1].Own, AValue);
        if P = 0 then
        begin
          Fill(Result, First, I - 1, AValue);
          Exit;
        end;
        Fill(Result, First, I - 1, Copy(AValue, 1, P - 1));
        Delete(AValue, 1, P);
        First := I + 1;
        if AValue = '' then
          Exit;
      end;
    Fill(Result, First, Length(FPlaces), AValue);
  end
  else if FTrimType = metTrimRight then
  begin
    K := 1;
    for I := 1 to Length(FPlaces) do
      if not IsOwn(I) and (K <= Length(AValue)) then
      begin
        if AValue[K] <> ' ' then
          Result[I] := AValue[K];
        Inc(K);
      end;
  end
  else
  begin
    K := Length(AValue);
    for I := Length(FPlaces) downto 1 do
      if not IsOwn(I) and (K >= 1) then
      begin
        if AValue[K] <> ' ' then
          Result[I] := AValue[K];
        Dec(K);
      end;
  end;
end;

function TMaskUtils.TryValidateInput(out ValidatedString: string): Boolean;
var
  S: string;
  I: Integer;
  P: TPlace;
begin
  S := Spaced(ApplyMaskToText(FValue));
  Result := True;
  for I := 1 to Length(FPlaces) do
  begin
    P := FPlaces[I - 1];
    if IsOwn(I) then
      Result := Result and (S[I] = P.Own)
    else
      Result := Result and ((S[I] in P.Takes) or ((S[I] = ' ') and not P.Need));
  end;
  ValidatedString := '';
  if not Result then
    Exit;
  if FSave then
    ValidatedString := S
  else
  begin
    for I := 1 to Length(FPlaces) do
      if not IsOwn(I) then
        ValidatedString := ValidatedString + S[I];
    if FTrimType = metTrimLeft then
      ValidatedString := TrimLeft(ValidatedString)
    else
      ValidatedString := TrimRight(ValidatedString);
  end;
end;

function TMaskUtils.ValidateInput: string;
begin
  if not TryValidateInput(Result) then
    raise Exception.Create(SValidationFailed);
end;

function FormatMaskText(const EditMask: string; const AValue: string): string;
var
  M: TMaskUtils;
begin
  M := TMaskUtils.Create;
  try
    M.Mask := EditMask;
    Result := M.Spaced(M.ApplyMaskToText(AValue));
  finally
    M.Free;
  end;
end;

function FormatMaskInput(const EditMask: string): string;
var
  M: TMaskUtils;
begin
  M := TMaskUtils.Create;
  try
    M.Mask := EditMask;
    Result := M.InputMask;
  finally
    M.Free;
  end;
end;

function MaskDoFormatText(const EditMask: string; const AValue: string; ASpaceChar: Char): string;
var
  M: TMaskUtils;
  Part: string;
  Save: Boolean;
  Blank: Char;
begin
  SplitEditMask(EditMask, Part, Save, Blank);
  M := TMaskUtils.Create;
  try
    M.Mask := Part + MaskFieldSeparator + '1' + MaskFieldSeparator + ASpaceChar;
    M.Value := AValue;
    Result := M.ValidateInput;
  finally
    M.Free;
  end;
end;

end.
