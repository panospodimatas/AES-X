unit Classes;
{ gxPascal's Classes: lists, string lists, streams, TPersistent, TComponent, threads; collections,
  TBytesStream, TThreadList, TInterfacedPersistent, and components in Free Pascal's and Delphi's binary
  format (TReader, TWriter, RegisterClass) in classesx.inc. Written from Delphi's and Free Pascal's
  documentation. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Types;

const
  { the old Seek's, a Word }
  soFromBeginning = 0;
  soFromCurrent = 1;
  soFromEnd = 2;

type
  { (Free Pascal's Classes has these, too) }
  TPoint = Types.TPoint;
  TRect = Types.TRect;
  TSmallPoint = Types.TSmallPoint;

  EListError = SysUtils.EListError;
  EStringListError = SysUtils.EStringListError;
  EStreamError = SysUtils.EStreamError;
  EFOpenError = SysUtils.EFOpenError;
  EFCreateError = SysUtils.EFCreateError;
  EReadError = SysUtils.EReadError;
  EWriteError = SysUtils.EWriteError;

  TNotifyEvent = procedure(Sender: TObject) of object;
  { the keys and mouse buttons held as a key or mouse event happens (Delphi's, from Classes) }
  TShiftStateItem = (ssShift, ssAlt, ssCtrl, ssLeft, ssRight, ssMiddle, ssDouble, ssTouch, ssPen, ssCommand, ssHorizontal);
  TShiftState = set of TShiftStateItem;
  TDuplicates = (dupIgnore, dupAccept, dupError);
  TSeekOrigin = (soBeginning, soCurrent, soEnd);
  TListSortCompare = function(Item1, Item2: Pointer): Integer;
  TListNotification = (lnAdded, lnExtracted, lnDeleted);

  { A list of pointers }
  TList = class;
  TListEnumerator = class;

  TList = class(TObject)
  private
    FList: array of Pointer;
    FCount: Integer;
    function Get(Index: Integer): Pointer;
    procedure Put(Index: Integer; Item: Pointer);
    procedure SetCount(NewCount: Integer);
    function GetCapacity: Integer;
    procedure SetCapacity(NewCapacity: Integer);
    procedure DeleteAt(Index: Integer);
  protected
    procedure Error(const Msg: string; Data: Integer);
    procedure Notify(Ptr: Pointer; Action: TListNotification); virtual;
  public
    destructor Destroy; override;
    function Add(Item: Pointer): Integer;
    procedure Insert(Index: Integer; Item: Pointer);
    procedure Delete(Index: Integer);
    function Remove(Item: Pointer): Integer;
    function Extract(Item: Pointer): Pointer;
    function IndexOf(Item: Pointer): Integer;
    procedure Clear; virtual;
    procedure Exchange(Index1, Index2: Integer);
    procedure Move(CurIndex, NewIndex: Integer);
    function First: Pointer;
    function Last: Pointer;
    procedure Pack;
    procedure Sort(Compare: TListSortCompare);
    function GetEnumerator: TListEnumerator;
    property Count: Integer read FCount write SetCount;
    property Capacity: Integer read GetCapacity write SetCapacity;
    property Items[Index: Integer]: Pointer read Get write Put; default;
  end;

  { Free Pascal's list without notices: a TList here }
  TFPList = class(TList)
  end;

  { for P in List: its items }
  TListEnumerator = class(TObject)
  private
    FList: TList;
    FIndex: Integer;
    function GetCurrent: Pointer;
  public
    constructor Create(AList: TList);
    function MoveNext: Boolean;
    property Current: Pointer read GetCurrent;
  end;

  TStrings = class;
  TStringsEnumerator = class;

  TFiler = class;
  TReader = class;
  TWriter = class;
  TComponent = class;
  TCollection = class;

  { Persistent objects: Assign copies one into another; their published properties a filer's }
  TPersistent = class(TObject)
  protected
    procedure AssignTo(Dest: TPersistent); virtual;
    procedure DefineProperties(Filer: TFiler); virtual;
    function GetOwner: TPersistent; virtual;
  public
    procedure Assign(Source: TPersistent); virtual;
    function GetNamePath: string; virtual;
  end;

  TStream = class;

  { Strings, each maybe with an object; Name=Value pairs }
  TStrings = class(TPersistent)
  private
    FDelimiter: Char;
    FQuoteChar: Char;
    FNameValueSeparator: Char;
    FUpdateCount: Integer;
    function GetName(Index: Integer): string;
    function GetValue(const Name: string): string;
    procedure SetValue(const Name, Value: string);
    function GetValueFromIndex(Index: Integer): string;
    function GetCommaText: string;
    procedure SetCommaText(const Value: string);
    function GetDelimitedText: string;
    procedure SetDelimitedText(const Value: string);
  protected
    function Get(Index: Integer): string; virtual; abstract;
    function GetCount: Integer; virtual; abstract;
    function GetObject(Index: Integer): TObject; virtual;
    procedure Put(Index: Integer; const S: string); virtual;
    procedure PutObject(Index: Integer; AObject: TObject); virtual;
    function GetTextStr: string; virtual;
    procedure SetTextStr(const Value: string); virtual;
    { Updating: the first BeginUpdate; not: the last EndUpdate }
    procedure SetUpdateState(Updating: Boolean); virtual;
    property UpdateCount: Integer read FUpdateCount;
    procedure Error(const Msg: string; Data: Integer);
  public
    constructor Create;
    { A line's name and value; without the separator all of it is the value }
    procedure GetNameValue(Index: Integer; out AName, AValue: string);
    function Add(const S: string): Integer; virtual;
    function AddObject(const S: string; AObject: TObject): Integer; virtual;
    function AddPair(const Name, Value: string): TStrings;
    procedure AddStrings(Strings: TStrings); virtual;
    procedure Append(const S: string);
    procedure Assign(Source: TPersistent); override;
    procedure BeginUpdate;
    procedure EndUpdate;
    procedure Clear; virtual; abstract;
    procedure Delete(Index: Integer); virtual; abstract;
    procedure Insert(Index: Integer; const S: string); virtual; abstract;
    procedure InsertObject(Index: Integer; const S: string; AObject: TObject); virtual;
    procedure Exchange(Index1, Index2: Integer); virtual;
    procedure Move(CurIndex, NewIndex: Integer); virtual;
    function IndexOf(const S: string): Integer; virtual;
    function IndexOfName(const Name: string): Integer; virtual;
    function IndexOfObject(AObject: TObject): Integer; virtual;
    function Equals(Strings: TStrings): Boolean;
    procedure LoadFromFile(const FileName: string); virtual;
    procedure SaveToFile(const FileName: string); virtual;
    procedure LoadFromStream(Stream: TStream); virtual;
    procedure SaveToStream(Stream: TStream); virtual;
    property Count: Integer read GetCount;
    function GetEnumerator: TStringsEnumerator;
    property Strings[Index: Integer]: string read Get write Put; default;
    property Objects[Index: Integer]: TObject read GetObject write PutObject;
    property Names[Index: Integer]: string read GetName;
    property Values[const Name: string]: string read GetValue write SetValue;
    property ValueFromIndex[Index: Integer]: string read GetValueFromIndex;
    property Text: string read GetTextStr write SetTextStr;
    property CommaText: string read GetCommaText write SetCommaText;
    property DelimitedText: string read GetDelimitedText write SetDelimitedText;
    property Delimiter: Char read FDelimiter write FDelimiter;
    property QuoteChar: Char read FQuoteChar write FQuoteChar;
    property NameValueSeparator: Char read FNameValueSeparator write FNameValueSeparator;
  end;

  TStringItem = record
    FString: string;
    FObject: TObject;
  end;

  { for S in Strings: its strings }
  TStringsEnumerator = class(TObject)
  private
    FStrings: TStrings;
    FIndex: Integer;
    function GetCurrent: string;
  public
    constructor Create(AStrings: TStrings);
    function MoveNext: Boolean;
    property Current: string read GetCurrent;
  end;

  TStringList = class;
  TStringListSortCompare = function(List: TStringList; Index1, Index2: Integer): Integer;

  TStringList = class(TStrings)
  private
    FList: array of TStringItem;
    FCount: Integer;
    FSorted: Boolean;
    FDuplicates: TDuplicates;
    FCaseSensitive: Boolean;
    FOwnsObjects: Boolean;
    FOnChange: TNotifyEvent;
    FOnChanging: TNotifyEvent;
    procedure SetSorted(Value: Boolean);
    procedure SetCaseSensitive(Value: Boolean);
    procedure QuickSort(L, R: Integer; Compare: TStringListSortCompare);
    procedure Grow;
  protected
    function Get(Index: Integer): string; override;
    function GetCount: Integer; override;
    function GetObject(Index: Integer): TObject; override;
    procedure Put(Index: Integer; const S: string); override;
    procedure PutObject(Index: Integer; AObject: TObject); override;
    procedure Changed; virtual;
    procedure Changing; virtual;
    procedure SetUpdateState(Updating: Boolean); override;
    function CompareStrings(const S1, S2: string): Integer; virtual;
  public
    constructor Create; overload;
    constructor Create(OwnsObjects: Boolean); overload;
    destructor Destroy; override;
    function Add(const S: string): Integer; override;
    function AddObject(const S: string; AObject: TObject): Integer; override;
    procedure Clear; override;
    procedure Delete(Index: Integer); override;
    procedure Exchange(Index1, Index2: Integer); override;
    function Find(const S: string; var Index: Integer): Boolean; virtual;
    function IndexOf(const S: string): Integer; override;
    procedure Insert(Index: Integer; const S: string); override;
    procedure InsertObject(Index: Integer; const S: string; AObject: TObject); override;
    procedure Sort; virtual;
    procedure CustomSort(Compare: TStringListSortCompare); virtual;
    property Duplicates: TDuplicates read FDuplicates write FDuplicates;
    property Sorted: Boolean read FSorted write SetSorted;
    property CaseSensitive: Boolean read FCaseSensitive write SetCaseSensitive;
    property OwnsObjects: Boolean read FOwnsObjects write FOwnsObjects;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
    property OnChanging: TNotifyEvent read FOnChanging write FOnChanging;
  end;

  { Streams }
  TStream = class(TObject)
  private
    function GetPosition: Int64;
    procedure SetPosition(const Pos: Int64);
  protected
    function GetSize: Int64; virtual;
    procedure SetSize(const NewSize: Int64); virtual;
  public
    function Read(var Buffer; Count: Longint): Longint; virtual; abstract;
    function Write(const Buffer; Count: Longint): Longint; virtual; abstract;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; virtual; abstract; overload;
    { soFromBeginning, soFromCurrent, soFromEnd }
    function Seek(Offset: Longint; Origin: Word): Longint; overload;
    { All of Count, in as many Reads or Writes as it takes (a pipe or a socket gives what it has), or an error }
    procedure ReadBuffer(var Buffer; Count: Longint);
    procedure WriteBuffer(const Buffer; Count: Longint);
    { Count 0: Source from its start to its end }
    function CopyFrom(Source: TStream; Count: Int64): Int64;
    { numbers as this CPU has them in memory (Free Pascal's) }
    function ReadByte: Byte;
    function ReadWord: Word;
    function ReadDWord: Cardinal;
    function ReadQWord: QWord;
    procedure WriteByte(B: Byte);
    procedure WriteWord(W: Word);
    procedure WriteDWord(D: Cardinal);
    procedure WriteQWord(Q: QWord);
    function ReadAnsiString: string;
    procedure WriteAnsiString(const S: string);
    { a component, its published properties and its children, in the binary format (TWriter's) }
    procedure WriteComponent(Instance: TComponent);
    procedure WriteDescendent(Instance, Ancestor: TComponent);
    function ReadComponent(Instance: TComponent): TComponent;
    property Position: Int64 read GetPosition write SetPosition;
    property Size: Int64 read GetSize write SetSize;
  end;

  TFileStream = class(TStream)
  private
    FFile: file;
    FFileName: string;
  public
    constructor Create(const AFileName: string; Mode: Word);
    destructor Destroy; override;
    function Read(var Buffer; Count: Longint): Longint; override;
    function Write(const Buffer; Count: Longint): Longint; override;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; override;
    property FileName: string read FFileName;
  end;

  { a stream that is in memory: a descendant's, which tells where with SetPointer }
  TCustomMemoryStream = class(TStream)
  private
    FMemory: Pointer;
    FSize: Int64;
    FPosition: Int64;
  protected
    function GetSize: Int64; override;
    procedure SetPointer(Ptr: Pointer; const ASize: Int64);
  public
    function Read(var Buffer; Count: Longint): Longint; override;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; override;
    procedure SaveToStream(Stream: TStream);
    procedure SaveToFile(const FileName: string);
    property Memory: Pointer read FMemory;
  end;

  TMemoryStream = class(TCustomMemoryStream)
  private
    FData: array of Byte;
    procedure Resize(const ASize: Int64);
  protected
    procedure SetSize(const NewSize: Int64); override;
  public
    function Write(const Buffer; Count: Longint): Longint; override;
    procedure Clear;
    procedure LoadFromStream(Stream: TStream);
    procedure LoadFromFile(const FileName: string);
  end;

  TStringStream = class(TMemoryStream)
  private
    function GetDataString: string;
  public
    constructor Create(const AString: string = '');
    function ReadString(Count: Longint): string;
    procedure WriteString(const AString: string);
    property DataString: string read GetDataString;
  end;

  { Components: an owner frees what it owns }
  TComponentName = string;
  TOperation = (opInsert, opRemove);
  TComponentStateItem = (csLoading, csReading, csWriting, csDestroying, csDesigning, csAncestor, csUpdating,
    csFixups, csFreeNotification, csInline, csDesignInstance);
  TComponentState = set of TComponentStateItem;
  TComponentStyleItem = (csInheritable, csCheckPropAvail, csSubComponent, csTransient);
  TComponentStyle = set of TComponentStyleItem;
  TGetChildProc = procedure(Child: TComponent) of object;

  TComponent = class(TPersistent, IInterface)
  private
    FOwner: TComponent;
    FName: TComponentName;
    FTag: NativeInt;
    FComponents: TList;
    FFreeNotifies: TList;
    FComponentState: TComponentState;
    FComponentStyle: TComponentStyle;
    function GetComponent(Index: Integer): TComponent;
    function GetComponentCount: Integer;
    function GetComponentIndex: Integer;
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); virtual;
    procedure SetName(const NewName: TComponentName); virtual;
    { streaming's (TWriter, TReader) }
    procedure GetChildren(Proc: TGetChildProc; Root: TComponent); virtual;
    function GetChildOwner: TComponent; virtual;
    function GetChildParent: TComponent; virtual;
    function GetOwner: TPersistent; override;
    procedure Loaded; virtual;
    procedure ReadState(Reader: TReader); virtual;
    procedure WriteState(Writer: TWriter); virtual;
    procedure SetChildOrder(Child: TComponent; Order: Integer); virtual;
    procedure SetParentComponent(Value: TComponent); virtual;
    { a component that has interfaces is not freed by them }
    function QueryInterface(const IID: TGUID; out Obj): HRESULT; virtual;
    function _AddRef: Integer;
    function _Release: Integer;
  public
    constructor Create(AOwner: TComponent); virtual;
    destructor Destroy; override;
    procedure DestroyComponents;
    function FindComponent(const AName: string): TComponent;
    procedure FreeNotification(AComponent: TComponent);
    procedure RemoveFreeNotification(AComponent: TComponent);
    procedure InsertComponent(AComponent: TComponent);
    procedure RemoveComponent(AComponent: TComponent);
    procedure BeforeDestruction; override;
    function GetNamePath: string; override;
    function GetParentComponent: TComponent; virtual;
    function HasParent: Boolean; virtual;
    procedure SetSubComponent(IsSubComponent: Boolean);
    property Components[Index: Integer]: TComponent read GetComponent;
    property ComponentCount: Integer read GetComponentCount;
    property ComponentIndex: Integer read GetComponentIndex;
    property ComponentState: TComponentState read FComponentState;
    property ComponentStyle: TComponentStyle read FComponentStyle;
    property Owner: TComponent read FOwner;
  published
    property Name: TComponentName read FName write SetName stored False;
    property Tag: NativeInt read FTag write FTag default 0;
  end;

  TComponentClass = class of TComponent;

  { Threads: Execute runs in a thread of its own; Synchronize and Queue hand a method to the
    main thread, which runs them in CheckSynchronize (WaitFor's, a form's main loop's, the
    program's own) }
  TThreadMethod = procedure of object;
  TThreadProcedure = reference to procedure;
  TThreadPriority = (tpIdle, tpLowest, tpLower, tpNormal, tpHigher, tpHighest, tpTimeCritical);
  EThread = class(Exception);
  { a parser's (TParser's, jsonscanner's) }
  EParserError = class(Exception);

  TThread = class
  private
    FHandle: TThreadID;
    FThreadID: TThreadID;
    FCreateSuspended: Boolean;
    FStarted: Boolean;
    FTerminated: Boolean;
    FFinished: Boolean;
    FFreeOnTerminate: Boolean;
    FReturnValue: Integer;
    FPriority: TThreadPriority;
    FOnTerminate: TNotifyEvent;
    FFatalException: TObject;
    procedure CallOnTerminate;
    function GetSuspended: Boolean;
  protected
    procedure Execute; virtual; abstract;
    procedure DoTerminate; virtual;
    procedure TerminatedSet; virtual;
    procedure Synchronize(AMethod: TThreadMethod); overload;
    procedure Queue(AMethod: TThreadMethod); overload;
    property ReturnValue: Integer read FReturnValue write FReturnValue;
    property Terminated: Boolean read FTerminated;
  public
    constructor Create(CreateSuspended: Boolean; const StackSize: SizeUInt = 0);
    destructor Destroy; override;
    procedure AfterConstruction; override;
    procedure Start;
    procedure Resume;
    procedure Suspend;
    procedure Terminate;
    function WaitFor: LongWord;
    class procedure Synchronize(AThread: TThread; AMethod: TThreadMethod); overload;
    class procedure Queue(AThread: TThread; AMethod: TThreadMethod); overload;
    class procedure Synchronize(AThread: TThread; AThreadProc: TThreadProcedure); overload;
    class procedure Queue(AThread: TThread; AThreadProc: TThreadProcedure); overload;
    { as Queue, but never at once: the main thread too goes on first (ADelay: no sooner than so many ms) }
    class procedure ForceQueue(AThread: TThread; AMethod: TThreadMethod; ADelay: Integer = 0); overload;
    class procedure ForceQueue(AThread: TThread; AThreadProc: TThreadProcedure; ADelay: Integer = 0); overload;
    { a thread that runs AProc, made suspended (Start it), freed when it ends }
    class function CreateAnonymousThread(const AProc: TProc): TThread; static;
    class function CurrentThread: TThread;
    class function GetProcessorCount: Integer; static;
    class function GetIsSingleProcessor: Boolean; static;
    class function GetCurrent: TThread; static;
    class procedure NameThreadForDebugging(const AThreadName: string; AThreadID: TThreadID = 0); static;
    class procedure SpinWait(Iterations: Integer); static;
    class function GetTickCount: Cardinal; static;
    class function CheckTerminated: Boolean;
    class procedure Sleep(Milliseconds: Cardinal);
    class procedure Yield;
    class function GetTickCount64: QWord;
    property FreeOnTerminate: Boolean read FFreeOnTerminate write FFreeOnTerminate;
    property Handle: TThreadID read FHandle;
    property ThreadID: TThreadID read FThreadID;
    property Suspended: Boolean read GetSuspended;
    property Finished: Boolean read FFinished;
    property Priority: TThreadPriority read FPriority write FPriority;
    property OnTerminate: TNotifyEvent read FOnTerminate write FOnTerminate;
    property FatalException: TObject read FFatalException;
    { nil in the main thread }
    class property Current: TThread read GetCurrent;
    class property ProcessorCount: Integer read GetProcessorCount;
    class property IsSingleProcessor: Boolean read GetIsSingleProcessor;
  end;

{$I classesx.inc}
{$I streamsx.inc}

function Point(AX, AY: Integer): TPoint;
function SmallPoint(AX, AY: SmallInt): TSmallPoint;
function Rect(ALeft, ATop, ARight, ABottom: Integer): TRect;
function Bounds(ALeft, ATop, AWidth, AHeight: Integer): TRect;
function PointsEqual(const P1, P2: TPoint): Boolean; overload;
function PointsEqual(const P1, P2: TSmallPoint): Boolean; overload;
function InvalidPoint(X, Y: Integer): Boolean; overload;
function InvalidPoint(const At: TPoint): Boolean; overload;
function InvalidPoint(const At: TSmallPoint): Boolean; overload;

{ The main thread: run what threads have handed it (Synchronize, Queue), waiting up to Timeout ms
  for something; whether anything ran }
function CheckSynchronize(Timeout: Integer = 0): Boolean;

{ a form's binder (gxpascal's): what a .xfm has, made in Pascal: it is csLoading till all of it is set, then Loaded;
  a dataset's field, its dataset's }
procedure NPLoading(C: TComponent);
procedure NPLoaded(C: TComponent);
procedure NPInto(C, AParent: TComponent);

implementation

uses
  TypInfo;

{ TList }

destructor TList.Destroy;
begin
  Clear;
  inherited Destroy;
end;

procedure TList.Error(const Msg: string; Data: Integer);
begin
  raise EListError.CreateFmt(Msg, [Data]);
end;

function TList.Get(Index: Integer): Pointer;
begin
  if (Index < 0) or (Index >= FCount) then
    Error('List index out of bounds (%d)', Index);
  Result := FList[Index];
end;

{ (what is added to the list and taken out of it, not nil, for a descendant that keeps objects) }
procedure TList.Notify(Ptr: Pointer; Action: TListNotification);
begin
end;

procedure TList.Put(Index: Integer; Item: Pointer);
var
  Old: Pointer;
begin
  if (Index < 0) or (Index >= FCount) then
    Error('List index out of bounds (%d)', Index);
  Old := FList[Index];
  FList[Index] := Item;
  if Old <> nil then
    Notify(Old, lnDeleted);
  if Item <> nil then
    Notify(Item, lnAdded);
end;

function TList.GetCapacity: Integer;
begin
  Result := Length(FList);
end;

procedure TList.SetCapacity(NewCapacity: Integer);
begin
  if NewCapacity < FCount then
    Error('List capacity out of bounds (%d)', NewCapacity);
  SetLength(FList, NewCapacity);
end;

procedure TList.SetCount(NewCount: Integer);
var
  I: Integer;
begin
  if NewCount < 0 then
    Error('List count out of bounds (%d)', NewCount);
  while FCount > NewCount do
    Delete(FCount - 1);
  if NewCount > Length(FList) then
    SetLength(FList, NewCount);
  for I := FCount to NewCount - 1 do
    FList[I] := nil;
  FCount := NewCount;
end;

function TList.Add(Item: Pointer): Integer;
begin
  if FCount = Length(FList) then
    SetLength(FList, FCount * 2 + 4);
  FList[FCount] := Item;
  Result := FCount;
  Inc(FCount);
  if Item <> nil then
    Notify(Item, lnAdded);
end;

procedure TList.Insert(Index: Integer; Item: Pointer);
var
  I: Integer;
begin
  if (Index < 0) or (Index > FCount) then
    Error('List index out of bounds (%d)', Index);
  if FCount = Length(FList) then
    SetLength(FList, FCount * 2 + 4);
  for I := FCount downto Index + 1 do
    FList[I] := FList[I - 1];
  FList[Index] := Item;
  Inc(FCount);
  if Item <> nil then
    Notify(Item, lnAdded);
end;

procedure TList.DeleteAt(Index: Integer);
var
  I: Integer;
begin
  if (Index < 0) or (Index >= FCount) then
    Error('List index out of bounds (%d)', Index);
  for I := Index to FCount - 2 do
    FList[I] := FList[I + 1];
  Dec(FCount);
  FList[FCount] := nil;
end;

procedure TList.Delete(Index: Integer);
var
  P: Pointer;
begin
  P := Get(Index);
  DeleteAt(Index);
  if P <> nil then
    Notify(P, lnDeleted);
end;

function TList.IndexOf(Item: Pointer): Integer;
var
  I: Integer;
begin
  for I := 0 to FCount - 1 do
    if FList[I] = Item then
      Exit(I);
  Result := -1;
end;

function TList.Remove(Item: Pointer): Integer;
begin
  Result := IndexOf(Item);
  if Result >= 0 then
    Delete(Result);
end;

function TList.Extract(Item: Pointer): Pointer;
var
  I: Integer;
begin
  Result := nil;
  I := IndexOf(Item);
  if I >= 0 then
  begin
    Result := Item;
    DeleteAt(I);
    Notify(Result, lnExtracted);
  end;
end;

procedure TList.Clear;
begin
  while FCount > 0 do
    Delete(FCount - 1);
  SetLength(FList, 0);
end;

procedure TList.Exchange(Index1, Index2: Integer);
var
  P: Pointer;
begin
  P := Get(Index1);
  FList[Index1] := Get(Index2);
  FList[Index2] := P;
end;

procedure TList.Move(CurIndex, NewIndex: Integer);
var
  P: Pointer;
  I: Integer;
begin
  if CurIndex <> NewIndex then
  begin
    { (the item stays in the list: no notices) }
    P := Get(CurIndex);
    if (NewIndex < 0) or (NewIndex >= FCount) then
      Error('List index out of bounds (%d)', NewIndex);
    DeleteAt(CurIndex);
    for I := FCount downto NewIndex + 1 do
      FList[I] := FList[I - 1];
    FList[NewIndex] := P;
    Inc(FCount);
  end;
end;

function TList.First: Pointer;
begin
  Result := Get(0);
end;

function TList.Last: Pointer;
begin
  Result := Get(FCount - 1);
end;

function TList.GetEnumerator: TListEnumerator;
begin
  Result := TListEnumerator.Create(Self);
end;

{ TListEnumerator }

constructor TListEnumerator.Create(AList: TList);
begin
  inherited Create;
  FList := AList;
  FIndex := -1;
end;

function TListEnumerator.GetCurrent: Pointer;
begin
  Result := FList[FIndex];
end;

function TListEnumerator.MoveNext: Boolean;
begin
  Inc(FIndex);
  Result := FIndex < FList.Count;
end;

procedure TList.Pack;
var
  I, J: Integer;
begin
  J := 0;
  for I := 0 to FCount - 1 do
    if FList[I] <> nil then
    begin
      FList[J] := FList[I];
      Inc(J);
    end;
  FCount := J;
end;

procedure TList.Sort(Compare: TListSortCompare);
var
  I, J: Integer;
  P: Pointer;
begin
  { insertion sort: stable, and lists are seldom long }
  for I := 1 to FCount - 1 do
  begin
    P := FList[I];
    J := I - 1;
    while (J >= 0) and (Compare(FList[J], P) > 0) do
    begin
      FList[J + 1] := FList[J];
      Dec(J);
    end;
    FList[J + 1] := P;
  end;
end;

{ TPersistent }

procedure TPersistent.AssignTo(Dest: TPersistent);
begin
  raise EConvertError.CreateFmt('Cannot assign a %s to a %s', [ClassName, Dest.ClassName]);
end;

procedure TPersistent.Assign(Source: TPersistent);
begin
  if Source <> nil then
    Source.AssignTo(Self)
  else
    raise EConvertError.CreateFmt('Cannot assign nil to a %s', [ClassName]);
end;

{ TStringsEnumerator }

constructor TStringsEnumerator.Create(AStrings: TStrings);
begin
  inherited Create;
  FStrings := AStrings;
  FIndex := -1;
end;

function TStringsEnumerator.GetCurrent: string;
begin
  Result := FStrings[FIndex];
end;

function TStringsEnumerator.MoveNext: Boolean;
begin
  Inc(FIndex);
  Result := FIndex < FStrings.Count;
end;

{ TStrings }

function TStrings.GetEnumerator: TStringsEnumerator;
begin
  Result := TStringsEnumerator.Create(Self);
end;

constructor TStrings.Create;
begin
  inherited Create;
  FDelimiter := ',';
  FQuoteChar := '"';
  FNameValueSeparator := '=';
end;

procedure TStrings.Error(const Msg: string; Data: Integer);
begin
  raise EStringListError.CreateFmt(Msg, [Data]);
end;

function TStrings.GetObject(Index: Integer): TObject;
begin
  Result := nil;
end;

procedure TStrings.Put(Index: Integer; const S: string);
var
  O: TObject;
begin
  O := GetObject(Index);
  Delete(Index);
  InsertObject(Index, S, O);
end;

procedure TStrings.PutObject(Index: Integer; AObject: TObject);
begin
end;

function TStrings.Add(const S: string): Integer;
begin
  Result := GetCount;
  Insert(Result, S);
end;

function TStrings.AddObject(const S: string; AObject: TObject): Integer;
begin
  Result := Add(S);
  PutObject(Result, AObject);
end;

function TStrings.AddPair(const Name, Value: string): TStrings;
begin
  Add(Name + NameValueSeparator + Value);
  Result := Self;
end;

procedure TStrings.AddStrings(Strings: TStrings);
var
  I: Integer;
begin
  BeginUpdate;
  try
    for I := 0 to Strings.Count - 1 do
      AddObject(Strings[I], Strings.Objects[I]);
  finally
    EndUpdate;
  end;
end;

procedure TStrings.Append(const S: string);
begin
  Add(S);
end;

procedure TStrings.Assign(Source: TPersistent);
begin
  if Source is TStrings then
  begin
    { (one change; from itself: nothing to do) }
    if Source = Self then
      Exit;
    BeginUpdate;
    try
      Clear;
      AddStrings(TStrings(Source));
    finally
      EndUpdate;
    end;
  end
  else
    inherited Assign(Source);
end;

procedure TStrings.SetUpdateState(Updating: Boolean);
begin
end;

procedure TStrings.BeginUpdate;
begin
  if FUpdateCount = 0 then
    SetUpdateState(True);
  Inc(FUpdateCount);
end;

procedure TStrings.EndUpdate;
begin
  if FUpdateCount > 0 then
    Dec(FUpdateCount);
  if FUpdateCount = 0 then
    SetUpdateState(False);
end;

procedure TStrings.InsertObject(Index: Integer; const S: string; AObject: TObject);
begin
  Insert(Index, S);
  PutObject(Index, AObject);
end;

procedure TStrings.Exchange(Index1, Index2: Integer);
var
  S: string;
  O: TObject;
begin
  S := Strings[Index1];
  O := Objects[Index1];
  BeginUpdate;
  try
    Strings[Index1] := Strings[Index2];
    Objects[Index1] := Objects[Index2];
    Strings[Index2] := S;
    Objects[Index2] := O;
  finally
    EndUpdate;
  end;
end;

procedure TStrings.Move(CurIndex, NewIndex: Integer);
var
  S: string;
  O: TObject;
begin
  if CurIndex <> NewIndex then
  begin
    S := Strings[CurIndex];
    O := Objects[CurIndex];
    BeginUpdate;
    try
      Delete(CurIndex);
      InsertObject(NewIndex, S, O);
    finally
      EndUpdate;
    end;
  end;
end;

function TStrings.IndexOf(const S: string): Integer;
begin
  for Result := 0 to GetCount - 1 do
    if SameText(Get(Result), S) then
      Exit;
  Result := -1;
end;

function TStrings.IndexOfName(const Name: string): Integer;
var
  P: Integer;
  S: string;
begin
  for Result := 0 to GetCount - 1 do
  begin
    S := Get(Result);
    P := Pos(NameValueSeparator, S);
    if (P > 0) and SameText(Copy(S, 1, P - 1), Name) then
      Exit;
  end;
  Result := -1;
end;

function TStrings.IndexOfObject(AObject: TObject): Integer;
begin
  for Result := 0 to GetCount - 1 do
    if GetObject(Result) = AObject then
      Exit;
  Result := -1;
end;

function TStrings.Equals(Strings: TStrings): Boolean;
var
  I: Integer;
begin
  Result := False;
  if Strings.Count <> Count then
    Exit;
  for I := 0 to Count - 1 do
    if Get(I) <> Strings[I] then
      Exit;
  Result := True;
end;

procedure TStrings.GetNameValue(Index: Integer; out AName, AValue: string);
var
  P: Integer;
  S: string;
begin
  S := Get(Index);
  P := Pos(NameValueSeparator, S);
  AName := Copy(S, 1, P - 1);
  AValue := Copy(S, P + 1, MaxInt);
end;

function TStrings.GetName(Index: Integer): string;
var
  P: Integer;
  S: string;
begin
  S := Get(Index);
  P := Pos(NameValueSeparator, S);
  if P > 0 then
    Result := Copy(S, 1, P - 1)
  else
    Result := '';
end;

function TStrings.GetValue(const Name: string): string;
var
  I: Integer;
begin
  I := IndexOfName(Name);
  if I >= 0 then
    Result := GetValueFromIndex(I)
  else
    Result := '';
end;

procedure TStrings.SetValue(const Name, Value: string);
var
  I: Integer;
begin
  I := IndexOfName(Name);
  if Value <> '' then
  begin
    if I < 0 then
      Add(Name + NameValueSeparator + Value)
    else
      Put(I, Name + NameValueSeparator + Value);
  end
  else if I >= 0 then
    Delete(I);
end;

function TStrings.GetValueFromIndex(Index: Integer): string;
var
  P: Integer;
  S: string;
begin
  S := Get(Index);
  P := Pos(NameValueSeparator, S);
  if P > 0 then
    Result := Copy(S, P + 1, MaxInt)
  else
    Result := '';
end;

function TStrings.GetTextStr: string;
var
  I: Integer;
begin
  Result := '';
  for I := 0 to GetCount - 1 do
    Result := Result + Get(I) + sLineBreak;
end;

procedure TStrings.SetTextStr(const Value: string);
var
  I, Start: Integer;
begin
  BeginUpdate;
  Clear;
  Start := 1;
  I := 1;
  while I <= Length(Value) do
  begin
    if (Value[I] = #13) or (Value[I] = #10) then
    begin
      Add(Copy(Value, Start, I - Start));
      if (Value[I] = #13) and (I < Length(Value)) and (Value[I + 1] = #10) then
        Inc(I);
      Start := I + 1;
    end;
    Inc(I);
  end;
  if Start <= Length(Value) then
    Add(Copy(Value, Start, MaxInt));
  EndUpdate;
end;

function TStrings.GetDelimitedText: string;
var
  I, J: Integer;
  S: string;
  Quote: Boolean;
begin
  Result := '';
  for I := 0 to GetCount - 1 do
  begin
    S := Get(I);
    Quote := S = '';
    for J := 1 to Length(S) do
      if (S[J] <= ' ') or (S[J] = FDelimiter) or (S[J] = FQuoteChar) then
        Quote := True;
    if Quote then
      S := AnsiQuotedStr(S, FQuoteChar);
    if I > 0 then
      Result := Result + FDelimiter;
    Result := Result + S;
  end;
end;

procedure TStrings.SetDelimitedText(const Value: string);
var
  I, N: Integer;
  S: string;
begin
  BeginUpdate;
  Clear;
  I := 1;
  N := Length(Value);
  while I <= N do
  begin
    while (I <= N) and (Value[I] <= ' ') and (Value[I] <> FDelimiter) do
      Inc(I);
    if I > N then
      Break;
    S := '';
    if Value[I] = FQuoteChar then
    begin
      Inc(I);
      while I <= N do
      begin
        if Value[I] = FQuoteChar then
        begin
          if (I < N) and (Value[I + 1] = FQuoteChar) then
          begin
            S := S + FQuoteChar;
            Inc(I, 2);
            Continue;
          end;
          Inc(I);
          Break;
        end;
        S := S + Value[I];
        Inc(I);
      end;
    end
    else
      while (I <= N) and (Value[I] <> FDelimiter) and (Value[I] > ' ') do
      begin
        S := S + Value[I];
        Inc(I);
      end;
    Add(S);
    while (I <= N) and (Value[I] <= ' ') and (Value[I] <> FDelimiter) do
      Inc(I);
    if (I <= N) and (Value[I] = FDelimiter) then
    begin
      Inc(I);
      if I > N then
        Add('');
    end;
  end;
  EndUpdate;
end;

function TStrings.GetCommaText: string;
var
  D, Q: Char;
begin
  D := FDelimiter;
  Q := FQuoteChar;
  FDelimiter := ',';
  FQuoteChar := '"';
  Result := GetDelimitedText;
  FDelimiter := D;
  FQuoteChar := Q;
end;

procedure TStrings.SetCommaText(const Value: string);
var
  D, Q: Char;
begin
  D := FDelimiter;
  Q := FQuoteChar;
  FDelimiter := ',';
  FQuoteChar := '"';
  SetDelimitedText(Value);
  FDelimiter := D;
  FQuoteChar := Q;
end;

procedure TStrings.LoadFromStream(Stream: TStream);
var
  S: string;
  N: Int64;
begin
  N := Stream.Size - Stream.Position;
  SetLength(S, N);
  if N > 0 then
    Stream.ReadBuffer(S[1], N);
  SetTextStr(S);
end;

procedure TStrings.SaveToStream(Stream: TStream);
var
  S: string;
begin
  S := GetTextStr;
  if Length(S) > 0 then
    Stream.WriteBuffer(S[1], Length(S));
end;

procedure TStrings.LoadFromFile(const FileName: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(FileName, fmOpenRead);
  try
    LoadFromStream(F);
  finally
    F.Free;
  end;
end;

procedure TStrings.SaveToFile(const FileName: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(FileName, fmCreate);
  try
    SaveToStream(F);
  finally
    F.Free;
  end;
end;

{ TStringList }

constructor TStringList.Create;
begin
  inherited Create;
end;

constructor TStringList.Create(OwnsObjects: Boolean);
begin
  inherited Create;
  FOwnsObjects := OwnsObjects;
end;

destructor TStringList.Destroy;
begin
  { nobody is told of its end }
  FOnChange := nil;
  FOnChanging := nil;
  Clear;
  inherited Destroy;
end;

procedure TStringList.Changed;
begin
  if (FUpdateCount = 0) and Assigned(FOnChange) then
    FOnChange(Self);
end;

procedure TStringList.Changing;
begin
  if (FUpdateCount = 0) and Assigned(FOnChanging) then
    FOnChanging(Self);
end;

procedure TStringList.SetUpdateState(Updating: Boolean);
begin
  if Updating then
    Changing
  else
    Changed;
end;

function TStringList.CompareStrings(const S1, S2: string): Integer;
begin
  if FCaseSensitive then
    Result := CompareStr(S1, S2)
  else
    Result := CompareText(S1, S2);
end;

procedure TStringList.Grow;
begin
  if FCount = Length(FList) then
    SetLength(FList, FCount * 2 + 4);
end;

function TStringList.Get(Index: Integer): string;
begin
  if (Index < 0) or (Index >= FCount) then
    Error('List index out of bounds (%d)', Index);
  Result := FList[Index].FString;
end;

function TStringList.GetCount: Integer;
begin
  Result := FCount;
end;

function TStringList.GetObject(Index: Integer): TObject;
begin
  if (Index < 0) or (Index >= FCount) then
    Error('List index out of bounds (%d)', Index);
  Result := FList[Index].FObject;
end;

procedure TStringList.Put(Index: Integer; const S: string);
begin
  if FSorted then
    Error('Operation not allowed on sorted list', 0);
  if (Index < 0) or (Index >= FCount) then
    Error('List index out of bounds (%d)', Index);
  Changing;
  FList[Index].FString := S;
  Changed;
end;

procedure TStringList.PutObject(Index: Integer; AObject: TObject);
begin
  if (Index < 0) or (Index >= FCount) then
    Error('List index out of bounds (%d)', Index);
  Changing;
  FList[Index].FObject := AObject;
  Changed;
end;

function TStringList.Find(const S: string; var Index: Integer): Boolean;
var
  L, H, I, C: Integer;
begin
  Result := False;
  L := 0;
  H := FCount - 1;
  while L <= H do
  begin
    I := (L + H) shr 1;
    C := CompareStrings(FList[I].FString, S);
    if C < 0 then
      L := I + 1
    else
    begin
      H := I - 1;
      if C = 0 then
      begin
        Result := True;
        if FDuplicates <> dupAccept then
          L := I;
      end;
    end;
  end;
  Index := L;
end;

function TStringList.IndexOf(const S: string): Integer;
begin
  if FSorted then
  begin
    if not Find(S, Result) then
      Result := -1;
  end
  else
  begin
    for Result := 0 to FCount - 1 do
      if CompareStrings(FList[Result].FString, S) = 0 then
        Exit;
    Result := -1;
  end;
end;

function TStringList.Add(const S: string): Integer;
begin
  Result := AddObject(S, nil);
end;

function TStringList.AddObject(const S: string; AObject: TObject): Integer;
begin
  if FSorted then
  begin
    if Find(S, Result) then
      case FDuplicates of
        dupIgnore: Exit;
        dupError: Error('Duplicates not allowed', 0);
      end;
  end
  else
    Result := FCount;
  InsertObject(Result, S, AObject);
end;

procedure TStringList.Insert(Index: Integer; const S: string);
begin
  InsertObject(Index, S, nil);
end;

procedure TStringList.InsertObject(Index: Integer; const S: string; AObject: TObject);
var
  I: Integer;
begin
  if (Index < 0) or (Index > FCount) then
    Error('List index out of bounds (%d)', Index);
  Changing;
  Grow;
  for I := FCount downto Index + 1 do
    FList[I] := FList[I - 1];
  FList[Index].FString := S;
  FList[Index].FObject := AObject;
  Inc(FCount);
  Changed;
end;

procedure TStringList.Delete(Index: Integer);
var
  I: Integer;
begin
  if (Index < 0) or (Index >= FCount) then
    Error('List index out of bounds (%d)', Index);
  Changing;
  if FOwnsObjects then
    FList[Index].FObject.Free;
  for I := Index to FCount - 2 do
    FList[I] := FList[I + 1];
  Dec(FCount);
  FList[FCount].FString := '';
  FList[FCount].FObject := nil;
  Changed;
end;

procedure TStringList.Clear;
var
  I: Integer;
begin
  if FCount = 0 then
    Exit;
  Changing;
  if FOwnsObjects then
    for I := 0 to FCount - 1 do
      FList[I].FObject.Free;
  FCount := 0;
  SetLength(FList, 0);
  Changed;
end;

procedure TStringList.Exchange(Index1, Index2: Integer);
var
  T: TStringItem;
begin
  if (Index1 < 0) or (Index1 >= FCount) then
    Error('List index out of bounds (%d)', Index1);
  if (Index2 < 0) or (Index2 >= FCount) then
    Error('List index out of bounds (%d)', Index2);
  Changing;
  T := FList[Index1];
  FList[Index1] := FList[Index2];
  FList[Index2] := T;
  Changed;
end;

function CompareItems(List: TStringList; Index1, Index2: Integer): Integer;
begin
  Result := List.CompareStrings(List.FList[Index1].FString, List.FList[Index2].FString);
end;

procedure TStringList.QuickSort(L, R: Integer; Compare: TStringListSortCompare);
var
  I, J, P: Integer;
  T: TStringItem;
begin
  repeat
    I := L;
    J := R;
    P := (L + R) shr 1;
    repeat
      while Compare(Self, I, P) < 0 do
        Inc(I);
      while Compare(Self, J, P) > 0 do
        Dec(J);
      if I <= J then
      begin
        if I <> J then
        begin
          T := FList[I];
          FList[I] := FList[J];
          FList[J] := T;
        end;
        if P = I then
          P := J
        else if P = J then
          P := I;
        Inc(I);
        Dec(J);
      end;
    until I > J;
    if L < J then
      QuickSort(L, J, Compare);
    L := I;
  until I >= R;
end;

procedure TStringList.CustomSort(Compare: TStringListSortCompare);
begin
  if FCount > 1 then
  begin
    Changing;
    QuickSort(0, FCount - 1, Compare);
    Changed;
  end;
end;

procedure TStringList.Sort;
begin
  CustomSort(CompareItems);
end;

procedure TStringList.SetSorted(Value: Boolean);
begin
  if Value and not FSorted then
    Sort;
  FSorted := Value;
end;

procedure TStringList.SetCaseSensitive(Value: Boolean);
begin
  if Value <> FCaseSensitive then
  begin
    FCaseSensitive := Value;
    if FSorted then
      Sort;
  end;
end;

{ TStream }

function TStream.Seek(Offset: Longint; Origin: Word): Longint;
begin
  Result := Seek(Int64(Offset), TSeekOrigin(Origin));
end;

function TStream.GetPosition: Int64;
begin
  Result := Seek(0, soCurrent);
end;

procedure TStream.SetPosition(const Pos: Int64);
begin
  Seek(Pos, soBeginning);
end;

function TStream.GetSize: Int64;
var
  P: Int64;
begin
  P := Seek(0, soCurrent);
  Result := Seek(0, soEnd);
  Seek(P, soBeginning);
end;

procedure TStream.SetSize(const NewSize: Int64);
begin
end;

procedure TStream.ReadBuffer(var Buffer; Count: Longint);
var
  P: PByte;
  N: Longint;
begin
  P := @Buffer;
  while Count > 0 do
  begin
    N := Read(P^, Count);
    if N <= 0 then
      raise EReadError.Create('Stream read error');
    Inc(P, N);
    Dec(Count, N);
  end;
end;

procedure TStream.WriteBuffer(const Buffer; Count: Longint);
var
  P: PByte;
  N: Longint;
begin
  P := @Buffer;
  while Count > 0 do
  begin
    N := Write(P^, Count);
    if N <= 0 then
      raise EWriteError.Create('Stream write error');
    Inc(P, N);
    Dec(Count, N);
  end;
end;

function TStream.ReadByte: Byte;
begin
  ReadBuffer(Result, SizeOf(Result));
end;

procedure TStream.WriteByte(B: Byte);
begin
  WriteBuffer(B, SizeOf(B));
end;

function TStream.ReadWord: Word;
begin
  ReadBuffer(Result, SizeOf(Result));
end;

procedure TStream.WriteWord(W: Word);
begin
  WriteBuffer(W, SizeOf(W));
end;

function TStream.ReadDWord: Cardinal;
begin
  ReadBuffer(Result, SizeOf(Result));
end;

procedure TStream.WriteDWord(D: Cardinal);
begin
  WriteBuffer(D, SizeOf(D));
end;

function TStream.ReadQWord: QWord;
begin
  ReadBuffer(Result, SizeOf(Result));
end;

procedure TStream.WriteQWord(Q: QWord);
begin
  WriteBuffer(Q, SizeOf(Q));
end;

function TStream.CopyFrom(Source: TStream; Count: Int64): Int64;
var
  Buf: array[0..4095] of Byte;
  N: Longint;
begin
  if Count = 0 then
  begin
    { (to where Read gives no more: not every stream knows its size) }
    Result := 0;
    Source.Position := 0;
    repeat
      N := Source.Read(Buf, SizeOf(Buf));
      if N > 0 then
      begin
        WriteBuffer(Buf, N);
        Inc(Result, N);
      end;
    until N <= 0;
    Exit;
  end;
  Result := Count;
  while Count > 0 do
  begin
    if Count > SizeOf(Buf) then
      N := SizeOf(Buf)
    else
      N := Count;
    Source.ReadBuffer(Buf, N);
    WriteBuffer(Buf, N);
    Dec(Count, N);
  end;
end;

function TStream.ReadAnsiString: string;
var
  N: Longint;
begin
  N := 0;
  ReadBuffer(N, SizeOf(N));
  SetLength(Result, N);
  if N > 0 then
    ReadBuffer(Result[1], N);
end;

procedure TStream.WriteAnsiString(const S: string);
var
  N: Longint;
begin
  N := Length(S);
  WriteBuffer(N, SizeOf(N));
  if N > 0 then
    WriteBuffer(S[1], N);
end;

{ TFileStream }

constructor TFileStream.Create(const AFileName: string; Mode: Word);
begin
  inherited Create;
  FFileName := AFileName;
  Assign(FFile, AFileName);
  {$I-}
  if Mode and $FF00 = fmCreate then
  begin
    Rewrite(FFile, 1);
    if IOResult <> 0 then
      raise EFCreateError.CreateFmt('Cannot create file "%s"', [AFileName]);
  end
  else
  begin
    Reset(FFile, 1);
    if IOResult <> 0 then
      raise EFOpenError.CreateFmt('Cannot open file "%s"', [AFileName]);
  end;
  {$I+}
end;

destructor TFileStream.Destroy;
begin
  {$I-}
  Close(FFile);
  if IOResult <> 0 then ;
  {$I+}
  inherited Destroy;
end;

function TFileStream.Read(var Buffer; Count: Longint): Longint;
var
  N: Integer;
begin
  N := 0;
  BlockRead(FFile, Buffer, Count, N);
  Result := N;
end;

function TFileStream.Write(const Buffer; Count: Longint): Longint;
var
  N: Integer;
begin
  N := 0;
  BlockWrite(FFile, Buffer, Count, N);
  Result := N;
end;

function TFileStream.Seek(const Offset: Int64; Origin: TSeekOrigin): Int64;
begin
  case Origin of
    soBeginning: System.Seek(FFile, Offset);
    soCurrent: System.Seek(FFile, FilePos(FFile) + Offset);
    soEnd: System.Seek(FFile, FileSize(FFile) + Offset);
  end;
  Result := FilePos(FFile);
end;

{ TCustomMemoryStream }

function TCustomMemoryStream.GetSize: Int64;
begin
  Result := FSize;
end;

procedure TCustomMemoryStream.SetPointer(Ptr: Pointer; const ASize: Int64);
begin
  FMemory := Ptr;
  FSize := ASize;
end;

function TCustomMemoryStream.Read(var Buffer; Count: Longint): Longint;
begin
  Result := 0;
  if (Count <= 0) or (FPosition >= FSize) then
    Exit;
  Result := Count;
  if FSize - FPosition < Count then
    Result := FSize - FPosition;
  System.Move(PByte(FMemory)[FPosition], Buffer, Result);
  Inc(FPosition, Result);
end;

function TCustomMemoryStream.Seek(const Offset: Int64; Origin: TSeekOrigin): Int64;
begin
  case Origin of
    soBeginning: FPosition := Offset;
    soCurrent: FPosition := FPosition + Offset;
    soEnd: FPosition := FSize + Offset;
  end;
  if FPosition < 0 then
    FPosition := 0;
  Result := FPosition;
end;

procedure TCustomMemoryStream.SaveToStream(Stream: TStream);
begin
  if FSize > 0 then
    Stream.WriteBuffer(FMemory^, FSize);
end;

procedure TCustomMemoryStream.SaveToFile(const FileName: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(FileName, fmCreate);
  try
    SaveToStream(F);
  finally
    F.Free;
  end;
end;

{ TMemoryStream }

{ the array's own size }
procedure TMemoryStream.Resize(const ASize: Int64);
begin
  SetLength(FData, ASize);
  if ASize > 0 then
    FMemory := @FData[0]
  else
    FMemory := nil;
end;

procedure TMemoryStream.SetSize(const NewSize: Int64);
begin
  if NewSize > Length(FData) then
    Resize(NewSize);
  FSize := NewSize;
  if FPosition > FSize then
    FPosition := FSize;
end;

function TMemoryStream.Write(const Buffer; Count: Longint): Longint;
begin
  Result := Count;
  if Count <= 0 then
    Exit(0);
  if FPosition + Count > Length(FData) then
    Resize((FPosition + Count) * 2);
  System.Move(Buffer, FData[FPosition], Count);
  Inc(FPosition, Count);
  if FPosition > FSize then
    FSize := FPosition;
end;

procedure TMemoryStream.Clear;
begin
  Resize(0);
  FSize := 0;
  FPosition := 0;
end;

procedure TMemoryStream.LoadFromStream(Stream: TStream);
begin
  Stream.Position := 0;
  SetSize(Stream.Size);
  if FSize > 0 then
    Stream.ReadBuffer(FData[0], FSize);
  FPosition := 0;
end;

procedure TMemoryStream.LoadFromFile(const FileName: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(FileName, fmOpenRead);
  try
    LoadFromStream(F);
  finally
    F.Free;
  end;
end;

{ TStringStream }

constructor TStringStream.Create(const AString: string = '');
begin
  inherited Create;
  WriteString(AString);
  Position := 0;
end;

function TStringStream.GetDataString: string;
begin
  SetLength(Result, Size);
  if Size > 0 then
    System.Move(FData[0], Result[1], Size);
end;

function TStringStream.ReadString(Count: Longint): string;
var
  N: Longint;
begin
  N := Size - Position;
  if N > Count then
    N := Count;
  SetLength(Result, N);
  if N > 0 then
    ReadBuffer(Result[1], N);
end;

procedure TStringStream.WriteString(const AString: string);
begin
  if Length(AString) > 0 then
    WriteBuffer(AString[1], Length(AString));
end;

{ TComponent }

function TComponent.QueryInterface(const IID: TGUID; out Obj): HRESULT;
begin
  if GetInterface(IID, Obj) then
    Result := 0
  else
    Result := HRESULT($80004002);
end;

function TComponent._AddRef: Integer;
begin
  Result := -1;
end;

function TComponent._Release: Integer;
begin
  Result := -1;
end;

constructor TComponent.Create(AOwner: TComponent);
begin
  inherited Create;
  if AOwner <> nil then
    AOwner.InsertComponent(Self);
end;

destructor TComponent.Destroy;
var
  C: TComponent;
begin
  { each is told, and forgets this one as this one forgets it }
  while (FFreeNotifies <> nil) and (FFreeNotifies.Count > 0) do
  begin
    C := TComponent(FFreeNotifies.Last);
    FFreeNotifies.Remove(C);
    C.Notification(Self, opRemove);
  end;
  FFreeNotifies.Free;
  FFreeNotifies := nil;
  DestroyComponents;
  if FOwner <> nil then
    FOwner.RemoveComponent(Self);
  inherited Destroy;
end;

procedure TComponent.DestroyComponents;
var
  C: TComponent;
begin
  while (FComponents <> nil) and (FComponents.Count > 0) do
  begin
    C := TComponent(FComponents.Last);
    { (all go: the others are not told of each) }
    if csDestroying in ComponentState then
    begin
      FComponents.Remove(C);
      C.FOwner := nil;
    end
    else
      RemoveComponent(C);
    C.Free;
  end;
  FComponents.Free;
  FComponents := nil;
end;

function TComponent.GetComponent(Index: Integer): TComponent;
begin
  if FComponents = nil then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
  Result := TComponent(FComponents[Index]);
end;

function TComponent.GetComponentCount: Integer;
begin
  if FComponents = nil then
    Result := 0
  else
    Result := FComponents.Count;
end;

function TComponent.GetComponentIndex: Integer;
begin
  if (FOwner = nil) or (FOwner.FComponents = nil) then
    Result := -1
  else
    Result := FOwner.FComponents.IndexOf(Self);
end;

{ a component has joined, or leaves: also those this one owns are told }
procedure TComponent.Notification(AComponent: TComponent; Operation: TOperation);
var
  I: Integer;
begin
  if (Operation = opRemove) and (FFreeNotifies <> nil) then
    FFreeNotifies.Remove(AComponent);
  if FComponents <> nil then
  begin
    I := FComponents.Count - 1;
    while I >= 0 do
    begin
      TComponent(FComponents[I]).Notification(AComponent, Operation);
      Dec(I);
      if I >= FComponents.Count then
        I := FComponents.Count - 1;
    end;
  end;
end;

procedure TComponent.SetName(const NewName: TComponentName);
begin
  FName := NewName;
end;

function TComponent.FindComponent(const AName: string): TComponent;
var
  I: Integer;
begin
  if (AName <> '') and (FComponents <> nil) then
    for I := 0 to FComponents.Count - 1 do
    begin
      Result := TComponent(FComponents[I]);
      if SameText(Result.FName, AName) then
        Exit;
    end;
  Result := nil;
end;

{ both ways: whichever goes first, the other forgets it }
procedure TComponent.FreeNotification(AComponent: TComponent);
begin
  if AComponent = nil then
    Exit;
  if FFreeNotifies = nil then
    FFreeNotifies := TList.Create;
  if FFreeNotifies.IndexOf(AComponent) >= 0 then
    Exit;
  FFreeNotifies.Add(AComponent);
  AComponent.FreeNotification(Self);
end;

procedure TComponent.RemoveFreeNotification(AComponent: TComponent);
begin
  if FFreeNotifies <> nil then
    FFreeNotifies.Remove(AComponent);
  if (AComponent <> nil) and (AComponent.FFreeNotifies <> nil) then
    AComponent.FFreeNotifies.Remove(Self);
end;

procedure TComponent.InsertComponent(AComponent: TComponent);
begin
  if FComponents = nil then
    FComponents := TList.Create;
  FComponents.Add(AComponent);
  AComponent.FOwner := Self;
  Notification(AComponent, opInsert);
end;

procedure TComponent.RemoveComponent(AComponent: TComponent);
begin
  Notification(AComponent, opRemove);
  if FComponents <> nil then
    FComponents.Remove(AComponent);
  AComponent.FOwner := nil;
end;

{ TThread }

function NPThreadWait(H: TThreadID; Timeout: LongInt): LongInt; external name 'np_thread_wait';
procedure NPThreadDetach(H: TThreadID); external name 'np_thread_detach';
procedure NPSync(M: Pointer; Wait: LongInt); external name 'np_sync_p';
function NPSyncCheck(Timeout: LongInt): LongInt; external name 'np_sync_check';

threadvar
  NPCurrent: TThread;

function CheckSynchronize(Timeout: Integer): Boolean;
begin
  Result := NPSyncCheck(Timeout) <> 0;
end;

{ The thread's own function: Execute, its exception kept, OnTerminate, then freed if asked }
function NPThreadMain(P: Pointer): PtrInt;
var
  T: TThread;
  FreeIt: Boolean;
begin
  T := TThread(P);
  NPCurrent := T;
  try
    if not T.FTerminated then
      T.Execute;
  except
    T.FFatalException := TObject(AcquireExceptionObject);
  end;
  FreeIt := T.FFreeOnTerminate;
  Result := T.FReturnValue;
  T.FFinished := True;
  T.DoTerminate;
  if FreeIt then
    T.Free;
end;

constructor TThread.Create(CreateSuspended: Boolean; const StackSize: SizeUInt);
begin
  inherited Create;
  FCreateSuspended := CreateSuspended;
  FPriority := tpNormal;
  { made suspended; AfterConstruction starts it once every constructor has run }
  FHandle := BeginThread(nil, StackSize, NPThreadMain, Pointer(Self), 4, FThreadID);
  if FHandle = 0 then
    raise EThread.Create('Thread creation error');
end;

procedure TThread.AfterConstruction;
begin
  inherited AfterConstruction;
  if not FCreateSuspended then
    Start;
end;

destructor TThread.Destroy;
begin
  if FHandle <> 0 then
  begin
    if GetCurrentThreadId = FThreadID then
      { freed by its own thread (FreeOnTerminate): let go of, freed as it ends }
      NPThreadDetach(FHandle)
    else
    begin
      if not FFinished then
      begin
        Terminate;
        if not FStarted then
          Start;
        WaitFor;
      end;
      CloseThread(FHandle);
    end;
    FHandle := 0;
  end;
  FFatalException.Free;
  inherited Destroy;
end;

procedure TThread.Start;
begin
  if FStarted then
    Exit;
  FStarted := True;
  ResumeThread(FHandle);
end;

procedure TThread.Resume;
begin
  Start;
end;

procedure TThread.Suspend;
begin
  raise EThread.Create('Suspending a running thread is not supported');
end;

function TThread.GetSuspended: Boolean;
begin
  Result := not FStarted;
end;

procedure TThread.Terminate;
begin
  FTerminated := True;
  TerminatedSet;
end;

procedure TThread.TerminatedSet;
begin
end;

function TThread.WaitFor: LongWord;
begin
  if GetCurrentThreadId = MainThreadID then
  begin
    { the main thread: running what the thread hands it while it waits }
    while NPThreadWait(FHandle, 0) <> 0 do
    begin
      CheckSynchronize(0);
      NPThreadWait(FHandle, 5);
    end;
    CheckSynchronize(0);
  end
  else
    NPThreadWait(FHandle, -1);
  Result := LongWord(FReturnValue);
end;

procedure TThread.CallOnTerminate;
begin
  if Assigned(FOnTerminate) then
    FOnTerminate(Self);
end;

procedure TThread.DoTerminate;
begin
  if Assigned(FOnTerminate) then
    Synchronize(CallOnTerminate);
end;

type
  { what the main thread is handed: a method or a reference; an error in it is Synchronize's caller's }
  TNPHanded = class
    FMethod: TThreadMethod;
    FProc: TThreadProcedure;
    FError: TObject;
    FDelay: Integer;
    procedure Call;
    procedure Run;
    procedure RunAndFree;
    procedure Later;
  end;

  TNPLater = class(TThread)
    FHanded: TNPHanded;
  protected
    procedure Execute; override;
  end;

procedure TNPHanded.Call;
begin
  if Assigned(FMethod) then
    FMethod()
  else if Assigned(FProc) then
    FProc();
end;

procedure TNPHanded.Run;
begin
  try
    Call;
  except
    FError := TObject(AcquireExceptionObject);
  end;
end;

procedure TNPHanded.RunAndFree;
begin
  try
    Call;
  finally
    Free;
  end;
end;

procedure TNPHanded.Later;
var
  M: TThreadMethod;
  T: TNPLater;
begin
  if FDelay > 0 then
  begin
    T := TNPLater.Create(True);
    T.FreeOnTerminate := True;
    T.FHanded := Self;
    T.Start;
    Exit;
  end;
  M := RunAndFree;
  NPSync(@M, 2);
end;

procedure TNPLater.Execute;
begin
  SysUtils.Sleep(FHanded.FDelay);
  FHanded.FDelay := 0;
  FHanded.Later;
end;

{ Wait: 1 Synchronize, 0 Queue, 2 ForceQueue }
procedure NPHand(const AMethod: TThreadMethod; const AProc: TThreadProcedure; Wait, Delay: Integer);
var
  H: TNPHanded;
  M: TThreadMethod;
  E: TObject;
begin
  if (Wait <> 2) and (GetCurrentThreadId = MainThreadID) then
  begin
    if Assigned(AMethod) then
      AMethod()
    else if Assigned(AProc) then
      AProc();
    Exit;
  end;
  H := TNPHanded.Create;
  H.FMethod := AMethod;
  H.FProc := AProc;
  H.FDelay := Delay;
  if Wait <> 1 then
  begin
    H.Later;
    Exit;
  end;
  M := H.Run;
  NPSync(@M, 1);
  E := H.FError;
  H.Free;
  if E <> nil then
    raise E;
end;

procedure TThread.Synchronize(AMethod: TThreadMethod);
begin
  NPHand(AMethod, nil, 1, 0);
end;

procedure TThread.Queue(AMethod: TThreadMethod);
begin
  NPHand(AMethod, nil, 0, 0);
end;

class procedure TThread.Synchronize(AThread: TThread; AMethod: TThreadMethod);
begin
  NPHand(AMethod, nil, 1, 0);
end;

class procedure TThread.Queue(AThread: TThread; AMethod: TThreadMethod);
begin
  NPHand(AMethod, nil, 0, 0);
end;

class procedure TThread.Synchronize(AThread: TThread; AThreadProc: TThreadProcedure);
begin
  NPHand(nil, AThreadProc, 1, 0);
end;

class procedure TThread.Queue(AThread: TThread; AThreadProc: TThreadProcedure);
begin
  NPHand(nil, AThreadProc, 0, 0);
end;

class procedure TThread.ForceQueue(AThread: TThread; AMethod: TThreadMethod; ADelay: Integer);
begin
  NPHand(AMethod, nil, 2, ADelay);
end;

class procedure TThread.ForceQueue(AThread: TThread; AThreadProc: TThreadProcedure; ADelay: Integer);
begin
  NPHand(nil, AThreadProc, 2, ADelay);
end;

class function TThread.GetCurrent: TThread;
begin
  Result := NPCurrent;
end;

class function TThread.GetProcessorCount: Integer;
begin
  Result := CPUCount;
end;

class function TThread.GetIsSingleProcessor: Boolean;
begin
  Result := CPUCount = 1;
end;

class procedure TThread.NameThreadForDebugging(const AThreadName: string; AThreadID: TThreadID);
begin
end;

class procedure TThread.SpinWait(Iterations: Integer);
begin
  if Iterations > 0 then
    ThreadSwitch;
end;

class function TThread.GetTickCount: Cardinal;
begin
  Result := Cardinal(SysUtils.GetTickCount64);
end;

class function TThread.CurrentThread: TThread;
begin
  Result := NPCurrent;
end;

class function TThread.CheckTerminated: Boolean;
begin
  Result := (NPCurrent <> nil) and NPCurrent.FTerminated;
end;

class procedure TThread.Sleep(Milliseconds: Cardinal);
begin
  SysUtils.Sleep(Milliseconds);
end;

class procedure TThread.Yield;
begin
  ThreadSwitch;
end;

class function TThread.GetTickCount64: QWord;
begin
  Result := SysUtils.GetTickCount64;
end;

{ points and rectangles }

function Point(AX, AY: Integer): TPoint;
begin
  Result := Types.Point(AX, AY);
end;

function SmallPoint(AX, AY: SmallInt): TSmallPoint;
begin
  Result := Types.SmallPoint(AX, AY);
end;

function Rect(ALeft, ATop, ARight, ABottom: Integer): TRect;
begin
  Result := Types.Rect(ALeft, ATop, ARight, ABottom);
end;

function Bounds(ALeft, ATop, AWidth, AHeight: Integer): TRect;
begin
  Result := Types.Bounds(ALeft, ATop, AWidth, AHeight);
end;

function PointsEqual(const P1, P2: TPoint): Boolean;
begin
  Result := (P1.X = P2.X) and (P1.Y = P2.Y);
end;

function PointsEqual(const P1, P2: TSmallPoint): Boolean;
begin
  Result := (P1.X = P2.X) and (P1.Y = P2.Y);
end;

function InvalidPoint(X, Y: Integer): Boolean;
begin
  Result := (X = -1) and (Y = -1);
end;

function InvalidPoint(const At: TPoint): Boolean;
begin
  Result := InvalidPoint(At.X, At.Y);
end;

function InvalidPoint(const At: TSmallPoint): Boolean;
begin
  Result := InvalidPoint(At.X, At.Y);
end;

{$I streamsx_imp.inc}
{$I classesx_imp.inc}

end.
