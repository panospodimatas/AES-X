unit xmlutils;

{ gxPascal's RTL: Free Pascal's xmlutils unit -- what the XML units share: the types, what a name is, the table of
  names.

  XMLString is string here, and string is UTF-8: Length and S[I] count bytes (Free Pascal's XMLString is
  UnicodeString: 16-bit units). Written from the XML 1.0 (fifth edition) and 1.1 recommendations and Free Pascal's
  declarations. Not here: what only Free Pascal's reader needs (TWideCharBuf, TNodeData, TNSSupport, Decode_...). }

{$MODE OBJFPC}
{$H+}

interface

uses
  SysUtils, Classes;

type
  TXMLVersion = (xmlVersionUnknown, xmlVersion10, xmlVersion11);
  TSetOfChar = set of Char;
  XMLString = string;
  PXMLString = ^XMLString;
  PXMLChar = PChar;

  TXMLNodeType = (ntNone, ntElement, ntAttribute, ntText, ntCDATA, ntEntityReference, ntEntity,
    ntProcessingInstruction, ntComment, ntDocument, ntDocumentType, ntDocumentFragment, ntNotation, ntWhitespace,
    ntSignificantWhitespace, ntEndElement, ntEndEntity, ntXmlDeclaration);

  TAttrDataType = (dtCdata, dtId, dtIdRef, dtIdRefs, dtEntity, dtEntities, dtNmToken, dtNmTokens, dtNotation);

  { a place in a text; LinePos counts from 1, in 16-bit units as Free Pascal's does }
  TLocation = record
    Line: Integer;
    LinePos: Integer;
  end;

const
  xmlVersionStr: array[TXMLVersion] of XMLString = ('', '1.0', '1.1');
  stduri_xml: XMLString = 'http://www.w3.org/XML/1998/namespace';
  stduri_xmlns: XMLString = 'http://www.w3.org/2000/xmlns/';

{ (the names of both versions of XML are the same since the fifth edition of 1.0: Xml11 makes no difference) }
function IsXmlName(const Value: XMLString; Xml11: Boolean = False): Boolean; overload;
function IsXmlName(Value: PXMLChar; Len: Integer; Xml11: Boolean = False): Boolean; overload;
function IsXmlNames(const Value: XMLString; Xml11: Boolean = False): Boolean;
function IsXmlNmToken(const Value: XMLString; Xml11: Boolean = False): Boolean;
function IsXmlNmTokens(const Value: XMLString; Xml11: Boolean = False): Boolean;
function IsValidXmlEncoding(const Value: XMLString): Boolean;
{ no blanks (#32) at the ends, one between the words }
procedure NormalizeSpaces(var Value: XMLString);
function IsXmlWhiteSpace(C: Char): Boolean;

type
  { a table of strings, each with an object }
  PHashItem = ^THashItem;
  PPHashItem = ^PHashItem;
  THashItem = record
    Key: XMLString;
    HashValue: LongWord;
    Next: PHashItem;
    Data: TObject;
  end;

  { False: no more }
  THashForEach = function(Entry: PHashItem; Arg: Pointer): Boolean;

  THashTable = class(TObject)
  private
    FCount: LongWord;
    FBuckets: array of PHashItem;
    FOwnsObjects: Boolean;
    function Search(Key: PXMLChar; KeyLen: Integer; H: LongWord): PHashItem;
    procedure Grow;
  public
    constructor Create(InitSize: Integer; OwnObjects: Boolean);
    destructor Destroy; override;
    procedure Clear;
    function Find(Key: PXMLChar; KeyLen: Integer): PHashItem;
    function FindOrAdd(Key: PXMLChar; KeyLen: Integer; var Found: Boolean): PHashItem; overload;
    function FindOrAdd(Key: PXMLChar; KeyLen: Integer): PHashItem; overload;
    function FindOrAdd(const Key: XMLString): PHashItem; overload;
    function Get(Key: PXMLChar; KeyLen: Integer): TObject;
    function Remove(Entry: PHashItem): Boolean;
    { the entry goes, the object stays }
    function RemoveData(AData: TObject): Boolean;
    procedure ForEach(Proc: THashForEach; Arg: Pointer);
    property Count: LongWord read FCount;
  end;

function Hash(InitValue: LongWord; Key: PXMLChar; KeyLen: Integer): LongWord;

{ ----- for the other XML units ----- }

{ the bytes of the character at P (0: it is none), and its code. The text ends with a #0 }
function XmlCharLen(P: PXMLChar; out Code: LongWord): Integer;
function IsXmlNameStart(Code: LongWord): Boolean;
function IsXmlNameChar(Code: LongWord): Boolean;
{ past the name characters that begin at P: (Start) the first must be able to begin a name }
function XmlNameEnd(P: PXMLChar; Start, Colons: Boolean): PXMLChar;
{ the 16-bit units a piece of text takes }
function XmlUnits(P, PEnd: PXMLChar): Integer;
{ the order of names in a TDOMNamedNodeMap: the shorter first }
function CompareXmlNames(P1: PXMLChar; L1: Integer; P2: PXMLChar; L2: Integer): Integer;
{ a character in UTF-8, at Dest (4 bytes at most): how many }
function PutXmlChar(Dest: PXMLChar; Code: LongWord): Integer;

implementation

const
  kStart = 1;             { can begin a name }
  kName = 2;              { can be in a name }

var
  Kinds: array[0..255] of Byte;       { of the ASCII characters }

{ ----- characters ----- }

function XmlCharLen(P: PXMLChar; out Code: LongWord): Integer;
var
  B, B1, B2, B3: LongWord;
begin
  Result := 0;
  B := Ord(P^);
  Code := B;
  if B < $80 then
    Exit(1);
  if (B < $C2) or (B > $F4) then
    Exit;
  B1 := Ord(P[1]);
  if (B1 and $C0) <> $80 then
    Exit;
  if B < $E0 then
  begin
    Code := ((B and $1F) shl 6) or (B1 and $3F);
    Exit(2);
  end;
  B2 := Ord(P[2]);
  if (B2 and $C0) <> $80 then
    Exit;
  if B < $F0 then
  begin
    Code := ((B and $0F) shl 12) or ((B1 and $3F) shl 6) or (B2 and $3F);
    if (Code >= $800) and ((Code < $D800) or (Code > $DFFF)) then
      Result := 3;
    Exit;
  end;
  B3 := Ord(P[3]);
  if (B3 and $C0) <> $80 then
    Exit;
  Code := ((B and $07) shl 18) or ((B1 and $3F) shl 12) or ((B2 and $3F) shl 6) or (B3 and $3F);
  if (Code >= $10000) and (Code <= $10FFFF) then
    Result := 4;
end;

function PutXmlChar(Dest: PXMLChar; Code: LongWord): Integer;
begin
  if Code < $80 then
  begin
    Dest^ := Chr(Code);
    Result := 1;
  end
  else if Code < $800 then
  begin
    Dest^ := Chr($C0 or (Code shr 6));
    Dest[1] := Chr($80 or (Code and $3F));
    Result := 2;
  end
  else if Code < $10000 then
  begin
    Dest^ := Chr($E0 or (Code shr 12));
    Dest[1] := Chr($80 or ((Code shr 6) and $3F));
    Dest[2] := Chr($80 or (Code and $3F));
    Result := 3;
  end
  else
  begin
    Dest^ := Chr($F0 or (Code shr 18));
    Dest[1] := Chr($80 or ((Code shr 12) and $3F));
    Dest[2] := Chr($80 or ((Code shr 6) and $3F));
    Dest[3] := Chr($80 or (Code and $3F));
    Result := 4;
  end;
end;

{ [4] and [4a] of the recommendation, without the colon }
function IsXmlNameStart(Code: LongWord): Boolean;
begin
  if Code < $80 then
    Result := (Kinds[Code] and kStart) <> 0
  else if Code < $2000 then
    Result := ((Code >= $C0) and (Code <= $2FF) and (Code <> $D7) and (Code <> $F7))
      or ((Code >= $370) and (Code <> $37E))
  else if Code < $3001 then
    Result := (Code = $200C) or (Code = $200D) or ((Code >= $2070) and (Code <= $218F))
      or ((Code >= $2C00) and (Code <= $2FEF))
  else
    Result := (Code <= $D7FF) or ((Code >= $F900) and (Code <= $FDCF)) or ((Code >= $FDF0) and (Code <= $FFFD))
      or ((Code >= $10000) and (Code <= $EFFFF));
end;

function IsXmlNameChar(Code: LongWord): Boolean;
begin
  if Code < $80 then
    Result := (Kinds[Code] and kName) <> 0
  else
    Result := IsXmlNameStart(Code) or (Code = $B7) or ((Code >= $300) and (Code <= $36F)) or (Code = $203F)
      or (Code = $2040);
end;

function XmlNameEnd(P: PXMLChar; Start, Colons: Boolean): PXMLChar;
var
  Code: LongWord;
  N: Integer;
begin
  Result := P;
  if Start then
  begin
    N := XmlCharLen(P, Code);
    if (N = 0) or not (IsXmlNameStart(Code) or (Colons and (P^ = ':'))) then
      Exit;
    Inc(P, N);
  end;
  while True do
  begin
    while (Kinds[Ord(P^)] and kName) <> 0 do
      Inc(P);
    if P^ = ':' then
    begin
      if not Colons then
        Break;
      Inc(P);
    end
    else if P^ < #128 then
      Break
    else
    begin
      N := XmlCharLen(P, Code);
      if (N = 0) or not IsXmlNameChar(Code) then
        Break;
      Inc(P, N);
    end;
  end;
  Result := P;
end;

function XmlUnits(P, PEnd: PXMLChar): Integer;
begin
  Result := 0;
  while P < PEnd do
  begin
    if (Ord(P^) and $C0) <> $80 then
      Inc(Result);
    if Ord(P^) >= $F0 then
      Inc(Result);
    Inc(P);
  end;
end;

function CompareXmlNames(P1: PXMLChar; L1: Integer; P2: PXMLChar; L2: Integer): Integer;
var
  I, N: Integer;
begin
  Result := XmlUnits(P1, P1 + L1) - XmlUnits(P2, P2 + L2);
  if Result <> 0 then
    Exit;
  N := L1;
  if L2 < N then
    N := L2;
  for I := 0 to N - 1 do
  begin
    Result := Ord(P1[I]) - Ord(P2[I]);
    if Result <> 0 then
      Exit;
  end;
  Result := L1 - L2;
end;

{ ----- names ----- }

function IsXmlName(Value: PXMLChar; Len: Integer; Xml11: Boolean): Boolean;
begin
  Result := (Len > 0) and (XmlNameEnd(Value, True, True) = Value + Len);
end;

function IsXmlName(const Value: XMLString; Xml11: Boolean): Boolean;
begin
  Result := IsXmlName(PXMLChar(Value), Length(Value), Xml11);
end;

function IsXmlNmToken(const Value: XMLString; Xml11: Boolean): Boolean;
begin
  Result := (Value <> '') and (XmlNameEnd(PXMLChar(Value), False, True) = PXMLChar(Value) + Length(Value));
end;

{ words with blanks between them; none at the end (Free Pascal lets some pass at the beginning and between) }
function AreWords(const Value: XMLString; Start: Boolean): Boolean;
var
  P, E, Stop: PXMLChar;
begin
  Result := False;
  if Value = '' then
    Exit;
  P := PXMLChar(Value);
  Stop := P + Length(Value);
  while True do
  begin
    while P^ = ' ' do
      Inc(P);
    E := XmlNameEnd(P, Start, True);
    if E = P then
      Exit;
    P := E;
    if P = Stop then
      Exit(True);
    if P^ <> ' ' then
      Exit;
  end;
end;

function IsXmlNames(const Value: XMLString; Xml11: Boolean): Boolean;
begin
  Result := AreWords(Value, True);
end;

function IsXmlNmTokens(const Value: XMLString; Xml11: Boolean): Boolean;
begin
  Result := AreWords(Value, False);
end;

function IsValidXmlEncoding(const Value: XMLString): Boolean;
var
  I: Integer;
begin
  Result := False;
  if (Value = '') or not (Value[1] in ['A'..'Z', 'a'..'z']) then
    Exit;
  for I := 2 to Length(Value) do
    if not (Value[I] in ['A'..'Z', 'a'..'z', '0'..'9', '.', '_', '-']) then
      Exit;
  Result := True;
end;

function IsXmlWhiteSpace(C: Char): Boolean;
begin
  Result := (C = ' ') or (C = #9) or (C = #10) or (C = #13);
end;

procedure NormalizeSpaces(var Value: XMLString);
var
  I, N, L: Integer;
begin
  L := Length(Value);
  if L = 0 then
    Exit;
  if (Value[1] = ' ') or (Value[L] = ' ') then
  begin
    Value := Trim(Value);
    L := Length(Value);
  end;
  if Pos('  ', Value) = 0 then
    Exit;
  N := 1;
  for I := 2 to L do
    if (Value[I] <> ' ') or (Value[I - 1] <> ' ') then
    begin
      Inc(N);
      if N <> I then
        Value[N] := Value[I];
    end;
  SetLength(Value, N);
end;

{ ----- THashTable ----- }

{$PUSH}{$Q-}{$R-}
function Hash(InitValue: LongWord; Key: PXMLChar; KeyLen: Integer): LongWord;
var
  I: Integer;
begin
  Result := InitValue xor $811C9DC5;
  for I := 0 to KeyLen - 1 do
    Result := (Result xor Ord(Key[I])) * $01000193;
  Result := Result xor (Result shr 15);
end;
{$POP}

constructor THashTable.Create(InitSize: Integer; OwnObjects: Boolean);
var
  N: Integer;
begin
  inherited Create;
  FOwnsObjects := OwnObjects;
  N := 32;
  while N < InitSize do
    N := N * 2;
  SetLength(FBuckets, N);
end;

destructor THashTable.Destroy;
begin
  Clear;
  inherited Destroy;
end;

procedure THashTable.Clear;
var
  I: Integer;
  E, Next: PHashItem;
begin
  for I := 0 to High(FBuckets) do
  begin
    E := FBuckets[I];
    FBuckets[I] := nil;
    while E <> nil do
    begin
      Next := E^.Next;
      if FOwnsObjects then
        E^.Data.Free;
      Dispose(E);
      E := Next;
    end;
  end;
  FCount := 0;
end;

function THashTable.Search(Key: PXMLChar; KeyLen: Integer; H: LongWord): PHashItem;
begin
  Result := FBuckets[H and LongWord(High(FBuckets))];
  while Result <> nil do
  begin
    if (Result^.HashValue = H) and (Length(Result^.Key) = KeyLen)
      and ((KeyLen = 0) or CompareMem(PXMLChar(Result^.Key), Key, KeyLen)) then
      Exit;
    Result := Result^.Next;
  end;
end;

procedure THashTable.Grow;
var
  Old: array of PHashItem;
  I, N: Integer;
  B: LongWord;
  E, Next: PHashItem;
begin
  Old := FBuckets;
  N := Length(Old) * 2;
  FBuckets := nil;
  SetLength(FBuckets, N);
  for I := 0 to High(Old) do
  begin
    E := Old[I];
    while E <> nil do
    begin
      Next := E^.Next;
      B := E^.HashValue and LongWord(N - 1);
      E^.Next := FBuckets[B];
      FBuckets[B] := E;
      E := Next;
    end;
  end;
end;

function THashTable.Find(Key: PXMLChar; KeyLen: Integer): PHashItem;
begin
  Result := Search(Key, KeyLen, Hash(0, Key, KeyLen));
end;

function THashTable.FindOrAdd(Key: PXMLChar; KeyLen: Integer; var Found: Boolean): PHashItem;
var
  H, B: LongWord;
begin
  H := Hash(0, Key, KeyLen);
  Result := Search(Key, KeyLen, H);
  Found := Result <> nil;
  if Found then
    Exit;
  if FCount >= LongWord(Length(FBuckets)) then
    Grow;
  New(Result);
  SetString(Result^.Key, Key, KeyLen);
  Result^.HashValue := H;
  Result^.Data := nil;
  B := H and LongWord(High(FBuckets));
  Result^.Next := FBuckets[B];
  FBuckets[B] := Result;
  Inc(FCount);
end;

function THashTable.FindOrAdd(Key: PXMLChar; KeyLen: Integer): PHashItem;
var
  Found: Boolean;
begin
  Result := FindOrAdd(Key, KeyLen, Found);
end;

function THashTable.FindOrAdd(const Key: XMLString): PHashItem;
var
  Found: Boolean;
begin
  Result := FindOrAdd(PXMLChar(Key), Length(Key), Found);
end;

function THashTable.Get(Key: PXMLChar; KeyLen: Integer): TObject;
var
  E: PHashItem;
begin
  E := Find(Key, KeyLen);
  if E <> nil then
    Result := E^.Data
  else
    Result := nil;
end;

function THashTable.Remove(Entry: PHashItem): Boolean;
var
  Link: PPHashItem;
begin
  Link := @FBuckets[Entry^.HashValue and LongWord(High(FBuckets))];
  while (Link^ <> nil) and (Link^ <> Entry) do
    Link := @Link^^.Next;
  Result := Link^ <> nil;
  if not Result then
    Exit;
  Link^ := Entry^.Next;
  if FOwnsObjects then
    Entry^.Data.Free;
  Dispose(Entry);
  Dec(FCount);
end;

function THashTable.RemoveData(AData: TObject): Boolean;
var
  I: Integer;
  E: PHashItem;
begin
  Result := False;
  for I := 0 to High(FBuckets) do
  begin
    E := FBuckets[I];
    while (E <> nil) and (E^.Data <> AData) do
      E := E^.Next;
    if E <> nil then
    begin
      E^.Data := nil;
      Exit(Remove(E));
    end;
  end;
end;

procedure THashTable.ForEach(Proc: THashForEach; Arg: Pointer);
var
  I: Integer;
  E: PHashItem;
begin
  for I := 0 to High(FBuckets) do
  begin
    E := FBuckets[I];
    while E <> nil do
    begin
      if not Proc(E, Arg) then
        Exit;
      E := E^.Next;
    end;
  end;
end;

procedure FillKinds;
var
  C: Char;
begin
  for C := #0 to #127 do
    if C in ['A'..'Z', 'a'..'z', '_'] then
      Kinds[Ord(C)] := kStart or kName
    else if C in ['0'..'9', '-', '.'] then
      Kinds[Ord(C)] := kName;
end;

initialization
  FillKinds;
end.
