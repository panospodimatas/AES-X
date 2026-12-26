unit dom;

{ gxPascal's RTL: Free Pascal's DOM unit -- an XML document as a tree of nodes (W3C's Document Object Model, level 2).

  DOMString is string here, and string is UTF-8: Length, SubstringData, InsertData ... count bytes (Free Pascal's
  DOMString is UnicodeString: 16-bit units).

  A node belongs to its document and is freed with it, wherever it is: also one that was never put into the tree, or
  was taken out of it. A node may be freed earlier (it leaves the tree then). The lists that ChildNodes and
  GetElementsByTagName give belong to the document too; they may be freed. They follow the tree when it changes.
  Written from the W3C's recommendation, and Free Pascal's declarations and the behaviour of its unit. Not here: the
  parts that are only its reader's and its memory management's (TNodePool, Alloc, LoadElement). }

{$MODE OBJFPC}
{$H+}

interface

uses
  SysUtils, Classes, xmlutils, dtdmodel;

const
  { EDOMError.Code }
  INDEX_SIZE_ERR = 1;
  DOMSTRING_SIZE_ERR = 2;
  HIERARCHY_REQUEST_ERR = 3;
  WRONG_DOCUMENT_ERR = 4;
  INVALID_CHARACTER_ERR = 5;
  NO_DATA_ALLOWED_ERR = 6;
  NO_MODIFICATION_ALLOWED_ERR = 7;
  NOT_FOUND_ERR = 8;
  NOT_SUPPORTED_ERR = 9;
  INUSE_ATTRIBUTE_ERR = 10;
  INVALID_STATE_ERR = 11;
  SYNTAX_ERR = 12;
  INVALID_MODIFICATION_ERR = 13;
  NAMESPACE_ERR = 14;
  INVALID_ACCESS_ERR = 15;

  { TDOMNode.NodeType }
  ELEMENT_NODE = 1;
  ATTRIBUTE_NODE = 2;
  TEXT_NODE = 3;
  CDATA_SECTION_NODE = 4;
  ENTITY_REFERENCE_NODE = 5;
  ENTITY_NODE = 6;
  PROCESSING_INSTRUCTION_NODE = 7;
  COMMENT_NODE = 8;
  DOCUMENT_NODE = 9;
  DOCUMENT_TYPE_NODE = 10;
  DOCUMENT_FRAGMENT_NODE = 11;
  NOTATION_NODE = 12;

type
  TDOMDocument = class;
  TDOMNodeList = class;
  TDOMNamedNodeMap = class;
  TDOMAttr = class;
  TDOMElement = class;
  TDOMText = class;
  TDOMComment = class;
  TDOMCDATASection = class;
  TDOMDocumentType = class;
  TDOMEntityReference = class;
  TDOMProcessingInstruction = class;

  DOMString = XMLString;
  DOMPChar = PXMLChar;
  PDOMString = ^DOMString;

  EDOMError = class(Exception)
  public
    Code: Integer;
    constructor Create(ACode: Integer; const ASituation: string);
  end;

  EDOMIndexSize = class(EDOMError)
  public
    constructor Create(const ASituation: string);
  end;

  EDOMHierarchyRequest = class(EDOMError)
  public
    constructor Create(const ASituation: string);
  end;

  EDOMWrongDocument = class(EDOMError)
  public
    constructor Create(const ASituation: string);
  end;

  EDOMNotFound = class(EDOMError)
  public
    constructor Create(const ASituation: string);
  end;

  EDOMNotSupported = class(EDOMError)
  public
    constructor Create(const ASituation: string);
  end;

  EDOMInUseAttribute = class(EDOMError)
  public
    constructor Create(const ASituation: string);
  end;

  EDOMInvalidState = class(EDOMError)
  public
    constructor Create(const ASituation: string);
  end;

  EDOMSyntax = class(EDOMError)
  public
    constructor Create(const ASituation: string);
  end;

  EDOMInvalidModification = class(EDOMError)
  public
    constructor Create(const ASituation: string);
  end;

  EDOMNamespace = class(EDOMError)
  public
    constructor Create(const ASituation: string);
  end;

  EDOMInvalidAccess = class(EDOMError)
  public
    constructor Create(const ASituation: string);
  end;

  TNodeFlagEnum = (
    nfReadonly,
    nfRecycled,             { (not used) }
    nfLevel2,               { it was made with a namespace (it may be an empty one): it has a LocalName }
    nfIgnorableWS,          { blanks between the elements of an element that has no text }
    nfSpecified,            { an attribute that was written, not one the DTD added }
    nfDestroying,
    nfFirstChild            { (not used) }
  );
  TNodeFlags = set of TNodeFlagEnum;

  TDOMNode = class
  private
    FPrevInDoc, FNextInDoc: TDOMNode;       { all the nodes of the document }
    procedure Join(ADoc: TDOMDocument);
  protected
    FFlags: TNodeFlags;
    FParentNode: TDOMNode;                  { an attribute's: its element }
    FPreviousSibling, FNextSibling: TDOMNode;
    FOwnerDocument: TDOMDocument;
    function GetNodeName: DOMString; virtual; abstract;
    function GetNodeValue: DOMString; virtual;
    function GetParentNode: TDOMNode; virtual;
    procedure SetNodeValue(const AValue: DOMString); virtual;
    function GetFirstChild: TDOMNode; virtual;
    function GetLastChild: TDOMNode; virtual;
    function GetPreviousSibling: TDOMNode; virtual;
    function GetAttributes: TDOMNamedNodeMap; virtual;
    function GetRevision: Integer;
    function GetNodeType: Integer; virtual; abstract;
    function GetTextContent: DOMString; virtual;
    procedure SetTextContent(const AValue: DOMString); virtual;
    function GetLocalName: DOMString; virtual;
    function GetNamespaceURI: DOMString; virtual;
    function GetPrefix: DOMString; virtual;
    procedure SetPrefix(const Value: DOMString); virtual;
    function GetOwnerDocument: TDOMDocument; virtual;
    function GetBaseURI: DOMString;
    procedure Changing;
  public
    constructor Create(AOwner: TDOMDocument);
    destructor Destroy; override;
    function GetChildNodes: TDOMNodeList;
    property NodeName: DOMString read GetNodeName;
    property NodeValue: DOMString read GetNodeValue write SetNodeValue;
    property NodeType: Integer read GetNodeType;
    property ParentNode: TDOMNode read GetParentNode;
    property FirstChild: TDOMNode read GetFirstChild;
    property LastChild: TDOMNode read GetLastChild;
    property ChildNodes: TDOMNodeList read GetChildNodes;
    property PreviousSibling: TDOMNode read GetPreviousSibling;
    property NextSibling: TDOMNode read FNextSibling;
    property Attributes: TDOMNamedNodeMap read GetAttributes;
    property OwnerDocument: TDOMDocument read GetOwnerDocument;

    function InsertBefore(NewChild, RefChild: TDOMNode): TDOMNode; virtual;
    function ReplaceChild(NewChild, OldChild: TDOMNode): TDOMNode; virtual;
    function DetachChild(OldChild: TDOMNode): TDOMNode; virtual;
    { it is not freed (the document will, or you) }
    function RemoveChild(OldChild: TDOMNode): TDOMNode;
    function AppendChild(NewChild: TDOMNode): TDOMNode;
    function HasChildNodes: Boolean; virtual;
    function CloneNode(Deep: Boolean): TDOMNode; overload; virtual;

    function IsSupported(const Feature, Version: DOMString): Boolean;
    function HasAttributes: Boolean; virtual;
    procedure Normalize; virtual;

    property NamespaceURI: DOMString read GetNamespaceURI;
    property LocalName: DOMString read GetLocalName;
    property Prefix: DOMString read GetPrefix write SetPrefix;
    property TextContent: DOMString read GetTextContent write SetTextContent;
    function LookupPrefix(const NsURI: DOMString): DOMString;
    function LookupNamespaceURI(const APrefix: DOMString): DOMString;
    function IsDefaultNamespace(const NsURI: DOMString): Boolean;
    property BaseURI: DOMString read GetBaseURI;
    { not W3C's: }
    function CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode; overload; virtual;
    { the first child with this name, nil: none }
    function FindNode(const ANodeName: DOMString): TDOMNode; virtual;
    function CompareName(const Name: DOMString): Integer; virtual;
    procedure SetReadOnly(Value: Boolean);
    property Flags: TNodeFlags read FFlags;
  end;

  TDOMNodeClass = class of TDOMNode;
  TDOMElementClass = class of TDOMElement;

  TDOMNode_WithChildren = class(TDOMNode)
  protected
    FFirstChild, FLastChild: TDOMNode;
    FChildNodes: TDOMNodeList;
    function GetFirstChild: TDOMNode; override;
    function GetLastChild: TDOMNode; override;
    procedure CloneChildren(ACopy: TDOMNode; ACloneOwner: TDOMDocument);
    procedure FreeChildren;
    function GetTextContent: DOMString; override;
    procedure SetTextContent(const AValue: DOMString); override;
  public
    destructor Destroy; override;
    function InsertBefore(NewChild, RefChild: TDOMNode): TDOMNode; override;
    function ReplaceChild(NewChild, OldChild: TDOMNode): TDOMNode; override;
    function DetachChild(OldChild: TDOMNode): TDOMNode; override;
    function HasChildNodes: Boolean; override;
    function FindNode(const ANodeName: DOMString): TDOMNode; override;
    { without the checks of AppendChild (the reader's) }
    procedure InternalAppend(NewChild: TDOMNode);
  end;

  TDOMNode_TopLevel = class(TDOMNode_WithChildren)
  protected
    FInputEncoding: DOMString;
    FXMLEncoding: DOMString;
    FURI: DOMString;
    FXMLVersion: TXMLVersion;
    function GetXMLVersion: DOMString;
  public
    property InputEncoding: DOMString read FInputEncoding;
    property XMLEncoding: DOMString read FXMLEncoding;
    procedure SetHeaderData(AXmlVersion: TXMLVersion; const AXmlEncoding: DOMString);
  end;

  TFilterResult = (frFalse, frNorecurseFalse, frTrue, frNorecurseTrue);

  { the children of a node; a descendant with its own NodeFilter: other nodes below it }
  TDOMNodeList = class(TObject)
  protected
    FNode: TDOMNode;
    FRevision: Integer;
    FList: TFPList;
    FEntry: PHashItem;                      { in the document's lists }
    procedure Update;
    function GetCount: LongWord;
    function GetItem(Index: LongWord): TDOMNode;
    function NodeFilter(ANode: TDOMNode): TFilterResult; virtual;
    procedure BuildList; virtual;
  public
    constructor Create(ANode: TDOMNode);
    destructor Destroy; override;
    property Item[Index: LongWord]: TDOMNode read GetItem; default;
    property Count: LongWord read GetCount;
    property Length: LongWord read GetCount;
  end;

  { the elements below a node with a name ('*': any) }
  TDOMElementList = class(TDOMNodeList)
  protected
    Filter: DOMString;
    FNSURI: DOMString;
    FNSIndexFilter: Integer;
    FMatchNS: Boolean;
    FMatchAnyNS: Boolean;
    UseFilter: Boolean;
    function NodeFilter(ANode: TDOMNode): TFilterResult; override;
    procedure BuildList; override;
  public
    constructor Create(ANode: TDOMNode; const AFilter: DOMString); overload;
    constructor Create(ANode: TDOMNode; const NsURI, LocalName: DOMString); overload;
  end;

  { sorted: the shorter names first }
  TDOMNamedNodeMap = class(TObject)
  protected
    FOwner: TDOMNode;
    FList: TFPList;
    function GetItem(Index: LongWord): TDOMNode;
    function GetLength: LongWord;
    function Find(const Name: DOMString; out Index: LongWord): Boolean;
    function Delete(Index: LongWord): TDOMNode; virtual;
    function InternalRemove(const Name: DOMString): TDOMNode;
    function ValidateInsert(Arg: TDOMNode): Integer; virtual;
  public
    constructor Create(AOwner: TDOMNode);
    destructor Destroy; override;
    function GetNamedItem(const Name: DOMString): TDOMNode;
    function SetNamedItem(Arg: TDOMNode): TDOMNode; virtual;
    function RemoveNamedItem(const Name: DOMString): TDOMNode;
    function GetNamedItemNS(const NamespaceURI, LocalName: DOMString): TDOMNode; virtual;
    function SetNamedItemNS(Arg: TDOMNode): TDOMNode; virtual;
    function RemoveNamedItemNS(const NamespaceURI, LocalName: DOMString): TDOMNode; virtual;
    property Item[Index: LongWord]: TDOMNode read GetItem; default;
    property Length: LongWord read GetLength;
  end;

  TDOMCharacterData = class(TDOMNode)
  private
    FNodeValue: DOMString;
  protected
    function GetLength: LongWord;
    function GetNodeValue: DOMString; override;
    procedure SetNodeValue(const AValue: DOMString); override;
  public
    property Data: DOMString read FNodeValue write SetNodeValue;
    property Length: LongWord read GetLength;
    { Offset: from 0 }
    function SubstringData(Offset, Count: LongWord): DOMString;
    procedure AppendData(const Arg: DOMString);
    procedure InsertData(Offset: LongWord; const Arg: DOMString);
    procedure DeleteData(Offset, Count: LongWord);
    procedure ReplaceData(Offset, Count: LongWord; const Arg: DOMString);
  end;

  TDOMImplementation = class
  public
    function HasFeature(const Feature, Version: DOMString): Boolean;
    function CreateDocumentType(const QualifiedName, PublicID, SystemID: DOMString): TDOMDocumentType;
    function CreateDocument(const NamespaceURI, QualifiedName: DOMString; DocType: TDOMDocumentType): TDOMDocument;
  end;

  TDOMDocumentFragment = class(TDOMNode_WithChildren)
  protected
    function GetNodeType: Integer; override;
    function GetNodeName: DOMString; override;
  public
    function CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode; overload; override;
  end;

  TNamespaces = array of DOMString;

  TDOMDocument = class(TDOMNode_TopLevel)
  private
    FNodes: TDOMNode;                       { all of them, the newest first }
    procedure FreeNodes;
  protected
    FIDList: THashTable;
    FRevision: Integer;                     { changes when the tree does }
    FImplementation: TDOMImplementation;
    FNamespaces: TNamespaces;
    FNames: THashTable;
    FEmptyNode: TDOMElement;
    FNodeLists: THashTable;
    FXmlStandalone: Boolean;
    function GetDocumentElement: TDOMElement;
    function GetDocType: TDOMDocumentType;
    function GetNodeType: Integer; override;
    function GetNodeName: DOMString; override;
    function GetTextContent: DOMString; override;
    function GetOwnerDocument: TDOMDocument; override;
    procedure SetTextContent(const Value: DOMString); override;
    procedure RemoveID(Elem: TDOMElement);
    function GetChildNodeList(ANode: TDOMNode): TDOMNodeList;
    function GetElementList(ANode: TDOMNode; const NsURI, ALocalName: DOMString; UseNS: Boolean): TDOMNodeList;
    procedure NodeListDestroyed(AList: TDOMNodeList);
    procedure SetXMLVersion(const AValue: DOMString); virtual;
    procedure SetXMLStandalone(AValue: Boolean); virtual;
    function ValidateQName(const NsUri, QName: DOMString): Integer;
  public
    constructor Create; virtual;
    destructor Destroy; override;
    function IndexOfNS(const NsURI: DOMString; AddIfAbsent: Boolean = False): Integer;
    function InsertBefore(NewChild, RefChild: TDOMNode): TDOMNode; override;
    function ReplaceChild(NewChild, OldChild: TDOMNode): TDOMNode; override;
    property DocType: TDOMDocumentType read GetDocType;
    property Impl: TDOMImplementation read FImplementation;
    property DocumentElement: TDOMElement read GetDocumentElement;

    function CreateElement(const TagName: DOMString): TDOMElement; virtual;
    function CreateElementBuf(Buf: DOMPChar; Length: Integer): TDOMElement;
    function CreateDocumentFragment: TDOMDocumentFragment;
    function CreateTextNode(const Data: DOMString): TDOMText;
    function CreateTextNodeBuf(Buf: DOMPChar; Length: Integer; IgnWS: Boolean): TDOMText;
    function CreateComment(const Data: DOMString): TDOMComment;
    function CreateCommentBuf(Buf: DOMPChar; Length: Integer): TDOMComment;
    function CreateCDATASection(const Data: DOMString): TDOMCDATASection; virtual;
    function CreateProcessingInstruction(const Target, Data: DOMString): TDOMProcessingInstruction; virtual;
    function CreateAttribute(const Name: DOMString): TDOMAttr;
    function CreateAttributeBuf(Buf: DOMPChar; Length: Integer): TDOMAttr;
    function CreateEntityReference(const Name: DOMString): TDOMEntityReference; virtual;
    function GetElementsByTagName(const TagName: DOMString): TDOMNodeList;

    { of another document: a copy }
    function ImportNode(ImportedNode: TDOMNode; Deep: Boolean): TDOMNode;
    function CreateElementNS(const NsURI, QualifiedName: DOMString): TDOMElement; overload;
    function CreateElementNS(const NsURI, QualifiedName: DOMString; AClass: TDOMElementClass): TDOMElement; overload;
    function CreateAttributeNS(const NsURI, QualifiedName: DOMString): TDOMAttr;
    function GetElementsByTagNameNS(const NsURI, ALocalName: DOMString): TDOMNodeList;
    function GetElementById(const ElementID: DOMString): TDOMElement;
    property DocumentURI: DOMString read FURI write FURI;
    property XMLVersion: DOMString read GetXMLVersion write SetXMLVersion;
    property XMLStandalone: Boolean read FXmlStandalone write SetXMLStandalone;

    function CloneNode(Deep: Boolean): TDOMNode; overload; override;
    property Names: THashTable read FNames;
    property IDs: THashTable read FIDList write FIDList;
  end;

  TXMLDocument = class(TDOMDocument)
  protected
    procedure SetXMLVersion(const AValue: DOMString); override;
    procedure SetXMLStandalone(AValue: Boolean); override;
  public
    StylesheetType, StylesheetHRef: DOMString;
    constructor Create; override;
    function CreateCDATASection(const Data: DOMString): TDOMCDATASection; override;
    function CreateProcessingInstruction(const Target, Data: DOMString): TDOMProcessingInstruction; override;
    function CreateEntityReference(const Name: DOMString): TDOMEntityReference; override;
  end;

  { a name: its namespace (a number: TDOMDocument.IndexOfNS) and how long the prefix is, with the ':' }
  TNamespaceInfo = record
    NSIndex: LongWord;
    PrefixLen: LongWord;
    QName: PHashItem;
  end;

  TAttrDataType = xmlutils.TAttrDataType;

  { elements and attributes }
  TDOMNode_NS = class(TDOMNode_WithChildren)
  protected
    FNSI: TNamespaceInfo;
    function GetNodeName: DOMString; override;
    function GetLocalName: DOMString; override;
    function GetNamespaceURI: DOMString; override;
    function GetPrefix: DOMString; override;
    procedure SetPrefix(const Value: DOMString); override;
  public
    { the reader's. ColonPos: from 1; 0: no prefix }
    procedure SetNSI(const NsUri: DOMString; ColonPos: Integer);
    procedure SetNSIndex(Index, ColonPos: Integer);
    function CompareName(const AName: DOMString): Integer; override;
    property NSI: TNamespaceInfo read FNSI;
  end;

  TDOMAttr = class(TDOMNode_NS)
  protected
    FDataType: TAttrDataType;
    function GetNodeValue: DOMString; override;
    function GetNodeType: Integer; override;
    function GetParentNode: TDOMNode; override;
    function GetSpecified: Boolean;
    function GetIsID: Boolean;
    function GetOwnerElement: TDOMElement;
    procedure SetNodeValue(const AValue: DOMString); override;
  public
    destructor Destroy; override;
    function CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode; overload; override;
    property Name: DOMString read GetNodeName;
    property Specified: Boolean read GetSpecified;
    property Value: DOMString read GetNodeValue write SetNodeValue;
    property OwnerElement: TDOMElement read GetOwnerElement;
    property IsID: Boolean read GetIsID;
    property DataType: TAttrDataType read FDataType write FDataType;
  end;

  TDOMElement = class(TDOMNode_NS)
  protected
    FAttributes: TDOMNamedNodeMap;
    function GetNodeType: Integer; override;
    function GetAttributes: TDOMNamedNodeMap; override;
    procedure AttachDefaultAttrs;
    procedure RestoreDefaultAttr(AttrDef: TAttributeDef);
  public
    destructor Destroy; override;
    function CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode; overload; override;
    procedure Normalize; override;
    property TagName: DOMString read GetNodeName;
    { '': also when there is none (HasAttribute) }
    function GetAttribute(const Name: DOMString): DOMString;
    procedure SetAttribute(const Name, Value: DOMString);
    procedure RemoveAttribute(const Name: DOMString);
    function GetAttributeNode(const Name: DOMString): TDOMAttr;
    { the one it takes the place of, nil: none }
    function SetAttributeNode(NewAttr: TDOMAttr): TDOMAttr;
    function RemoveAttributeNode(OldAttr: TDOMAttr): TDOMAttr;
    function GetElementsByTagName(const Name: DOMString): TDOMNodeList;

    function GetAttributeNS(const NsURI, ALocalName: DOMString): DOMString;
    procedure SetAttributeNS(const NsURI, QualifiedName, Value: DOMString);
    procedure RemoveAttributeNS(const NsURI, ALocalName: DOMString);
    function GetAttributeNodeNS(const NsURI, ALocalName: DOMString): TDOMAttr;
    function SetAttributeNodeNS(NewAttr: TDOMAttr): TDOMAttr;
    function GetElementsByTagNameNS(const NsURI, ALocalName: DOMString): TDOMNodeList;
    function HasAttribute(const Name: DOMString): Boolean;
    function HasAttributeNS(const NsURI, ALocalName: DOMString): Boolean;
    function HasAttributes: Boolean; override;
    { the reader's: Attr's name is not there yet }
    procedure InternalAddAttr(Attr: TDOMAttr; IsSpecified: Boolean);
    property AttribStrings[const Name: DOMString]: DOMString read GetAttribute write SetAttribute; default;
  end;

  TDOMText = class(TDOMCharacterData)
  protected
    function GetNodeType: Integer; override;
    function GetNodeName: DOMString; override;
    procedure SetNodeValue(const AValue: DOMString); override;
  public
    function CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode; overload; override;
    { the text from Offset on goes into a new node after this one }
    function SplitText(Offset: LongWord): TDOMText;
    function IsElementContentWhitespace: Boolean;
  end;

  TDOMComment = class(TDOMCharacterData)
  protected
    function GetNodeType: Integer; override;
    function GetNodeName: DOMString; override;
  public
    function CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode; overload; override;
  end;

  TDOMCDATASection = class(TDOMText)
  protected
    function GetNodeType: Integer; override;
    function GetNodeName: DOMString; override;
  public
    function CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode; overload; override;
  end;

  TDOMDocumentType = class(TDOMNode)
  protected
    FModel: TDTDModel;
    FEntities, FNotations: TDOMNamedNodeMap;
    function GetNodeType: Integer; override;
    function GetNodeName: DOMString; override;
    function GetPublicID: DOMString;
    function GetSystemID: DOMString;
    function GetInternalSubset: DOMString;
  public
    constructor Create(AOwner: TDOMDocument; AModel: TDTDModel);
    destructor Destroy; override;
    property Name: DOMString read GetNodeName;
    property Entities: TDOMNamedNodeMap read FEntities;
    property Notations: TDOMNamedNodeMap read FNotations;
    property PublicID: DOMString read GetPublicID;
    property SystemID: DOMString read GetSystemID;
    property InternalSubset: DOMString read GetInternalSubset;
    property Model: TDTDModel read FModel;
  end;

  TDOMNotation = class(TDOMNode)
  protected
    FDecl: TNotationDecl;
    FBaseURI: DOMString;
    function GetNodeType: Integer; override;
    function GetNodeName: DOMString; override;
    function GetPublicID: DOMString;
    function GetSystemID: DOMString;
  public
    function CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode; overload; override;
    property PublicID: DOMString read GetPublicID;
    property SystemID: DOMString read GetSystemID;
  end;

  TDOMEntity = class(TDOMNode_TopLevel)
  protected
    FDecl: TEntityDecl;
    FBaseURI: DOMString;
    function GetNodeType: Integer; override;
    function GetNodeName: DOMString; override;
    function GetPublicID: DOMString;
    function GetSystemID: DOMString;
    function GetNotationName: DOMString;
  public
    function CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode; overload; override;
    property PublicID: DOMString read GetPublicID;
    property SystemID: DOMString read GetSystemID;
    property NotationName: DOMString read GetNotationName;
    property XMLVersion: DOMString read GetXMLVersion;
  end;

  TDOMEntityReference = class(TDOMNode_WithChildren)
  protected
    FName: DOMString;
    function GetNodeType: Integer; override;
    function GetNodeName: DOMString; override;
  public
    function CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode; overload; override;
  end;

  TDOMProcessingInstruction = class(TDOMNode)
  private
    FTarget: DOMString;
    FNodeValue: DOMString;
  protected
    function GetNodeType: Integer; override;
    function GetNodeName: DOMString; override;
    function GetNodeValue: DOMString; override;
    procedure SetNodeValue(const AValue: DOMString); override;
  public
    function CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode; overload; override;
    property Target: DOMString read FTarget;
    property Data: DOMString read FNodeValue write SetNodeValue;
  end;

implementation

uses
  uriparser;

const
  { the numbers of these namespaces in every document (0: none) }
  nsNone = 0;
  nsXml = 1;
  nsXmlns = 2;

type
  { an element's attributes }
  TAttributeMap = class(TDOMNamedNodeMap)
  private
    function FindNS(NsIndex: Integer; const ALocalName: DOMString; out Index: LongWord): Boolean;
    function InternalRemoveNS(const NsURI, ALocalName: DOMString): TDOMNode;
    procedure RestoreDefault(AName: PHashItem);
  protected
    function Delete(Index: LongWord): TDOMNode; override;
    function ValidateInsert(Arg: TDOMNode): Integer; override;
  public
    function SetNamedItem(Arg: TDOMNode): TDOMNode; override;
    function GetNamedItemNS(const NamespaceURI, LocalName: DOMString): TDOMNode; override;
    function SetNamedItemNS(Arg: TDOMNode): TDOMNode; override;
    function RemoveNamedItemNS(const NamespaceURI, LocalName: DOMString): TDOMNode; override;
  end;

{ ----- the exceptions ----- }

constructor EDOMError.Create(ACode: Integer; const ASituation: string);
begin
  inherited Create(ClassName + ' in ' + ASituation);
  Code := ACode;
end;

constructor EDOMIndexSize.Create(const ASituation: string);
begin
  inherited Create(INDEX_SIZE_ERR, ASituation);
end;

constructor EDOMHierarchyRequest.Create(const ASituation: string);
begin
  inherited Create(HIERARCHY_REQUEST_ERR, ASituation);
end;

constructor EDOMWrongDocument.Create(const ASituation: string);
begin
  inherited Create(WRONG_DOCUMENT_ERR, ASituation);
end;

constructor EDOMNotFound.Create(const ASituation: string);
begin
  inherited Create(NOT_FOUND_ERR, ASituation);
end;

constructor EDOMNotSupported.Create(const ASituation: string);
begin
  inherited Create(NOT_SUPPORTED_ERR, ASituation);
end;

constructor EDOMInUseAttribute.Create(const ASituation: string);
begin
  inherited Create(INUSE_ATTRIBUTE_ERR, ASituation);
end;

constructor EDOMInvalidState.Create(const ASituation: string);
begin
  inherited Create(INVALID_STATE_ERR, ASituation);
end;

constructor EDOMSyntax.Create(const ASituation: string);
begin
  inherited Create(SYNTAX_ERR, ASituation);
end;

constructor EDOMInvalidModification.Create(const ASituation: string);
begin
  inherited Create(INVALID_MODIFICATION_ERR, ASituation);
end;

constructor EDOMNamespace.Create(const ASituation: string);
begin
  inherited Create(NAMESPACE_ERR, ASituation);
end;

constructor EDOMInvalidAccess.Create(const ASituation: string);
begin
  inherited Create(INVALID_ACCESS_ERR, ASituation);
end;

{ ----- TDOMNode ----- }

constructor TDOMNode.Create(AOwner: TDOMDocument);
begin
  inherited Create;
  if AOwner <> nil then
    Join(AOwner);
end;

{ into the document's list of its nodes }
procedure TDOMNode.Join(ADoc: TDOMDocument);
begin
  FOwnerDocument := ADoc;
  FNextInDoc := ADoc.FNodes;
  if ADoc.FNodes <> nil then
    ADoc.FNodes.FPrevInDoc := Self;
  ADoc.FNodes := Self;
end;

destructor TDOMNode.Destroy;
begin
  if (FOwnerDocument <> nil) and (FOwnerDocument <> Self) and not (nfDestroying in FOwnerDocument.FFlags) then
  begin
    if FParentNode <> nil then
      FParentNode.DetachChild(Self);
    if FPrevInDoc <> nil then
      FPrevInDoc.FNextInDoc := FNextInDoc
    else
      FOwnerDocument.FNodes := FNextInDoc;
    if FNextInDoc <> nil then
      FNextInDoc.FPrevInDoc := FPrevInDoc;
  end;
  inherited Destroy;
end;

function TDOMNode.GetNodeValue: DOMString;
begin
  Result := '';
end;

procedure TDOMNode.SetNodeValue(const AValue: DOMString);
begin
  { most nodes have none }
end;

function TDOMNode.GetParentNode: TDOMNode;
begin
  Result := FParentNode;
end;

function TDOMNode.GetFirstChild: TDOMNode;
begin
  Result := nil;
end;

function TDOMNode.GetLastChild: TDOMNode;
begin
  Result := nil;
end;

function TDOMNode.GetPreviousSibling: TDOMNode;
begin
  Result := FPreviousSibling;
end;

function TDOMNode.GetAttributes: TDOMNamedNodeMap;
begin
  Result := nil;
end;

function TDOMNode.GetRevision: Integer;
begin
  Result := FOwnerDocument.FRevision;
end;

function TDOMNode.GetTextContent: DOMString;
begin
  Result := NodeValue;
end;

procedure TDOMNode.SetTextContent(const AValue: DOMString);
begin
  SetNodeValue(AValue);
end;

function TDOMNode.GetLocalName: DOMString;
begin
  Result := '';
end;

function TDOMNode.GetNamespaceURI: DOMString;
begin
  Result := '';
end;

function TDOMNode.GetPrefix: DOMString;
begin
  Result := '';
end;

procedure TDOMNode.SetPrefix(const Value: DOMString);
begin
  { elements and attributes have one }
end;

function TDOMNode.GetOwnerDocument: TDOMDocument;
begin
  Result := FOwnerDocument;
end;

procedure TDOMNode.Changing;
begin
  if (nfReadonly in FFlags) and not ((FOwnerDocument <> nil) and (nfDestroying in FOwnerDocument.FFlags)) then
    raise EDOMError.Create(NO_MODIFICATION_ALLOWED_ERR, 'Node.CheckReadOnly');
end;

function TDOMNode.GetChildNodes: TDOMNodeList;
begin
  Result := FOwnerDocument.GetChildNodeList(Self);
end;

function TDOMNode.InsertBefore(NewChild, RefChild: TDOMNode): TDOMNode;
begin
  Changing;
  Result := nil;
  raise EDOMHierarchyRequest.Create('Node.InsertBefore');
end;

function TDOMNode.ReplaceChild(NewChild, OldChild: TDOMNode): TDOMNode;
begin
  Changing;
  Result := nil;
  raise EDOMHierarchyRequest.Create('Node.ReplaceChild');
end;

function TDOMNode.DetachChild(OldChild: TDOMNode): TDOMNode;
begin
  Result := nil;
  raise EDOMNotFound.Create('Node.RemoveChild');
end;

function TDOMNode.RemoveChild(OldChild: TDOMNode): TDOMNode;
begin
  Result := DetachChild(OldChild);
end;

function TDOMNode.AppendChild(NewChild: TDOMNode): TDOMNode;
begin
  Result := InsertBefore(NewChild, nil);
end;

function TDOMNode.HasChildNodes: Boolean;
begin
  Result := False;
end;

function TDOMNode.CloneNode(Deep: Boolean): TDOMNode;
begin
  Result := CloneNode(Deep, FOwnerDocument);
end;

function TDOMNode.CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode;
begin
  Result := nil;
  raise EDOMNotSupported.Create(Format('Cloning/importing of %s is not supported', [ClassName]));
end;

function TDOMNode.IsSupported(const Feature, Version: DOMString): Boolean;
begin
  Result := FOwnerDocument.Impl.HasFeature(Feature, Version);
end;

function TDOMNode.HasAttributes: Boolean;
begin
  Result := False;
end;

{ no empty text nodes, and no two of them beside each other }
procedure TDOMNode.Normalize;
var
  Child, Next: TDOMNode;
  Text: TDOMText;
begin
  Text := nil;
  Child := FirstChild;
  while Child <> nil do
  begin
    Next := Child.FNextSibling;
    if Child.NodeType <> TEXT_NODE then
    begin
      Child.Normalize;
      Text := nil;
    end
    else if TDOMText(Child).Data = '' then
      Child.Free
    else if Text = nil then
      Text := TDOMText(Child)
    else
    begin
      Text.AppendData(TDOMText(Child).Data);
      Exclude(Text.FFlags, nfIgnorableWS);
      Child.Free;
    end;
    Child := Next;
  end;
end;

{ the nearest element above N (nil: there is none) }
function ElementAbove(N: TDOMNode): TDOMElement;
var
  P: TDOMNode;
begin
  case N.NodeType of
    DOCUMENT_NODE:
      P := TDOMDocument(N).DocumentElement;
    ATTRIBUTE_NODE:
      P := TDOMAttr(N).OwnerElement;
  else
    P := N.ParentNode;
    while (P <> nil) and (P.NodeType <> ELEMENT_NODE) do
      P := P.ParentNode;
  end;
  Result := TDOMElement(P);
end;

function TDOMNode.LookupNamespaceURI(const APrefix: DOMString): DOMString;
var
  E: TDOMElement;
  A: TDOMAttr;
  I: Integer;
begin
  Result := '';
  if NodeType = ELEMENT_NODE then
    E := TDOMElement(Self)
  else
    E := ElementAbove(Self);
  while E <> nil do
  begin
    if (nfLevel2 in E.FFlags) and (E.Prefix = APrefix) then
      Exit(E.NamespaceURI);
    if E.HasAttributes then
      for I := 0 to Integer(E.FAttributes.Length) - 1 do
      begin
        A := TDOMAttr(E.FAttributes[I]);
        if ((APrefix = '') and (A.LocalName = 'xmlns')) or ((A.Prefix = 'xmlns') and (A.LocalName = APrefix)) then
          Exit(A.NodeValue);
      end;
    E := ElementAbove(E);
  end;
end;

function TDOMNode.LookupPrefix(const NsURI: DOMString): DOMString;
var
  First, E: TDOMElement;
  A: TDOMAttr;
  I: Integer;
begin
  Result := '';
  if NsURI = '' then
    Exit;
  if NodeType = ELEMENT_NODE then
    First := TDOMElement(Self)
  else
    First := ElementAbove(Self);
  E := First;
  while E <> nil do
  begin
    { one found further up counts when nothing nearer gives the prefix another meaning }
    if (nfLevel2 in E.FFlags) and (E.FNSI.PrefixLen > 0) and (E.NamespaceURI = NsURI) then
    begin
      Result := E.Prefix;
      if First.LookupNamespaceURI(Result) = NsURI then
        Exit;
    end;
    if E.HasAttributes then
      for I := 0 to Integer(E.FAttributes.Length) - 1 do
      begin
        A := TDOMAttr(E.FAttributes[I]);
        if (A.Prefix = 'xmlns') and (A.Value = NsURI) then
        begin
          Result := A.LocalName;
          if First.LookupNamespaceURI(Result) = NsURI then
            Exit;
        end;
      end;
    E := ElementAbove(E);
  end;
  Result := '';
end;

function TDOMNode.IsDefaultNamespace(const NsURI: DOMString): Boolean;
var
  E: TDOMElement;
  A: TDOMAttr;
  I: Integer;
begin
  Result := False;
  if NodeType = ELEMENT_NODE then
    E := TDOMElement(Self)
  else
    E := ElementAbove(Self);
  while E <> nil do
  begin
    if E.FNSI.PrefixLen = 0 then
      Exit(E.NamespaceURI = NsURI);
    if E.HasAttributes then
      for I := 0 to Integer(E.FAttributes.Length) - 1 do
      begin
        A := TDOMAttr(E.FAttributes[I]);
        if A.LocalName = 'xmlns' then
          Exit(A.Value = NsURI);
      end;
    E := ElementAbove(E);
  end;
end;

{ what an address in N's parent stands on }
function ParentURI(N: TDOMNode): DOMString;
var
  P, Ent: TDOMNode;
begin
  P := N.ParentNode;
  if P = nil then
    Exit(N.OwnerDocument.DocumentURI);
  Ent := nil;
  if P.NodeType = ENTITY_NODE then
    Ent := P
  else if (P.NodeType = ENTITY_REFERENCE_NODE) and (N.OwnerDocument.DocType <> nil) then
    Ent := N.OwnerDocument.DocType.Entities.GetNamedItem(P.NodeName);
  if Ent = nil then
    Result := P.BaseURI
  else
    ResolveRelativeURI(TDOMEntity(Ent).FDecl.FURI, TDOMEntity(Ent).SystemID, Result);
end;

function TDOMNode.GetBaseURI: DOMString;
var
  Base: DOMString;
  Ent: TDOMNode;
begin
  Result := '';
  case NodeType of
    ELEMENT_NODE:
      begin
        Result := ParentURI(Self);
        Base := TDOMElement(Self).GetAttribute('xml:base');
        if Base <> '' then
          ResolveRelativeURI(Result, Base, Result);
      end;
    DOCUMENT_NODE:
      Result := TDOMDocument(Self).FURI;
    PROCESSING_INSTRUCTION_NODE:
      Result := ParentURI(Self);
    ENTITY_NODE:
      Result := TDOMEntity(Self).FBaseURI;
    NOTATION_NODE:
      Result := TDOMNotation(Self).FBaseURI;
    ENTITY_REFERENCE_NODE:
      if FOwnerDocument.DocType <> nil then
      begin
        Ent := FOwnerDocument.DocType.Entities.GetNamedItem(NodeName);
        if Ent <> nil then
          Result := TDOMEntity(Ent).FDecl.FURI;
      end;
  end;
end;

function TDOMNode.FindNode(const ANodeName: DOMString): TDOMNode;
begin
  Result := nil;
end;

function TDOMNode.CompareName(const Name: DOMString): Integer;
var
  S: DOMString;
begin
  S := NodeName;
  Result := CompareXmlNames(DOMPChar(Name), System.Length(Name), DOMPChar(S), System.Length(S));
end;

procedure TDOMNode.SetReadOnly(Value: Boolean);
var
  Child: TDOMNode;
  I: Integer;
begin
  if Value then
    Include(FFlags, nfReadonly)
  else
    Exclude(FFlags, nfReadonly);
  Child := FirstChild;
  while Child <> nil do
  begin
    Child.SetReadOnly(Value);
    Child := Child.FNextSibling;
  end;
  if HasAttributes then
    for I := 0 to Integer(Attributes.Length) - 1 do
      Attributes[I].SetReadOnly(Value);
end;

{ ----- TDOMNode_WithChildren ----- }

destructor TDOMNode_WithChildren.Destroy;
begin
  if (FOwnerDocument <> nil) and not (nfDestroying in FOwnerDocument.FFlags) then
  begin
    FreeChildren;
    Inc(FOwnerDocument.FRevision);          { a list of this address must not take the next node for this one }
  end;
  FreeAndNil(FChildNodes);
  inherited Destroy;
end;

procedure TDOMNode_WithChildren.FreeChildren;
var
  Child, Next: TDOMNode;
begin
  Child := FFirstChild;
  FFirstChild := nil;
  FLastChild := nil;
  while Child <> nil do
  begin
    Next := Child.FNextSibling;
    Child.FParentNode := nil;
    Child.Free;
    Child := Next;
  end;
end;

function TDOMNode_WithChildren.GetFirstChild: TDOMNode;
begin
  Result := FFirstChild;
end;

function TDOMNode_WithChildren.GetLastChild: TDOMNode;
begin
  Result := FLastChild;
end;

function TDOMNode_WithChildren.HasChildNodes: Boolean;
begin
  Result := FFirstChild <> nil;
end;

{ may a node of this type have a child of that type }
function MayContain(NodeType, ChildType: Integer): Boolean;
begin
  case NodeType of
    ELEMENT_NODE, ENTITY_REFERENCE_NODE, ENTITY_NODE, DOCUMENT_FRAGMENT_NODE:
      Result := ChildType in [ELEMENT_NODE, TEXT_NODE, CDATA_SECTION_NODE, ENTITY_REFERENCE_NODE,
        PROCESSING_INSTRUCTION_NODE, COMMENT_NODE];
    ATTRIBUTE_NODE:
      Result := ChildType in [TEXT_NODE, ENTITY_REFERENCE_NODE];
    DOCUMENT_NODE:
      Result := ChildType in [ELEMENT_NODE, DOCUMENT_TYPE_NODE, PROCESSING_INSTRUCTION_NODE, COMMENT_NODE];
  else
    Result := False;
  end;
end;

function TDOMNode_WithChildren.InsertBefore(NewChild, RefChild: TDOMNode): TDOMNode;
var
  N: TDOMNode;
  T: Integer;
begin
  Result := NewChild;
  T := NewChild.NodeType;
  Changing;
  if (NewChild.FOwnerDocument <> FOwnerDocument)
    and not ((T = DOCUMENT_TYPE_NODE) and (NewChild.FOwnerDocument = nil)) then
    raise EDOMWrongDocument.Create('NodeWC.InsertBefore');
  if (RefChild <> nil) and (RefChild.ParentNode <> Self) then
    raise EDOMNotFound.Create('NodeWC.InsertBefore');
  if NewChild.HasChildNodes or (NewChild = Self) then
  begin
    N := Self;
    while N <> nil do
    begin
      if N = NewChild then
        raise EDOMHierarchyRequest.Create('NodeWC.InsertBefore (cycle in tree)');
      N := N.ParentNode;
    end;
  end;
  if NewChild = RefChild then
    Exit;

  if T = DOCUMENT_FRAGMENT_NODE then
  begin
    { its children; it stays, empty }
    N := NewChild.FirstChild;
    while N <> nil do
    begin
      if not MayContain(NodeType, N.NodeType) then
        raise EDOMHierarchyRequest.Create('NodeWC.InsertBefore');
      N := N.FNextSibling;
    end;
    while NewChild.FirstChild <> nil do
      InsertBefore(NewChild.FirstChild, RefChild);
    Exit;
  end;
  if not MayContain(NodeType, T) then
    raise EDOMHierarchyRequest.Create('NodeWC.InsertBefore');

  if NewChild.FParentNode <> nil then
    NewChild.FParentNode.DetachChild(NewChild);
  if NewChild.FOwnerDocument = nil then
    NewChild.Join(FOwnerDocument);
  if RefChild = nil then
    InternalAppend(NewChild)
  else
  begin
    NewChild.FNextSibling := RefChild;
    NewChild.FPreviousSibling := RefChild.FPreviousSibling;
    if RefChild.FPreviousSibling = nil then
      FFirstChild := NewChild
    else
      RefChild.FPreviousSibling.FNextSibling := NewChild;
    RefChild.FPreviousSibling := NewChild;
    NewChild.FParentNode := Self;
  end;
  Inc(FOwnerDocument.FRevision);
end;

procedure TDOMNode_WithChildren.InternalAppend(NewChild: TDOMNode);
begin
  NewChild.FParentNode := Self;
  NewChild.FNextSibling := nil;
  NewChild.FPreviousSibling := FLastChild;
  if FLastChild = nil then
    FFirstChild := NewChild
  else
    FLastChild.FNextSibling := NewChild;
  FLastChild := NewChild;
end;

function TDOMNode_WithChildren.ReplaceChild(NewChild, OldChild: TDOMNode): TDOMNode;
begin
  InsertBefore(NewChild, OldChild);
  if (OldChild <> nil) and (OldChild <> NewChild) then
    RemoveChild(OldChild);
  Result := OldChild;
end;

function TDOMNode_WithChildren.DetachChild(OldChild: TDOMNode): TDOMNode;
begin
  Changing;
  if (OldChild = nil) or (OldChild.ParentNode <> Self) then   { (an attribute has no parent) }
    raise EDOMNotFound.Create('NodeWC.RemoveChild');
  if OldChild.FPreviousSibling = nil then
    FFirstChild := OldChild.FNextSibling
  else
    OldChild.FPreviousSibling.FNextSibling := OldChild.FNextSibling;
  if OldChild.FNextSibling = nil then
    FLastChild := OldChild.FPreviousSibling
  else
    OldChild.FNextSibling.FPreviousSibling := OldChild.FPreviousSibling;
  OldChild.FPreviousSibling := nil;
  OldChild.FNextSibling := nil;
  OldChild.FParentNode := nil;
  Inc(FOwnerDocument.FRevision);
  Result := OldChild;
end;

function TDOMNode_WithChildren.FindNode(const ANodeName: DOMString): TDOMNode;
begin
  Result := FFirstChild;
  while (Result <> nil) and (Result.NodeName <> ANodeName) do
    Result := Result.FNextSibling;
end;

procedure TDOMNode_WithChildren.CloneChildren(ACopy: TDOMNode; ACloneOwner: TDOMDocument);
var
  N: TDOMNode;
begin
  N := FFirstChild;
  while N <> nil do
  begin
    TDOMNode_WithChildren(ACopy).InternalAppend(N.CloneNode(True, ACloneOwner));
    N := N.FNextSibling;
  end;
end;

function TDOMNode_WithChildren.GetTextContent: DOMString;
var
  N: TDOMNode;
begin
  Result := '';
  N := FFirstChild;
  while N <> nil do
  begin
    case N.NodeType of
      COMMENT_NODE, PROCESSING_INSTRUCTION_NODE: ;
      TEXT_NODE:
        if not (nfIgnorableWS in N.FFlags) then
          Result := Result + TDOMText(N).FNodeValue;
    else
      Result := Result + N.TextContent;
    end;
    N := N.FNextSibling;
  end;
end;

procedure TDOMNode_WithChildren.SetTextContent(const AValue: DOMString);
begin
  Changing;
  while FFirstChild <> nil do
    DetachChild(FFirstChild);
  if AValue <> '' then
    AppendChild(FOwnerDocument.CreateTextNode(AValue));
end;

{ ----- TDOMNode_TopLevel ----- }

function TDOMNode_TopLevel.GetXMLVersion: DOMString;
begin
  Result := xmlVersionStr[FXMLVersion];
end;

procedure TDOMNode_TopLevel.SetHeaderData(AXmlVersion: TXMLVersion; const AXmlEncoding: DOMString);
begin
  if AXmlVersion <> xmlVersionUnknown then
    FXMLVersion := AXmlVersion;
  FXMLEncoding := AXmlEncoding;
end;

{ ----- TDOMNodeList ----- }

constructor TDOMNodeList.Create(ANode: TDOMNode);
begin
  inherited Create;
  FNode := ANode;
  FRevision := ANode.GetRevision - 1;
  FList := TFPList.Create;
end;

destructor TDOMNodeList.Destroy;
begin
  if FEntry <> nil then
    FNode.FOwnerDocument.NodeListDestroyed(Self)
  else if (FNode is TDOMNode_WithChildren) and (TDOMNode_WithChildren(FNode).FChildNodes = Self) then
    TDOMNode_WithChildren(FNode).FChildNodes := nil;
  FList.Free;
  inherited Destroy;
end;

procedure TDOMNodeList.Update;
begin
  if FRevision = FNode.GetRevision then
    Exit;
  FList.Clear;
  FRevision := FNode.GetRevision;
  BuildList;
end;

function TDOMNodeList.NodeFilter(ANode: TDOMNode): TFilterResult;
begin
  Result := frNorecurseTrue;
end;

procedure TDOMNodeList.BuildList;
var
  N, Next: TDOMNode;
  R: TFilterResult;
begin
  N := FNode.FirstChild;
  while N <> nil do
  begin
    R := NodeFilter(N);
    if R in [frTrue, frNorecurseTrue] then
      FList.Add(N);
    Next := nil;
    if R in [frTrue, frFalse] then
      Next := N.FirstChild;
    while (Next = nil) and (N <> FNode) do
    begin
      Next := N.FNextSibling;
      if Next = nil then
        N := N.FParentNode;
    end;
    N := Next;
  end;
end;

function TDOMNodeList.GetCount: LongWord;
begin
  Update;
  Result := FList.Count;
end;

function TDOMNodeList.GetItem(Index: LongWord): TDOMNode;
begin
  Update;
  if Index < LongWord(FList.Count) then
    Result := TDOMNode(FList[Index])
  else
    Result := nil;
end;

{ ----- TDOMElementList ----- }

constructor TDOMElementList.Create(ANode: TDOMNode; const AFilter: DOMString);
begin
  inherited Create(ANode);
  Filter := AFilter;
  UseFilter := AFilter <> '*';
end;

constructor TDOMElementList.Create(ANode: TDOMNode; const NsURI, LocalName: DOMString);
begin
  inherited Create(ANode);
  Filter := LocalName;
  UseFilter := LocalName <> '*';
  FMatchNS := True;
  FMatchAnyNS := NsURI = '*';
  FNSURI := NsURI;
end;

procedure TDOMElementList.BuildList;
begin
  if FMatchNS and not FMatchAnyNS then
  begin
    FNSIndexFilter := FNode.FOwnerDocument.IndexOfNS(FNSURI);
    if FNSIndexFilter < 0 then
      Exit;
  end;
  inherited BuildList;
end;

{ the name of N without its prefix is Name }
function LocalNameIs(N: TDOMNode_NS; const Name: DOMString): Boolean;
var
  L, P: Integer;
begin
  P := N.FNSI.PrefixLen;
  L := System.Length(Name);
  Result := (System.Length(N.FNSI.QName^.Key) = L + P)
    and ((L = 0) or CompareMem(DOMPChar(N.FNSI.QName^.Key) + P, DOMPChar(Name), L));
end;

function TDOMElementList.NodeFilter(ANode: TDOMNode): TFilterResult;
var
  E: TDOMElement;
  Ok: Boolean;
begin
  Result := frFalse;
  if ANode.NodeType <> ELEMENT_NODE then
    Exit;
  E := TDOMElement(ANode);
  if FMatchNS then
    Ok := (FMatchAnyNS or (Integer(E.FNSI.NSIndex) = FNSIndexFilter)) and (not UseFilter or LocalNameIs(E, Filter))
  else
    Ok := not UseFilter or (E.FNSI.QName^.Key = Filter);
  if Ok then
    Result := frTrue;
end;

{ ----- TDOMNamedNodeMap ----- }

constructor TDOMNamedNodeMap.Create(AOwner: TDOMNode);
begin
  inherited Create;
  FOwner := AOwner;
  FList := TFPList.Create;
end;

destructor TDOMNamedNodeMap.Destroy;
var
  I: Integer;
begin
  if (FOwner.FOwnerDocument <> nil) and not (nfDestroying in FOwner.FOwnerDocument.FFlags) then
    for I := FList.Count - 1 downto 0 do
    begin
      TDOMNode(FList[I]).FParentNode := nil;
      TDOMNode(FList[I]).Free;
    end;
  FList.Free;
  inherited Destroy;
end;

function TDOMNamedNodeMap.GetItem(Index: LongWord): TDOMNode;
begin
  if Index < LongWord(FList.Count) then
    Result := TDOMNode(FList[Index])
  else
    Result := nil;
end;

function TDOMNamedNodeMap.GetLength: LongWord;
begin
  Result := FList.Count;
end;

{ Index: where it is, or would be }
function TDOMNamedNodeMap.Find(const Name: DOMString; out Index: LongWord): Boolean;
var
  Lo, Hi, Mid, C: Integer;
begin
  Result := False;
  Lo := 0;
  Hi := FList.Count;
  while Lo < Hi do
  begin
    Mid := (Lo + Hi) div 2;
    C := TDOMNode(FList[Mid]).CompareName(Name);
    if C > 0 then
      Lo := Mid + 1
    else
    begin
      Hi := Mid;                { of several with this name (their namespaces differ) the first }
      if C = 0 then
        Result := True;
    end;
  end;
  Index := Lo;
end;

function TDOMNamedNodeMap.GetNamedItem(const Name: DOMString): TDOMNode;
var
  I: LongWord;
begin
  if Find(Name, I) then
    Result := TDOMNode(FList[I])
  else
    Result := nil;
end;

function TDOMNamedNodeMap.ValidateInsert(Arg: TDOMNode): Integer;
begin
  if nfReadonly in FOwner.FFlags then
    Result := NO_MODIFICATION_ALLOWED_ERR
  else if Arg.FOwnerDocument <> FOwner.FOwnerDocument then
    Result := WRONG_DOCUMENT_ERR
  else
    Result := 0;
end;

function TDOMNamedNodeMap.SetNamedItem(Arg: TDOMNode): TDOMNode;
var
  I: LongWord;
  Err: Integer;
begin
  Err := ValidateInsert(Arg);
  if Err <> 0 then
    raise EDOMError.Create(Err, 'NamedNodeMap.SetNamedItem');
  Result := nil;
  if Find(Arg.NodeName, I) then
  begin
    Result := TDOMNode(FList[I]);
    FList[I] := Arg;
  end
  else
    FList.Insert(I, Arg);
end;

function TDOMNamedNodeMap.Delete(Index: LongWord): TDOMNode;
begin
  Result := TDOMNode(FList[Index]);
  FList.Delete(Index);
end;

function TDOMNamedNodeMap.InternalRemove(const Name: DOMString): TDOMNode;
var
  I: LongWord;
begin
  if Find(Name, I) then
    Result := Delete(I)
  else
    Result := nil;
end;

function TDOMNamedNodeMap.RemoveNamedItem(const Name: DOMString): TDOMNode;
begin
  if nfReadonly in FOwner.FFlags then
    raise EDOMError.Create(NO_MODIFICATION_ALLOWED_ERR, 'NamedNodeMap.RemoveNamedItem');
  Result := InternalRemove(Name);
  if Result = nil then
    raise EDOMNotFound.Create('NamedNodeMap.RemoveNamedItem');
end;

{ (entities and notations are in no namespace) }
function TDOMNamedNodeMap.GetNamedItemNS(const NamespaceURI, LocalName: DOMString): TDOMNode;
begin
  Result := nil;
end;

function TDOMNamedNodeMap.SetNamedItemNS(Arg: TDOMNode): TDOMNode;
begin
  Result := SetNamedItem(Arg);
end;

function TDOMNamedNodeMap.RemoveNamedItemNS(const NamespaceURI, LocalName: DOMString): TDOMNode;
begin
  Result := nil;
  raise EDOMNotFound.Create('NamedNodeMap.RemoveNamedItemNS');
end;

{ ----- TAttributeMap ----- }

{ (the list is sorted by the whole name: one by one) }
function TAttributeMap.FindNS(NsIndex: Integer; const ALocalName: DOMString; out Index: LongWord): Boolean;
var
  I: Integer;
  A: TDOMAttr;
begin
  for I := 0 to FList.Count - 1 do
  begin
    A := TDOMAttr(FList[I]);
    if (Integer(A.FNSI.NSIndex) = NsIndex) and LocalNameIs(A, ALocalName) then
    begin
      Index := I;
      Exit(True);
    end;
  end;
  Result := False;
end;

function TAttributeMap.Delete(Index: LongWord): TDOMNode;
begin
  Result := inherited Delete(Index);
  Result.FParentNode := nil;
  if TDOMAttr(Result).FNSI.QName <> nil then
    RestoreDefault(TDOMAttr(Result).FNSI.QName);
end;

{ when the DTD has a default value for an attribute that went, it is there again }
procedure TAttributeMap.RestoreDefault(AName: PHashItem);
var
  E: TElementDecl;
  D: TAttributeDef;
begin
  if (TDOMElement(FOwner).FNSI.QName = nil) or (nfDestroying in FOwner.FFlags) then
    Exit;
  E := TElementDecl(TDOMElement(FOwner).FNSI.QName^.Data);
  if E = nil then
    Exit;
  D := E.GetAttrDef(AName);
  if (D <> nil) and (D.Default in [adDefault, adFixed]) then
    TDOMElement(FOwner).RestoreDefaultAttr(D);
end;

function TAttributeMap.ValidateInsert(Arg: TDOMNode): Integer;
begin
  Result := inherited ValidateInsert(Arg);
  if Result <> 0 then
    Exit;
  if Arg.NodeType <> ATTRIBUTE_NODE then
    Result := HIERARCHY_REQUEST_ERR
  else if (Arg.FParentNode <> nil) and (Arg.FParentNode <> FOwner) then
    Result := INUSE_ATTRIBUTE_ERR;
end;

function TAttributeMap.SetNamedItem(Arg: TDOMNode): TDOMNode;
begin
  Result := inherited SetNamedItem(Arg);
  if Result <> nil then
    Result.FParentNode := nil;
  Arg.FParentNode := FOwner;
end;

function TAttributeMap.GetNamedItemNS(const NamespaceURI, LocalName: DOMString): TDOMNode;
var
  Ns: Integer;
  I: LongWord;
begin
  Ns := FOwner.FOwnerDocument.IndexOfNS(NamespaceURI);
  if (Ns >= 0) and FindNS(Ns, LocalName, I) then
    Result := TDOMNode(FList[I])
  else
    Result := nil;
end;

function TAttributeMap.SetNamedItemNS(Arg: TDOMNode): TDOMNode;
var
  I: LongWord;
  Err: Integer;
  A: TDOMAttr;
begin
  Err := ValidateInsert(Arg);
  if Err <> 0 then
    raise EDOMError.Create(Err, 'NamedNodeMap.SetNamedItemNS');
  Result := nil;
  A := TDOMAttr(Arg);
  if FindNS(A.FNSI.NSIndex, Copy(A.FNSI.QName^.Key, A.FNSI.PrefixLen + 1, MaxInt), I) then
  begin
    Result := TDOMNode(FList[I]);
    FList.Delete(I);
  end;
  if Find(A.FNSI.QName^.Key, I) and (Result = nil) then
  begin
    Result := TDOMNode(FList[I]);
    FList[I] := Arg;
  end
  else
    FList.Insert(I, Arg);
  if Result <> nil then
    Result.FParentNode := nil;
  Arg.FParentNode := FOwner;
end;

function TAttributeMap.InternalRemoveNS(const NsURI, ALocalName: DOMString): TDOMNode;
var
  Ns: Integer;
  I: LongWord;
begin
  Ns := FOwner.FOwnerDocument.IndexOfNS(NsURI);
  if (Ns >= 0) and FindNS(Ns, ALocalName, I) then
    Result := Delete(I)
  else
    Result := nil;
end;

function TAttributeMap.RemoveNamedItemNS(const NamespaceURI, LocalName: DOMString): TDOMNode;
begin
  if nfReadonly in FOwner.FFlags then
    raise EDOMError.Create(NO_MODIFICATION_ALLOWED_ERR, 'NamedNodeMap.RemoveNamedItemNS');
  Result := InternalRemoveNS(NamespaceURI, LocalName);
  if Result = nil then
    raise EDOMNotFound.Create('NamedNodeMap.RemoveNamedItemNS');
end;

{ ----- TDOMCharacterData ----- }

function TDOMCharacterData.GetLength: LongWord;
begin
  Result := System.Length(FNodeValue);
end;

function TDOMCharacterData.GetNodeValue: DOMString;
begin
  Result := FNodeValue;
end;

procedure TDOMCharacterData.SetNodeValue(const AValue: DOMString);
begin
  Changing;
  FNodeValue := AValue;
end;

function TDOMCharacterData.SubstringData(Offset, Count: LongWord): DOMString;
begin
  if Offset > Length then
    raise EDOMIndexSize.Create('CharacterData.SubstringData');
  if Count > Length - Offset then
    Count := Length - Offset;
  Result := Copy(FNodeValue, Offset + 1, Count);
end;

procedure TDOMCharacterData.AppendData(const Arg: DOMString);
begin
  Changing;
  FNodeValue := FNodeValue + Arg;
end;

procedure TDOMCharacterData.InsertData(Offset: LongWord; const Arg: DOMString);
begin
  Changing;
  if Offset > Length then
    raise EDOMIndexSize.Create('CharacterData.InsertData');
  Insert(Arg, FNodeValue, Offset + 1);
end;

procedure TDOMCharacterData.DeleteData(Offset, Count: LongWord);
begin
  Changing;
  if Offset > Length then
    raise EDOMIndexSize.Create('CharacterData.DeleteData');
  if Count > Length - Offset then
    Count := Length - Offset;
  Delete(FNodeValue, Offset + 1, Count);
end;

procedure TDOMCharacterData.ReplaceData(Offset, Count: LongWord; const Arg: DOMString);
begin
  DeleteData(Offset, Count);
  InsertData(Offset, Arg);
end;

{ ----- TDOMImplementation ----- }

{ the length of the prefix with its ':' (0: there is none), or minus the error's code }
function CheckQName(const QName: DOMString): Integer;
var
  P, E, Stop: DOMPChar;
begin
  if not IsXmlName(QName) then
    Exit(-INVALID_CHARACTER_ERR);
  P := DOMPChar(QName);
  Stop := P + Length(QName);
  E := XmlNameEnd(P, True, False);
  if E = Stop then
    Exit(0);
  Result := -NAMESPACE_ERR;
  if (E > P) and (E^ = ':') and (E + 1 < Stop) and (XmlNameEnd(E + 1, True, False) = Stop) then
    Result := E + 1 - P;
end;

function TDOMImplementation.HasFeature(const Feature, Version: DOMString): Boolean;
begin
  if SameText(Feature, 'XML') then
    Result := (Version = '') or (Version = '1.0') or (Version = '2.0')
  else
    Result := SameText(Feature, 'Core') and ((Version = '') or (Version = '2.0'));
end;

function TDOMImplementation.CreateDocumentType(const QualifiedName, PublicID, SystemID: DOMString): TDOMDocumentType;
var
  Err: Integer;
  Model: TDTDModel;
begin
  Err := CheckQName(QualifiedName);
  if Err < 0 then
    raise EDOMError.Create(-Err, 'Implementation.CreateDocumentType');
  Model := TDTDModel.Create(nil);
  Model.FName := QualifiedName;
  Model.FPublicID := PublicID;
  Model.FSystemID := SystemID;
  Result := TDOMDocumentType.Create(nil, Model);
  Model.Release;
end;

function TDOMImplementation.CreateDocument(const NamespaceURI, QualifiedName: DOMString;
  DocType: TDOMDocumentType): TDOMDocument;
begin
  if (DocType <> nil) and (DocType.OwnerDocument <> nil) then
    raise EDOMWrongDocument.Create('Implementation.CreateDocument');
  Result := TXMLDocument.Create;
  Result.FImplementation := Self;
  try
    if DocType <> nil then
      Result.AppendChild(DocType);
    Result.AppendChild(Result.CreateElementNS(NamespaceURI, QualifiedName));
  except
    Result.Free;
    raise;
  end;
end;

{ ----- TDOMDocumentFragment ----- }

function TDOMDocumentFragment.GetNodeType: Integer;
begin
  Result := DOCUMENT_FRAGMENT_NODE;
end;

function TDOMDocumentFragment.GetNodeName: DOMString;
begin
  Result := '#document-fragment';
end;

function TDOMDocumentFragment.CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode;
begin
  Result := ACloneOwner.CreateDocumentFragment;
  if Deep then
    CloneChildren(Result, ACloneOwner);
end;

{ ----- TDOMDocument ----- }

constructor TDOMDocument.Create;
begin
  inherited Create(nil);
  FOwnerDocument := Self;
  FNames := THashTable.Create(64, True);
  SetLength(FNamespaces, 3);
  FNamespaces[nsNone] := '';
  FNamespaces[nsXml] := stduri_xml;
  FNamespaces[nsXmlns] := stduri_xmlns;
  FEmptyNode := TDOMElement.Create(Self);
end;

destructor TDOMDocument.Destroy;
begin
  Include(FFlags, nfDestroying);
  FNodeLists.Free;
  FNodeLists := nil;
  FreeAndNil(FIDList);
  FreeNodes;
  inherited Destroy;
  FNames.Free;
end;

{ one after the other, not each with what is below it: a deep tree needs no deep stack }
procedure TDOMDocument.FreeNodes;
var
  N, Next: TDOMNode;
begin
  N := FNodes;
  FNodes := nil;
  while N <> nil do
  begin
    Next := N.FNextInDoc;
    N.Free;
    N := Next;
  end;
end;

function TDOMDocument.GetNodeType: Integer;
begin
  Result := DOCUMENT_NODE;
end;

function TDOMDocument.GetNodeName: DOMString;
begin
  Result := '#document';
end;

function TDOMDocument.GetTextContent: DOMString;
begin
  Result := '';
end;

procedure TDOMDocument.SetTextContent(const Value: DOMString);
begin
  { a document has none }
end;

function TDOMDocument.GetOwnerDocument: TDOMDocument;
begin
  Result := nil;
end;

function TDOMDocument.GetDocumentElement: TDOMElement;
var
  N: TDOMNode;
begin
  N := FFirstChild;
  while (N <> nil) and (N.NodeType <> ELEMENT_NODE) do
    N := N.FNextSibling;
  Result := TDOMElement(N);
end;

function TDOMDocument.GetDocType: TDOMDocumentType;
var
  N: TDOMNode;
begin
  N := FFirstChild;
  while (N <> nil) and (N.NodeType <> DOCUMENT_TYPE_NODE) do
    N := N.FNextSibling;
  Result := TDOMDocumentType(N);
end;

{ one root, one document type }
function TDOMDocument.InsertBefore(NewChild, RefChild: TDOMNode): TDOMNode;
var
  T: Integer;
begin
  T := NewChild.NodeType;
  if ((T = ELEMENT_NODE) and (DocumentElement <> nil)) or ((T = DOCUMENT_TYPE_NODE) and (DocType <> nil)) then
    raise EDOMHierarchyRequest.Create('Document.InsertBefore');
  Result := inherited InsertBefore(NewChild, RefChild);
end;

function TDOMDocument.ReplaceChild(NewChild, OldChild: TDOMNode): TDOMNode;
var
  T: Integer;
begin
  T := NewChild.NodeType;
  if (OldChild <> nil) and (((T = ELEMENT_NODE) and (OldChild = DocumentElement))
    or ((T = DOCUMENT_TYPE_NODE) and (OldChild = DocType))) then
  begin
    inherited InsertBefore(NewChild, OldChild);
    if OldChild <> NewChild then
      RemoveChild(OldChild);
    Result := OldChild;
  end
  else
    Result := inherited ReplaceChild(NewChild, OldChild);
end;

procedure TDOMDocument.RemoveID(Elem: TDOMElement);
begin
  FIDList.RemoveData(Elem);
end;

function TDOMDocument.IndexOfNS(const NsURI: DOMString; AddIfAbsent: Boolean): Integer;
begin
  for Result := 0 to High(FNamespaces) do
    if FNamespaces[Result] = NsURI then
      Exit;
  Result := -1;
  if AddIfAbsent then
  begin
    Result := Length(FNamespaces);
    SetLength(FNamespaces, Result + 1);
    FNamespaces[Result] := NsURI;
  end;
end;

function TDOMDocument.CreateElement(const TagName: DOMString): TDOMElement;
begin
  if not IsXmlName(TagName) then
    raise EDOMError.Create(INVALID_CHARACTER_ERR, 'DOMDocument.CreateElement');
  Result := CreateElementBuf(DOMPChar(TagName), Length(TagName));
  Result.AttachDefaultAttrs;
end;

function TDOMDocument.CreateElementBuf(Buf: DOMPChar; Length: Integer): TDOMElement;
begin
  Result := TDOMElement.Create(Self);
  Result.FNSI.QName := FNames.FindOrAdd(Buf, Length);
end;

function TDOMDocument.CreateDocumentFragment: TDOMDocumentFragment;
begin
  Result := TDOMDocumentFragment.Create(Self);
end;

function TDOMDocument.CreateTextNode(const Data: DOMString): TDOMText;
begin
  Result := TDOMText.Create(Self);
  Result.FNodeValue := Data;
end;

function TDOMDocument.CreateTextNodeBuf(Buf: DOMPChar; Length: Integer; IgnWS: Boolean): TDOMText;
begin
  Result := TDOMText.Create(Self);
  SetString(Result.FNodeValue, Buf, Length);
  if IgnWS then
    Include(Result.FFlags, nfIgnorableWS);
end;

function TDOMDocument.CreateComment(const Data: DOMString): TDOMComment;
begin
  Result := TDOMComment.Create(Self);
  Result.FNodeValue := Data;
end;

function TDOMDocument.CreateCommentBuf(Buf: DOMPChar; Length: Integer): TDOMComment;
begin
  Result := TDOMComment.Create(Self);
  SetString(Result.FNodeValue, Buf, Length);
end;

function TDOMDocument.CreateCDATASection(const Data: DOMString): TDOMCDATASection;
begin
  Result := nil;
  raise EDOMNotSupported.Create('DOMDocument.CreateCDATASection');
end;

function TDOMDocument.CreateProcessingInstruction(const Target, Data: DOMString): TDOMProcessingInstruction;
begin
  Result := nil;
  raise EDOMNotSupported.Create('DOMDocument.CreateProcessingInstruction');
end;

function TDOMDocument.CreateEntityReference(const Name: DOMString): TDOMEntityReference;
begin
  Result := nil;
  raise EDOMNotSupported.Create('DOMDocument.CreateEntityReference');
end;

function TDOMDocument.CreateAttribute(const Name: DOMString): TDOMAttr;
begin
  if not IsXmlName(Name) then
    raise EDOMError.Create(INVALID_CHARACTER_ERR, 'DOMDocument.CreateAttribute');
  Result := CreateAttributeBuf(DOMPChar(Name), Length(Name));
end;

function TDOMDocument.CreateAttributeBuf(Buf: DOMPChar; Length: Integer): TDOMAttr;
begin
  Result := TDOMAttr.Create(Self);
  Result.FNSI.QName := FNames.FindOrAdd(Buf, Length);
  Include(Result.FFlags, nfSpecified);
end;

{ the length of the prefix with its ':', or minus the error's code }
function TDOMDocument.ValidateQName(const NsUri, QName: DOMString): Integer;
var
  P: DOMString;
begin
  Result := CheckQName(QName);
  if Result < 0 then
    Exit;
  P := Copy(QName, 1, Result);
  if ((NsUri = '') and (P <> ''))
    or (((QName = 'xmlns') or (P = 'xmlns:')) <> (NsUri = stduri_xmlns))
    or ((P = 'xml:') and (NsUri <> stduri_xml)) then
    Result := -NAMESPACE_ERR;
end;

function TDOMDocument.CreateElementNS(const NsURI, QualifiedName: DOMString; AClass: TDOMElementClass): TDOMElement;
var
  L: Integer;
begin
  L := ValidateQName(NsURI, QualifiedName);
  if L < 0 then
    raise EDOMError.Create(-L, 'Document.CreateElementNS');
  Result := AClass.Create(Self);
  Result.FNSI.QName := FNames.FindOrAdd(QualifiedName);
  Result.SetNSI(NsURI, L);
  Result.AttachDefaultAttrs;
end;

function TDOMDocument.CreateElementNS(const NsURI, QualifiedName: DOMString): TDOMElement;
begin
  Result := CreateElementNS(NsURI, QualifiedName, TDOMElement);
end;

function TDOMDocument.CreateAttributeNS(const NsURI, QualifiedName: DOMString): TDOMAttr;
var
  L: Integer;
begin
  L := ValidateQName(NsURI, QualifiedName);
  if L < 0 then
    raise EDOMError.Create(-L, 'Document.CreateAttributeNS');
  Result := CreateAttributeBuf(DOMPChar(QualifiedName), Length(QualifiedName));
  Result.SetNSI(NsURI, L);
end;

function TDOMDocument.ImportNode(ImportedNode: TDOMNode; Deep: Boolean): TDOMNode;
begin
  Result := ImportedNode.CloneNode(Deep, Self);
end;

function TDOMDocument.GetElementById(const ElementID: DOMString): TDOMElement;
begin
  Result := nil;
  if FIDList <> nil then
    Result := TDOMElement(FIDList.Get(DOMPChar(ElementID), Length(ElementID)));
end;

function TDOMDocument.GetChildNodeList(ANode: TDOMNode): TDOMNodeList;
var
  N: TDOMNode_WithChildren;
begin
  if ANode is TDOMNode_WithChildren then
    N := TDOMNode_WithChildren(ANode)
  else
    N := FEmptyNode;
  if N.FChildNodes = nil then
    N.FChildNodes := TDOMNodeList.Create(N);
  Result := N.FChildNodes;
end;

{ one list for each node and name }
function TDOMDocument.GetElementList(ANode: TDOMNode; const NsURI, ALocalName: DOMString;
  UseNS: Boolean): TDOMNodeList;
var
  Key: DOMString;
  E: PHashItem;
begin
  if FNodeLists = nil then
    FNodeLists := THashTable.Create(32, True);
  Key := IntToHex(PtrUInt(ANode), 1) + #12 + ALocalName;
  if UseNS then
    Key := Key + #12 + NsURI;
  E := FNodeLists.FindOrAdd(Key);
  if E^.Data = nil then
  begin
    if UseNS then
      E^.Data := TDOMElementList.Create(ANode, NsURI, ALocalName)
    else
      E^.Data := TDOMElementList.Create(ANode, ALocalName);
    TDOMNodeList(E^.Data).FEntry := E;
  end;
  Result := TDOMNodeList(E^.Data);
end;

procedure TDOMDocument.NodeListDestroyed(AList: TDOMNodeList);
var
  E: PHashItem;
begin
  if nfDestroying in FFlags then
    Exit;
  E := AList.FEntry;
  E^.Data := nil;
  FNodeLists.Remove(E);
end;

function TDOMDocument.GetElementsByTagName(const TagName: DOMString): TDOMNodeList;
begin
  Result := GetElementList(Self, '', TagName, False);
end;

function TDOMDocument.GetElementsByTagNameNS(const NsURI, ALocalName: DOMString): TDOMNodeList;
begin
  Result := GetElementList(Self, NsURI, ALocalName, True);
end;

procedure TDOMDocument.SetXMLVersion(const AValue: DOMString);
begin
  raise EDOMNotSupported.Create('DOMDocument.SetXMLVersion');
end;

procedure TDOMDocument.SetXMLStandalone(AValue: Boolean);
begin
  raise EDOMNotSupported.Create('DOMDocument.SetXMLStandalone');
end;

{ (without the document type) }
function TDOMDocument.CloneNode(Deep: Boolean): TDOMNode;
type
  TDocClass = class of TDOMDocument;
var
  Doc: TDOMDocument;
  N: TDOMNode;
begin
  Doc := TDocClass(ClassType).Create;
  Doc.FInputEncoding := FInputEncoding;
  Doc.FXMLEncoding := FXMLEncoding;
  Doc.FXMLVersion := FXMLVersion;
  Doc.FXmlStandalone := FXmlStandalone;
  Doc.FURI := FURI;
  if Deep then
  begin
    N := FFirstChild;
    while N <> nil do
    begin
      if N.NodeType <> DOCUMENT_TYPE_NODE then
        Doc.InternalAppend(N.CloneNode(True, Doc));
      N := N.FNextSibling;
    end;
  end;
  Result := Doc;
end;

{ ----- TXMLDocument ----- }

constructor TXMLDocument.Create;
begin
  inherited Create;
  FXMLVersion := xmlVersion10;
end;

procedure TXMLDocument.SetXMLVersion(const AValue: DOMString);
begin
  if AValue = '1.0' then
    FXMLVersion := xmlVersion10
  else if AValue = '1.1' then
    FXMLVersion := xmlVersion11
  else
    raise EDOMNotSupported.Create('XMLDocument.SetXMLVersion');
end;

procedure TXMLDocument.SetXMLStandalone(AValue: Boolean);
begin
  FXmlStandalone := AValue;
end;

function TXMLDocument.CreateCDATASection(const Data: DOMString): TDOMCDATASection;
begin
  Result := TDOMCDATASection.Create(Self);
  Result.FNodeValue := Data;
end;

function TXMLDocument.CreateProcessingInstruction(const Target, Data: DOMString): TDOMProcessingInstruction;
begin
  if not IsXmlName(Target) then
    raise EDOMError.Create(INVALID_CHARACTER_ERR, 'XMLDocument.CreateProcessingInstruction');
  Result := TDOMProcessingInstruction.Create(Self);
  Result.FTarget := Target;
  Result.FNodeValue := Data;
end;

{ with a copy of what the entity stands for }
function TXMLDocument.CreateEntityReference(const Name: DOMString): TDOMEntityReference;
var
  T: TDOMDocumentType;
  Ent: TDOMNode;
begin
  if not IsXmlName(Name) then
    raise EDOMError.Create(INVALID_CHARACTER_ERR, 'XMLDocument.CreateEntityReference');
  Result := TDOMEntityReference.Create(Self);
  Result.FName := Name;
  T := DocType;
  if T <> nil then
  begin
    Ent := T.Entities.GetNamedItem(Name);
    if Ent <> nil then
      TDOMEntity(Ent).CloneChildren(Result, Self);
  end;
  Result.SetReadOnly(True);
end;

{ ----- TDOMNode_NS ----- }

function TDOMNode_NS.GetNodeName: DOMString;
begin
  if FNSI.QName = nil then
    Result := ''
  else
    Result := FNSI.QName^.Key;
end;

function TDOMNode_NS.GetLocalName: DOMString;
begin
  if nfLevel2 in FFlags then
    Result := Copy(FNSI.QName^.Key, FNSI.PrefixLen + 1, MaxInt)
  else
    Result := '';
end;

function TDOMNode_NS.GetNamespaceURI: DOMString;
begin
  Result := FOwnerDocument.FNamespaces[FNSI.NSIndex];
end;

function TDOMNode_NS.GetPrefix: DOMString;
begin
  if FNSI.PrefixLen < 2 then
    Result := ''
  else
    Result := Copy(FNSI.QName^.Key, 1, FNSI.PrefixLen - 1);
end;

procedure TDOMNode_NS.SetPrefix(const Value: DOMString);
var
  S: DOMString;
  L: TFPList;
  I: LongWord;
begin
  Changing;
  if (Value <> '') and not IsXmlName(Value) then
    raise EDOMError.Create(INVALID_CHARACTER_ERR, 'Node.SetPrefix');
  if (Pos(':', Value) > 0) or (FNSI.NSIndex = nsNone) or ((Value = 'xml') and (FNSI.NSIndex <> nsXml))
    or ((NodeType = ATTRIBUTE_NODE) and (((Value = 'xmlns') and (FNSI.NSIndex <> nsXmlns)) or (NodeName = 'xmlns'))) then
    raise EDOMNamespace.Create('Node.SetPrefix');
  S := Copy(FNSI.QName^.Key, FNSI.PrefixLen + 1, MaxInt);
  FNSI.PrefixLen := 0;
  if Value <> '' then
  begin
    S := Value + ':' + S;
    FNSI.PrefixLen := Length(Value) + 1;
  end;
  { an element's attributes are sorted by name: this one's place changes }
  L := nil;
  if (NodeType = ATTRIBUTE_NODE) and (FParentNode <> nil) then
    L := FParentNode.Attributes.FList;
  if L <> nil then
    L.Remove(Self);
  FNSI.QName := FOwnerDocument.FNames.FindOrAdd(S);
  if L <> nil then
  begin
    FParentNode.Attributes.Find(S, I);
    L.Insert(I, Self);
  end;
end;

function TDOMNode_NS.CompareName(const AName: DOMString): Integer;
begin
  Result := CompareXmlNames(DOMPChar(AName), Length(AName), DOMPChar(FNSI.QName^.Key), Length(FNSI.QName^.Key));
end;

procedure TDOMNode_NS.SetNSI(const NsUri: DOMString; ColonPos: Integer);
begin
  SetNSIndex(FOwnerDocument.IndexOfNS(NsUri, True), ColonPos);
end;

procedure TDOMNode_NS.SetNSIndex(Index, ColonPos: Integer);
begin
  FNSI.NSIndex := Index;
  FNSI.PrefixLen := ColonPos;
  Include(FFlags, nfLevel2);
end;

{ ----- TDOMAttr ----- }

destructor TDOMAttr.Destroy;
begin
  if (FParentNode <> nil) and not (nfDestroying in FOwnerDocument.FFlags) then
    TDOMElement(FParentNode).RemoveAttributeNode(Self);
  FParentNode := nil;
  inherited Destroy;
end;

function TDOMAttr.GetNodeType: Integer;
begin
  Result := ATTRIBUTE_NODE;
end;

function TDOMAttr.GetParentNode: TDOMNode;
begin
  Result := nil;
end;

function TDOMAttr.GetOwnerElement: TDOMElement;
begin
  Result := TDOMElement(FParentNode);
end;

function TDOMAttr.GetSpecified: Boolean;
begin
  Result := nfSpecified in FFlags;
end;

function TDOMAttr.GetIsID: Boolean;
begin
  Result := FDataType = dtId;
end;

function TDOMAttr.GetNodeValue: DOMString;
begin
  Result := GetTextContent;
  if FDataType <> dtCdata then
    NormalizeSpaces(Result);
end;

procedure TDOMAttr.SetNodeValue(const AValue: DOMString);
begin
  SetTextContent(AValue);
  Include(FFlags, nfSpecified);
end;

function TDOMAttr.CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode;
begin
  if nfLevel2 in FFlags then
    Result := ACloneOwner.CreateAttributeNS(NamespaceURI, NodeName)
  else
    Result := ACloneOwner.CreateAttribute(NodeName);
  TDOMAttr(Result).FDataType := FDataType;
  CloneChildren(Result, ACloneOwner);
end;

{ ----- TDOMElement ----- }

destructor TDOMElement.Destroy;
begin
  Include(FFlags, nfDestroying);
  if FOwnerDocument.FIDList <> nil then
    FOwnerDocument.RemoveID(Self);
  FreeAndNil(FAttributes);
  inherited Destroy;
end;

function TDOMElement.GetNodeType: Integer;
begin
  Result := ELEMENT_NODE;
end;

function TDOMElement.GetAttributes: TDOMNamedNodeMap;
begin
  if FAttributes = nil then
    FAttributes := TAttributeMap.Create(Self);
  Result := FAttributes;
end;

function TDOMElement.HasAttributes: Boolean;
begin
  Result := (FAttributes <> nil) and (FAttributes.FList.Count > 0);
end;

procedure TDOMElement.InternalAddAttr(Attr: TDOMAttr; IsSpecified: Boolean);
var
  I: LongWord;
begin
  GetAttributes.Find(Attr.FNSI.QName^.Key, I);
  FAttributes.FList.Insert(I, Attr);
  Attr.FParentNode := Self;
  if not IsSpecified then
    Exclude(Attr.FFlags, nfSpecified);
end;

function TDOMElement.CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode;
var
  I: Integer;
  A, C: TDOMAttr;
  E: TDOMElement;
begin
  if ACloneOwner = FOwnerDocument then
  begin
    E := TDOMElement.Create(FOwnerDocument);
    E.FNSI := FNSI;
    if nfLevel2 in FFlags then
      Include(E.FFlags, nfLevel2);
  end
  else if nfLevel2 in FFlags then
    E := ACloneOwner.CreateElementNS(NamespaceURI, NodeName)
  else
    E := ACloneOwner.CreateElement(NodeName);
  Result := E;
  if FAttributes <> nil then
    for I := 0 to FAttributes.FList.Count - 1 do
    begin
      A := TDOMAttr(FAttributes.FList[I]);
      { those the other document's DTD adds are there already }
      if (ACloneOwner <> FOwnerDocument) and not A.Specified then
        Continue;
      C := TDOMAttr(A.CloneNode(True, ACloneOwner));
      if not A.Specified then
        Exclude(C.FFlags, nfSpecified);
      E.SetAttributeNode(C).Free;
    end;
  if Deep then
    CloneChildren(Result, ACloneOwner);
end;

procedure TDOMElement.Normalize;
var
  I: Integer;
begin
  if FAttributes <> nil then
    for I := 0 to FAttributes.FList.Count - 1 do
      TDOMNode(FAttributes.FList[I]).Normalize;
  inherited Normalize;
end;

procedure TDOMElement.AttachDefaultAttrs;
var
  D: TElementDecl;
  I: Integer;
begin
  D := TElementDecl(FNSI.QName^.Data);
  if (D = nil) or not D.NeedsDefaultPass then
    Exit;
  for I := 0 to D.AttrDefCount - 1 do
    if D.AttrDefs[I].Default in [adDefault, adFixed] then
      RestoreDefaultAttr(D.AttrDefs[I]);
end;

procedure TDOMElement.RestoreDefaultAttr(AttrDef: TAttributeDef);
var
  A: TDOMAttr;
  I, L: Integer;
  Uri, Name: DOMString;
begin
  if nfDestroying in FOwnerDocument.FFlags then
    Exit;
  Name := AttrDef.Name^.Key;
  A := FOwnerDocument.CreateAttributeBuf(DOMPChar(Name), Length(Name));
  A.FDataType := AttrDef.DataType;
  if Length(AttrDef.Parts) = 0 then
  begin
    if AttrDef.Value <> '' then
      A.InternalAppend(FOwnerDocument.CreateTextNode(AttrDef.Value));
  end
  else
    for I := 0 to High(AttrDef.Parts) do
      if AttrDef.Parts[I].IsRef then
        A.InternalAppend(FOwnerDocument.CreateEntityReference(AttrDef.Parts[I].Text))
      else
        A.InternalAppend(FOwnerDocument.CreateTextNode(AttrDef.Parts[I].Text));
  if nfLevel2 in FFlags then
  begin
    L := AttrDef.ColonPos + 1;
    if AttrDef.IsNamespaceDecl then
      Uri := stduri_xmlns
    else if L = 0 then
      Uri := ''
    else if Copy(Name, 1, L) = 'xml:' then
      Uri := stduri_xml
    else
      Uri := LookupNamespaceURI(Copy(Name, 1, L - 1));
    A.SetNSI(Uri, L);
  end;
  GetAttributes.SetNamedItem(A);
  Exclude(A.FFlags, nfSpecified);
end;

function TDOMElement.GetAttribute(const Name: DOMString): DOMString;
var
  I: LongWord;
begin
  if (FAttributes <> nil) and FAttributes.Find(Name, I) then
    Result := TDOMNode(FAttributes.FList[I]).NodeValue
  else
    Result := '';
end;

procedure TDOMElement.SetAttribute(const Name, Value: DOMString);
var
  I: LongWord;
  A: TDOMAttr;
begin
  Changing;
  if GetAttributes.Find(Name, I) then
    A := TDOMAttr(FAttributes.FList[I])
  else
  begin
    A := FOwnerDocument.CreateAttribute(Name);
    A.FParentNode := Self;
    FAttributes.FList.Insert(I, A);
  end;
  A.NodeValue := Value;
end;

procedure TDOMElement.RemoveAttribute(const Name: DOMString);
begin
  Changing;
  if FAttributes <> nil then
    FAttributes.InternalRemove(Name).Free;
end;

function TDOMElement.GetAttributeNode(const Name: DOMString): TDOMAttr;
begin
  if FAttributes = nil then
    Result := nil
  else
    Result := TDOMAttr(FAttributes.GetNamedItem(Name));
end;

function TDOMElement.SetAttributeNode(NewAttr: TDOMAttr): TDOMAttr;
begin
  Result := TDOMAttr(Attributes.SetNamedItem(NewAttr));
end;

function TDOMElement.RemoveAttributeNode(OldAttr: TDOMAttr): TDOMAttr;
var
  I: Integer;
begin
  Changing;
  Result := OldAttr;
  I := -1;
  if FAttributes <> nil then
    I := FAttributes.FList.IndexOf(OldAttr);
  if I < 0 then
    raise EDOMNotFound.Create('Element.RemoveAttributeNode');
  FAttributes.Delete(I);
end;

function TDOMElement.HasAttribute(const Name: DOMString): Boolean;
begin
  Result := GetAttributeNode(Name) <> nil;
end;

function TDOMElement.GetElementsByTagName(const Name: DOMString): TDOMNodeList;
begin
  Result := FOwnerDocument.GetElementList(Self, '', Name, False);
end;

function TDOMElement.GetAttributeNodeNS(const NsURI, ALocalName: DOMString): TDOMAttr;
begin
  if FAttributes = nil then
    Result := nil
  else
    Result := TDOMAttr(FAttributes.GetNamedItemNS(NsURI, ALocalName));
end;

function TDOMElement.GetAttributeNS(const NsURI, ALocalName: DOMString): DOMString;
var
  A: TDOMAttr;
begin
  A := GetAttributeNodeNS(NsURI, ALocalName);
  if A = nil then
    Result := ''
  else
    Result := A.NodeValue;
end;

procedure TDOMElement.SetAttributeNS(const NsURI, QualifiedName, Value: DOMString);
var
  I: LongWord;
  L, Ns: Integer;
  A: TDOMAttr;
begin
  Changing;
  L := FOwnerDocument.ValidateQName(NsURI, QualifiedName);
  if L < 0 then
    raise EDOMError.Create(-L, 'Element.SetAttributeNS');
  Ns := FOwnerDocument.IndexOfNS(NsURI, True);
  if TAttributeMap(Attributes).FindNS(Ns, Copy(QualifiedName, L + 1, MaxInt), I) then
  begin
    { the name may change: its place too }
    A := TDOMAttr(FAttributes.FList[I]);
    FAttributes.FList.Delete(I);
    A.FNSI.QName := FOwnerDocument.FNames.FindOrAdd(QualifiedName);
  end
  else
  begin
    A := FOwnerDocument.CreateAttributeBuf(DOMPChar(QualifiedName), Length(QualifiedName));
    A.FParentNode := Self;
  end;
  A.SetNSI(NsURI, L);
  FAttributes.Find(QualifiedName, I);
  FAttributes.FList.Insert(I, A);
  A.NodeValue := Value;
end;

procedure TDOMElement.RemoveAttributeNS(const NsURI, ALocalName: DOMString);
begin
  Changing;
  if FAttributes <> nil then
    TAttributeMap(FAttributes).InternalRemoveNS(NsURI, ALocalName).Free;
end;

function TDOMElement.SetAttributeNodeNS(NewAttr: TDOMAttr): TDOMAttr;
begin
  Result := TDOMAttr(Attributes.SetNamedItemNS(NewAttr));
end;

function TDOMElement.GetElementsByTagNameNS(const NsURI, ALocalName: DOMString): TDOMNodeList;
begin
  Result := FOwnerDocument.GetElementList(Self, NsURI, ALocalName, True);
end;

function TDOMElement.HasAttributeNS(const NsURI, ALocalName: DOMString): Boolean;
begin
  Result := GetAttributeNodeNS(NsURI, ALocalName) <> nil;
end;

{ ----- TDOMText, TDOMComment, TDOMCDATASection ----- }

function TDOMText.GetNodeType: Integer;
begin
  Result := TEXT_NODE;
end;

function TDOMText.GetNodeName: DOMString;
begin
  Result := '#text';
end;

procedure TDOMText.SetNodeValue(const AValue: DOMString);
begin
  inherited SetNodeValue(AValue);
  Exclude(FFlags, nfIgnorableWS);
end;

function TDOMText.CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode;
begin
  Result := ACloneOwner.CreateTextNode(FNodeValue);
end;

function TDOMText.SplitText(Offset: LongWord): TDOMText;
begin
  Changing;
  if Offset > Length then
    raise EDOMIndexSize.Create('Text.SplitText');
  Result := FOwnerDocument.CreateTextNodeBuf(DOMPChar(FNodeValue) + Offset, Length - Offset,
    nfIgnorableWS in FFlags);
  SetLength(FNodeValue, Offset);
  if FParentNode <> nil then
    FParentNode.InsertBefore(Result, FNextSibling);
end;

function TDOMText.IsElementContentWhitespace: Boolean;
begin
  Result := nfIgnorableWS in FFlags;
end;

function TDOMComment.GetNodeType: Integer;
begin
  Result := COMMENT_NODE;
end;

function TDOMComment.GetNodeName: DOMString;
begin
  Result := '#comment';
end;

function TDOMComment.CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode;
begin
  Result := ACloneOwner.CreateComment(FNodeValue);
end;

function TDOMCDATASection.GetNodeType: Integer;
begin
  Result := CDATA_SECTION_NODE;
end;

function TDOMCDATASection.GetNodeName: DOMString;
begin
  Result := '#cdata-section';
end;

function TDOMCDATASection.CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode;
begin
  Result := ACloneOwner.CreateCDATASection(FNodeValue);
end;

{ ----- TDOMDocumentType, TDOMNotation, TDOMEntity ----- }

function AddEntity(Entry: PHashItem; Arg: Pointer): Boolean;
var
  T: TDOMDocumentType;
  E: TDOMEntity;
begin
  T := TDOMDocumentType(Arg);
  E := TDOMEntity.Create(T.FOwnerDocument);
  E.FDecl := TEntityDecl(Entry^.Data);
  E.FBaseURI := E.FDecl.FURI;
  E.SetReadOnly(True);
  T.FEntities.SetNamedItem(E);
  Result := True;
end;

function AddNotation(Entry: PHashItem; Arg: Pointer): Boolean;
var
  T: TDOMDocumentType;
  N: TDOMNotation;
begin
  T := TDOMDocumentType(Arg);
  N := TDOMNotation.Create(T.FOwnerDocument);
  N.FDecl := TNotationDecl(Entry^.Data);
  N.FBaseURI := N.FDecl.FURI;
  N.SetReadOnly(True);
  T.FNotations.SetNamedItem(N);
  Result := True;
end;

constructor TDOMDocumentType.Create(AOwner: TDOMDocument; AModel: TDTDModel);
begin
  inherited Create(AOwner);
  FModel := AModel.Reference;
  FEntities := TDOMNamedNodeMap.Create(Self);
  FNotations := TDOMNamedNodeMap.Create(Self);
  FModel.Entities.ForEach(@AddEntity, Self);
  FModel.Notations.ForEach(@AddNotation, Self);
  SetReadOnly(True);
end;

destructor TDOMDocumentType.Destroy;
begin
  FEntities.Free;
  FNotations.Free;
  FModel.Release;
  inherited Destroy;
end;

function TDOMDocumentType.GetNodeType: Integer;
begin
  Result := DOCUMENT_TYPE_NODE;
end;

function TDOMDocumentType.GetNodeName: DOMString;
begin
  Result := FModel.FName;
end;

function TDOMDocumentType.GetPublicID: DOMString;
begin
  Result := FModel.FPublicID;
end;

function TDOMDocumentType.GetSystemID: DOMString;
begin
  Result := FModel.FSystemID;
end;

function TDOMDocumentType.GetInternalSubset: DOMString;
begin
  Result := FModel.FInternalSubset;
end;

function TDOMNotation.GetNodeType: Integer;
begin
  Result := NOTATION_NODE;
end;

function TDOMNotation.GetNodeName: DOMString;
begin
  Result := FDecl.FName;
end;

function TDOMNotation.GetPublicID: DOMString;
begin
  Result := FDecl.FPublicID;
end;

function TDOMNotation.GetSystemID: DOMString;
begin
  Result := FDecl.FSystemID;
end;

function TDOMNotation.CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode;
begin
  Result := TDOMNotation.Create(ACloneOwner);
  TDOMNotation(Result).FDecl := FDecl;
end;

function TDOMEntity.GetNodeType: Integer;
begin
  Result := ENTITY_NODE;
end;

function TDOMEntity.GetNodeName: DOMString;
begin
  Result := FDecl.FName;
end;

function TDOMEntity.GetPublicID: DOMString;
begin
  Result := FDecl.FPublicID;
end;

function TDOMEntity.GetSystemID: DOMString;
begin
  Result := FDecl.FSystemID;
end;

function TDOMEntity.GetNotationName: DOMString;
begin
  Result := FDecl.FNotationName;
end;

function TDOMEntity.CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode;
begin
  Result := TDOMEntity.Create(ACloneOwner);
  TDOMEntity(Result).FDecl := FDecl;
  if Deep then
    CloneChildren(Result, ACloneOwner);
  Result.SetReadOnly(True);
end;

{ ----- TDOMEntityReference, TDOMProcessingInstruction ----- }

function TDOMEntityReference.GetNodeType: Integer;
begin
  Result := ENTITY_REFERENCE_NODE;
end;

function TDOMEntityReference.GetNodeName: DOMString;
begin
  Result := FName;
end;

{ (its children come from the entity) }
function TDOMEntityReference.CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode;
begin
  Result := ACloneOwner.CreateEntityReference(FName);
end;

function TDOMProcessingInstruction.GetNodeType: Integer;
begin
  Result := PROCESSING_INSTRUCTION_NODE;
end;

function TDOMProcessingInstruction.GetNodeName: DOMString;
begin
  Result := FTarget;
end;

function TDOMProcessingInstruction.GetNodeValue: DOMString;
begin
  Result := FNodeValue;
end;

procedure TDOMProcessingInstruction.SetNodeValue(const AValue: DOMString);
begin
  Changing;
  FNodeValue := AValue;
end;

function TDOMProcessingInstruction.CloneNode(Deep: Boolean; ACloneOwner: TDOMDocument): TDOMNode;
begin
  Result := ACloneOwner.CreateProcessingInstruction(FTarget, FNodeValue);
end;

end.
