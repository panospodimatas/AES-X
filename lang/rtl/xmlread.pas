unit xmlread;

{ gxPascal's RTL: Free Pascal's xmlread unit -- an XML text read into a TXMLDocument.

  The text may be UTF-8, UTF-16 (with its mark at the beginning), US-ASCII, ISO-8859-1, or what a decoder of
  RegisterDecoder reads. What is not well-formed raises EXMLReadError, with Free Pascal's messages and places. The
  document type definition is read, with the external one and external entities when they are files that are there;
  TDOMParser has the options (also: does the document keep to its DTD).
  As Free Pascal: without PreserveWhitespace (ReadXMLFile is) text that is only blanks makes no node, and blanks after
  a start tag are left out; without ExpandEntities &name; is a TDOMEntityReference with the text below it.
  Better than there: an attribute of type ID is found by GetElementById without Validate too; an entity may use the
  prefixes of the place it is used at. Written from the XML 1.0, 1.1 and Namespaces recommendations and the behaviour
  of Free Pascal's unit. }

{$MODE OBJFPC}
{$H+}

interface

uses
  SysUtils, Classes, dom, xmlutils, xmlreader;

type
  TErrorSeverity = xmlreader.TErrorSeverity;
  EXMLReadError = xmlreader.EXMLReadError;
  TXMLInputSource = xmlreader.TXMLInputSource;
  TXMLErrorEvent = xmlreader.TXMLErrorEvent;
  TDOMParseOptions = xmlreader.TXMLReaderSettings;

const
  esWarning = xmlreader.esWarning;
  esError = xmlreader.esError;
  esFatal = xmlreader.esFatal;

{ ADoc: free it, also after an error (what was read before it is there; nil: the file cannot be opened) }
procedure ReadXMLFile(out ADoc: TXMLDocument; const AFilename: string); overload;
procedure ReadXMLFile(out ADoc: TXMLDocument; var F: Text); overload;
procedure ReadXMLFile(out ADoc: TXMLDocument; F: TStream); overload;
procedure ReadXMLFile(out ADoc: TXMLDocument; F: TStream; const ABaseURI: string); overload;

{ content without a root element; its nodes are added to AParentNode }
procedure ReadXMLFragment(AParentNode: TDOMNode; const AFilename: string); overload;
procedure ReadXMLFragment(AParentNode: TDOMNode; var F: Text); overload;
procedure ReadXMLFragment(AParentNode: TDOMNode; F: TStream); overload;
procedure ReadXMLFragment(AParentNode: TDOMNode; F: TStream; const ABaseURI: string); overload;

{ a DTD alone: a document with only a DocType }
procedure ReadDTDFile(out ADoc: TXMLDocument; const AFilename: string); overload;
procedure ReadDTDFile(out ADoc: TXMLDocument; var F: Text); overload;
procedure ReadDTDFile(out ADoc: TXMLDocument; F: TStream); overload;
procedure ReadDTDFile(out ADoc: TXMLDocument; F: TStream; const ABaseURI: string); overload;

type
  TXMLContextAction = (xaAppendAsChildren = 1, xaReplaceChildren, xaInsertBefore, xaInsertAfter, xaReplace);

  TDOMParser = class(TObject)
  private
    FOptions: TDOMParseOptions;
    function GetOnError: TXMLErrorEvent;
    procedure SetOnError(Value: TXMLErrorEvent);
  public
    constructor Create;
    destructor Destroy; override;
    procedure Parse(Src: TXMLInputSource; out ADoc: TXMLDocument);
    procedure ParseUri(const URI: XMLString; out ADoc: TXMLDocument);
    { Src's content goes to that place; its first node }
    function ParseWithContext(Src: TXMLInputSource; Context: TDOMNode; Action: TXMLContextAction): TDOMNode;
    property Options: TDOMParseOptions read FOptions;
    property OnError: TXMLErrorEvent read GetOnError write SetOnError;
  end;

  { another encoding: Decode turns InCnt bytes at InBuf into at most OutCnt 16-bit units at OutBuf; both come back as
    what is left of them. Its result: the units made, below 0: a byte that is no character }
  TDecoder = record
    Context: Pointer;
    Decode: function(Context: Pointer; InBuf: PChar; var InCnt: Cardinal; OutBuf: PWideChar;
      var OutCnt: Cardinal): Integer; stdcall;
    Cleanup: procedure(Context: Pointer); stdcall;
  end;
  TGetDecoderProc = function(const AEncoding: string; out Decoder: TDecoder): Boolean; stdcall;

procedure RegisterDecoder(Proc: TGetDecoderProc);

implementation

uses
  uriparser, dtdmodel;

type
  { text being put together }
  TText = record
    Data: PChar;
    Len, Size: Integer;
  end;

  TSourceKind = (skNone, skInternalSubset, skManualPop);

  { what is being read: the document, a file it names, an entity. The text is UTF-8, its lines end with #10 }
  TSource = class
  private
    Text: string;
    First, Stop: PChar;                 { it, and the #0 after it }
    P: PChar;                           { where we are }
    Parent: TSource;                    { what goes on after it }
    Entity: TEntityDecl;
    Kind: TSourceKind;
    URI: string;
    Raw: string;                        { a file's bytes, until Open has read them }
    IsRaw: Boolean;
    Mask: Byte;                         { the characters Bad has to look at (b...) }
    Depth: Integer;                     { the elements open where it begins }
    BaseLine, BasePos: Integer;         { the place of its first character }
    SeenP, SeenLine: PChar;             { Locate: the last place, the beginning of its line }
    SeenNo: Integer;                    { and its number }
    Version: TXMLVersion;
    Encoding: string;
    Chars: Cardinal;
    BadEnd: Boolean;                    { after Stop there is a byte that is no character }
    procedure SetText(const S: string);
    function Locate(At: PChar): TLocation;
    function Base: string;
  end;

  TMark = record
    Src: TSource;
    P: PChar;
  end;

  { an attribute of the start tag being read }
  TAttrItem = record
    Name: PHashItem;
    Colon: Integer;                     { its place in the name, -1: none }
    Prefix: PHashItem;                  { nil: none, or a declaration (xmlns) }
    NsIndex: Integer;
    IsDecl: Boolean;
    IsDefault: Boolean;                 { the DTD's }
    Denormalized: Boolean;              { blanks went }
    Def: TAttributeDef;
    Value: string;
    Parts: TAttrParts;
    NameAt, ValueAt: PChar;
    IDEntry: PHashItem;
  end;
  TAttrItems = array of TAttrItem;

  { an element that is open }
  TOpenElement = record
    Name: PHashItem;
    NsTop: Integer;                     { the bindings before it }
  end;

  TNsBinding = record
    Prefix, Uri: PHashItem;
    Index: Integer;                     { the document's number of Uri }
  end;

  { what may still come in an element }
  TValidator = record
    Def: TElementDecl;
    CP: TContentParticle;               { its last child }
    Content: TElementContentType;
    Failed: Boolean;                    { one error is enough }
    SaViolation: Boolean;               { blanks here: an error in a standalone document }
  end;

  TForwardRef = record
    Value: string;
    Loc: TLocation;
    Uri: string;
  end;

  TReaderState = (sProlog, sDTD, sAfterDTD, sRoot, sEpilog);
  TLiteralType = (ltPlain, ltPubid, ltEntity);

  TParser = class
  private
    { the options }
    FValidate, FPreserve, FExpand, FCDataAsText, FNoComments, FNamespaces, FNoDoctype, FCanonical: Boolean;
    FMaxChars: Cardinal;
    FOnError: TXMLErrorEvent;

    FDoc: TDOMDocument;
    FNames: THashTable;
    FCursor: TDOMNode_WithChildren;     { new nodes go here; nil: make none }
    FSrc: TSource;
    FTok: TMark;                        { where the piece that is being read begins }
    FState: TReaderState;
    FReadingDTD: Boolean;               { ReadDTDFile }
    FXml11, FStandalone, FHavePERefs, FInsideDecl, FDTDProcessed: Boolean;
    FModel: TDTDModel;
    FPEs: THashTable;                   { parameter entities }
    FInEntity: Integer;

    FNameP: PChar;                      { the last name read }
    FNameLen, FColon: Integer;
    FText, FVal: TText;
    FAttrs: TAttrItems;
    FAttrCount, FSpecified: Integer;
    FOpen: array of TOpenElement;
    FDepth: Integer;
    FNs: array of TNsBinding;
    FNsTop: Integer;
    FNoPrefix, FXmlPrefix, FXmlnsPrefix, FNoUri, FXmlUri, FXmlnsUri: PHashItem;
    FValids: array of TValidator;
    FValidTop: Integer;
    FIDs: THashTable;
    FForward: array of TForwardRef;

    { errors }
    procedure Report(Sev: TErrorSeverity; const Msg: string; const Loc: TLocation; const Uri: string);
    procedure ReportAt(Sev: TErrorSeverity; const Msg: string; S: TSource; At: PChar);
    procedure Fatal(const Msg: string); overload;
    procedure Fatal(const Msg: string; At: PChar); overload;
    procedure FatalAtToken(const Msg: string);
    procedure Expected(C: Char);
    procedure Invalid(const Msg: string; At: PChar);
    procedure InvalidAtToken(const Msg: string);
    procedure SetToken;
    procedure AtStop;

    { sources }
    procedure Push(S: TSource);
    function Pop(Forced: Boolean): Boolean;
    procedure Open;
    procedure ReadDeclaration(TextDecl: Boolean);
    function OpenURI(const SystemID, BaseURI: string): TSource;
    function EntitySource(Ent: TEntityDecl): TSource;
    function PushEntity(Ent: TEntityDecl): Boolean;
    procedure CheckMaxChars(ToAdd: Cardinal);

    { small pieces }
    procedure Bad(P: PChar);
    function SkipS: Boolean;
    procedure NeedS;
    function SkipWs(PercentAloneIsOk: Boolean = False): Boolean;
    procedure NeedWs;
    procedure Expect(C: Char);
    function Take(C: Char): Boolean;
    function Matches(const S: string): Boolean;
    procedure ExpectString(const S: string);
    procedure ExpectEq;
    function SkipQuote(Required: Boolean): Char;
    function ReadName(Optional: Boolean = False): Boolean;
    procedure ReadNmToken;
    procedure NoColon;
    procedure NameNotFound;
    function NameStr: string;
    function NameItem: PHashItem;
    function FindPair(C1, C2: Char): PChar;
    function ReadRef(var Dest: TText; Predefined: Boolean): Boolean;
    function CheckEntity(NoExternals: Boolean): TEntityDecl;
    procedure ResolveEntity(Ent: TEntityDecl);
    procedure ReadAttValue(var Value: string; var Parts: TAttrParts; NonCData: Boolean; out Denorm: Boolean);

    { the document }
    procedure SkipComment;
    procedure ReadComment;
    procedure ReadPI(Build: Boolean);
    procedure ReadDoctype;
    procedure ReadStartTag;
    procedure ReadAttribute(Def: TElementDecl);
    procedure AddDefaults(Def: TElementDecl);
    procedure ResolvePrefixes(const Elem: TOpenElement; Colon: Integer; At: PChar; out NsIndex: Integer);
    function Bind(var A: TAttrItem): Boolean;
    procedure AddBinding(Prefix, Uri: PHashItem);
    function FindBinding(Prefix: PHashItem): Integer;
    procedure ReadEndTag;
    procedure CloseElement;
    procedure Flush(From, Upto: PChar; NonWs: Boolean);
    procedure ReadCData;
    procedure ReadContent(Bottom: TSource; Root: Boolean);

    { is it valid }
    procedure PushValidator(Def: TElementDecl);
    procedure CheckElement(Name: PHashItem; Def: TElementDecl; At: PChar);
    procedure CheckAttrValue(var A: TAttrItem);
    procedure CheckNode(NodeType: Integer);
    procedure CheckText(NonWs: Boolean; out Ignorable: Boolean);
    procedure AddForward(P: PChar; Len: Integer; At: PChar);
    procedure CheckIDRefs;
    procedure CheckNotations;

    { the DTD }
    procedure StartPE;
    function Prefetch(Ent: TEntityDecl): Boolean;
    function ReadLiteral(var S: string; Kind: TLiteralType; Required: Boolean): Boolean;
    function ReadExternalID(out SysID, PubID: string; SysIDOptional: Boolean): Boolean;
    procedure CheckNesting(S: TSource);
    function ReadQuantity: TCPQuant;
    function ReadElementName: TElementDecl;
    procedure ReadChoiceOrSeq(CP: TContentParticle; S: TSource);
    procedure ReadElementDecl;
    procedure ReadNotationDecl;
    procedure ReadAttlistDecl;
    procedure ReadAttType(Elem: TElementDecl; Def: TAttributeDef; Discard: Boolean);
    procedure ReadEntityDecl;
    procedure SkipIgnored;
    procedure ReadMarkupDecls;
  public
    constructor Create(ADoc: TDOMDocument; Options: TDOMParseOptions);
    destructor Destroy; override;
    procedure ParseDocument;
    procedure ParseFragment(AOwner: TDOMNode_WithChildren);
    procedure ParseDTD;
    procedure SetInput(Src: TXMLInputSource);
    procedure SetStream(F: TStream; const URI: string);
    procedure SetFile(var F: Text);
    procedure SetURI(const URI: string);
  end;

const
  { TSource.Mask, and what a byte is: it ends a run of ... }
  bText = 1;                { text }
  bValue = 2;               { an attribute's value }
  bControl = 4;             { a control character, or the beginning of #$FFFE }
  b11 = 8;                  { one that XML 1.1 does not want }
  bBlank = 16;

  atUnresolved = 'The specified URI could not be resolved';

var
  Marks: array[0..255] of Byte;
  Decoders: array of TGetDecoderProc;

procedure RegisterDecoder(Proc: TGetDecoderProc);
begin
  SetLength(Decoders, Length(Decoders) + 1);
  Decoders[High(Decoders)] := Proc;
end;

{ ----- TText ----- }

procedure Need(var T: TText; N: Integer);
begin
  if T.Len + N <= T.Size then
    Exit;
  T.Size := (T.Len + N) * 2 + 64;
  ReallocMem(T.Data, T.Size);
end;

procedure Add(var T: TText; P: PChar; N: Integer);
begin
  if N <= 0 then
    Exit;
  Need(T, N);
  Move(P^, T.Data[T.Len], N);
  Inc(T.Len, N);
end;

procedure AddChar(var T: TText; C: Char);
begin
  Need(T, 1);
  T.Data[T.Len] := C;
  Inc(T.Len);
end;

function Str(const T: TText; From: Integer = 0): string;
begin
  SetString(Result, T.Data + From, T.Len - From);
end;

{ no blanks at the ends, one between the words. True: something went }
function Squeeze(var T: TText): Boolean;
var
  I, N: Integer;
begin
  N := 0;
  for I := 0 to T.Len - 1 do
    if (T.Data[I] <> ' ') or ((N > 0) and (T.Data[N - 1] <> ' ')) then
    begin
      T.Data[N] := T.Data[I];
      Inc(N);
    end;
  if (N > 0) and (T.Data[N - 1] = ' ') then
    Dec(N);
  Result := N <> T.Len;
  T.Len := N;
end;

{ ----- encodings ----- }

{ UTF-16 to UTF-8; half a pair, and a byte too many, become a #$FF, which is no UTF-8 }
function FromUtf16(P: PChar; Len: Integer; BigEndian: Boolean): string;
var
  I, L: Integer;
  D: PChar;
  C, C2: LongWord;

  function Unit16(K: Integer): LongWord;
  begin
    if BigEndian then
      Result := (Ord(P[K]) shl 8) or Ord(P[K + 1])
    else
      Result := (Ord(P[K + 1]) shl 8) or Ord(P[K]);
  end;

begin
  SetLength(Result, (Len div 2) * 3 + 1);
  D := PChar(Result);
  I := 0;
  while I + 1 < Len do
  begin
    C := Unit16(I);
    Inc(I, 2);
    if (C >= $D800) and (C <= $DFFF) then
    begin
      C2 := 0;
      if (C < $DC00) and (I + 1 < Len) then
        C2 := Unit16(I);
      if (C2 < $DC00) or (C2 > $DFFF) then
      begin
        D^ := #$FF;
        Inc(D);
        Continue;
      end;
      Inc(I, 2);
      C := ((C - $D800) shl 10) + (C2 - $DC00) + $10000;
    end;
    Inc(D, PutXmlChar(D, C));
  end;
  if I < Len then
  begin
    D^ := #$FF;
    Inc(D);
  end;
  L := D - PChar(Result);
  SetLength(Result, L);
end;

{ with a decoder of the program's }
function FromDecoder(var Dec: TDecoder; P: PChar; Len: Integer): string;
var
  Buf: array[0..1023] of WideChar;
  Units: string;                { the 16-bit units, as bytes }
  InCnt, OutCnt: Cardinal;
  R, N: Integer;
  Failed: Boolean;
begin
  Units := '';
  Failed := False;
  while (Len > 0) and not Failed do
  begin
    InCnt := Len;
    OutCnt := Length(Buf);
    R := Dec.Decode(Dec.Context, P, InCnt, @Buf[0], OutCnt);
    Failed := (R < 0) or ((R = 0) and (Integer(InCnt) = Len));
    N := (Length(Buf) - Integer(OutCnt)) * 2;
    SetLength(Units, Length(Units) + N);
    if N > 0 then
      Move(Buf[0], Units[Length(Units) - N + 1], N);
    Inc(P, Len - Integer(InCnt));
    Len := InCnt;
  end;
  if Assigned(Dec.Cleanup) then
    Dec.Cleanup(Dec.Context);
  Result := FromUtf16(PChar(Units), Length(Units), {$IFDEF ENDIAN_BIG}True{$ELSE}False{$ENDIF});
  if Failed then
    Result := Result + #$FF;
end;

{ the bytes at P in UTF-8, with #10 for each end of a line. Ok False: Result is what is before one that is none }
function Normalized(P, Stop: PChar; Latin1, Xml11: Boolean; out Ok: Boolean): string;
var
  D: PChar;
  N, I, L: Integer;
  Code: LongWord;
begin
  Ok := True;
  L := Stop - P;
  if Latin1 then
    L := L * 2;
  SetLength(Result, L);
  if L = 0 then
    Exit;
  D := PChar(Result);
  while P < Stop do
  begin
    if P^ < #128 then
    begin
      if P^ <> #13 then
        D^ := P^
      else
      begin
        D^ := #10;
        if P[1] = #10 then
          Inc(P)
        else if Xml11 and Latin1 and (P[1] = #$85) then
          Inc(P)
        else if Xml11 and (P[1] = #$C2) and (P[2] = #$85) then
          Inc(P, 2);
      end;
      Inc(P);
      Inc(D);
      Continue;
    end;
    if Latin1 then
    begin
      N := 1;
      Code := Ord(P^);
    end
    else
      N := XmlCharLen(P, Code);
    if (N = 0) or (P + N > Stop) then
    begin
      Ok := False;
      Break;
    end;
    if Xml11 and ((Code = $85) or (Code = $2028)) then
    begin
      D^ := #10;
      Inc(D);
    end
    else if Latin1 then
      Inc(D, PutXmlChar(D, Code))
    else
      for I := 0 to N - 1 do
      begin
        D^ := P[I];
        Inc(D);
      end;
    Inc(P, N);
  end;
  L := D - PChar(Result);
  SetLength(Result, L);
end;

{ ----- TSource ----- }

procedure TSource.SetText(const S: string);
begin
  Text := S;
  First := PChar(Text);
  Stop := First + Length(Text);
  P := First;
  SeenP := First;
  SeenLine := First;
  SeenNo := 0;
end;

{ from the last place that was asked for: not from the beginning each time }
function TSource.Locate(At: PChar): TLocation;
var
  Q: PChar;
begin
  Q := SeenP;
  while Q < At do
  begin
    if Q^ = #10 then
    begin
      Inc(SeenNo);
      SeenLine := Q + 1;
    end;
    Inc(Q);
  end;
  if At < SeenLine then
  begin
    Q := SeenLine;
    while Q > At do
    begin
      Dec(Q);
      if Q^ = #10 then
        Dec(SeenNo);
    end;
    while (Q > First) and (Q[-1] <> #10) do
      Dec(Q);
    SeenLine := Q;
  end;
  SeenP := At;
  Result.Line := BaseLine + SeenNo;
  Result.LinePos := XmlUnits(SeenLine, At) + 1;
  if SeenNo = 0 then
    Inc(Result.LinePos, BasePos - 1);
end;

{ what addresses in it stand on: an entity that is no file is where its declaration is }
function TSource.Base: string;
var
  S: TSource;
begin
  S := Self;
  while (S.URI = '') and (S.Parent <> nil) do
    S := S.Parent;
  Result := S.URI;
end;

{ ----- TParser: errors ----- }

constructor TParser.Create(ADoc: TDOMDocument; Options: TDOMParseOptions);
begin
  inherited Create;
  FDoc := ADoc;
  FNames := ADoc.Names;
  if Options <> nil then
  begin
    FValidate := Options.Validate;
    FPreserve := Options.PreserveWhitespace;
    FExpand := Options.ExpandEntities;
    FCDataAsText := Options.CDSectionsAsText;
    FNoComments := Options.IgnoreComments;
    FNamespaces := Options.Namespaces;
    FNoDoctype := Options.DisallowDoctype;
    FCanonical := Options.CanonicalForm;
    FMaxChars := Options.MaxChars;
    FOnError := Options.OnError;
  end;
  SetLength(FOpen, 16);
  SetLength(FValids, 16);
  FValids[0].Content := ctAny;
  if FNamespaces then
  begin
    FNoPrefix := FNames.FindOrAdd('');
    FNoUri := FNoPrefix;
    FXmlPrefix := FNames.FindOrAdd('xml');
    FXmlnsPrefix := FNames.FindOrAdd('xmlns');
    FXmlUri := FNames.FindOrAdd(stduri_xml);
    FXmlnsUri := FNames.FindOrAdd(stduri_xmlns);
    SetLength(FNs, 16);
    AddBinding(FXmlPrefix, FXmlUri);
    AddBinding(FNoPrefix, FNoUri);
  end;
end;

destructor TParser.Destroy;
begin
  if FSrc <> nil then
    while Pop(True) do ;
  FSrc.Free;
  FModel.Release;
  FPEs.Free;
  FIDs.Free;
  FreeMem(FText.Data);
  FreeMem(FVal.Data);
  inherited Destroy;
end;

procedure TParser.Report(Sev: TErrorSeverity; const Msg: string; const Loc: TLocation; const Uri: string);
var
  E: EXMLReadError;
begin
  if (Sev <> esFatal) and not Assigned(FOnError) then
    Exit;
  E := EXMLReadError.Create(Sev, Msg, Loc.Line, Loc.LinePos, Uri);
  try
    if Assigned(FOnError) then
      FOnError(E);
  except
    E.Free;
    raise;
  end;
  if Sev = esFatal then
    raise E;
  E.Free;
end;

procedure TParser.ReportAt(Sev: TErrorSeverity; const Msg: string; S: TSource; At: PChar);
var
  Uri: string;
begin
  Uri := S.URI;
  if (Uri = '') and (S.Entity <> nil) then
    Uri := S.Entity.FURI;
  Report(Sev, Msg, S.Locate(At), Uri);
end;

{ the text ends: there may be more of it that cannot be read }
procedure TParser.AtStop;
begin
  if (FSrc <> nil) and FSrc.BadEnd then
    ReportAt(esFatal, 'Invalid character in input stream', FSrc, FSrc.Stop);
end;

procedure TParser.Fatal(const Msg: string; At: PChar);
begin
  if FSrc.P >= FSrc.Stop then
    AtStop;
  ReportAt(esFatal, Msg, FSrc, At);
end;

procedure TParser.Fatal(const Msg: string);
begin
  Fatal(Msg, FSrc.P);
end;

procedure TParser.FatalAtToken(const Msg: string);
begin
  ReportAt(esFatal, Msg, FTok.Src, FTok.P);
end;

procedure TParser.Expected(C: Char);
begin
  Fatal('Expected "' + C + '"');
end;

procedure TParser.Invalid(const Msg: string; At: PChar);
begin
  if FValidate then
    ReportAt(esError, Msg, FSrc, At);
end;

procedure TParser.InvalidAtToken(const Msg: string);
begin
  if FValidate then
    ReportAt(esError, Msg, FTok.Src, FTok.P);
end;

procedure TParser.SetToken;
begin
  FTok.Src := FSrc;
  FTok.P := FSrc.P;
end;

{ ----- TParser: sources ----- }

function NewSource: TSource;
begin
  Result := TSource.Create;
  Result.BaseLine := 1;
  Result.BasePos := 1;
  Result.SetText('');
end;

procedure TParser.Push(S: TSource);
begin
  S.Parent := FSrc;
  S.Depth := FDepth;
  FSrc := S;
end;

function TParser.Pop(Forced: Boolean): Boolean;
var
  S: TSource;
  Nested: Boolean;
begin
  S := FSrc;
  Result := (S.Parent <> nil) and (Forced or (S.Kind = skNone));
  if not Forced then
    AtStop;
  if not Result then
    Exit;
  Nested := True;
  if S.Entity <> nil then
  begin
    S.Entity.FOnStack := False;
    S.Entity.FCharCount := S.Chars;
    Nested := not (S.Entity.FBetweenDecls and FInsideDecl);
  end;
  FSrc := S.Parent;
  if FTok.Src = S then
    SetToken;
  S.Free;
  if not Nested then
    Fatal('Parameter entities must be properly nested');
end;

procedure TParser.CheckMaxChars(ToAdd: Cardinal);
var
  S: TSource;
  Total: Int64;
begin
  if FMaxChars = 0 then
    Exit;
  Inc(FSrc.Chars, ToAdd);
  Total := 0;
  S := FSrc;
  while S <> nil do
  begin
    Total := Total + S.Chars;
    S := S.Parent;
  end;
  if Total > FMaxChars then
    Fatal('Exceeded character count limit');
end;

{ FSrc's bytes become its text: first what they are, then the declaration, which may say it better }
procedure TParser.Open;
var
  S: TSource;
  P, Q, Stop: PChar;
  Head, Rest, Enc, Decoded: string;
  Ok, Latin1, Utf16: Boolean;
  Big, HasDecl: Boolean;
  Dec: TDecoder;
  I: Integer;

begin
  S := FSrc;
  if not S.IsRaw then
    Exit;
  S.IsRaw := False;
  S.Mask := bControl;
  P := PChar(S.Raw);
  Stop := P + Length(S.Raw);
  Utf16 := False;
  Big := False;
  if Stop - P >= 2 then
  begin
    Big := (P^ = #$FE) and (P[1] = #$FF);
    Utf16 := Big or ((P^ = #$FF) and (P[1] = #$FE));
  end;
  if Utf16 then
  begin
    S.Raw := FromUtf16(P + 2, Stop - P - 2, Big);
    P := PChar(S.Raw);
    Stop := P + Length(S.Raw);
  end
  else if (Stop - P >= 3) and (P^ = #$EF) and (P[1] = #$BB) and (P[2] = #$BF) then
    Inc(P, 3);

  Head := '';
  Latin1 := False;
  HasDecl := (Stop - P >= 5) and CompareMem(P, PChar('<?xml'), 5) and not (IsXmlNmToken(P[5]) or (P[5] >= #128));
  if HasDecl then
  begin
    Q := P + 5;
    while (Q < Stop) and not ((Q^ = '?') and (Q[1] = '>')) do
      Inc(Q);
    if Q < Stop then
      Inc(Q, 2);
    Head := Normalized(P, Q, False, False, Ok);
    S.SetText(Head);
    S.BadEnd := not Ok;
    Inc(S.P, 5);
    ReadDeclaration((S.Parent <> nil) or (FState <> sProlog));
    P := Q;

    Enc := S.Encoding;
    if Utf16 then
      Ok := SameText(Enc, 'UTF-16') or SameText(Enc, 'unicode') or (Big and SameText(Enc, 'UTF-16BE'))
        or (not Big and SameText(Enc, 'UTF-16LE'))
    else
      Ok := SameText(Enc, 'UTF-8') or SameText(Enc, 'US-ASCII');
    if not Ok and not Utf16 and (Enc <> '') then
    begin
      for I := 0 to 8 do
        if SameText(Enc, Copy('ISO-8859-1 ISO_8859-1 latin1     iso-ir-100 l1         IBM819     CP819      '
          + 'csISOLatin1ISO8859-1  ', I * 11 + 1, 11).TrimRight) then
          Latin1 := True;
      Ok := Latin1;
      if not Ok then
        for I := 0 to High(Decoders) do
        begin
          FillChar(Dec, SizeOf(Dec), 0);
          if Decoders[I](Enc, Dec) then
          begin
            Decoded := FromDecoder(Dec, P, Stop - P);
            P := PChar(Decoded);
            Stop := P + Length(Decoded);
            Ok := True;
            Break;
          end;
        end;
    end;
    if not Ok and (Enc <> '') then
      Fatal('Encoding ''' + Enc + ''' is not supported', FTok.P);
  end;

  Rest := Normalized(P, Stop, Latin1, FXml11, Ok);
  S.BadEnd := not Ok;
  if FXml11 then
    S.Mask := S.Mask or b11;
  I := S.P - S.First;
  if Head = '' then
    S.SetText(Rest)
  else
    S.SetText(Head + Rest);
  if HasDecl then
    Inc(S.P, I);
  S.Raw := '';
  Decoded := '';
  if FMaxChars > 0 then
    CheckMaxChars(XmlUnits(S.First, S.Stop));
end;

{ <?xml ...?>; TextDecl: that of an external entity (the encoding must be there, standalone may not). FTok stays at the
  encoding's name }
procedure TParser.ReadDeclaration(TextDecl: Boolean);
var
  Delim: Char;
  P: PChar;
  EncAt: PChar;
begin
  NeedS;
  EncAt := FSrc.P;
  if FReadingDTD and (FSrc.P^ = 'e') then
    TextDecl := True;
  if not TextDecl or (FSrc.P^ = 'v') then
  begin
    ExpectString('version');
    ExpectEq;
    Delim := SkipQuote(True);
    P := FSrc.P;
    if (P^ <> '1') or (P[1] <> '.') or not (P[2] in ['0'..'9']) then
      Fatal('Illegal version number', P);
    if P[2] = '1' then
      FSrc.Version := xmlVersion11
    else
      FSrc.Version := xmlVersion10;
    Inc(FSrc.P, 3);
    Expect(Delim);
    if TextDecl and (FSrc.Version = xmlVersion11) and not FXml11 then
      FatalAtToken('XML 1.0 document cannot invoke XML 1.1 entities');
    if TextDecl or (FSrc.P^ <> '?') then
      NeedS;
  end;
  if TextDecl or (FSrc.P^ = 'e') then
  begin
    ExpectString('encoding');
    ExpectEq;
    Delim := SkipQuote(True);
    P := FSrc.P;
    EncAt := P;
    if P^ in ['A'..'Z', 'a'..'z'] then
      while (P^ in ['A'..'Z', 'a'..'z', '0'..'9', '.', '-', '_']) and (P - EncAt < 30) do
        Inc(P);
    if P^ <> Delim then
      Fatal('Illegal encoding name', EncAt);
    SetString(FSrc.Encoding, EncAt, P - EncAt);
    FSrc.P := P + 1;
    if FSrc.P^ <> '?' then
      if TextDecl then
        SkipS
      else
        NeedS;
  end;
  if not TextDecl and (FSrc.P^ = 's') then
  begin
    ExpectString('standalone');
    ExpectEq;
    Delim := SkipQuote(True);
    if Matches('yes') then
      FStandalone := True
    else if not Matches('no') then
      Fatal('Only "yes" or "no" are permitted as values of "standalone"', FSrc.P);
    Expect(Delim);
    SkipS;
  end;
  ExpectString('?>');
  if FSrc.Version = xmlVersion11 then
    FXml11 := True;
  FTok.P := EncAt;
end;

function ReadAll(F: TStream): string;
var
  N, Got: Integer;
begin
  Result := '';
  N := 0;
  repeat
    if Length(Result) < N + 4096 then
      SetLength(Result, N * 2 + 16384);
    Got := F.Read(Result[N + 1], Length(Result) - N);
    if Got > 0 then
      Inc(N, Got);
  until Got <= 0;
  SetLength(Result, N);
end;

{ the file at that address, nil: there is none }
function TParser.OpenURI(const SystemID, BaseURI: string): TSource;
var
  Uri, FileName: string;
  F: TFileStream;
begin
  Result := nil;
  if not ResolveRelativeURI(BaseURI, SystemID, Uri) or not URIToFilename(Uri, FileName) then
    Exit;
  if not FileExists(FileName) then
    Exit;
  try
    F := TFileStream.Create(FileName, fmOpenRead or fmShareDenyWrite);
  except
    on EStreamError do
      Exit;
  end;
  Result := NewSource;
  Result.URI := Uri;
  Result.IsRaw := True;
  try
    Result.Raw := ReadAll(F);
  finally
    F.Free;
  end;
end;

function TParser.EntitySource(Ent: TEntityDecl): TSource;
const
  Percent: array[Boolean] of string = ('', '%');
begin
  if Ent.FOnStack then
    Fatal('Entity ''' + Percent[Ent.FIsPE] + Ent.FName + ''' recursively references itself');
  if (Ent.FSystemID <> '') and not Ent.FPrefetched then
  begin
    Result := OpenURI(Ent.FSystemID, Ent.FURI);
    if Result = nil then
    begin
      Invalid('Unable to resolve external entity ''' + Ent.FName + '''', FNameP - 1);
      Exit;
    end;
  end
  else
  begin
    Result := NewSource;
    Result.SetText(Ent.FReplacementText);
    Result.BaseLine := Ent.FStartLocation.Line;
    Result.BasePos := Ent.FStartLocation.LinePos;
    if Ent.FSystemID <> '' then
      Result.URI := Ent.FURI;
    if FMaxChars > 0 then
      Result.Chars := XmlUnits(Result.First, Result.Stop);
  end;
  Ent.FOnStack := True;
  Result.Entity := Ent;
end;

function TParser.PushEntity(Ent: TEntityDecl): Boolean;
var
  S: TSource;
begin
  S := EntitySource(Ent);
  Result := S <> nil;
  if not Result then
    Exit;
  Push(S);
  Open;
end;

procedure TParser.SetInput(Src: TXMLInputSource);
begin
  if Src <> nil then
    if Src.Stream <> nil then
      SetStream(Src.Stream, Src.BaseURI)
    else if Src.StringData <> '' then
    begin
      FSrc := NewSource;
      FSrc.URI := Src.BaseURI;
      FSrc.Raw := Src.StringData;
      FSrc.IsRaw := True;
    end
    else if Src.SystemID <> '' then
      FSrc := OpenURI(Src.SystemID, Src.BaseURI);
  if FSrc = nil then
    raise EXMLReadError.Create('No input source specified');
end;

procedure TParser.SetStream(F: TStream; const URI: string);
begin
  FSrc := NewSource;
  FSrc.URI := URI;
  FSrc.IsRaw := True;
  FSrc.Raw := ReadAll(F);
end;

procedure TParser.SetFile(var F: Text);
var
  Line: string;
  T: TText;
begin
  FSrc := NewSource;
  FSrc.URI := FilenameToURI(PChar(@TextRec(F).Name[0]));
  FSrc.IsRaw := True;
  FillChar(T, SizeOf(T), 0);
  while not Eof(F) do
  begin
    ReadLn(F, Line);
    Add(T, PChar(Line), Length(Line));
    AddChar(T, #10);
  end;
  FSrc.Raw := Str(T);
  FreeMem(T.Data);
end;

procedure TParser.SetURI(const URI: string);
begin
  FSrc := OpenURI(URI, '');
  if FSrc = nil then
    raise EXMLReadError.Create(atUnresolved);
end;

{ ----- TParser: small pieces ----- }

{ P: a byte that Mask stops at and that ends nothing. An error, unless it is only the beginning of a good character }
procedure TParser.Bad(P: PChar);
var
  Code: LongWord;
begin
  if (P^ < #128) or (XmlCharLen(P, Code) = 0) or (Code = $FFFE) or (Code = $FFFF) or (Code <= $9F) then
    Fatal('Invalid character', P);
end;

function TParser.SkipS: Boolean;
var
  P: PChar;
begin
  P := FSrc.P;
  while (Marks[Ord(P^)] and bBlank) <> 0 do
    Inc(P);
  Result := P > FSrc.P;
  FSrc.P := P;
end;

procedure TParser.NeedS;
begin
  if not SkipS then
    Fatal('Expected whitespace');
end;

{ blanks in the DTD: at the end of a parameter entity it goes on after it, and %name; begins one }
function TParser.SkipWs(PercentAloneIsOk: Boolean): Boolean;
begin
  Result := False;
  while True do
  begin
    if SkipS then
      Result := True;
    if FSrc.P >= FSrc.Stop then
    begin
      Result := True;
      if not Pop(False) then
        Break;
    end
    else
    begin
      if (FSrc.P^ <> '%') or (FState <> sDTD)
        or (PercentAloneIsOk and (XmlNameEnd(FSrc.P + 1, True, False) = FSrc.P + 1)) then
        Break;
      StartPE;
      Result := True;
    end;
  end;
end;

procedure TParser.NeedWs;
begin
  if not SkipWs then
    Fatal('Expected whitespace');
end;

procedure TParser.Expect(C: Char);
begin
  if FSrc.P^ <> C then
    Expected(C);
  Inc(FSrc.P);
end;

function TParser.Take(C: Char): Boolean;
begin
  Result := FSrc.P^ = C;
  if Result then
    Inc(FSrc.P);
end;

function TParser.Matches(const S: string): Boolean;
var
  I: Integer;
begin
  for I := 1 to Length(S) do
    if FSrc.P[I - 1] <> S[I] then
      Exit(False);
  Inc(FSrc.P, Length(S));
  Result := True;
end;

procedure TParser.ExpectString(const S: string);
begin
  if not Matches(S) then
    Fatal('Expected "' + S + '"');
end;

procedure TParser.ExpectEq;
begin
  SkipS;
  Expect('=');
  SkipS;
end;

{ #0: there is none }
function TParser.SkipQuote(Required: Boolean): Char;
begin
  Result := FSrc.P^;
  if (Result = '''') or (Result = '"') then
  begin
    Inc(FSrc.P);
    SetToken;
  end
  else
  begin
    Result := #0;
    if Required then
      Fatal('Expected single or double quote');
  end;
end;

{ FNameP, FNameLen, FColon }
function TParser.ReadName(Optional: Boolean): Boolean;
var
  P, E: PChar;
begin
  P := FSrc.P;
  FNameP := P;
  FColon := -1;
  E := XmlNameEnd(P, True, not FNamespaces);
  Result := E > P;
  if Result and FNamespaces and (E^ = ':') then
  begin
    FColon := E - P;
    P := E + 1;
    E := XmlNameEnd(P, True, False);
    Result := E > P;
  end;
  FSrc.P := E;
  FNameLen := E - FNameP;
  if not Result and not Optional then
    NameNotFound;
end;

procedure TParser.ReadNmToken;
begin
  FNameP := FSrc.P;
  FColon := -1;
  FSrc.P := XmlNameEnd(FNameP, False, True);
  FNameLen := FSrc.P - FNameP;
  if FNameLen = 0 then
    NameNotFound;
end;

procedure TParser.NameNotFound;
begin
  if FColon >= 0 then
    Fatal('Bad QName syntax, local part is missing')
  else if FSrc.P^ in [' ', #9, #10, #13] then
    Fatal('Whitespace is not allowed here')
  else
    Fatal('Name starts with invalid character');
end;

procedure TParser.NoColon;
begin
  if FColon >= 0 then
    Fatal('Names of entities, notations and processing instructions may not contain colons', FNameP);
end;

function TParser.NameStr: string;
begin
  SetString(Result, FNameP, FNameLen);
end;

function TParser.NameItem: PHashItem;
begin
  Result := FNames.FindOrAdd(FNameP, FNameLen);
end;

{ the next place with C1 C2, nil: none. (The characters before it are looked at) }
function TParser.FindPair(C1, C2: Char): PChar;
var
  P: PChar;
  M: Byte;
begin
  M := FSrc.Mask;
  P := FSrc.P;
  while True do
  begin
    if (P^ = C1) and (P[1] = C2) then
      Exit(P);
    if P >= FSrc.Stop then
      Break;
    if (Marks[Ord(P^)] and M) <> 0 then
      Bad(P);
    Inc(P);
  end;
  AtStop;
  Result := nil;
end;

{ FSrc.P is at a '&'. A character (Predefined: also &lt; ...) goes to Dest: True. Else its name is read }
function TParser.ReadRef(var Dest: TText; Predefined: Boolean): Boolean;
var
  Code: LongWord;
  C: Char;
begin
  Inc(FSrc.P);
  Result := Take('#');
  if Result then
  begin
    Code := 0;
    if Take('x') then
      while Code <= $10FFFF do
      begin
        C := FSrc.P^;
        case C of
          '0'..'9': Code := Code * 16 + LongWord(Ord(C) - Ord('0'));
          'a'..'f': Code := Code * 16 + LongWord(Ord(C) - Ord('a') + 10);
          'A'..'F': Code := Code * 16 + LongWord(Ord(C) - Ord('A') + 10);
        else
          Break;
        end;
        Inc(FSrc.P);
      end
    else
      while (Code <= $10FFFF) and (FSrc.P^ in ['0'..'9']) do
      begin
        Code := Code * 10 + LongWord(Ord(FSrc.P^) - Ord('0'));
        Inc(FSrc.P);
      end;
    if (Code = 0) or ((Code < 32) and not FXml11 and not (Code in [9, 10, 13])) or ((Code >= $D800) and (Code <= $DFFF))
      or (Code = $FFFE) or (Code = $FFFF) or (Code > $10FFFF) then
      Fatal('Invalid character reference');
    Need(Dest, 4);
    Inc(Dest.Len, PutXmlChar(Dest.Data + Dest.Len, Code));
    Expect(';');
    Exit;
  end;
  ReadName;
  Expect(';');
  if not Predefined then
    Exit;
  C := #0;
  case FNameLen of
    2:
      if FNameP[1] = 't' then
        if FNameP^ = 'l' then
          C := '<'
        else if FNameP^ = 'g' then
          C := '>';
    3:
      if CompareMem(FNameP, PChar('amp'), 3) then
        C := '&';
    4:
      if CompareMem(FNameP, PChar('apos'), 4) then
        C := ''''
      else if CompareMem(FNameP, PChar('quot'), 4) then
        C := '"';
  end;
  Result := C <> #0;
  if Result then
    AddChar(Dest, C);
end;

{ the entity whose name was read. nil: it is not declared, but that may be in something that was not read }
function TParser.CheckEntity(NoExternals: Boolean): TEntityDecl;
var
  At: PChar;
begin
  At := FNameP - 1;
  Result := nil;
  if FModel <> nil then
    Result := TEntityDecl(FModel.Entities.Get(FNameP, FNameLen));
  if Result = nil then
  begin
    if FStandalone or (FModel = nil) or not (FHavePERefs or (FModel.FSystemID <> '')) then
      Fatal('Reference to undefined entity ''' + NameStr + '''', At)
    else
      Invalid('Undefined entity ''' + NameStr + ''' referenced', At);
    Exit;
  end;
  if FStandalone and Result.ExternallyDeclared then
    Fatal('Standalone constraint violation', At);
  if Result.FNotationName <> '' then
    Fatal('Reference to unparsed entity ''' + NameStr + '''', At);
  if NoExternals and (Result.FSystemID <> '') then
    Fatal('External entity reference is not allowed in attribute value', At);
  if not Result.FResolved then
    ResolveEntity(Result);
  if Result.FCharCount > Cardinal(FNameLen + 2) then
    CheckMaxChars(Result.FCharCount - Cardinal(FNameLen + 2));
end;

{ what the entity stands for becomes the children of its TDOMEntity. (It is parsed when it is used the first time) }
procedure TParser.ResolveEntity(Ent: TEntityDecl);
var
  Node: TDOMNode;
  S: TSource;
  SaveCursor: TDOMNode_WithChildren;
  SaveText, SaveVal: TText;
  SaveAttrs: TAttrItems;
  SaveCount, SaveSpecified, SaveColon, SaveLen, SaveValid: Integer;
  SaveName: PChar;
  SaveValidate: Boolean;
  SaveTok: TMark;
begin
  if FDoc.DocType = nil then
    Exit;
  Node := FDoc.DocType.Entities.GetNamedItem(Ent.FName);
  if (Node = nil) or not PushEntity(Ent) then
    Exit;
  SaveCursor := FCursor;
  SaveText := FText;
  SaveVal := FVal;
  SaveAttrs := FAttrs;
  SaveCount := FAttrCount;
  SaveSpecified := FSpecified;
  SaveName := FNameP;
  SaveLen := FNameLen;
  SaveColon := FColon;
  SaveValid := FValidTop;
  SaveValidate := FValidate;
  SaveTok := FTok;
  FillChar(FText, SizeOf(FText), 0);
  FillChar(FVal, SizeOf(FVal), 0);
  FAttrs := nil;
  FCursor := TDOMNode_WithChildren(Node);
  FValidate := FValidate and not FExpand;       { (else it is looked at where it is used) }
  Inc(FInEntity);
  PushValidator(nil);
  Node.SetReadOnly(False);
  try
    S := FSrc;
    TDOMEntity(Node).SetHeaderData(S.Version, S.Encoding);
    ReadContent(S, False);
    Ent.FResolved := True;
    Pop(True);
  finally
    Node.SetReadOnly(True);
    FreeMem(FText.Data);
    FreeMem(FVal.Data);
    FText := SaveText;
    FVal := SaveVal;
    FAttrs := SaveAttrs;
    FAttrCount := SaveCount;
    FSpecified := SaveSpecified;
    FCursor := SaveCursor;
    FNameP := SaveName;
    FNameLen := SaveLen;
    FColon := SaveColon;
    FValidTop := SaveValid;
    FValidate := SaveValidate;
    FTok := SaveTok;
    Dec(FInEntity);
  end;
end;

{ "...": Value is the text, with everything put in. When entities are not expanded and there are some, Parts has the
  texts and the names }
procedure TParser.ReadAttValue(var Value: string; var Parts: TAttrParts; NonCData: Boolean; out Denorm: Boolean);
var
  Delim: Char;
  Base: TSource;
  P: PChar;
  M: Byte;
  Begun: Integer;               { of FVal: not in Parts yet }
  Ent: TEntityDecl;

  procedure AddPart(IsRef: Boolean; const S: string);
  begin
    SetLength(Parts, Length(Parts) + 1);
    Parts[High(Parts)].IsRef := IsRef;
    Parts[High(Parts)].Text := S;
  end;

begin
  Delim := SkipQuote(True);
  Parts := nil;
  Denorm := False;
  Base := FSrc;
  FVal.Len := 0;
  Begun := 0;
  while True do
  begin
    P := FSrc.P;
    M := FSrc.Mask or bValue;
    while (Marks[Ord(P^)] and M) = 0 do
      Inc(P);
    if (P^ = Delim) and (FVal.Len = 0) and (FSrc = Base) and (Parts = nil) and not NonCData then
    begin
      SetString(Value, FSrc.P, P - FSrc.P);        { most are like this }
      FSrc.P := P + 1;
      Exit;
    end;
    Add(FVal, FSrc.P, P - FSrc.P);
    FSrc.P := P;
    case P^ of
      '''', '"':
        begin
          Inc(FSrc.P);
          if (P^ = Delim) and (FSrc = Base) then
            Break;
          AddChar(FVal, P^);
        end;
      #9, #10, #13:
        begin
          Inc(FSrc.P);
          AddChar(FVal, ' ');
        end;
      '<':
        Fatal('Character ''<'' is not allowed in attribute value');
      '&':
        if not ReadRef(FVal, True) then
        begin
          Ent := CheckEntity(True);
          if ((Ent = nil) or not FExpand) and (FSrc = Base) then
          begin
            if FVal.Len > Begun then
              AddPart(False, Str(FVal, Begun));
            AddPart(True, NameStr);
          end;
          Begun := FVal.Len;
          if Ent <> nil then
            PushEntity(Ent);
        end;
    else
      if P < FSrc.Stop then
      begin
        Bad(P);
        AddChar(FVal, P^);
        Inc(FSrc.P);
      end
      else
      begin
        AtStop;
        if (FSrc = Base) or not Pop(False) then
          FatalAtToken('Literal has no closing quote');
        Begun := FVal.Len;
      end;
    end;
  end;
  if (Parts <> nil) and (FVal.Len > Begun) then
    AddPart(False, Str(FVal, Begun));
  if NonCData then
    Denorm := Squeeze(FVal);
  Value := Str(FVal);
end;

{ ----- TParser: the document ----- }

{ (FSrc.P is after the '<!') }
procedure TParser.SkipComment;
var
  P: PChar;
begin
  ExpectString('--');
  SetToken;
  P := FindPair('-', '-');
  if P = nil then
    FatalAtToken('Unterminated comment');
  FSrc.P := P + 2;
  Expect('>');
end;

procedure TParser.ReadComment;
begin
  SkipComment;
  if FValidate then
    CheckNode(COMMENT_NODE);
  if not FNoComments and (FCursor <> nil) then
    FCursor.InternalAppend(FDoc.CreateCommentBuf(FTok.P, FSrc.P - FTok.P - 3));
end;

{ (at the '?') }
procedure TParser.ReadPI(Build: Boolean);
var
  P: PChar;
  Target, Data: string;
begin
  Inc(FSrc.P);
  ReadName;
  NoColon;
  Target := NameStr;
  if SameText(Target, 'xml') then
    if Target = 'xml' then
      Fatal('XML declaration is not allowed here', FNameP)
    else
      Fatal('''xml'' is a reserved word; it must be lowercase', FNameP);
  if FSrc.P^ <> '?' then
    NeedS;
  SetToken;
  P := FindPair('?', '>');
  if P = nil then
    FatalAtToken('Unterminated processing instruction');
  FSrc.P := P + 2;
  if not Build then
    Exit;
  if FValidate then
    CheckNode(PROCESSING_INSTRUCTION_NODE);
  if FCursor <> nil then
  begin
    SetString(Data, FTok.P, P - FTok.P);
    FCursor.InternalAppend(FDoc.CreateProcessingInstruction(Target, Data));
  end;
end;

{ the latest binding of a prefix, -1: none }
function TParser.FindBinding(Prefix: PHashItem): Integer;
begin
  Result := FNsTop - 1;
  while (Result >= 0) and (FNs[Result].Prefix <> Prefix) do
    Dec(Result);
end;

procedure TParser.AddBinding(Prefix, Uri: PHashItem);
begin
  if FNsTop = Length(FNs) then
    SetLength(FNs, FNsTop * 2);
  FNs[FNsTop].Prefix := Prefix;
  FNs[FNsTop].Uri := Uri;
  FNs[FNsTop].Index := FDoc.IndexOfNS(Uri^.Key, True);
  Inc(FNsTop);
end;

{ xmlns="..." or xmlns:a="...". False: it says what is so already }
function TParser.Bind(var A: TAttrItem): Boolean;
var
  Prefix, Uri: PHashItem;
  I: Integer;
begin
  Prefix := FNoPrefix;
  if A.Colon > 0 then
    Prefix := FNames.FindOrAdd(PChar(A.Name^.Key) + 6, Length(A.Name^.Key) - 6);
  Uri := FNames.FindOrAdd(A.Value);
  if (Prefix = FXmlnsPrefix) or ((Prefix = FXmlPrefix) and (Uri <> FXmlUri)) then
    Fatal('Illegal usage of reserved prefix ''' + Prefix^.Key + '''', A.NameAt)
  else if (Uri = FXmlnsUri) or ((Uri = FXmlUri) and (Prefix <> FXmlPrefix)) then
    Fatal('Illegal usage of reserved namespace URI ''' + A.Value + '''', A.ValueAt)
  else if (A.Value = '') and (Prefix <> FNoPrefix) and not FXml11 then
    Fatal('Illegal undefining of namespace', A.ValueAt);
  I := FindBinding(Prefix);
  Result := (I < 0) or (FNs[I].Uri <> Uri);
  if Result then
    AddBinding(Prefix, Uri);
end;

{ a name and its value }
procedure TParser.ReadAttribute(Def: TElementDecl);
var
  N, I: Integer;
  Item: PHashItem;
  NonCData: Boolean;
begin
  ReadName;
  Item := NameItem;
  N := FAttrCount;
  for I := 0 to N - 1 do
    if FAttrs[I].Name = Item then
      Fatal('Duplicate attribute', FNameP);
  if N = Length(FAttrs) then
    SetLength(FAttrs, N * 2 + 8);
  FAttrs[N].Name := Item;
  FAttrs[N].Colon := FColon;
  FAttrs[N].NameAt := FNameP;
  FAttrs[N].Prefix := nil;
  FAttrs[N].IsDecl := False;
  FAttrs[N].IsDefault := False;
  FAttrs[N].IDEntry := nil;
  FAttrs[N].NsIndex := 0;
  FAttrs[N].Def := nil;
  if Def <> nil then
    FAttrs[N].Def := Def.GetAttrDef(Item);
  NonCData := (FAttrs[N].Def <> nil) and (FAttrs[N].Def.DataType <> dtCdata);
  if FNamespaces then
    if (Item = FXmlnsPrefix) or ((FColon = 5) and CompareMem(FNameP, PChar('xmlns'), 5)) then
      FAttrs[N].IsDecl := True
    else if FColon > 0 then
      FAttrs[N].Prefix := FNames.FindOrAdd(FNameP, FColon);
  ExpectEq;
  ReadAttValue(FAttrs[N].Value, FAttrs[N].Parts, NonCData, FAttrs[N].Denormalized);
  FAttrs[N].ValueAt := FTok.P;
  FAttrCount := N + 1;
  if FAttrs[N].IsDecl and not Bind(FAttrs[N]) and FCanonical then
    FAttrCount := N;
end;

{ those the DTD has a value for and that are not there }
procedure TParser.AddDefaults(Def: TElementDecl);
var
  I, K, N: Integer;
  D: TAttributeDef;
begin
  for I := 0 to Def.AttrDefCount - 1 do
  begin
    D := Def.AttrDefs[I];
    if not (D.Default in [adDefault, adFixed]) then
      Continue;
    K := 0;
    while (K < FSpecified) and (FAttrs[K].Name <> D.Name) do
      Inc(K);
    if K < FSpecified then
      Continue;
    N := FAttrCount;
    if N = Length(FAttrs) then
      SetLength(FAttrs, N * 2 + 8);
    FAttrs[N].Name := D.Name;
    FAttrs[N].Colon := D.ColonPos;
    FAttrs[N].NameAt := FSrc.P;
    FAttrs[N].ValueAt := FSrc.P;
    FAttrs[N].Prefix := nil;
    FAttrs[N].IsDecl := False;
    FAttrs[N].IsDefault := not FCanonical;
    FAttrs[N].Denormalized := False;
    FAttrs[N].IDEntry := nil;
    FAttrs[N].NsIndex := 0;
    FAttrs[N].Def := D;
    FAttrs[N].Value := D.Value;
    FAttrs[N].Parts := D.Parts;
    if FNamespaces then
      if D.IsNamespaceDecl then
        FAttrs[N].IsDecl := True
      else if D.ColonPos > 0 then
        FAttrs[N].Prefix := FNames.FindOrAdd(PChar(D.Name^.Key), D.ColonPos);
    FAttrCount := N + 1;
    if FAttrs[N].IsDecl and not Bind(FAttrs[N]) and FCanonical then
      FAttrCount := N;
  end;
end;

{ which namespaces the names are in: the tag is read whole, its declarations hold for it too }
procedure TParser.ResolvePrefixes(const Elem: TOpenElement; Colon: Integer; At: PChar; out NsIndex: Integer);
var
  I, J, K: Integer;
  N1, N2: string;
  Prefix: PHashItem;
begin
  for I := 0 to FAttrCount - 1 do
  begin
    if FAttrs[I].IsDecl then
      FAttrs[I].NsIndex := 2;
    if FAttrs[I].Prefix = nil then
      Continue;
    K := FindBinding(FAttrs[I].Prefix);
    if (K < 0) or (FNs[K].Uri = FNoUri) then
      Fatal('Unbound attribute name prefix "' + FAttrs[I].Prefix^.Key + '"', FAttrs[I].NameAt);
    FAttrs[I].NsIndex := FNs[K].Index;
    for J := 0 to I - 1 do
      if (FAttrs[J].Prefix <> nil) and (FAttrs[J].Prefix <> FAttrs[I].Prefix)
        and (FAttrs[J].NsIndex = FAttrs[I].NsIndex) then
      begin
        N1 := FAttrs[I].Name^.Key;
        N2 := FAttrs[J].Name^.Key;
        if Copy(N1, FAttrs[I].Colon + 2, MaxInt) = Copy(N2, FAttrs[J].Colon + 2, MaxInt) then
          Fatal('Duplicate prefixed attribute', FAttrs[I].NameAt);
      end;
  end;
  Prefix := FNoPrefix;
  if Colon > 0 then
    Prefix := FNames.FindOrAdd(PChar(Elem.Name^.Key), Colon);
  K := FindBinding(Prefix);
  if (Colon > 0) and ((K < 0) or (FNs[K].Uri = FNoUri)) then
    Fatal('Unbound element name prefix "' + Prefix^.Key + '"', At);
  NsIndex := FNs[K].Index;
end;

{ (the name is read) }
procedure TParser.ReadStartTag;
var
  Elem: TOpenElement;
  Def: TElementDecl;
  At: PChar;
  Colon, NsIndex, I, J: Integer;
  IsEmpty: Boolean;
  E: TDOMElement;
  A: TDOMAttr;
begin
  At := FNameP;
  Colon := FColon;
  Elem.Name := NameItem;
  Elem.NsTop := FNsTop;
  Def := TElementDecl(Elem.Name^.Data);
  FAttrCount := 0;
  while not (FSrc.P^ in ['>', '/']) do
  begin
    NeedS;
    if FSrc.P^ in ['>', '/'] then
      Break;
    ReadAttribute(Def);
  end;
  IsEmpty := Take('/');
  Expect('>');
  FSpecified := FAttrCount;
  if (Def <> nil) and Def.NeedsDefaultPass then
    AddDefaults(Def);
  NsIndex := 0;
  if FNamespaces then
    ResolvePrefixes(Elem, Colon, At, NsIndex);
  if not IsEmpty and not FPreserve then
    SkipS;

  if FValidate then
    CheckElement(Elem.Name, Def, At)
  else if FInEntity = 0 then
    for I := 0 to FAttrCount - 1 do
      if (FAttrs[I].Def <> nil) and (FAttrs[I].Def.DataType = dtId) then
      begin
        if FIDs = nil then
          FIDs := THashTable.Create(64, False);
        FAttrs[I].IDEntry := FIDs.FindOrAdd(FAttrs[I].Value);
        if FAttrs[I].IDEntry^.Data <> nil then
          FAttrs[I].IDEntry := nil;
      end;

  if FDepth = Length(FOpen) then
    SetLength(FOpen, FDepth * 2);
  FOpen[FDepth] := Elem;
  Inc(FDepth);

  if FCursor <> nil then
  begin
    E := FDoc.CreateElementBuf(PChar(Elem.Name^.Key), Length(Elem.Name^.Key));
    if FNamespaces then
      E.SetNSIndex(NsIndex, Colon + 1);
    for I := 0 to FAttrCount - 1 do
    begin
      A := FDoc.CreateAttributeBuf(PChar(FAttrs[I].Name^.Key), Length(FAttrs[I].Name^.Key));
      if FAttrs[I].Def <> nil then
        A.DataType := FAttrs[I].Def.DataType;
      if FNamespaces then
        A.SetNSIndex(FAttrs[I].NsIndex, FAttrs[I].Colon + 1);
      if FAttrs[I].Parts = nil then
      begin
        if FAttrs[I].Value <> '' then
          A.InternalAppend(FDoc.CreateTextNode(FAttrs[I].Value));
      end
      else
        for J := 0 to High(FAttrs[I].Parts) do
          if FAttrs[I].Parts[J].IsRef then
            A.InternalAppend(FDoc.CreateEntityReference(FAttrs[I].Parts[J].Text))
          else
            A.InternalAppend(FDoc.CreateTextNode(FAttrs[I].Parts[J].Text));
      E.InternalAddAttr(A, not FAttrs[I].IsDefault);
      if FAttrs[I].IDEntry <> nil then
        FAttrs[I].IDEntry^.Data := E;
    end;
    FCursor.InternalAppend(E);
    FCursor := E;
  end;
  if IsEmpty then
    CloseElement;
end;

{ (at the '/') }
procedure TParser.ReadEndTag;
var
  Name: PHashItem;
  L: Integer;
begin
  if FDepth <= FSrc.Depth then
    Fatal('End-tag is not allowed here');
  Inc(FSrc.P);
  SetToken;
  Name := FOpen[FDepth - 1].Name;
  L := Length(Name^.Key);
  if (FSrc.Stop - FSrc.P < L) or not CompareMem(FSrc.P, PChar(Name^.Key), L) then
    FatalAtToken('Unmatching element end tag (expected "</' + Name^.Key + '>")');
  Inc(FSrc.P, L);
  if FSrc.P^ <> '>' then
    SkipS;
  Expect('>');
  CloseElement;
end;

procedure TParser.CloseElement;
var
  V: TValidator;
  Missing: Boolean;
begin
  Dec(FDepth);
  FNsTop := FOpen[FDepth].NsTop;
  if FValidate then
  begin
    V := FValids[FValidTop];
    if (V.Content = ctChildren) and not V.Failed then
    begin
      if V.CP = nil then
        Missing := V.Def.RootCP.IsRequired
      else
        Missing := V.CP.MoreRequired(0);
      if Missing then
        InvalidAtToken('Element ''' + FOpen[FDepth].Name^.Key + ''' is missing required sub-elements');
    end;
    Dec(FValidTop);
  end;
  if FCursor <> nil then
    FCursor := TDOMNode_WithChildren(FCursor.ParentNode);
end;

{ FText and the piece From .. Upto become a text node }
procedure TParser.Flush(From, Upto: PChar; NonWs: Boolean);
var
  Ignorable: Boolean;
begin
  if (FText.Len = 0) and (From = Upto) then
    Exit;
  Ignorable := False;
  if FValidate then
    CheckText(NonWs, Ignorable);
  if (NonWs or FPreserve) and (FCursor <> nil) then
    if FText.Len = 0 then
      FCursor.InternalAppend(FDoc.CreateTextNodeBuf(From, Upto - From, Ignorable))
    else
    begin
      Add(FText, From, Upto - From);
      FCursor.InternalAppend(FDoc.CreateTextNodeBuf(FText.Data, FText.Len, Ignorable));
    end;
  FText.Len := 0;
  SetToken;
end;

{ (after the '<!') its text goes to FText, or into a node of its own }
procedure TParser.ReadCData;
var
  P, Q: PChar;
begin
  ExpectString('[CDATA[');
  SetToken;
  P := FSrc.P;
  while True do
  begin
    Q := FindPair(']', ']');
    if Q = nil then
      FatalAtToken('Unterminated CDATA section');
    if Q[2] = '>' then
      Break;
    FSrc.P := Q + 1;
  end;
  FSrc.P := Q + 3;
  if FCDataAsText then
  begin
    Add(FText, P, Q - P);
    Exit;
  end;
  if FValidate then
    CheckNode(CDATA_SECTION_NODE);
  if FCursor <> nil then
    FCursor.InternalAppend(FDoc.CreateCDATASection(Copy(FSrc.Text, P - FSrc.First + 1, Q - P)));
end;

{ content up to the end of Bottom; Root: up to the end of the element that is open now }
procedure TParser.ReadContent(Bottom: TSource; Root: Boolean);
var
  S: TSource;
  From, P: PChar;               { a piece of text }
  M: Byte;
  NonWs, Known: Boolean;
  Ent: TEntityDecl;
  Base: Integer;
  SaveCursor: TDOMNode_WithChildren;
  Name: string;
begin
  Base := FDepth;
  NonWs := False;
  FText.Len := 0;
  SetToken;
  while True do
  begin
    S := FSrc;
    From := S.P;
    P := From;
    M := S.Mask or bText;
    while True do
    begin
      while (Marks[Ord(P^)] and bBlank) <> 0 do
        Inc(P);
      if (Marks[Ord(P^)] and M) = 0 then
      begin
        NonWs := True;
        repeat
          Inc(P);
        until (Marks[Ord(P^)] and M) <> 0;
      end;
      case P^ of
        '<', '&':
          Break;
        '>':
          if (P - From >= 2) and (P[-1] = ']') and (P[-2] = ']') then
            Fatal('Literal '']]>'' is not allowed in text', P - 2);
      else
        if P >= S.Stop then
          Break;
        Bad(P);
      end;
      NonWs := True;
      Inc(P);
    end;

    if P^ = '&' then
    begin
      if FValidate and (FValids[FValidTop].Content = ctEmpty) then
        InvalidAtToken('References are illegal in EMPTY elements');
      S.P := P;
      Add(FText, From, P - From);
      if ReadRef(FText, True) then
      begin
        NonWs := True;
        Continue;
      end;
      Name := NameStr;
      Ent := nil;
      if FModel <> nil then
        Ent := TEntityDecl(FModel.Entities.Get(FNameP, FNameLen));
      Known := (Ent <> nil) and Ent.FResolved;
      Ent := CheckEntity(False);
      if FExpand and (Ent <> nil) then
      begin
        PushEntity(Ent);
        Continue;
      end;
      Flush(P, P, NonWs);
      NonWs := False;
      if FCursor <> nil then
      begin
        FCursor.InternalAppend(FDoc.CreateEntityReference(Name));
        if Known and FNamespaces and PushEntity(Ent) then
        begin
          { are its prefixes known here too }
          SaveCursor := FCursor;
          FCursor := nil;
          Known := FValidate;
          FValidate := False;
          ReadContent(FSrc, False);
          Pop(True);
          FCursor := SaveCursor;
          FValidate := Known;
        end;
      end;
      SetToken;
      Continue;
    end;

    if P^ <> '<' then
    begin
      { the end of S }
      S.P := P;
      AtStop;
      if FDepth > S.Depth then
        Fatal('End-tag is missing for ''' + FOpen[FDepth - 1].Name^.Key + '''');
      if S = Bottom then
      begin
        Flush(From, P, NonWs);
        Exit;
      end;
      Add(FText, From, P - From);
      Pop(True);
      Continue;
    end;

    S.P := P + 1;
    case P[1] of
      '/':
        begin
          Flush(From, P, NonWs);
          ReadEndTag;
          if Root and (FDepth < Base) then
            Exit;
        end;
      '?':
        begin
          Flush(From, P, NonWs);
          ReadPI(True);
        end;
      '!':
        begin
          Inc(S.P);
          if P[2] = '-' then
          begin
            if FNoComments and ((FText.Len > 0) or (P > From)) then
            begin
              Add(FText, From, P - From);
              SkipComment;
              Continue;
            end;
            Flush(From, P, NonWs);
            ReadComment;
          end
          else if P[2] = '[' then
          begin
            if FCDataAsText then
            begin
              Add(FText, From, P - From);
              From := S.P + 7;
              ReadCData;
              while (From < S.P - 3) and ((Marks[Ord(From^)] and bBlank) <> 0) do
                Inc(From);
              if From < S.P - 3 then
                NonWs := True;
              Continue;
            end;
            Flush(From, P, NonWs);
            ReadCData;
          end
          else
            ReadDoctype;                 { an error }
        end;
    else
      if not ReadName(True) then
        NameNotFound;
      Flush(From, P, NonWs);
      ReadStartTag;
    end;
    NonWs := False;
    SetToken;
  end;
end;

procedure TParser.ParseDocument;
var
  Lf: Boolean;

  { canonical: each thing beside the root is on a line of its own }
  procedure NewLine;
  begin
    FCursor.InternalAppend(FDoc.CreateTextNodeBuf(#10, 1, True));
  end;

begin
  FDoc.DocumentURI := FSrc.URI;
  FCursor := FDoc;
  FState := sProlog;
  Open;
  FDoc.SetHeaderData(FSrc.Version, FSrc.Encoding);
  while True do
  begin
    SetToken;
    SkipS;
    if FSrc.P >= FSrc.Stop then
    begin
      AtStop;
      if FState < sRoot then
        Fatal('Root element is missing');
      Break;
    end;
    if FSrc.P^ <> '<' then
      Fatal('Illegal at document level');
    Inc(FSrc.P);
    Lf := FCanonical;
    if Lf and (FState = sEpilog) and not (FNoComments and (FSrc.P^ = '!') and (FSrc.P[1] = '-')) then
    begin
      NewLine;
      Lf := False;
    end;
    case FSrc.P^ of
      '!':
        begin
          Inc(FSrc.P);
          if FSrc.P^ = '-' then
          begin
            if FNoComments then
              Lf := False;
            ReadComment;
          end
          else
          begin
            ReadDoctype;
            Lf := False;
          end;
        end;
      '?':
        ReadPI(True);
    else
      ReadName;
      if FState > sRoot then
        Fatal('Only one top-level element allowed', FNameP);
      FForward := nil;
      FState := sRoot;
      ReadStartTag;
      if FDepth > 0 then
        ReadContent(FSrc, True);
      FState := sEpilog;
      Lf := False;
    end;
    if Lf then
      NewLine;
  end;
  FDoc.XMLStandalone := FStandalone;
  if FValidate then
    CheckIDRefs;
  FDoc.IDs := FIDs;
  FIDs := nil;
end;

procedure TParser.ParseFragment(AOwner: TDOMNode_WithChildren);
begin
  FCursor := AOwner;
  FState := sRoot;
  Inc(FInEntity);               { (its IDs are not the document's) }
  FXml11 := FDoc.XMLVersion = '1.1';
  if FDoc.DocType <> nil then
    FModel := FDoc.DocType.Model.Reference;
  Open;
  ReadContent(FSrc, False);
end;

procedure TParser.ParseDTD;
begin
  FDoc.DocumentURI := FSrc.URI;
  FReadingDTD := True;
  FModel := TDTDModel.Create(FNames);
  Open;
  FState := sDTD;
  FDTDProcessed := True;
  ReadMarkupDecls;
  FDoc.AppendChild(TDOMDocumentType.Create(FDoc, FModel));
end;

{ ----- TParser: is it valid ----- }

procedure TParser.PushValidator(Def: TElementDecl);
begin
  Inc(FValidTop);
  if FValidTop = Length(FValids) then
    SetLength(FValids, FValidTop * 2);
  FillChar(FValids[FValidTop], SizeOf(TValidator), 0);
  FValids[FValidTop].Def := Def;
  FValids[FValidTop].Content := ctAny;
  if Def = nil then
    Exit;
  FValids[FValidTop].Content := Def.ContentType;
  FValids[FValidTop].SaViolation := FStandalone and Def.ExternallyDeclared;
end;

procedure TParser.CheckElement(Name: PHashItem; Def: TElementDecl; At: PChar);
var
  I, K: Integer;
  D: TAttributeDef;
  V: TValidator;
  Next: TContentParticle;
  Ok: Boolean;
begin
  if (FDepth = 0) and (FState = sRoot) and (FInEntity = 0) then
    if FModel = nil then
      Invalid('Missing DTD', At)
    else if FModel.FName <> Name^.Key then
      Invalid('Root element name does not match DTD', At);
  if (Def = nil) or (Def.ContentType = ctUndeclared) then
    Invalid('Using undeclared element ''' + Name^.Key + '''', At);

  V := FValids[FValidTop];
  Ok := True;
  if (Def <> nil) and (V.Def <> nil) then
    if V.Content = ctEmpty then
      Ok := False
    else if (V.Content in [ctMixed, ctChildren]) and not V.Failed then
    begin
      if V.CP = nil then
        Next := V.Def.RootCP.FindFirst(Def)
      else
        Next := V.CP.FindNext(Def, 0);
      Ok := Next <> nil;
      if Ok then
        FValids[FValidTop].CP := Next
      else
        FValids[FValidTop].Failed := True;
    end;
  if not Ok then
    Invalid('Element ''' + Name^.Key + ''' is not allowed in this context', At);
  PushValidator(Def);
  if Def = nil then
    Exit;

  for I := 0 to FAttrCount - 1 do
  begin
    D := FAttrs[I].Def;
    if D = nil then
    begin
      Invalid('Using undeclared attribute ''' + FAttrs[I].Name^.Key + ''' on element ''' + Name^.Key + '''',
        FAttrs[I].NameAt);
      Continue;
    end;
    if (D.DataType = dtCdata) and (D.Default <> adFixed) then
      Continue;
    if FStandalone and D.ExternallyDeclared then
      if FAttrs[I].Denormalized then
        Invalid('In a standalone document, externally defined attribute cannot cause value normalization',
          FAttrs[I].ValueAt)
      else if I >= FSpecified then
        Invalid('In a standalone document, attribute cannot have a default value defined externally', FSrc.P);
    if (D.Default = adFixed) and (D.Value <> FAttrs[I].Value) then
      Invalid('Value of attribute ''' + FAttrs[I].Name^.Key + ''' does not match its #FIXED default',
        FAttrs[I].ValueAt);
    if not D.ValidateSyntax(FAttrs[I].Value, FNamespaces) then
      Invalid('Attribute ''' + FAttrs[I].Name^.Key + ''' type mismatch', FAttrs[I].ValueAt);
    CheckAttrValue(FAttrs[I]);
  end;
  if Def.HasRequiredAtts then
    for I := 0 to Def.AttrDefCount - 1 do
    begin
      D := Def.AttrDefs[I];
      if D.Default <> adRequired then
        Continue;
      K := 0;
      while (K < FSpecified) and (FAttrs[K].Name <> D.Name) do
        Inc(K);
      if K = FSpecified then
        Invalid('Required attribute ''' + D.Name^.Key + ''' of element ''' + Name^.Key + ''' is missing', FSrc.P);
    end;
end;

{ IDs and what refers to them, entities }
procedure TParser.CheckAttrValue(var A: TAttrItem);
var
  I, From: Integer;
  Found: Boolean;
  P: PChar;
  Ent: TEntityDecl;
begin
  if not (A.Def.DataType in [dtId..dtEntities]) or ((FInEntity > 0) and (A.Def.DataType <= dtIdRefs)) then
    Exit;
  if A.Def.DataType = dtId then
  begin
    if FIDs = nil then
      FIDs := THashTable.Create(64, False);
    A.IDEntry := FIDs.FindOrAdd(PChar(A.Value), Length(A.Value), Found);
    if Found then
    begin
      A.IDEntry := nil;
      Invalid('The ID ''' + A.Value + ''' is not unique', A.ValueAt);
    end;
    Exit;
  end;
  P := PChar(A.Value);
  From := 0;
  for I := 0 to Length(A.Value) do
    if (I = Length(A.Value)) or (P[I] = ' ') then
    begin
      if I > From then
        if A.Def.DataType in [dtIdRef, dtIdRefs] then
        begin
          if (FIDs = nil) or (FIDs.Find(P + From, I - From) = nil) then
            AddForward(P + From, I - From, A.ValueAt);
        end
        else
        begin
          Ent := nil;
          if FModel <> nil then
            Ent := TEntityDecl(FModel.Entities.Get(P + From, I - From));
          if (Ent = nil) or (Ent.FNotationName = '') then
            Invalid('Attribute ''' + A.Name^.Key + ''' type mismatch', A.ValueAt);
        end;
      From := I + 1;
    end;
end;

procedure TParser.CheckNode(NodeType: Integer);
begin
  case FValids[FValidTop].Content of
    ctChildren:
      if NodeType = CDATA_SECTION_NODE then
        InvalidAtToken('CDATA sections are not allowed in element-only content');
    ctEmpty:
      if NodeType = PROCESSING_INSTRUCTION_NODE then
        InvalidAtToken('Processing instructions are not allowed within EMPTY elements')
      else if NodeType = COMMENT_NODE then
        InvalidAtToken('Comments are not allowed within EMPTY elements');
  end;
end;

procedure TParser.CheckText(NonWs: Boolean; out Ignorable: Boolean);
begin
  Ignorable := False;
  case FValids[FValidTop].Content of
    ctChildren:
      if NonWs then
        InvalidAtToken('Character data is not allowed in element-only content')
      else
      begin
        if FValids[FValidTop].SaViolation then
          InvalidAtToken('Standalone constraint violation');
        Ignorable := True;
      end;
    ctEmpty:
      InvalidAtToken('Character data is not allowed in EMPTY elements');
  end;
end;

{ a name whose declaration may still come }
procedure TParser.AddForward(P: PChar; Len: Integer; At: PChar);
var
  N: Integer;
begin
  N := Length(FForward);
  SetLength(FForward, N + 1);
  SetString(FForward[N].Value, P, Len);
  FForward[N].Loc := FSrc.Locate(At);
  FForward[N].Uri := FSrc.Base;
end;

procedure TParser.CheckIDRefs;
var
  I: Integer;
begin
  for I := 0 to High(FForward) do
    if (FIDs = nil) or (FIDs.Find(PChar(FForward[I].Value), Length(FForward[I].Value)) = nil) then
      Report(esError, 'The ID ''' + FForward[I].Value + ''' does not match any element', FForward[I].Loc,
        FForward[I].Uri);
end;

procedure TParser.CheckNotations;
var
  I: Integer;
begin
  for I := 0 to High(FForward) do
    if FModel.Notations.Find(PChar(FForward[I].Value), Length(FForward[I].Value)) = nil then
      Report(esError, 'Notation ''' + FForward[I].Value + ''' is not declared', FForward[I].Loc, FForward[I].Uri);
end;

{ ----- TParser: the DTD ----- }

{ (after the '<!') }
procedure TParser.ReadDoctype;
var
  From: PChar;
  S: TSource;
begin
  if FState >= sDTD then
    Fatal('Markup declaration is not allowed here');
  if FNoDoctype then
    Fatal('Document type is prohibited by parser settings');
  ExpectString('DOCTYPE');
  NeedS;
  FModel := TDTDModel.Create(FNames);
  FDTDProcessed := True;
  FState := sDTD;
  ReadName;
  FModel.FName := NameStr;
  if SkipS then
  begin
    ReadExternalID(FModel.FSystemID, FModel.FPublicID, False);
    SkipS;
  end;
  if Take('[') then
  begin
    FSrc.Kind := skInternalSubset;
    From := FSrc.P;
    ReadMarkupDecls;
    SetString(FModel.FInternalSubset, From, FSrc.P - From);
    FSrc.Kind := skNone;
    Expect(']');
    SkipS;
  end;
  Expect('>');
  if FModel.FSystemID <> '' then
  begin
    S := OpenURI(FModel.FSystemID, FSrc.Base);
    if S = nil then
    begin
      InvalidAtToken('Unable to resolve external DTD subset');
      FDTDProcessed := FStandalone;
    end
    else
    begin
      Push(S);
      S.Kind := skManualPop;
      Open;
      ReadMarkupDecls;
      Pop(True);
    end;
  end;
  FState := sAfterDTD;
  if FValidate then
    CheckNotations;
  if not FCanonical then
    FDoc.InternalAppend(TDOMDocumentType.Create(FDoc, FModel));
end;

{ %name; }
procedure TParser.StartPE;
var
  Ent: TEntityDecl;
begin
  Inc(FSrc.P);
  ReadName;
  Expect(';');
  if (FSrc.Kind = skInternalSubset) and FInsideDecl then
    Fatal('Parameter entity references cannot appear inside markup declarations in internal subset', FNameP - 1);
  Ent := nil;
  if FPEs <> nil then
    Ent := TEntityDecl(FPEs.Get(FNameP, FNameLen));
  if Ent = nil then
  begin
    Invalid('Undefined parameter entity ''' + NameStr + ''' referenced', FNameP - 1);
    FDTDProcessed := FStandalone;
    Exit;
  end;
  if (Ent.FSystemID <> '') and not Ent.FPrefetched and not Prefetch(Ent) then
  begin
    FDTDProcessed := FStandalone;
    Exit;
  end;
  CheckMaxChars(Ent.FCharCount);
  Ent.FBetweenDecls := not FInsideDecl;
  PushEntity(Ent);
  FHavePERefs := True;
end;

{ an external parameter entity's text into memory: it may be used many times }
function TParser.Prefetch(Ent: TEntityDecl): Boolean;
var
  P: PChar;
begin
  Result := PushEntity(Ent);
  if not Result then
    Exit;
  P := FSrc.P;
  while P < FSrc.Stop do
  begin
    if (Marks[Ord(P^)] and FSrc.Mask) <> 0 then
      Bad(P);
    Inc(P);
  end;
  Ent.FURI := FSrc.URI;
  Ent.FStartLocation := FSrc.Locate(FSrc.P);
  SetString(Ent.FReplacementText, FSrc.P, P - FSrc.P);
  Pop(True);
  if FMaxChars > 0 then
    Ent.FCharCount := XmlUnits(PChar(Ent.FReplacementText), PChar(Ent.FReplacementText) + Length(Ent.FReplacementText));
  Ent.FPrefetched := True;
end;

{ "...". ltEntity: %name; and &#...; are put in, &name; stays }
function TParser.ReadLiteral(var S: string; Kind: TLiteralType; Required: Boolean): Boolean;
var
  Delim: Char;
  Base: TSource;
  P: PChar;
  T: TText;
  M: Byte;
begin
  Delim := SkipQuote(Required);
  Result := Delim <> #0;
  if not Result then
    Exit;
  Base := FSrc;
  T := FVal;
  T.Len := 0;
  FillChar(FVal, SizeOf(FVal), 0);
  try
    while True do
    begin
      P := FSrc.P;
      M := FSrc.Mask;
      while not (P^ in [#0, '''', '"', '%', '&', #10, #13]) and ((Marks[Ord(P^)] and M) = 0) do
        Inc(P);
      Add(T, FSrc.P, P - FSrc.P);
      FSrc.P := P;
      if (P^ = #0) and (P >= FSrc.Stop) then
      begin
        AtStop;
        if (FSrc = Base) or not Pop(False) then
          FatalAtToken('Literal has no closing quote');
      end
      else if (P^ = Delim) and (FSrc = Base) then
      begin
        Inc(FSrc.P);
        Break;
      end
      else if (P^ = '%') and (Kind = ltEntity) then
        StartPE
      else if (P^ = '&') and (Kind = ltEntity) then
      begin
        if not ReadRef(T, False) then
          Add(T, P, FSrc.P - P);
      end
      else
      begin
        if (Marks[Ord(P^)] and M) <> 0 then
          Bad(P);
        Inc(FSrc.P);
        if (Kind = ltPubid) and (P^ in [#10, #13]) then
          AddChar(T, ' ')
        else
          AddChar(T, P^);
      end;
    end;
    if Kind = ltPubid then
      Squeeze(T);
    S := Str(T);
  finally
    FVal := T;
  end;
end;

{ SYSTEM "..." or PUBLIC "..." "..." }
function TParser.ReadExternalID(out SysID, PubID: string; SysIDOptional: Boolean): Boolean;
var
  I: Integer;
begin
  SysID := '';
  PubID := '';
  Result := True;
  if Matches('SYSTEM') then
    SysIDOptional := False
  else if Matches('PUBLIC') then
  begin
    NeedWs;
    ReadLiteral(PubID, ltPubid, True);
    for I := 1 to Length(PubID) do
      if not (PubID[I] in [' ', 'a'..'z', 'A'..'Z', '0'..'9', '-', '''', '(', ')', '+', ',', '.', '/', ':', '=', '?',
        ';', '!', '*', '#', '@', '$', '_', '%']) then
        FatalAtToken('Illegal Public ID literal');
  end
  else
    Exit(False);
  if SysIDOptional then
    SkipWs
  else
    NeedWs;
  ReadLiteral(SysID, ltPlain, not SysIDOptional);
end;

procedure TParser.CheckNesting(S: TSource);
begin
  if FSrc <> S then
    Invalid('Parameter entities must be properly nested', FSrc.P);
end;

function TParser.ReadQuantity: TCPQuant;
begin
  if Take('?') then
    Result := cqZeroOrOnce
  else if Take('*') then
    Result := cqZeroOrMore
  else if Take('+') then
    Result := cqOnceOrMore
  else
    Result := cqOnce;
end;

function TParser.ReadElementName: TElementDecl;
var
  Item: PHashItem;
begin
  ReadName;
  Item := NameItem;
  if Item^.Data = nil then
    Item^.Data := TElementDecl.Create;
  Result := TElementDecl(Item^.Data);
end;

{ (after the '('; S: where it was) }
procedure TParser.ReadChoiceOrSeq(CP: TContentParticle; S: TSource);
var
  Delim: Char;
  One: TContentParticle;
begin
  Delim := #0;
  while True do
  begin
    One := CP.Add;
    SkipWs;
    if Take('(') then
      ReadChoiceOrSeq(One, FSrc)
    else
      One.Def := ReadElementName;
    One.CPQuant := ReadQuantity;
    SkipWs;
    if FSrc.P^ = ')' then
      Break;
    if Delim = #0 then
    begin
      Delim := FSrc.P^;
      if (Delim <> '|') and (Delim <> ',') then
        Fatal('Expected pipe or comma delimiter');
    end;
    Expect(Delim);
  end;
  CheckNesting(S);
  Inc(FSrc.P);
  if Delim = '|' then
    CP.CPType := ctChoice
  else
    CP.CPType := ctSeq;
end;

procedure TParser.ReadElementDecl;
var
  Elem: TElementDecl;
  CP, One: TContentParticle;
  Content: TElementContentType;
  Extern: Boolean;
  S: TSource;
  I: Integer;
begin
  NeedWs;
  Elem := ReadElementName;
  if Elem.ContentType <> ctUndeclared then
    Invalid('Duplicate declaration of element ''' + NameStr + '''', FNameP);
  Extern := FSrc.Kind <> skInternalSubset;
  NeedWs;
  CP := nil;
  Content := ctUndeclared;
  try
    if Matches('EMPTY') then
      Content := ctEmpty
    else if Matches('ANY') then
      Content := ctAny
    else if Take('(') then
    begin
      CP := TContentParticle.Create;
      S := FSrc;
      SkipWs;
      if Matches('#PCDATA') then
      begin
        Content := ctMixed;
        SkipWs;
        while FSrc.P^ <> ')' do
        begin
          Expect('|');
          SkipWs;
          One := CP.Add;
          One.Def := ReadElementName;
          for I := 0 to CP.ChildCount - 2 do
            if CP.Children[I].Def = One.Def then
              Invalid('Duplicate token in mixed section', FNameP);
          SkipWs;
        end;
        CheckNesting(S);
        Inc(FSrc.P);
        if not Take('*') and (CP.ChildCount > 0) then
          Expected('*');
        CP.CPQuant := cqZeroOrMore;
        CP.CPType := ctChoice;
      end
      else
      begin
        Content := ctChildren;
        ReadChoiceOrSeq(CP, S);
        CP.CPQuant := ReadQuantity;
      end;
    end
    else
      Fatal('Invalid content specification');
    if FDTDProcessed and (Elem.ContentType = ctUndeclared) then
    begin
      Elem.ExternallyDeclared := Extern;
      Elem.ContentType := Content;
      Elem.RootCP := CP;
      CP := nil;
    end;
  finally
    CP.Free;
  end;
end;

procedure TParser.ReadNotationDecl;
var
  Name, SysID, PubID, Uri: string;
  Item: PHashItem;
  N: TNotationDecl;
begin
  Uri := FSrc.Base;
  NeedWs;
  ReadName;
  NoColon;
  Name := NameStr;
  NeedWs;
  if not ReadExternalID(SysID, PubID, True) then
    Fatal('Expected external or public ID');
  if not FDTDProcessed then
    Exit;
  Item := FModel.Notations.FindOrAdd(Name);
  if Item^.Data <> nil then
  begin
    InvalidAtToken('Duplicate notation declaration: ''' + Name + '''');
    Exit;
  end;
  N := TNotationDecl.Create;
  N.FName := Name;
  N.FPublicID := PubID;
  N.FSystemID := SysID;
  N.FURI := Uri;
  Item^.Data := N;
end;

const
  AttTypes: array[TAttrDataType] of string = ('CDATA', 'ID', 'IDREF', 'IDREFS', 'ENTITY', 'ENTITIES', 'NMTOKEN',
    'NMTOKENS', 'NOTATION');

procedure TParser.ReadAttType(Elem: TElementDecl; Def: TAttributeDef; Discard: Boolean);
var
  T: TAttrDataType;
  Found: Boolean;
  At: PChar;
begin
  if Take('(') then
  begin
    Def.DataType := dtNmToken;
    repeat
      SkipWs;
      ReadNmToken;
      if not Def.AddEnumToken(FNameP, FNameLen) then
        Invalid('Duplicate token in enumerated attribute declaration', FNameP);
      SkipWs;
    until not Take('|');
    Expect(')');
    NeedWs;
    Exit;
  end;
  SetToken;
  At := FSrc.P;
  T := dtNotation;
  Found := Matches(AttTypes[T]);
  while not Found and (T > dtCdata) do
  begin
    Dec(T);
    Found := Matches(AttTypes[T]);
  end;
  if not Found or not SkipWs then
  begin
    if Found and (FSrc.P^ < 'A') then
      Fatal('Expected whitespace');
    Fatal('Illegal attribute type for ''' + Def.Name^.Key + '''', At);
  end;
  Def.DataType := T;
  if (T = dtId) and not Discard then
    if Elem.IDAttr <> nil then
      InvalidAtToken('Only one attribute of type ID is allowed per element')
    else
      Elem.IDAttr := Def;
  if T <> dtNotation then
    Exit;
  if not Discard then
  begin
    if Elem.NotationAttr <> nil then
      InvalidAtToken('Only one attribute of type NOTATION is allowed per element')
    else
      Elem.NotationAttr := Def;
    if Elem.ContentType = ctEmpty then
      InvalidAtToken('NOTATION attributes are not allowed on EMPTY elements');
  end;
  Expect('(');
  repeat
    SkipWs;
    SetToken;
    ReadName;
    NoColon;
    if not Def.AddEnumToken(FNameP, FNameLen) then
      Invalid('Duplicate token in NOTATION attribute declaration', FNameP);
    if not Discard and FValidate and (FModel.Notations.Get(FNameP, FNameLen) = nil) then
      AddForward(FNameP, FNameLen, FNameP);
    SkipWs;
  until not Take('|');
  Expect(')');
  NeedWs;
end;

procedure TParser.ReadAttlistDecl;
var
  Elem: TElementDecl;
  Def: TAttributeDef;
  Item: PHashItem;
  Discard, Dummy: Boolean;
begin
  NeedWs;
  Elem := ReadElementName;
  SkipWs;
  while FSrc.P^ <> '>' do
  begin
    ReadName;
    Item := NameItem;
    NeedWs;
    Def := TAttributeDef.Create(Item, Pos(':', Item^.Key) - 1);
    try
      Def.ExternallyDeclared := FSrc.Kind <> skInternalSubset;
      Discard := not FDTDProcessed or (Elem.GetAttrDef(Item) <> nil);
      ReadAttType(Elem, Def, Discard);
      SetToken;
      if Matches('#REQUIRED') then
        Def.Default := adRequired
      else if Matches('#IMPLIED') then
        Def.Default := adImplied
      else if Matches('#FIXED') then
      begin
        Def.Default := adFixed;
        NeedWs;
      end
      else
        Def.Default := adDefault;
      if Def.Default in [adDefault, adFixed] then
      begin
        if Def.DataType = dtId then
          InvalidAtToken('An attribute of type ID cannot have a default value');
        ReadAttValue(Def.Value, Def.Parts, Def.DataType <> dtCdata, Dummy);
        if not Def.ValidateSyntax(Def.Value, FNamespaces) then
          InvalidAtToken('Default value for attribute ''' + Item^.Key + ''' has wrong syntax');
      end;
      if not Discard then
      begin
        Elem.AddAttrDef(Def);
        Def := nil;
      end;
    finally
      if (Def <> nil) and (Elem.IDAttr = Def) then
        Elem.IDAttr := nil;
      if (Def <> nil) and (Elem.NotationAttr = Def) then
        Elem.NotationAttr := nil;
      Def.Free;
    end;
    SkipWs;
  end;
end;

procedure TParser.ReadEntityDecl;
var
  Ent: TEntityDecl;
  Map: THashTable;
  Item: PHashItem;
  Exists: Boolean;
begin
  Ent := TEntityDecl.Create;
  try
    Ent.ExternallyDeclared := FSrc.Kind <> skInternalSubset;
    Ent.FURI := FSrc.Base;
    if not SkipWs(True) then
      Fatal('Expected whitespace');
    Map := FModel.Entities;
    Ent.FIsPE := Take('%');
    if Ent.FIsPE then
    begin
      NeedWs;
      if FPEs = nil then
        FPEs := THashTable.Create(32, True);
      Map := FPEs;
    end;
    ReadName;
    NoColon;
    Ent.FName := NameStr;
    NeedWs;
    if ReadLiteral(Ent.FReplacementText, ltEntity, False) then
    begin
      Ent.FStartLocation := FTok.Src.Locate(FTok.P);
      if FMaxChars > 0 then
        Ent.FCharCount := XmlUnits(PChar(Ent.FReplacementText),
          PChar(Ent.FReplacementText) + Length(Ent.FReplacementText));
    end
    else
    begin
      if not ReadExternalID(Ent.FSystemID, Ent.FPublicID, False) then
        Fatal('Expected entity value or external ID');
      if not Ent.FIsPE then
      begin
        if FSrc.P^ <> '>' then
          NeedWs;
        if Matches('NDATA') then
        begin
          NeedWs;
          SetToken;
          ReadName;
          Ent.FNotationName := NameStr;
          if FValidate and (FModel.Notations.Get(FNameP, FNameLen) = nil) then
            AddForward(FNameP, FNameLen, FNameP);
        end;
      end;
    end;
    { the first declaration counts }
    if FDTDProcessed then
    begin
      Item := Map.FindOrAdd(PChar(Ent.FName), Length(Ent.FName), Exists);
      if not Exists then
      begin
        Item^.Data := Ent;
        Ent := nil;
      end;
    end;
  finally
    Ent.Free;
  end;
end;

{ <![IGNORE[ ... ]]>: only the < ![ and ]]> in it count }
procedure TParser.SkipIgnored;
var
  At, P: PChar;
  Level: Integer;
begin
  At := FSrc.P;
  P := At;
  Level := 1;
  while Level > 0 do
  begin
    if P >= FSrc.Stop then
    begin
      AtStop;
      Fatal('IGNORE section is not closed', At);
    end;
    if (P^ = '<') and (P[1] = '!') and (P[2] = '[') then
    begin
      Inc(Level);
      Inc(P, 3);
    end
    else if (P^ = ']') and (P[1] = ']') and (P[2] = '>') then
    begin
      Dec(Level);
      Inc(P, 3);
    end
    else
    begin
      if (Marks[Ord(P^)] and FSrc.Mask) <> 0 then
        Bad(P);
      Inc(P);
    end;
  end;
  FSrc.P := P;
end;

procedure TParser.ReadMarkupDecls;
var
  S: TSource;
  Level: Integer;
  Include: Boolean;
  IncludeLoc: TLocation;
  IncludeUri: string;
begin
  Level := 0;
  while True do
  begin
    SkipWs;
    if (FSrc.P^ = ']') and (Level > 0) then
    begin
      ExpectString(']]>');
      Dec(Level);
      Continue;
    end;
    if not Take('<') then
      Break;
    S := FSrc;
    if FSrc.P^ = '?' then
    begin
      ReadPI(False);
      Continue;
    end;
    Expect('!');
    if FSrc.P^ = '-' then
      SkipComment
    else if Take('[') then
    begin
      if FSrc.Kind = skInternalSubset then
        Fatal('Conditional sections are not allowed in internal subset', FSrc.P - 1);
      SkipWs;
      Include := Matches('INCLUDE');
      if not Include and not Matches('IGNORE') then
        Fatal('Expected "INCLUDE" or "IGNORE"');
      SkipWs;
      CheckNesting(S);
      Expect('[');
      if not Include then
        SkipIgnored
      else
      begin
        if Level = 0 then
        begin
          IncludeLoc := FSrc.Locate(FSrc.P);
          IncludeUri := FSrc.URI;
        end;
        Inc(Level);
      end;
    end
    else
    begin
      FInsideDecl := True;
      if Matches('ELEMENT') then
        ReadElementDecl
      else if Matches('ENTITY') then
        ReadEntityDecl
      else if Matches('ATTLIST') then
        ReadAttlistDecl
      else if Matches('NOTATION') then
        ReadNotationDecl
      else
        Fatal('Illegal markup declaration');
      SkipWs;
      CheckNesting(S);
      Expect('>');
      FInsideDecl := False;
    end;
  end;
  if Level > 0 then
    Report(esFatal, 'INCLUDE section is not closed', IncludeLoc, IncludeUri);
  if (FSrc.P < FSrc.Stop) and ((FSrc.Kind <> skInternalSubset) or (FSrc.P^ <> ']')) then
    Fatal('Illegal character in DTD');
end;

{ ----- TDOMParser ----- }

constructor TDOMParser.Create;
begin
  inherited Create;
  FOptions := TDOMParseOptions.Create;
end;

destructor TDOMParser.Destroy;
begin
  FOptions.Free;
  inherited Destroy;
end;

function TDOMParser.GetOnError: TXMLErrorEvent;
begin
  Result := FOptions.OnError;
end;

procedure TDOMParser.SetOnError(Value: TXMLErrorEvent);
begin
  FOptions.OnError := Value;
end;

procedure TDOMParser.Parse(Src: TXMLInputSource; out ADoc: TXMLDocument);
var
  P: TParser;
begin
  ADoc := TXMLDocument.Create;
  P := TParser.Create(ADoc, FOptions);
  try
    P.SetInput(Src);
    P.ParseDocument;
  finally
    P.Free;
  end;
end;

procedure TDOMParser.ParseUri(const URI: XMLString; out ADoc: TXMLDocument);
var
  P: TParser;
begin
  ADoc := TXMLDocument.Create;
  P := TParser.Create(ADoc, FOptions);
  try
    P.SetURI(URI);
    P.ParseDocument;
  finally
    P.Free;
  end;
end;

function TDOMParser.ParseWithContext(Src: TXMLInputSource; Context: TDOMNode; Action: TXMLContextAction): TDOMNode;
var
  Doc: TDOMDocument;
  Node: TDOMNode;
  Frag: TDOMDocumentFragment;
  P: TParser;
begin
  Node := Context;
  if Action in [xaInsertBefore, xaInsertAfter, xaReplace] then
    Node := Context.ParentNode;
  if (Action = xaReplaceChildren) and (Node.NodeType = DOCUMENT_NODE) then
    raise EDOMNotSupported.Create('DOMParser.ParseWithContext');
  if not (Node.NodeType in [ELEMENT_NODE, DOCUMENT_FRAGMENT_NODE]) then
    raise EDOMHierarchyRequest.Create('DOMParser.ParseWithContext');
  Doc := Context.OwnerDocument;
  P := TParser.Create(Doc, FOptions);
  Frag := nil;
  try
    P.SetInput(Src);
    Frag := Doc.CreateDocumentFragment;
    P.ParseFragment(Frag);
    Result := Frag.FirstChild;
    case Action of
      xaAppendAsChildren:
        Context.AppendChild(Frag);
      xaReplaceChildren:
        begin
          Context.TextContent := '';
          Context.AppendChild(Frag);
        end;
      xaInsertBefore:
        Node.InsertBefore(Frag, Context);
      xaInsertAfter:
        Node.InsertBefore(Frag, Context.NextSibling);
      xaReplace:
        Node.ReplaceChild(Frag, Context);
    end;
  finally
    Frag.Free;
    P.Free;
  end;
end;

{ ----- the functions ----- }

procedure ReadXMLFile(out ADoc: TXMLDocument; F: TStream; const ABaseURI: string);
var
  P: TParser;
begin
  ADoc := TXMLDocument.Create;
  P := TParser.Create(ADoc, nil);
  try
    P.SetStream(F, ABaseURI);
    P.ParseDocument;
  finally
    P.Free;
  end;
end;

procedure ReadXMLFile(out ADoc: TXMLDocument; F: TStream);
begin
  ReadXMLFile(ADoc, F, 'stream:');
end;

procedure ReadXMLFile(out ADoc: TXMLDocument; const AFilename: string);
var
  F: TFileStream;
begin
  ADoc := nil;
  F := TFileStream.Create(AFilename, fmOpenRead or fmShareDenyWrite);
  try
    ReadXMLFile(ADoc, F, FilenameToURI(AFilename));
  finally
    F.Free;
  end;
end;

procedure ReadXMLFile(out ADoc: TXMLDocument; var F: Text);
var
  P: TParser;
begin
  ADoc := TXMLDocument.Create;
  P := TParser.Create(ADoc, nil);
  try
    P.SetFile(F);
    P.ParseDocument;
  finally
    P.Free;
  end;
end;

procedure ReadXMLFragment(AParentNode: TDOMNode; F: TStream; const ABaseURI: string);
var
  P: TParser;
begin
  P := TParser.Create(AParentNode.OwnerDocument, nil);
  try
    P.SetStream(F, ABaseURI);
    P.ParseFragment(AParentNode as TDOMNode_WithChildren);
  finally
    P.Free;
  end;
end;

procedure ReadXMLFragment(AParentNode: TDOMNode; F: TStream);
begin
  ReadXMLFragment(AParentNode, F, 'stream:');
end;

procedure ReadXMLFragment(AParentNode: TDOMNode; const AFilename: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(AFilename, fmOpenRead or fmShareDenyWrite);
  try
    ReadXMLFragment(AParentNode, F, FilenameToURI(AFilename));
  finally
    F.Free;
  end;
end;

procedure ReadXMLFragment(AParentNode: TDOMNode; var F: Text);
var
  P: TParser;
begin
  P := TParser.Create(AParentNode.OwnerDocument, nil);
  try
    P.SetFile(F);
    P.ParseFragment(AParentNode as TDOMNode_WithChildren);
  finally
    P.Free;
  end;
end;

procedure ReadDTDFile(out ADoc: TXMLDocument; F: TStream; const ABaseURI: string);
var
  P: TParser;
begin
  ADoc := TXMLDocument.Create;
  P := TParser.Create(ADoc, nil);
  try
    P.SetStream(F, ABaseURI);
    P.ParseDTD;
  finally
    P.Free;
  end;
end;

procedure ReadDTDFile(out ADoc: TXMLDocument; F: TStream);
begin
  ReadDTDFile(ADoc, F, 'stream:');
end;

procedure ReadDTDFile(out ADoc: TXMLDocument; const AFilename: string);
var
  F: TFileStream;
begin
  ADoc := nil;
  F := TFileStream.Create(AFilename, fmOpenRead or fmShareDenyWrite);
  try
    ReadDTDFile(ADoc, F, FilenameToURI(AFilename));
  finally
    F.Free;
  end;
end;

procedure ReadDTDFile(out ADoc: TXMLDocument; var F: Text);
var
  P: TParser;
begin
  ADoc := TXMLDocument.Create;
  P := TParser.Create(ADoc, nil);
  try
    P.SetFile(F);
    P.ParseDTD;
  finally
    P.Free;
  end;
end;

procedure FillMarks;
var
  I: Integer;
begin
  for I := 0 to 31 do
    if not (I in [9, 10]) then
      Marks[I] := bControl;
  Marks[0] := bText or bValue or bControl;
  Marks[9] := bBlank or bValue;
  Marks[10] := bBlank or bValue;
  Marks[13] := bBlank or bValue or bControl;
  Marks[32] := bBlank;
  Marks[Ord('<')] := bText or bValue;
  Marks[Ord('&')] := bText or bValue;
  Marks[Ord('>')] := bText;
  Marks[Ord('"')] := bValue;
  Marks[Ord('''')] := bValue;
  Marks[$EF] := bControl;
  Marks[$7F] := b11;
  Marks[$C2] := b11;
end;

initialization
  FillMarks;
end.
