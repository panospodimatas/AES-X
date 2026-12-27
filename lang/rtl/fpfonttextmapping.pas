{
  gxPascal: the fpFontTextMapping unit (Free Pascal's names, our own code): which glyph of a font each of a text's
  characters is, and the glyph's number in a subset of that font.
}
unit fpFontTextMapping;

{$MODE OBJFPC}{$H+}

interface

uses
  Classes, SysUtils, contnrs;

type
  TTextMapping = class(TObject)
  private
    FCharID, FGlyphID, FNewGlyphID: LongWord;
    FGlyphData: TStream;
    FIsCompoundGlyph: Boolean;
  public
    constructor Create;
    class function NewTextMap(const ACharID, AGlyphID: LongWord): TTextMapping;
    property CharID: LongWord read FCharID write FCharID;            { the character, in Unicode }
    property GlyphID: LongWord read FGlyphID write FGlyphID;         { its glyph in the font }
    property NewGlyphID: LongWord read FNewGlyphID write FNewGlyphID; { and in the subset }
    property GlyphData: TStream read FGlyphData write FGlyphData;
    property IsCompoundGlyph: Boolean read FIsCompoundGlyph write FIsCompoundGlyph;
  end;

  { Each character once. }
  TTextMappingList = class(TObject)
  private
    FList: TFPObjectList;
    FSorted: Boolean;
    function GetCount: Integer;
    { where ACharID is; or, not there, where it belongs in a sorted list }
    function Search(ACharID: LongWord; out AIndex: Integer): Boolean;
  protected
    function GetItem(AIndex: Integer): TTextMapping; virtual;
    procedure SetItem(AIndex: Integer; AValue: TTextMapping); virtual;
  public
    constructor Create;
    destructor Destroy; override;
    { the new one's index; -1: the character is already there (and AObject is still the caller's) }
    function Add(AObject: TTextMapping): Integer; overload;
    function Add(const ACharID, AGlyphID: LongWord): Integer; overload;
    function Contains(const AGlyphID: LongWord): Boolean;
    function ContainsCharID(const AID: LongWord): Boolean;
    function GetNewGlyphID(const ACharID: LongWord): LongWord; { 0: no such character }
    function GetMaxCharID: LongWord;
    function GetMaxGlyphID: LongWord;
    procedure Insert(const AIndex: Integer; const ACharID, AGlyphID: LongWord);
    procedure Sort; { by character }
    property Count: Integer read GetCount;
    property Items[AIndex: Integer]: TTextMapping read GetItem write SetItem; default;
  end;

implementation

{ TTextMapping }

constructor TTextMapping.Create;
begin
  inherited Create;
end;

class function TTextMapping.NewTextMap(const ACharID, AGlyphID: LongWord): TTextMapping;
begin
  Result := TTextMapping.Create;
  Result.CharID := ACharID;
  Result.GlyphID := AGlyphID;
end;

{ TTextMappingList }

constructor TTextMappingList.Create;
begin
  inherited Create;
  FList := TFPObjectList.Create(True);
  FSorted := True;
end;

destructor TTextMappingList.Destroy;
begin
  FList.Free;
  inherited Destroy;
end;

function TTextMappingList.GetCount: Integer;
begin
  Result := FList.Count;
end;

function TTextMappingList.GetItem(AIndex: Integer): TTextMapping;
begin
  Result := TTextMapping(FList[AIndex]);
end;

procedure TTextMappingList.SetItem(AIndex: Integer; AValue: TTextMapping);
begin
  FList[AIndex] := AValue;
  FSorted := False;
end;

function TTextMappingList.Search(ACharID: LongWord; out AIndex: Integer): Boolean;
var
  L, H, M: Integer;
  C: LongWord;
begin
  if not FSorted then
  begin
    AIndex := 0;
    while (AIndex < Count) and (Items[AIndex].CharID <> ACharID) do
      Inc(AIndex);
    Exit(AIndex < Count);
  end;
  L := 0;
  H := Count - 1;
  while L <= H do
  begin
    M := (L + H) div 2;
    C := Items[M].CharID;
    if C = ACharID then
    begin
      AIndex := M;
      Exit(True);
    end;
    if C < ACharID then
      L := M + 1
    else
      H := M - 1;
  end;
  AIndex := L;
  Result := False;
end;

function TTextMappingList.Add(AObject: TTextMapping): Integer;
var
  At: Integer;
begin
  if Search(AObject.CharID, At) then
    Exit(-1);
  Result := FList.Add(AObject);
  { added at the end, as the list always did: still in order only after the last }
  FSorted := FSorted and (At = Result);
end;

function TTextMappingList.Add(const ACharID, AGlyphID: LongWord): Integer;
var
  M: TTextMapping;
begin
  M := TTextMapping.NewTextMap(ACharID, AGlyphID);
  Result := Add(M);
  if Result < 0 then
    M.Free;
end;

function TTextMappingList.Contains(const AGlyphID: LongWord): Boolean;
var
  I: Integer;
begin
  for I := 0 to Count - 1 do
    if Items[I].GlyphID = AGlyphID then
      Exit(True);
  Result := False;
end;

function TTextMappingList.ContainsCharID(const AID: LongWord): Boolean;
var
  At: Integer;
begin
  Result := Search(AID, At);
end;

function TTextMappingList.GetNewGlyphID(const ACharID: LongWord): LongWord;
var
  At: Integer;
begin
  if Search(ACharID, At) then
    Result := Items[At].NewGlyphID
  else
    Result := 0;
end;

function TTextMappingList.GetMaxCharID: LongWord;
begin
  Sort;
  if Count = 0 then
    Result := 0
  else
    Result := Items[Count - 1].CharID;
end;

function TTextMappingList.GetMaxGlyphID: LongWord;
var
  I: Integer;
begin
  Result := 0;
  for I := 0 to Count - 1 do
    if Items[I].GlyphID > Result then
      Result := Items[I].GlyphID;
end;

procedure TTextMappingList.Insert(const AIndex: Integer; const ACharID, AGlyphID: LongWord);
begin
  FList.Insert(AIndex, TTextMapping.NewTextMap(ACharID, AGlyphID));
  FSorted := False;
end;

function ByChar(A, B: Pointer): Integer;
begin
  Result := Ord(TTextMapping(A).CharID > TTextMapping(B).CharID) - Ord(TTextMapping(A).CharID < TTextMapping(B).CharID);
end;

procedure TTextMappingList.Sort;
begin
  if not FSorted then
    FList.Sort(@ByChar);
  FSorted := True;
end;

end.
