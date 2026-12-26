unit xmlwrite;

{ gxPascal's RTL: Free Pascal's xmlwrite unit -- a document, or one of its nodes, as XML text (UTF-8).

  Elements go on lines of their own, indented, unless the element that holds them begins with text. A document that was
  made with namespaces gets the xmlns attributes it needs; those the reader did not need are left out. A document type
  is written with the text of its internal subset.
  Better than Free Pascal's: a disk that is full raises EWriteError; an element never gets two declarations of one
  prefix, nor xmlns:a="" in XML 1.0. Written from the XML recommendations, and Free Pascal's declarations and what its unit writes. }

{$MODE OBJFPC}
{$H+}

interface

uses
  Classes, SysUtils, dom, xmlutils;

type
  TNamespaceBinding = record
    Prefix, Uri: XMLString;
    Level: Integer;                     { of the element that has it }
  end;

  { the pieces of an XML text one after the other. What has no place there is not noticed }
  TXMLWriter = class(TObject)
  private
    FStream: TStream;
    FBuf: PChar;
    FUsed: Integer;
    FIndentSize: Integer;
    FUseTab: Boolean;
    FLineBreak: XMLString;
    FCanonical: Boolean;
    FInText: Boolean;                   { no line breaks here: they would be text }
    FNesting: Integer;
    FOpen: array of XMLString;          { the names of the elements that are open }
    FBindings: array of TNamespaceBinding;
    FBound: Integer;
    FPrefixNo: Integer;
    procedure SetCanonical(AValue: Boolean);
    procedure Put(P: PChar; Len: Integer);
    procedure PutStr(const S: XMLString);
    procedure PutLines(const S: XMLString);
    procedure PutText(const S: XMLString);
    procedure PutAttr(const S: XMLString);
    procedure PutLiteral(const S: XMLString);
    procedure Indent(AtEnd: Boolean = False);
    procedure Flush;
    function FindPrefix(const Prefix: XMLString): Integer;
    procedure DefineBinding(const Prefix, Uri: XMLString);
    function PrefixFor(const Prefix, Uri: XMLString): XMLString;
  protected
    { as the canonical form of XML wants the text }
    property Canonical: Boolean read FCanonical write SetCanonical;
  public
    { ANameTable: not used here, nil will do. The last of the text is written by Destroy }
    constructor Create(AStream: TStream; ANameTable: THashTable);
    destructor Destroy; override;
    { AStandalone: 1: yes, 0: no, -1: nothing of it }
    procedure WriteXMLDecl(const aVersion, aEncoding: XMLString; aStandalone: Integer); virtual;
    { (the '>' is not written: attributes may follow) }
    procedure WriteStartElement(const Name: XMLString); virtual;
    { shortForm: '/>' }
    procedure WriteEndElement(shortForm: Boolean); virtual;
    procedure WriteProcessingInstruction(const Target, Data: XMLString); virtual;
    procedure WriteEntityRef(const Name: XMLString); virtual;
    procedure WriteAttributeString(const Name, Value: XMLString); virtual;
    procedure WriteDocType(const Name, PubId, SysId, Subset: XMLString); virtual;
    procedure WriteString(const Text: XMLString); virtual;
    procedure WriteCDATA(const Text: XMLString); virtual;
    procedure WriteComment(const Text: XMLString); virtual;
    { set these before writing }
    property UseTab: Boolean read FUseTab write FUseTab;
    property IndentSize: Integer read FIndentSize write FIndentSize;            { 2 }
    property LineBreak: XMLString read FLineBreak write FLineBreak;             { the system's }
  end;

  TDOMWriter = class(TXMLWriter)
  protected
    procedure NamespaceFixup(Element: TDOMElement);
    procedure VisitDocument(Node: TDOMNode);
    procedure VisitDocument_Canonical(Node: TDOMNode);
    procedure VisitElement(Node: TDOMNode);
    procedure VisitFragment(Node: TDOMNode);
    procedure VisitAttribute(Node: TDOMNode);
    procedure VisitEntityRef(Node: TDOMNode);
    procedure VisitDocumentType(Node: TDOMNode);
    procedure VisitPI(Node: TDOMNode);
  public
    constructor Create(AStream: TStream; aNode: TDOMNode);
    procedure WriteNode(Node: TDOMNode);
  end;

procedure WriteXMLFile(doc: TXMLDocument; const AFileName: string); overload;
procedure WriteXMLFile(doc: TXMLDocument; var AFile: Text); overload;
procedure WriteXMLFile(doc: TXMLDocument; AStream: TStream); overload;

{ a node with what is below it }
procedure WriteXML(Element: TDOMNode; const AFileName: string); overload;
procedure WriteXML(Element: TDOMNode; var AFile: Text); overload;
procedure WriteXML(Element: TDOMNode; AStream: TStream); overload;

implementation

const
  BufSize = 4096;

{ ----- TXMLWriter ----- }

constructor TXMLWriter.Create(AStream: TStream; ANameTable: THashTable);
begin
  inherited Create;
  FStream := AStream;
  GetMem(FBuf, BufSize);
  FIndentSize := 2;
  FLineBreak := sLineBreak;
  SetLength(FOpen, 16);
  SetLength(FBindings, 16);
  DefineBinding('xml', stduri_xml);
  DefineBinding('', '');
end;

destructor TXMLWriter.Destroy;
begin
  if FUsed > 0 then
    FStream.Write(FBuf^, FUsed);
  FreeMem(FBuf);
  inherited Destroy;
end;

procedure TXMLWriter.SetCanonical(AValue: Boolean);
begin
  FCanonical := AValue;
  if AValue then
    FLineBreak := #10;
end;

procedure TXMLWriter.Flush;
var
  N: Integer;
begin
  N := FUsed;
  FUsed := 0;
  if N > 0 then
    FStream.WriteBuffer(FBuf^, N);
end;

procedure TXMLWriter.Put(P: PChar; Len: Integer);
begin
  if Len <= 0 then
    Exit;
  if FUsed + Len > BufSize then
  begin
    Flush;
    if Len >= BufSize then
    begin
      FStream.WriteBuffer(P^, Len);
      Exit;
    end;
  end;
  Move(P^, FBuf[FUsed], Len);
  Inc(FUsed, Len);
end;

procedure TXMLWriter.PutStr(const S: XMLString);
begin
  Put(PChar(S), Length(S));
end;

{ each end of a line in S becomes LineBreak }
procedure TXMLWriter.PutLines(const S: XMLString);
var
  From, P, Stop: PChar;
begin
  From := PChar(S);
  P := From;
  Stop := P + Length(S);
  while P < Stop do
  begin
    if (P^ = #10) or (P^ = #13) then
    begin
      Put(From, P - From);
      PutStr(FLineBreak);
      if (P^ = #13) and (P[1] = #10) then
        Inc(P);
      From := P + 1;
    end;
    Inc(P);
  end;
  Put(From, P - From);
end;

procedure IllegalChar;
begin
  raise EConvertError.Create('Illegal character');
end;

procedure TXMLWriter.PutText(const S: XMLString);
var
  From, P, Stop: PChar;
begin
  From := PChar(S);
  P := From;
  Stop := P + Length(S);
  while P < Stop do
  begin
    if (P^ in [#0..#31, '<', '>', '&']) and (P^ <> #9) then
    begin
      Put(From, P - From);
      case P^ of
        '<': Put('&lt;', 4);
        '>': Put('&gt;', 4);
        '&': Put('&amp;', 5);
        #10: PutStr(FLineBreak);
        #13:
          if FCanonical then
            Put('&#xD;', 5)
          else
          begin
            PutStr(FLineBreak);
            if P[1] = #10 then
              Inc(P);
          end;
      else
        IllegalChar;
      end;
      From := P + 1;
    end;
    Inc(P);
  end;
  Put(From, P - From);
end;

procedure TXMLWriter.PutAttr(const S: XMLString);
var
  From, P, Stop: PChar;
begin
  From := PChar(S);
  P := From;
  Stop := P + Length(S);
  while P < Stop do
  begin
    if (P^ in [#0..#31, '<', '"', '&']) or ((P^ = '>') and not FCanonical) then
    begin
      Put(From, P - From);
      case P^ of
        '"': Put('&quot;', 6);
        '&': Put('&amp;', 5);
        '<': Put('&lt;', 4);
        '>': Put('&gt;', 4);            { (some readers want it) }
        #9: Put('&#x9;', 5);
        #10: Put('&#xA;', 5);
        #13: Put('&#xD;', 5);
      else
        IllegalChar;
      end;
      From := P + 1;
    end;
    Inc(P);
  end;
  Put(From, P - From);
end;

procedure TXMLWriter.PutLiteral(const S: XMLString);
var
  Quote: XMLString;
begin
  Quote := '"';
  if Pos('"', S) > 0 then
    Quote := '''';
  PutStr(Quote);
  PutLines(S);
  PutStr(Quote);
end;

{ a new line, and the blanks before a thing at this depth (AtEnd: before its end tag) }
procedure TXMLWriter.Indent(AtEnd: Boolean);
var
  N: Integer;
begin
  if FCanonical then
    Exit;
  PutStr(FLineBreak);
  N := (FNesting - Ord(AtEnd)) * FIndentSize;
  if N <= 0 then
    Exit;
  if FUseTab then
    PutStr(StringOfChar(#9, N))
  else
    PutStr(StringOfChar(' ', N));
end;

procedure TXMLWriter.WriteXMLDecl(const aVersion, aEncoding: XMLString; aStandalone: Integer);
begin
  PutStr('<?xml version="');
  if aVersion = '' then
    PutStr('1.0')
  else
    PutStr(aVersion);
  PutStr('" encoding="');
  PutStr(aEncoding);
  if aStandalone > 0 then
    PutStr('" standalone="yes')
  else if aStandalone = 0 then
    PutStr('" standalone="no');
  PutStr('"?>');
end;

procedure TXMLWriter.WriteStartElement(const Name: XMLString);
begin
  if not FInText then
    Indent;
  Inc(FNesting);
  if FNesting >= Length(FOpen) then
    SetLength(FOpen, FNesting * 2);
  FOpen[FNesting] := Name;
  Put('<', 1);
  PutStr(Name);
end;

procedure TXMLWriter.WriteEndElement(shortForm: Boolean);
begin
  if shortForm then
    Put('/>', 2)
  else
  begin
    Put('</', 2);
    PutStr(FOpen[FNesting]);
    Put('>', 1);
  end;
  while (FBound > 0) and (FBindings[FBound - 1].Level = FNesting) and (FNesting > 0) do
    Dec(FBound);
  if FNesting > 0 then
    Dec(FNesting);
end;

procedure TXMLWriter.WriteAttributeString(const Name, Value: XMLString);
begin
  Put(' ', 1);
  PutStr(Name);
  Put('="', 2);
  PutAttr(Value);
  Put('"', 1);
end;

procedure TXMLWriter.WriteString(const Text: XMLString);
begin
  PutText(Text);
end;

procedure TXMLWriter.WriteCDATA(const Text: XMLString);
var
  From, P, Stop: PChar;
begin
  if not FInText then
    Indent;
  if FCanonical then
  begin
    PutText(Text);
    Exit;
  end;
  Put('<![CDATA[', 9);
  From := PChar(Text);
  P := From;
  Stop := P + Length(Text);
  while P < Stop do
  begin
    if P^ in [#0..#8, #11, #12, #14..#31] then
      IllegalChar;
    if (P^ = ']') and (P[1] = ']') and (P[2] = '>') then
    begin
      { it would end the section: one ends between its brackets and the '>', another begins }
      Put(From, P - From + 2);
      PutStr(']]><![CDATA[');
      From := P + 2;
      Inc(P, 2);
    end;
    Inc(P);
  end;
  Put(From, P - From);
  Put(']]>', 3);
end;

procedure TXMLWriter.WriteEntityRef(const Name: XMLString);
begin
  Put('&', 1);
  PutStr(Name);
  Put(';', 1);
end;

procedure TXMLWriter.WriteProcessingInstruction(const Target, Data: XMLString);
begin
  if not FInText then
    Indent;
  Put('<?', 2);
  PutStr(Target);
  if Data <> '' then
  begin
    Put(' ', 1);
    PutLines(Data);
  end;
  Put('?>', 2);
end;

procedure TXMLWriter.WriteComment(const Text: XMLString);
begin
  if not FInText then
    Indent;
  Put('<!--', 4);
  PutLines(Text);
  Put('-->', 3);
end;

procedure TXMLWriter.WriteDocType(const Name, PubId, SysId, Subset: XMLString);
begin
  PutStr(FLineBreak);
  PutStr('<!DOCTYPE ');
  PutStr(Name);
  Put(' ', 1);
  if PubId <> '' then
  begin
    PutStr('PUBLIC ');
    PutLiteral(PubId);
    Put(' ', 1);
    PutLiteral(SysId);
  end
  else if SysId <> '' then
  begin
    PutStr('SYSTEM ');
    PutLiteral(SysId);
  end;
  if Subset <> '' then
  begin
    Put('[', 1);
    PutLines(Subset);
    Put(']', 1);
  end;
  Put('>', 1);
end;

{ what the prefix stands for now, -1: nothing }
function TXMLWriter.FindPrefix(const Prefix: XMLString): Integer;
begin
  Result := FBound - 1;
  while (Result >= 0) and (FBindings[Result].Prefix <> Prefix) do
    Dec(Result);
end;

{ from this element on, unless it is so already }
procedure TXMLWriter.DefineBinding(const Prefix, Uri: XMLString);
var
  I: Integer;
begin
  I := FindPrefix(Prefix);
  if (I >= 0) and (FBindings[I].Uri = Uri) then
    Exit;
  if (I < 0) or (FBindings[I].Level < FNesting) or (FNesting = 0) then
  begin
    I := FBound;
    if I = Length(FBindings) then
      SetLength(FBindings, I * 2);
    Inc(FBound);
    FBindings[I].Prefix := Prefix;
    FBindings[I].Level := FNesting;
  end;
  FBindings[I].Uri := Uri;
end;

{ for an attribute in the namespace Uri: its own prefix, or one that stands for it, or a new one }
function TXMLWriter.PrefixFor(const Prefix, Uri: XMLString): XMLString;
var
  I: Integer;
  Own: Boolean;               { the prefix is free: it may be declared }
begin
  Result := Prefix;
  if Uri = '' then
    Exit;
  I := -1;
  if Prefix <> '' then
    I := FindPrefix(Prefix);
  if (I >= 0) and (FBindings[I].Uri = Uri) then
    Exit;
  Own := (Prefix <> '') and (I < 0);
  for I := FBound - 1 downto 0 do
    if (FBindings[I].Uri = Uri) and (FBindings[I].Prefix <> '') and (FindPrefix(FBindings[I].Prefix) = I) then
      Exit(FBindings[I].Prefix);
  if not Own then
    repeat
      Inc(FPrefixNo);
      Result := 'NS' + IntToStr(FPrefixNo);
    until FindPrefix(Result) < 0;
  DefineBinding(Result, Uri);
end;

{ ----- TDOMWriter ----- }

constructor TDOMWriter.Create(AStream: TStream; aNode: TDOMNode);
begin
  inherited Create(AStream, nil);
end;

procedure TDOMWriter.WriteNode(Node: TDOMNode);
begin
  case Node.NodeType of
    ELEMENT_NODE: VisitElement(Node);
    ATTRIBUTE_NODE: VisitAttribute(Node);
    TEXT_NODE: WriteString(TDOMCharacterData(Node).Data);
    CDATA_SECTION_NODE: WriteCDATA(TDOMCharacterData(Node).Data);
    ENTITY_REFERENCE_NODE: VisitEntityRef(Node);
    PROCESSING_INSTRUCTION_NODE: VisitPI(Node);
    COMMENT_NODE: WriteComment(TDOMCharacterData(Node).Data);
    DOCUMENT_NODE:
      if FCanonical then
        VisitDocument_Canonical(Node)
      else
        VisitDocument(Node);
    DOCUMENT_TYPE_NODE: VisitDocumentType(Node);
    ENTITY_NODE, DOCUMENT_FRAGMENT_NODE: VisitFragment(Node);
  end;
end;

procedure TDOMWriter.VisitDocument(Node: TDOMNode);
var
  Child: TDOMNode;
  Standalone: Integer;
begin
  Standalone := -1;
  if TDOMDocument(Node).XMLStandalone then
    Standalone := 1;
  WriteXMLDecl(TDOMDocument(Node).XMLVersion, 'utf-8', Standalone);
  if (Node is TXMLDocument) and (TXMLDocument(Node).StylesheetType <> '') then
  begin
    PutStr(FLineBreak);
    PutStr('<?xml-stylesheet type="');
    PutStr(TXMLDocument(Node).StylesheetType);
    PutStr('" href="');
    PutStr(TXMLDocument(Node).StylesheetHRef);
    PutStr('"?>');
  end;
  Child := Node.FirstChild;
  while Child <> nil do
  begin
    WriteNode(Child);
    Child := Child.NextSibling;
  end;
  PutStr(FLineBreak);
end;

{ no declaration, no document type; a line for each thing before and after the root }
procedure TDOMWriter.VisitDocument_Canonical(Node: TDOMNode);
var
  Child, Root: TDOMNode;
  After: Boolean;
begin
  Root := TDOMDocument(Node).DocumentElement;
  After := False;
  Child := Node.FirstChild;
  while Child <> nil do
  begin
    if Child = Root then
    begin
      VisitElement(Root);
      After := True;
    end
    else if Child.NodeType in [COMMENT_NODE, PROCESSING_INSTRUCTION_NODE] then
    begin
      if After then
        Put(#10, 1);
      WriteNode(Child);
      if not After then
        Put(#10, 1);
    end;
    Child := Child.NextSibling;
  end;
end;

procedure TDOMWriter.VisitElement(Node: TDOMNode);
var
  Child: TDOMNode;
  SaveInText: Boolean;
  I: Integer;
begin
  WriteStartElement(TDOMElement(Node).TagName);
  if nfLevel2 in Node.Flags then
    NamespaceFixup(TDOMElement(Node))
  else if Node.HasAttributes then
    for I := 0 to Integer(Node.Attributes.Length) - 1 do
      if FCanonical or TDOMAttr(Node.Attributes[I]).Specified then
        VisitAttribute(Node.Attributes[I]);
  Child := Node.FirstChild;
  if Child = nil then
  begin
    if FCanonical then
      Put('>', 1);
    WriteEndElement(not FCanonical);
    Exit;
  end;
  SaveInText := FInText;
  Put('>', 1);
  FInText := FCanonical or (Child.NodeType in [TEXT_NODE, CDATA_SECTION_NODE]);
  while Child <> nil do
  begin
    WriteNode(Child);
    Child := Child.NextSibling;
  end;
  if not (Node.LastChild.NodeType in [TEXT_NODE, CDATA_SECTION_NODE]) then
    Indent(True);
  FInText := SaveInText;
  WriteEndElement(False);
end;

{ the attributes of an element that knows its namespace: first the declarations it needs }
procedure TDOMWriter.NamespaceFixup(Element: TDOMElement);
var
  I, J, N, First: Integer;
  A: TDOMAttr;
  Attrs: array of TDOMAttr;
  Names: array of XMLString;
  T: TNamespaceBinding;
  S: XMLString;

  function Later(I: Integer): Boolean;
  begin
    if Attrs[I].NamespaceURI <> A.NamespaceURI then
      Result := CompareStr(Attrs[I].NamespaceURI, A.NamespaceURI) > 0
    else
      Result := CompareStr(Attrs[I].LocalName, A.LocalName) > 0;
  end;

  { an attribute xmlns or xmlns:a that was made without its namespace, and the element has that declaration }
  function Declared(const Name: XMLString): Boolean;
  var
    I: Integer;
  begin
    Result := False;
    if Copy(Name, 1, 5) = 'xmlns' then
      for I := First to FBound - 1 do
        if ((FBindings[I].Prefix = '') and (Name = 'xmlns')) or (Name = 'xmlns:' + FBindings[I].Prefix) then
          Result := True;
  end;

begin
  First := FBound;
  N := 0;
  Attrs := nil;
  Names := nil;
  if Element.HasAttributes then
  begin
    SetLength(Attrs, Element.Attributes.Length);
    SetLength(Names, Element.Attributes.Length);
    for I := 0 to High(Attrs) do
    begin
      A := TDOMAttr(Element.Attributes[I]);
      if A.NSI.NSIndex = 2 then
      begin
        S := '';
        if A.NSI.PrefixLen > 0 then
          S := A.LocalName;
        { xmlns:a="" is only XML 1.1's, and says nothing where the prefix is not declared }
        J := -1;
        if (S <> '') and (A.NodeValue = '') then
          J := FindPrefix(S);
        if (S = '') or (A.NodeValue <> '') or ((J >= 0) and (Element.OwnerDocument.XMLVersion = '1.1')) then
          DefineBinding(S, A.NodeValue);
      end
      else if FCanonical or A.Specified then
      begin
        Attrs[N] := A;
        Inc(N);
      end;
    end;
  end;
  DefineBinding(Element.Prefix, Element.NamespaceURI);
  if FCanonical then
    for I := 1 to N - 1 do
    begin
      A := Attrs[I];
      J := I - 1;
      while (J >= 0) and Later(J) do
      begin
        Attrs[J + 1] := Attrs[J];
        Dec(J);
      end;
      Attrs[J + 1] := A;
    end;
  for I := 0 to N - 1 do
  begin
    S := PrefixFor(Attrs[I].Prefix, Attrs[I].NamespaceURI);
    if S = Attrs[I].Prefix then
      Names[I] := Attrs[I].NodeName
    else
      Names[I] := S + ':' + Attrs[I].LocalName;
  end;
  if FCanonical then
    for I := First + 1 to FBound - 1 do
    begin
      T := FBindings[I];
      J := I - 1;
      while (J >= First) and (CompareStr(FBindings[J].Prefix, T.Prefix) > 0) do
      begin
        FBindings[J + 1] := FBindings[J];
        Dec(J);
      end;
      FBindings[J + 1] := T;
    end;
  for I := First to FBound - 1 do
    if FBindings[I].Prefix = '' then
      WriteAttributeString('xmlns', FBindings[I].Uri)
    else
      WriteAttributeString('xmlns:' + FBindings[I].Prefix, FBindings[I].Uri);
  for I := 0 to N - 1 do
    if not Declared(Names[I]) then
      WriteAttributeString(Names[I], Attrs[I].NodeValue);
end;

procedure TDOMWriter.VisitAttribute(Node: TDOMNode);
var
  Child: TDOMNode;
begin
  Put(' ', 1);
  PutStr(TDOMAttr(Node).Name);
  Put('="', 2);
  Child := Node.FirstChild;
  while Child <> nil do
  begin
    case Child.NodeType of
      ENTITY_REFERENCE_NODE: VisitEntityRef(Child);
      TEXT_NODE: PutAttr(TDOMCharacterData(Child).Data);
    end;
    Child := Child.NextSibling;
  end;
  Put('"', 1);
end;

procedure TDOMWriter.VisitFragment(Node: TDOMNode);
var
  Child: TDOMNode;
begin
  Child := Node.FirstChild;
  while Child <> nil do
  begin
    WriteNode(Child);
    Child := Child.NextSibling;
  end;
end;

procedure TDOMWriter.VisitEntityRef(Node: TDOMNode);
begin
  WriteEntityRef(Node.NodeName);
end;

procedure TDOMWriter.VisitDocumentType(Node: TDOMNode);
var
  T: TDOMDocumentType;
begin
  T := TDOMDocumentType(Node);
  WriteDocType(T.Name, T.PublicID, T.SystemID, T.InternalSubset);
end;

procedure TDOMWriter.VisitPI(Node: TDOMNode);
begin
  WriteProcessingInstruction(TDOMProcessingInstruction(Node).Target, TDOMProcessingInstruction(Node).Data);
end;

{ ----- the functions ----- }

type
  { what a stream gets goes to a text file }
  TTextStream = class(TStream)
  private
    FFile: ^Text;
  public
    constructor Create(var AFile: Text);
    function Write(const Buffer; Count: LongInt): LongInt; override;
  end;

constructor TTextStream.Create(var AFile: Text);
begin
  inherited Create;
  FFile := @AFile;
end;

function TTextStream.Write(const Buffer; Count: LongInt): LongInt;
var
  S: string;
begin
  SetString(S, PChar(@Buffer), Count);
  System.Write(FFile^, S);
  Result := Count;
end;

procedure WriteXML(Element: TDOMNode; AStream: TStream);
var
  W: TDOMWriter;
begin
  W := TDOMWriter.Create(AStream, Element);
  try
    W.WriteNode(Element);
    W.Flush;
  finally
    W.Free;
  end;
end;

procedure WriteXML(Element: TDOMNode; const AFileName: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(AFileName, fmCreate);
  try
    WriteXML(Element, F);
  finally
    F.Free;
  end;
end;

procedure WriteXML(Element: TDOMNode; var AFile: Text);
var
  S: TTextStream;
begin
  S := TTextStream.Create(AFile);
  try
    WriteXML(Element, S);
  finally
    S.Free;
  end;
end;

procedure WriteXMLFile(doc: TXMLDocument; const AFileName: string);
begin
  WriteXML(doc, AFileName);
end;

procedure WriteXMLFile(doc: TXMLDocument; var AFile: Text);
begin
  WriteXML(doc, AFile);
end;

procedure WriteXMLFile(doc: TXMLDocument; AStream: TStream);
begin
  WriteXML(doc, AStream);
end;

end.
