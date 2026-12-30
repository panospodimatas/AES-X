{ Classes' second part (the interface, in its first type section): collections, a stream of bytes, a
  thread-safe list, TInterfacedPersistent, and the filers that write components and their published
  properties to a stream and read them back (Delphi's and Free Pascal's binary format, 'TPF0').
  Written from Delphi's and Free Pascal's documentation; Free Pascal 3.2.2 is the reference its tests
  are checked against. }

  { A collection's item: its own published properties, its place in the collection }
  TCollectionItem = class(TPersistent)
  private
    FCollection: TCollection;
    FID: Integer;
    FUpdateCount: Integer;
    function GetIndex: Integer;
  protected
    procedure SetCollection(Value: TCollection); virtual;
    procedure Changed(AllItems: Boolean);
    function GetOwner: TPersistent; override;
    function GetDisplayName: string; virtual;
    procedure SetIndex(Value: Integer); virtual;
    procedure SetDisplayName(const Value: string); virtual;
    property UpdateCount: Integer read FUpdateCount;
  public
    constructor Create(ACollection: TCollection); virtual;
    destructor Destroy; override;
    function GetNamePath: string; override;
    property Collection: TCollection read FCollection write SetCollection;
    property ID: Integer read FID;
    property Index: Integer read GetIndex write SetIndex;
    property DisplayName: string read GetDisplayName write SetDisplayName;
  end;

  TCollectionEnumerator = class
  private
    FCollection: TCollection;
    FPosition: Integer;
  public
    constructor Create(ACollection: TCollection);
    function GetCurrent: TCollectionItem;
    function MoveNext: Boolean;
    property Current: TCollectionItem read GetCurrent;
  end;

  TCollectionItemClass = class of TCollectionItem;
  TCollectionNotification = (cnAdded, cnExtracting, cnDeleting);
  TCollectionSortCompare = function(Item1, Item2: TCollectionItem): Integer;

  { Items of one class, made by Add, freed by the collection }
  TCollection = class(TPersistent)
  private
    FItemClass: TCollectionItemClass;
    FItems: TList;
    FUpdateCount: Integer;
    FNextID: Integer;
    FPropName: string;
    function GetCount: Integer;
    function GetPropName: string;
    procedure InsertItem(Item: TCollectionItem);
    procedure RemoveItem(Item: TCollectionItem);
    procedure DoClear;
  protected
    procedure Changed;
    function GetItem(Index: Integer): TCollectionItem;
    procedure SetItem(Index: Integer; Value: TCollectionItem);
    procedure SetItemName(Item: TCollectionItem); virtual;
    procedure SetPropName; virtual;
    procedure Update(Item: TCollectionItem); virtual;
    procedure Notify(Item: TCollectionItem; Action: TCollectionNotification); virtual;
    property PropName: string read GetPropName write FPropName;
    property UpdateCount: Integer read FUpdateCount;
  public
    constructor Create(AItemClass: TCollectionItemClass);
    destructor Destroy; override;
    function Owner: TPersistent;
    function Add: TCollectionItem;
    procedure Assign(Source: TPersistent); override;
    procedure BeginUpdate; virtual;
    procedure Clear;
    procedure EndUpdate; virtual;
    procedure Delete(Index: Integer);
    function GetEnumerator: TCollectionEnumerator;
    function GetNamePath: string; override;
    function Insert(Index: Integer): TCollectionItem;
    function FindItemID(ID: Integer): TCollectionItem;
    procedure Exchange(const Index1, Index2: Integer);
    procedure Move(const Index1, Index2: Integer);
    procedure Sort(const Compare: TCollectionSortCompare);
    property Count: Integer read GetCount;
    property ItemClass: TCollectionItemClass read FItemClass;
    property Items[Index: Integer]: TCollectionItem read GetItem write SetItem;
  end;

  { A collection with an owner (a component's published collection: its name path through it) }
  TOwnedCollection = class(TCollection)
  private
    FOwner: TPersistent;
  protected
    function GetOwner: TPersistent; override;
  public
    constructor Create(AOwner: TPersistent; AItemClass: TCollectionItemClass);
  end;

  { A memory stream on an array of bytes: Bytes (at least Size of them) }
  TBytesStream = class(TMemoryStream)
  private
    function GetBytes: TBytes;
  public
    constructor Create; overload;
    constructor Create(const ABytes: TBytes); overload;
    property Bytes: TBytes read GetBytes;
  end;

  { (Free Pascal's: the bytes as they are) }
  TRawByteStringStream = class(TBytesStream)
  public
    constructor Create(const AData: RawByteString = ''); overload;
    function DataString: RawByteString;
    function ReadString(Count: Longint): RawByteString;
    procedure WriteString(const AString: RawByteString);
  end;

  { A stream over another one, Source (freed with it when SourceOwner): base64's and zstream's streams are }
  TOwnerStream = class(TStream)
  protected
    FOwner: Boolean;
    FSource: TStream;
  public
    constructor Create(ASource: TStream);
    destructor Destroy; override;
    property Source: TStream read FSource;
    property SourceOwner: Boolean read FOwner write FOwner;
  end;

  { A stream over a SysUtils file handle (FileOpen's, FileCreate's, a pipe's), read and written with FileRead and
    FileWrite; the handle stays open when the stream goes. (Free Pascal's TFileStream descends from it; ours
    keeps its own file and doesn't.) }
  THandleStream = class(TStream)
  private
    FHandle: THandle;
  protected
    procedure SetSize(const NewSize: Int64); override;
  public
    constructor Create(AHandle: THandle);
    function Read(var Buffer; Count: Longint): Longint; override;
    function Write(const Buffer; Count: Longint): Longint; override;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; override;
    property Handle: THandle read FHandle;
  end;

  { A list for threads: LockList, then UnlockList (Add and Remove lock it themselves) }
  TThreadList = class
  private
    FList: TList;
    FDuplicates: TDuplicates;
    FLock: TRTLCriticalSection;
  public
    constructor Create;
    destructor Destroy; override;
    procedure Add(Item: Pointer);
    procedure Clear;
    function LockList: TList;
    procedure Remove(Item: Pointer);
    procedure UnlockList;
    property Duplicates: TDuplicates read FDuplicates write FDuplicates;
  end;

  { A list of interfaces, each counted while it is in it; it locks itself }
  IInterfaceList = interface
    ['{285DEA8A-B865-11D1-AAA7-00C04FB17A72}']
    function Get(I: Integer): IUnknown;
    function GetCapacity: Integer;
    function GetCount: Integer;
    procedure Put(I: Integer; Item: IUnknown);
    procedure SetCapacity(NewCapacity: Integer);
    procedure SetCount(NewCount: Integer);
    procedure Clear;
    procedure Delete(Index: Integer);
    procedure Exchange(Index1, Index2: Integer);
    function First: IUnknown;
    function IndexOf(const Item: IUnknown): Integer;
    function Add(Item: IUnknown): Integer;
    procedure Insert(I: Integer; Item: IUnknown);
    function Last: IUnknown;
    function Remove(Item: IUnknown): Integer;
    procedure Lock;
    procedure Unlock;
    property Capacity: Integer read GetCapacity write SetCapacity;
    property Count: Integer read GetCount write SetCount;
    property Items[Index: Integer]: IUnknown read Get write Put; default;
  end;

  TInterfaceList = class;

  TInterfaceListEnumerator = class
  private
    FList: TInterfaceList;
    FPosition: Integer;
  public
    constructor Create(AList: TInterfaceList);
    function GetCurrent: IUnknown;
    function MoveNext: Boolean;
    property Current: IUnknown read GetCurrent;
  end;

  TInterfaceList = class(TInterfacedObject, IInterfaceList)
  private
    FItems: array of IUnknown;
    FCount: Integer;
    FLock: TRTLCriticalSection;
    procedure CheckIndex(I, Limit: Integer);
    procedure Grow;
  protected
    function Get(I: Integer): IUnknown;
    function GetCapacity: Integer;
    function GetCount: Integer;
    procedure Put(I: Integer; Item: IUnknown);
    procedure SetCapacity(NewCapacity: Integer);
    procedure SetCount(NewCount: Integer);
  public
    constructor Create;
    destructor Destroy; override;
    procedure Clear;
    procedure Delete(Index: Integer);
    procedure Exchange(Index1, Index2: Integer);
    function First: IUnknown;
    function GetEnumerator: TInterfaceListEnumerator;
    function IndexOf(const Item: IUnknown): Integer;
    function Add(Item: IUnknown): Integer;
    procedure Insert(I: Integer; Item: IUnknown);
    function Last: IUnknown;
    function Remove(Item: IUnknown): Integer;
    procedure Lock;
    procedure Unlock;
    function Expand: TInterfaceList;
    property Capacity: Integer read GetCapacity write SetCapacity;
    property Count: Integer read GetCount write SetCount;
    property Items[Index: Integer]: IUnknown read Get write Put; default;
  end;

  { A persistent object with an interface, counted by its owner's (not freed by its count) }
  TInterfacedPersistent = class(TPersistent, IInterface)
  private
    FOwnerInterface: IInterface;
  public
    function _AddRef: Integer;
    function _Release: Integer;
    function QueryInterface(const IID: TGUID; out Obj): HResult; virtual;
    procedure AfterConstruction; override;
  end;

  { the binary format's values }
  TValueType = (vaNull, vaList, vaInt8, vaInt16, vaInt32, vaExtended, vaString, vaIdent, vaFalse, vaTrue,
    vaBinary, vaSet, vaLString, vaNil, vaCollection, vaSingle, vaCurrency, vaDate, vaWString, vaInt64,
    vaUTF8String, vaUString, vaQWord);
  TFilerFlag = (ffInherited, ffChildPos, ffInline);
  TFilerFlags = set of TFilerFlag;
  TReaderProc = procedure(Reader: TReader) of object;
  TWriterProc = procedure(Writer: TWriter) of object;
  TStreamProc = procedure(Stream: TStream) of object;

  TFiler = class(TObject)
  private
    FRoot: TComponent;
    FLookupRoot: TComponent;
    FAncestor: TPersistent;
    FIgnoreChildren: Boolean;
  protected
    FStream: TStream;
    procedure SetRoot(ARoot: TComponent); virtual;
  public
    constructor Create(Stream: TStream; BufSize: Integer);
    procedure DefineProperty(const Name: string; ReadData: TReaderProc; WriteData: TWriterProc;
      HasData: Boolean); virtual; abstract;
    procedure DefineBinaryProperty(const Name: string; ReadData, WriteData: TStreamProc;
      HasData: Boolean); virtual; abstract;
    procedure FlushBuffer; virtual;
    property Root: TComponent read FRoot write SetRoot;
    property LookupRoot: TComponent read FLookupRoot;
    property Ancestor: TPersistent read FAncestor write FAncestor;
    property IgnoreChildren: Boolean read FIgnoreChildren write FIgnoreChildren;
  end;

  { Writes values, and components with their published properties, in the binary format }
  TWriter = class(TFiler)
  private
    FPropPath: string;
    FCurrentPos: Integer;
    procedure WriteValue(Value: TValueType);
    procedure WriteStr(const Value: string);
    procedure WriteBytes(const Buffer; Count: Longint);
    procedure WriteLE(const Buffer; Count: Longint);   { a number, little-endian (the stream format's) }
  public
    procedure DefineProperty(const Name: string; ReadData: TReaderProc; WriteData: TWriterProc;
      HasData: Boolean); override;
    procedure DefineBinaryProperty(const Name: string; ReadData, WriteData: TStreamProc;
      HasData: Boolean); override;
    procedure Write(const Buffer; Count: Longint); virtual;
    procedure WriteBoolean(Value: Boolean);
    procedure WriteChar(Value: Char);
    procedure WriteCollection(Value: TCollection);
    procedure WriteComponent(Component: TComponent);
    procedure WriteComponentData(Instance: TComponent);
    procedure WriteChildren(Component: TComponent);
    procedure WriteDescendent(ARoot: TComponent; AAncestor: TComponent);
    procedure WriteFloat(const Value: Extended);
    procedure WriteSingle(const Value: Single);
    procedure WriteCurrency(const Value: Currency);
    procedure WriteDate(const Value: TDateTime);
    procedure WriteIdent(const Ident: string);
    procedure WriteInteger(Value: LongInt); overload;
    procedure WriteInteger(Value: Int64); overload;
    procedure WriteSet(Value: LongInt; SetType: Pointer);
    procedure WriteListBegin;
    procedure WriteListEnd;
    procedure WriteSignature;
    procedure WriteRootComponent(ARoot: TComponent);
    procedure WriteProperties(Instance: TPersistent);
    procedure WriteProperty(Instance: TPersistent; PropInfo: Pointer);
    procedure WriteString(const Value: string);
    procedure WriteWideString(const Value: WideString);
    procedure WriteUnicodeString(const Value: UnicodeString);
  end;

  { Reads what TWriter wrote: values, and components (their classes registered, RegisterClass) }
  TReader = class(TFiler)
  private
    FOwner: TComponent;
    FParent: TComponent;
    FPropName: string;
    FLoaded: TList;
    FFixups: TList;
    function ReadByte: Byte;
    function ReadStr: string;
    function ReadWord: Word;
    function ReadDWord: LongWord;
    function ReadQWord: QWord;
    procedure SkipBytes(Count: Int64);
    procedure ResolveFixups;
  protected
    procedure ReadProperty(AInstance: TPersistent);
    procedure ReadPropValue(Instance: TPersistent; PropInfo: Pointer);
    property PropName: string read FPropName;
  public
    destructor Destroy; override;
    procedure CheckValue(Value: TValueType);
    procedure DefineProperty(const Name: string; AReadData: TReaderProc; WriteData: TWriterProc;
      HasData: Boolean); override;
    procedure DefineBinaryProperty(const Name: string; AReadData, WriteData: TStreamProc;
      HasData: Boolean); override;
    function EndOfList: Boolean;
    function NextValue: TValueType;
    procedure Read(var Buf; Count: LongInt); virtual;
    procedure ReadLE(var Buf; Count: LongInt);          { a number, little-endian (the stream format's) }
    function ReadBoolean: Boolean;
    function ReadChar: Char;
    procedure ReadCollection(Collection: TCollection);
    function ReadComponent(Component: TComponent): TComponent;
    procedure ReadData(Instance: TComponent);
    function ReadFloat: Extended;
    function ReadSingle: Single;
    function ReadDate: TDateTime;
    function ReadCurrency: Currency;
    function ReadIdent: string;
    function ReadInteger: LongInt;
    function ReadInt64: Int64;
    function ReadSet(EnumType: Pointer): Integer;
    procedure ReadListBegin;
    procedure ReadListEnd;
    function ReadRootComponent(ARoot: TComponent): TComponent;
    procedure ReadSignature;
    function ReadString: string;
    function ReadWideString: WideString;
    function ReadUnicodeString: UnicodeString;
    function ReadValue: TValueType;
    procedure SkipValue;
    property Owner: TComponent read FOwner write FOwner;
    property Parent: TComponent read FParent write FParent;
  end;

  TPersistentClass = class of TPersistent;
  EFilerError = class(EStreamError);
  EClassNotFound = class(EFilerError);
  EMethodNotFound = class(EFilerError);
  EInvalidImage = class(EFilerError);

  { What the user can do, for whatever has it as a target (a data link, say) }
  TBasicAction = class(TComponent)
  private
    FActionComponent: TComponent;
    FOnExecute: TNotifyEvent;
    FOnUpdate: TNotifyEvent;
  public
    function HandlesTarget(Target: TObject): Boolean; virtual;
    procedure UpdateTarget(Target: TObject); virtual;
    procedure ExecuteTarget(Target: TObject); virtual;
    function Execute: Boolean; virtual;
    function Update: Boolean; virtual;
    { AESXCL's, a TAction's }
    function NPHandle: Pointer; virtual;
    property ActionComponent: TComponent read FActionComponent write FActionComponent;
    property OnExecute: TNotifyEvent read FOnExecute write FOnExecute;
    property OnUpdate: TNotifyEvent read FOnUpdate write FOnUpdate;
  end;

  { Components without a form, for all the program's units: a .xfm's as a form's (object DM: TDM), bound by the
    compiler; Application.CreateForm makes it, or the program }
  TDataModule = class(TComponent)
  private
    FOnCreate: TNotifyEvent;
    FOnDestroy: TNotifyEvent;
    FOldCreateOrder: Boolean;
  protected
    procedure DoCreate; virtual;
    procedure DoDestroy; virtual;
  public
    { AESXCL's form its components are on (never shown); Forms' }
    NPForm: Pointer;
    constructor Create(AOwner: TComponent); override;
    { without its .xfm }
    constructor CreateNew(AOwner: TComponent; Dummy: Integer = 0); virtual;
    destructor Destroy; override;
    procedure AfterConstruction; override;
    procedure BeforeDestruction; override;
    { kept: OnCreate comes after the constructor, always }
    property OldCreateOrder: Boolean read FOldCreateOrder write FOldCreateOrder;
    property OnCreate: TNotifyEvent read FOnCreate write FOnCreate;
    property OnDestroy: TNotifyEvent read FOnDestroy write FOnDestroy;
  end;

  { how text sits in its column or control }
  TAlignment = (taLeftJustify, taRightJustify, taCenter);

var
  { Forms': a data module's components from its .xfm; the form they are on freed }
  NPModuleMade: procedure(M: TDataModule) = nil;
  NPModuleGone: procedure(M: TDataModule) = nil;
  { a program's own way to show an exception that a component handles itself }
  ApplicationHandleException: procedure(Sender: TObject) of object;

const
  { the binary format's first four bytes }
  FilerSignature: array[1..4] of Char = 'TPF0';

{ the classes ReadComponent makes by their names }
procedure RegisterClass(AClass: TPersistentClass);
procedure RegisterClasses(const AClasses: array of TPersistentClass);
procedure UnRegisterClass(AClass: TPersistentClass);
procedure UnRegisterClasses(const AClasses: array of TPersistentClass);
function FindClass(const ClassName: string): TPersistentClass;
function GetClass(const AClassName: string): TPersistentClass;
