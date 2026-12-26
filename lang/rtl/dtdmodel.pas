unit dtdmodel;

{ gxPascal's RTL: Free Pascal's dtdmodel unit -- what a document type definition declares: elements, attributes,
  entities, notations.

  Written from the XML recommendation and Free Pascal's declarations. An attribute's default value is in Value and
  Parts (Free Pascal: Data, a record of its reader). }

{$MODE OBJFPC}
{$H+}

interface

uses
  Classes, SysUtils, xmlutils;

type
  TCPType = (ctName, ctChoice, ctSeq);
  TCPQuant = (cqOnce, cqZeroOrOnce, cqZeroOrMore, cqOnceOrMore);

  { a piece of an element's content: a name, or a (list | or, sequence) of pieces }
  TContentParticle = class(TObject)
  private
    FParent: TContentParticle;
    FChildren: TFPList;
    FIndex: Integer;
    FDef: TObject;
    FCPType: TCPType;
    FCPQuant: TCPQuant;
    function GetChildCount: Integer;
    function GetChild(Index: Integer): TContentParticle;
  public
    destructor Destroy; override;
    function Add: TContentParticle;
    { something of it must be there }
    function IsRequired: Boolean;
    { the name in it that an element ADef can begin with }
    function FindFirst(ADef: TObject): TContentParticle;
    { after the name (or piece) number ChildIdx: where the element ADef goes, nil: nowhere }
    function FindNext(ADef: TObject; ChildIdx: Integer): TContentParticle;
    { after number ChildIdx something else has to come }
    function MoreRequired(ChildIdx: Integer): Boolean;
    property ChildCount: Integer read GetChildCount;
    property Children[Index: Integer]: TContentParticle read GetChild;
    property Def: TObject read FDef write FDef;
    property CPType: TCPType read FCPType write FCPType;
    property CPQuant: TCPQuant read FCPQuant write FCPQuant;
  end;

  TDTDObject = class(TObject)
  private
    FExternallyDeclared: Boolean;
  public
    property ExternallyDeclared: Boolean read FExternallyDeclared write FExternallyDeclared;
  end;

  TAttrDefault = (adImplied, adDefault, adRequired, adFixed);

  { a default value with entity references in it that are kept }
  TAttrPart = record
    IsRef: Boolean;
    Text: XMLString;              { the text, or the entity's name }
  end;
  TAttrParts = array of TAttrPart;

  TAttributeDef = class(TDTDObject)
  private
    FName: PHashItem;
    FColonPos: Integer;
    FDataType: TAttrDataType;
    FDefault: TAttrDefault;
    FIndex: Cardinal;
    FIsNamespaceDecl: Boolean;
    FEnumeration: array of XMLString;
  public
    Value: XMLString;
    Parts: TAttrParts;
    constructor Create(AName: PHashItem; AColonPos: Integer);
    function AddEnumToken(Buf: PXMLChar; Len: Integer): Boolean;
    function HasEnumToken(const AValue: XMLString): Boolean;
    function ValidateSyntax(const AValue: XMLString; Namespaces: Boolean): Boolean;
    property Name: PHashItem read FName;
    property ColonPos: Integer read FColonPos;          { of the name's ':', from 0; -1: there is none }
    property Default: TAttrDefault read FDefault write FDefault;
    property DataType: TAttrDataType read FDataType write FDataType;
    property Index: Cardinal read FIndex;
    property IsNamespaceDecl: Boolean read FIsNamespaceDecl;
  end;

  TElementContentType = (ctUndeclared, ctAny, ctEmpty, ctMixed, ctChildren);

  TElementDecl = class(TDTDObject)
  private
    FAttrDefs: TFPList;
    FNeedsDefaultPass: Boolean;
    FHasRequiredAtts: Boolean;
    function GetAttrDefCount: Integer;
    function AttrDefByIndex(Index: Integer): TAttributeDef;
  public
    ContentType: TElementContentType;
    IDAttr: TAttributeDef;
    NotationAttr: TAttributeDef;
    RootCP: TContentParticle;
    destructor Destroy; override;
    function GetAttrDef(AName: PHashItem): TAttributeDef;
    procedure AddAttrDef(ADef: TAttributeDef);
    property AttrDefCount: Integer read GetAttrDefCount;
    property AttrDefs[Index: Integer]: TAttributeDef read AttrDefByIndex;
    property NeedsDefaultPass: Boolean read FNeedsDefaultPass;
    property HasRequiredAtts: Boolean read FHasRequiredAtts;
  end;

  TEntityDecl = class(TDTDObject)
  public
    FName: XMLString;
    FInputEncoding: XMLString;
    FXMLEncoding: XMLString;
    FPublicID: XMLString;
    FSystemID: XMLString;
    FNotationName: XMLString;
    FURI: XMLString;                 { of the file it is declared in }
    FReplacementText: XMLString;
    FXMLVersion: TXMLVersion;
    FPrefetched: Boolean;            { an external one whose text is in FReplacementText }
    FResolved: Boolean;              { its nodes are in the TDOMEntity }
    FOnStack: Boolean;               { being read }
    FBetweenDecls: Boolean;
    FIsPE: Boolean;
    FStartLocation: TLocation;
    FCharCount: Cardinal;
  end;

  TNotationDecl = class(TDTDObject)
  public
    FName: XMLString;
    FPublicID: XMLString;
    FSystemID: XMLString;
    FURI: XMLString;
  end;

  { counted: Create and Reference take one, Release gives it back. (The TElementDecl of an element is the Data of its
    name in the document's Names) }
  TDTDModel = class
  private
    FRefCount: Integer;
    FNameTable: THashTable;
    FEntities: THashTable;
    FNotations: THashTable;
  public
    FName: XMLString;
    FSystemID: XMLString;
    FPublicID: XMLString;
    FInternalSubset: XMLString;
    constructor Create(ANameTable: THashTable);
    destructor Destroy; override;
    function Reference: TDTDModel;
    procedure Release;
    property Entities: THashTable read FEntities;
    property Notations: THashTable read FNotations;
  end;

implementation

{ ----- TContentParticle ----- }

destructor TContentParticle.Destroy;
var
  I: Integer;
begin
  for I := 0 to ChildCount - 1 do
    Children[I].Free;
  FChildren.Free;
  inherited Destroy;
end;

function TContentParticle.GetChildCount: Integer;
begin
  if FChildren = nil then
    Result := 0
  else
    Result := FChildren.Count;
end;

function TContentParticle.GetChild(Index: Integer): TContentParticle;
begin
  Result := TContentParticle(FChildren[Index]);
end;

function TContentParticle.Add: TContentParticle;
begin
  if FChildren = nil then
    FChildren := TFPList.Create;
  Result := TContentParticle.Create;
  Result.FParent := Self;
  Result.FIndex := FChildren.Add(Result);
end;

{ a sequence: when one of its pieces is. A choice: when all are (Free Pascal: when one is) }
function TContentParticle.IsRequired: Boolean;
var
  I: Integer;
begin
  Result := FCPQuant in [cqOnce, cqOnceOrMore];
  if not Result or (FCPType = ctName) then
    Exit;
  Result := FCPType = ctChoice;
  for I := 0 to ChildCount - 1 do
    if Children[I].IsRequired <> Result then
      Exit(not Result);
end;

function TContentParticle.FindFirst(ADef: TObject): TContentParticle;
var
  I: Integer;
begin
  Result := nil;
  if FCPType = ctName then
  begin
    if FDef = ADef then
      Result := Self;
    Exit;
  end;
  for I := 0 to ChildCount - 1 do
  begin
    Result := Children[I].FindFirst(ADef);
    if Result <> nil then
      Exit;
    if (FCPType = ctSeq) and Children[I].IsRequired then
      Exit;
  end;
end;

function TContentParticle.FindNext(ADef: TObject; ChildIdx: Integer): TContentParticle;
var
  I: Integer;
begin
  Result := nil;
  if FCPType = ctSeq then
    for I := ChildIdx + 1 to ChildCount - 1 do
    begin
      Result := Children[I].FindFirst(ADef);
      if (Result <> nil) or Children[I].IsRequired then
        Exit;
    end;
  if FCPQuant in [cqZeroOrMore, cqOnceOrMore] then
    Result := FindFirst(ADef);
  if (Result = nil) and (FParent <> nil) then
    Result := FParent.FindNext(ADef, FIndex);
end;

function TContentParticle.MoreRequired(ChildIdx: Integer): Boolean;
var
  I: Integer;
begin
  if FCPType = ctSeq then
    for I := ChildIdx + 1 to ChildCount - 1 do
      if Children[I].IsRequired then
        Exit(True);
  Result := (FParent <> nil) and FParent.MoreRequired(FIndex);
end;

{ ----- TAttributeDef ----- }

constructor TAttributeDef.Create(AName: PHashItem; AColonPos: Integer);
begin
  inherited Create;
  FName := AName;
  FColonPos := AColonPos;
  FIsNamespaceDecl := (AName^.Key = 'xmlns') or ((AColonPos = 5) and (Copy(AName^.Key, 1, 5) = 'xmlns'));
end;

function TAttributeDef.AddEnumToken(Buf: PXMLChar; Len: Integer): Boolean;
var
  I: Integer;
  S: XMLString;
begin
  SetString(S, Buf, Len);
  for I := 0 to High(FEnumeration) do
    if FEnumeration[I] = S then
      Exit(False);
  I := Length(FEnumeration);
  SetLength(FEnumeration, I + 1);
  FEnumeration[I] := S;
  Result := True;
end;

function TAttributeDef.HasEnumToken(const AValue: XMLString): Boolean;
var
  I: Integer;
begin
  Result := True;
  if Length(FEnumeration) = 0 then
    Exit;
  for I := 0 to High(FEnumeration) do
    if FEnumeration[I] = AValue then
      Exit;
  Result := False;
end;

function TAttributeDef.ValidateSyntax(const AValue: XMLString; Namespaces: Boolean): Boolean;
begin
  Result := True;
  case FDataType of
    dtId, dtIdRef, dtEntity:
      Result := IsXmlName(AValue);
    dtIdRefs, dtEntities:
      Result := IsXmlNames(AValue);
    dtNmToken:
      Result := IsXmlNmToken(AValue) and HasEnumToken(AValue);
    dtNmTokens:
      Result := IsXmlNmTokens(AValue);
    dtNotation:
      Result := HasEnumToken(AValue);
  end;
  if Result and Namespaces and (FDataType in [dtId..dtEntities]) then
    Result := Pos(':', AValue) = 0;
end;

{ ----- TElementDecl ----- }

destructor TElementDecl.Destroy;
var
  I: Integer;
begin
  RootCP.Free;
  for I := 0 to AttrDefCount - 1 do
    AttrDefs[I].Free;
  FAttrDefs.Free;
  inherited Destroy;
end;

function TElementDecl.GetAttrDefCount: Integer;
begin
  if FAttrDefs = nil then
    Result := 0
  else
    Result := FAttrDefs.Count;
end;

function TElementDecl.AttrDefByIndex(Index: Integer): TAttributeDef;
begin
  if FAttrDefs = nil then
    Result := nil
  else
    Result := TAttributeDef(FAttrDefs[Index]);
end;

function TElementDecl.GetAttrDef(AName: PHashItem): TAttributeDef;
var
  I: Integer;
begin
  for I := 0 to AttrDefCount - 1 do
  begin
    Result := TAttributeDef(FAttrDefs[I]);
    if Result.FName = AName then
      Exit;
  end;
  Result := nil;
end;

procedure TElementDecl.AddAttrDef(ADef: TAttributeDef);
begin
  if FAttrDefs = nil then
    FAttrDefs := TFPList.Create;
  ADef.FIndex := FAttrDefs.Add(ADef);
  if ADef.Default <> adImplied then
    FNeedsDefaultPass := True;
  if ADef.Default = adRequired then
    FHasRequiredAtts := True;
end;

{ ----- TDTDModel ----- }

constructor TDTDModel.Create(ANameTable: THashTable);
begin
  inherited Create;
  FNameTable := ANameTable;
  FRefCount := 1;
  FEntities := THashTable.Create(32, True);
  FNotations := THashTable.Create(32, True);
end;

destructor TDTDModel.Destroy;
begin
  FEntities.Free;
  FNotations.Free;
  inherited Destroy;
end;

function TDTDModel.Reference: TDTDModel;
begin
  Inc(FRefCount);
  Result := Self;
end;

procedure TDTDModel.Release;
begin
  if Self = nil then
    Exit;
  Dec(FRefCount);
  if FRefCount = 0 then
    Destroy;
end;

end.
