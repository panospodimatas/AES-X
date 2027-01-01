unit BufDataset;
{ gxPascal's BufDataset, with the names of Free Pascal's: a dataset whose records are all in memory.
  TBufDataset works on its own (CreateDataset, SaveToFile and LoadFromFile), TCustomBufDataset is what
  SQLDB's queries are made of. It has indexes (AddIndex, IndexName, IndexFieldNames 'a;b DESC'), filters,
  Locate and Lookup, and it knows what has changed since the records came: CancelUpdates, RevertRecord,
  ApplyUpdates and MergeChangeLog.

  Files are Free Pascal's binary format 2.0. dfXML needs a reader of its own, as in Free Pascal
  (RegisterDatapacketReader; the units XMLDatapacketReader and DBClient have it).

  Added here, for DBClient's TClientDataSet and with its names: keys and ranges on the current index
  (FindKey, SetRange ...), UndoLastChange and SavePoint, StatusFilter, EmptyDataSet, and CloneCursor for
  several datasets on the same records. }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, SysUtils, DB, BufDataset_Parser;

type
  TCustomBufDataset = class;

  TResolverErrorEvent = procedure(Sender: TObject; DataSet: TCustomBufDataset; E: EUpdateError;
    UpdateKind: TUpdateKind; var Response: TResolverResponse) of object;

  { a blob's contents; a record has a TBufBlobField for each }
  PBlobBuffer = ^TBlobBuffer;
  TBlobBuffer = record
    FieldNo: Integer;
    OrgBufID: Integer;
    Buffer: Pointer;
    Size: PtrInt;
  end;
  PBufBlobField = ^TBufBlobField;
  TBufBlobField = record
    { for the descendant: what it finds the blob by, when it reads blobs later }
    ConnBlobBuffer: array[0..11] of Byte;
    BlobBuffer: PBlobBuffer;
  end;

  { A record: this, a link for each index, the null bits, the fields' data }
  TBufUpdate = class;
  PBufRecord = ^TBufRecord;
  TBufRecord = record
    Update: TBufUpdate;
    { while it is saved: the deleted records that were before it }
    Deleted: TBufUpdate;
    { the links of indexes that came later than there was room for }
    More: Pointer;
    { what it was in the change log that it came from as plain data }
    Status: TUpdateStatus;
  end;
  PBufLink = ^TBufLink;
  TBufLink = record
    Prior, Next: PBufRecord;
    Number: LongInt;
  end;

  { What happened to a record since it came }
  TBufUpdate = class
    Kind: TUpdateKind;
    Rec: PBufRecord;
    { a deleted one: the record that came after it, nil at the end }
    NextRec: PBufRecord;
    { the data before the change, nil for a new record }
    OldValues: TRecordBuffer;
    { applied, but not merged yet }
    Applied: Boolean;
    Chain: TBufUpdate;
    Order: Integer;
    { why it couldn't be applied }
    Error: string;
  end;

  { One step that UndoLastChange takes back }
  TBufUndo = class
    Kind: TUpdateKind;
    Rec: PBufRecord;
    { the data before it }
    Data: TRecordBuffer;
    { whether there was a TBufUpdate before it already, and of what kind }
    HadUpdate: Boolean;
    HadKind: TUpdateKind;
  end;

  PBufBookmark = ^TBufBookmark;
  TBufBookmark = record
    BookmarkData: PBufRecord;
    BookmarkInt: Integer;
    BookmarkFlag: TBookmarkFlag;
  end;

  { How records are compared by one field }
  TBufCompareKind = (ckText, ckWideText, ckSmallint, ckInteger, ckLargeint, ckWord, ckBoolean, ckDouble,
    ckBCD, ckBytes, ckVarBytes);
  TBufCompare = record
    Kind: TBufCompareKind;
    Index, Offset, Size: Integer;
    Descending: Boolean;
    Options: TLocateOptions;
  end;
  TBufCompares = array of TBufCompare;

  TBufStore = class;
  TBufIndexKind = (itNormal, itDefault, itCustom, itStatus);
  TBufDatasetIndex = class(TIndexDef)
  private
    FSlot: Integer;
    FKind: TBufIndexKind;
    FDiscardOnClose: Boolean;
    { Whether it has the records, and whether the links' Numbers are right }
    FReady, FNumbered: Boolean;
    FFirst, FLast: PBufRecord;
    FCompares: TBufCompares;
    { the same as an array, when FListed }
    FList: array of PBufRecord;
    FListCount: Integer;
    FListed: Boolean;
    { the dataset that it is for, when it isn't for all }
    FView: TCustomBufDataset;
  public
    destructor Destroy; override;
  end;
  TBufDatasetIndexDefs = class(TIndexDefs)
  private
    FStore: TBufStore;
    function GetBufIndex(AIndex: Integer): TBufDatasetIndex;
  public
    constructor Create(ADataSet: TDataSet); override;
    { nil when there is none }
    function FindIndex(const IndexName: string): TBufDatasetIndex;
    property BufIndexDefs[AIndex: Integer]: TBufDatasetIndex read GetBufIndex;
  end;

  { The records, with all that belongs to them; CloneCursor lets several datasets have one }
  TBufStore = class
    Views: TFPList;
    Indexes: TBufDatasetIndexDefs;
    DefaultIndex: TBufDatasetIndex;
    Count: Integer;
    AllFetched: Boolean;
    { the parts of a record: links and all, null bits, null bits and data }
    Slots, MoreSlots, HeaderSize, NullSize, RecordSize: Integer;
    Positions: array of Integer;
    { the field numbers of the blobs }
    BlobFields: array of Integer;
    Updates, Undo: TFPList;
    LogChanges: Boolean;
    { all TBlobBuffers, each at its OrgBufID }
    Blobs: TFPList;
    AutoIncValue: LongInt;
    { another number after each change }
    Stamp: Integer;
    Names: Integer;
    constructor Create(ADataSet: TCustomBufDataset);
    destructor Destroy; override;
  end;

  { Where a record is among those with the same values in the index's first fields }
  TGroupPosInd = (gbFirst, gbMiddle, gbLast);
  TGroupPosInds = set of TGroupPosInd;
  TBufEachProc = procedure of object;
  { From ApplyRecUpdate: no other change is to be applied }
  EUpdateAbort = class(EDatabaseError);

  TBufKeyIndex = (kiLookup, kiRangeStart, kiRangeEnd, kiCurRangeStart, kiCurRangeEnd, kiSave);
  TBufKey = record
    Data: TRecordBuffer;
    { how many of the index's fields count }
    FieldCount: Integer;
    Exclusive, Filled: Boolean;
  end;
  { What is to be done with a change that couldn't be applied }
  TBufReconcile = (rcSkip, rcAbort, rcMerge, rcCorrect, rcCancel, rcRefresh);

  TRowStateValue = (rsvOriginal, rsvDeleted, rsvInserted, rsvUpdated);
  TRowState = set of TRowStateValue;
  TDataPacketFormat = (dfBinary, dfXML, dfXMLUTF8, dfAny, dfDefault);

  { Reads and writes a dataset's records, with the changes }
  TDataPacketReader = class(TObject)
  private
    FDataSet: TCustomBufDataset;
    FStream: TStream;
  protected
    class function RowStateToByte(const ARowState: TRowState): Byte;
    class function ByteToRowState(const AByte: Byte): TRowState;
    procedure RestoreBlobField(AField: TField; ASource: Pointer; ASize: Integer);
    property DataSet: TCustomBufDataset read FDataSet;
    property Stream: TStream read FStream;
  public
    constructor Create(ADataSet: TCustomBufDataset; AStream: TStream); virtual;
    procedure LoadFieldDefs(var AnAutoIncValue: Integer); virtual; abstract;
    procedure InitLoadRecords; virtual; abstract;
    { Whether there is another record }
    function GetCurrentRecord: Boolean; virtual; abstract;
    function GetRecordRowState(out AUpdOrder: Integer): TRowState; virtual; abstract;
    { What UpdateStatus is for the record when it has no row state }
    function GetRowStatus: TUpdateStatus; virtual;
    { The record into the dataset's current one }
    procedure RestoreRecord; virtual; abstract;
    procedure GotoNextRecord; virtual; abstract;
    procedure StoreFieldDefs(AnAutoIncValue: Integer); virtual; abstract;
    procedure StoreRecord(ARowState: TRowState; AUpdOrder: Integer = 0); virtual; abstract;
    procedure FinalizeStoreRecords; virtual; abstract;
    class function RecognizeStream(AStream: TStream): Boolean; virtual; abstract;
  end;
  TDatapacketReaderClass = class of TDataPacketReader;

  TFpcBinaryDatapacketReader = class(TDataPacketReader)
  private
    FNullBits: TBytes;
    procedure ReadField(AField: TField);
    procedure WriteField(AField: TField);
  protected
    FVersion: Byte;
  public
    constructor Create(ADataSet: TCustomBufDataset; AStream: TStream); override;
    procedure LoadFieldDefs(var AnAutoIncValue: Integer); override;
    procedure StoreFieldDefs(AnAutoIncValue: Integer); override;
    procedure InitLoadRecords; override;
    function GetCurrentRecord: Boolean; override;
    function GetRecordRowState(out AUpdOrder: Integer): TRowState; override;
    procedure RestoreRecord; override;
    procedure GotoNextRecord; override;
    procedure StoreRecord(ARowState: TRowState; AUpdOrder: Integer = 0); override;
    procedure FinalizeStoreRecords; override;
    class function RecognizeStream(AStream: TStream): Boolean; override;
  end;

  TCustomBufDataset = class(TDBDataSet)
  private
    FFileName: TFileName;
    FReadFromFile: Boolean;
    FFileStream: TFileStream;
    FPacketReader: TDataPacketReader;
    FMaxIndexesCount: Integer;
    FStore: TBufStore;
    FCurrentIndex: TBufDatasetIndex;
    FIndexFieldNames, FIndexName: string;
    { where the record being compared, filtered, read or written is }
    FFilterBuffer: TRecordBuffer;
    FReadOnly, FOpen, FRefreshing, FManualMerge: Boolean;
    FSavedState: TDataSetState;
    FPacketRecords: Integer;
    { the current index's current record; or before the first one or after the last }
    FCursor: PBufRecord;
    FPlace: (bpBefore, bpRecord, bpAfter);
    { the TBlobBuffers that the present edit made }
    FEditBlobs: TFPList;
    FAutoIncField: TAutoIncField;
    FParser: TBufDatasetParser;
    FOnUpdateError: TResolverErrorEvent;
    { TClientDataSet's ways where they differ }
    FClientRules: Boolean;
    FCloned, FMadeFields: Boolean;
    FKeys: array[TBufKeyIndex] of TBufKey;
    FKeyIndex: TBufKeyIndex;
    FRangeOn: Boolean;
    FSeenIndex: TBufDatasetIndex;
    FSeenStamp, FSeenCount, FSeenChanges: Integer;
    FStatusFilter: TUpdateStatusSet;
    FStatusIndex, FStatusOrder: TBufDatasetIndex;
    FKeep: PBufRecord;
    FPacketParams: TStrings;
    { several datasets on the same records }
    procedure LeaveStore;
    procedure BeforeChange(Rec: PBufRecord; Going: Boolean);
    procedure AfterChange;
    function OwnName(const S: string): string;
    function CustomIndex: TBufDatasetIndex;
    { indexes }
    function UnusedSlot: Integer;
    procedure AddSlots(Count: Integer);
    procedure ListRecords(Index: TBufDatasetIndex);
    function CountBefore(Key: TRecordBuffer; N: Integer; AndEqual: Boolean): Integer;
    procedure CheckUnique(Data: TRecordBuffer; Rec: PBufRecord);
    { ranges }
    function RangePlace(Rec: PBufRecord): Integer;
    function RangeFirst: PBufRecord;
    function RangeLast: PBufRecord;
    function IsSeen(Rec: PBufRecord): Boolean;
    procedure NumberSeen;
    procedure ForgetSeen;
    function ShowsSome: Boolean;
    { keys }
    procedure NeedKeys;
    procedure FreeKeys;
    procedure CheckIndexed;
    procedure CopyKey(Source, Dest: TBufKeyIndex);
    procedure EditKeyBuffer(K: TBufKeyIndex; Clear: Boolean);
    procedure PostKey(Keep: Boolean);
    procedure FillKey(K: TBufKeyIndex; const Values: array of const);
    function SeekKey(Nearest: Boolean): Boolean;
    function GetKeyExclusive: Boolean;
    procedure SetKeyExclusive(Value: Boolean);
    function GetKeyFieldCount: Integer;
    procedure SetKeyFieldCount(Value: Integer);
    function GetIndexFieldCount: Integer;
    function GetIndexField(I: Integer): TField;
    { the change log }
    procedure BuildStatusIndex;
    function StatusOf(Rec: PBufRecord): TUpdateStatus;
    procedure SetStatusFilter(Value: TUpdateStatusSet);
    procedure AddUndo(Kind: TUpdateKind; Rec: PBufRecord; Data: TRecordBuffer);
    procedure ClearUndo(Rec: PBufRecord);
    procedure ForgetNext(Rec, Next: PBufRecord);
    procedure DropUpdate(U: TBufUpdate);
    function UndoStep: PBufRecord;
    function TakeBack(U: TBufUpdate): PBufRecord;
    function GetSavePoint: Integer;
    procedure SetSavePoint(Value: Integer);
    procedure SetLogChanges(Value: Boolean);
    function GetLogChanges: Boolean;
    procedure MergeUpdate(U: TBufUpdate);
    procedure ShowRecord(Rec: PBufRecord);
    function Reconcile(U: TBufUpdate): Boolean;
    function GetPacketParams: TStrings;
    { records }
    procedure FreeRecord(Rec: PBufRecord);
    procedure FreeAllBlobs;
    function FieldSize(Def: TFieldDef): Integer;
    procedure CalcRecordSize;
    function NewRecord: PBufRecord;
    function DataOf(Rec: PBufRecord): TRecordBuffer;
    function LinkOf(Rec: PBufRecord; Index: TBufDatasetIndex): PBufLink;
    function CopyOfData(Data: TRecordBuffer): TRecordBuffer;
    function CurrentData: TRecordBuffer;
    function BookmarkOf(Buffer: TRecordBuffer): PBufBookmark;
    procedure RecordToBuffer(Rec: PBufRecord; Buffer: TRecordBuffer);
    function Pending(Rec: PBufRecord): TBufUpdate;
    procedure FetchAll;
    function ReadRecord: Boolean;
    procedure FreeUnidirectionalRecord(Rec: PBufRecord);
    { blobs }
    function BlobOf(Data: TRecordBuffer; I: Integer): PBlobBuffer;
    procedure FreeBlobs(Data, Except1, Except2: TRecordBuffer);
    procedure KeepEditBlobs;
    procedure KeepLoadedBlob(Position: Integer; Blob: PBlobBuffer);
    { indexes }
    procedure InitDefaultIndexes;
    procedure SetUpIndex(Index: TBufDatasetIndex);
    function MakeCompare(AField: TField): TBufCompare;
    { by all of C's fields, or the first Count }
    function CompareData(const C: TBufCompares; A, B: TRecordBuffer; Count: Integer = -1): Integer;
    function IsKept(Index: TBufDatasetIndex): Boolean;
    procedure LinkBefore(Index: TBufDatasetIndex; Rec, Before: PBufRecord);
    procedure Unlink(Index: TBufDatasetIndex; Rec: PBufRecord);
    procedure Reorder(Index: TBufDatasetIndex; Rec: PBufRecord);
    procedure InsertIntoIndexes(Rec, Before: PBufRecord);
    procedure RemoveFromIndexes(Rec: PBufRecord);
    procedure ReorderInIndexes(Rec: PBufRecord);
    procedure BuildIndex(Index: TBufDatasetIndex);
    procedure BuildIndexes;
    procedure NumberRecords(Index: TBufDatasetIndex);
    procedure UseIndex(Index: TBufDatasetIndex);
    procedure SetUpCustomIndex;
    procedure BuildCustomIndex;
    { moving }
    function StepForward: Boolean;
    function StepBackward: Boolean;
    function IsCurrentValid: Boolean;
    procedure GotoRecord(Rec: PBufRecord; DoEvents: Boolean);
    { changes }
    function StillThere(Rec: PBufRecord): PBufRecord;
    procedure CancelUpdate(U: TBufUpdate);
    function ApplyOne(U: TBufUpdate; MaxErrors: Integer; var Failed: Integer): TResolverResponse;
    procedure HandleApplyError(E: Exception; U: TBufUpdate; MaxErrors: Integer; var Failed: Integer;
      var Response: TResolverResponse);
    { files }
    procedure LoadFieldDefsFromFile;
    procedure LoadRecordsFromFile;
    procedure LoadOneRecord(Orders: TFPList);
    procedure StoreData(Data: TRecordBuffer; State: TRowState; Order: Integer);
    procedure StoreDeleted(U: TBufUpdate);
    procedure StoreRecordOf(Rec: PBufRecord);
    function ChainDeleted: TBufUpdate;
    procedure ParseFilter(const AFilter: string);
    function FindRecordWith(const KeyFields: string; const KeyValues: Variant; Options: TLocateOptions): PBufRecord;
    function KeyMatches(Rec: PBufRecord; const C: TBufCompares; Key, Buffer: TRecordBuffer): Boolean;
    { properties }
    function GetBufUniDirectional: Boolean;
    procedure SetBufUniDirectional(const AValue: Boolean);
    function GetIndexDefs: TIndexDefs;
    function GetIndexFieldNames: string;
    procedure SetIndexFieldNames(const AValue: string);
    function GetIndexName: string;
    procedure SetIndexName(AValue: string);
    procedure SetMaxIndexesCount(const AValue: Integer);
  protected
    class function DefaultReadFileFormat: TDataPacketFormat; virtual;
    class function DefaultWriteFileFormat: TDataPacketFormat; virtual;
    class function DefaultPacketClass: TDatapacketReaderClass; virtual;
    function CreateDefaultPacketReader(AStream: TStream): TDataPacketReader; virtual;
    procedure SetPacketRecords(AValue: Integer); virtual;
    procedure SetRecNo(Value: LongInt); override;
    function GetRecNo: LongInt; override;
    function GetChangeCount: Integer; virtual;
    function AllocRecordBuffer: TRecordBuffer; override;
    procedure FreeRecordBuffer(var Buffer: TRecordBuffer); override;
    procedure ClearCalcFields(Buffer: TRecordBuffer); override;
    procedure InternalInitRecord(Buffer: TRecordBuffer); override;
    function GetCanModify: Boolean; override;
    function GetRecord(Buffer: TRecordBuffer; GetMode: TGetMode; DoCheck: Boolean): TGetResult; override;
    procedure DoBeforeClose; override;
    procedure InternalInitFieldDefs; override;
    procedure InternalOpen; override;
    procedure InternalClose; override;
    function GetRecordSize: Word; override;
    procedure InternalPost; override;
    procedure InternalCancel; override;
    procedure InternalDelete; override;
    procedure InternalFirst; override;
    procedure InternalLast; override;
    procedure InternalSetToRecord(Buffer: TRecordBuffer); override;
    procedure InternalGotoBookmark(ABookmark: Pointer); override;
    procedure SetBookmarkData(Buffer: TRecordBuffer; Data: Pointer); override;
    procedure SetBookmarkFlag(Buffer: TRecordBuffer; Value: TBookmarkFlag); override;
    procedure GetBookmarkData(Buffer: TRecordBuffer; Data: Pointer); override;
    function GetBookmarkFlag(Buffer: TRecordBuffer): TBookmarkFlag; override;
    function IsCursorOpen: Boolean; override;
    function GetRecordCount: LongInt; override;
    { One change to where the records came from: the record is the active one, its fields have OldValue }
    procedure ApplyRecUpdate(UpdateKind: TUpdateKind); virtual;
    procedure SetOnUpdateError(const AValue: TResolverErrorEvent);
    procedure SetFilterText(const Value: string); override;
    procedure SetFilterOptions(Value: TFilterOptions); override;
    procedure SetFiltered(Value: Boolean); override;
    procedure InternalRefresh; override;
    procedure DataEvent(Event: TDataEvent; Info: PtrInt); override;
    function GetNewBlobBuffer: PBlobBuffer;
    function GetNewWriteBlobBuffer: PBlobBuffer;
    procedure FreeBlobBuffer(var ABlobBuffer: PBlobBuffer);
    function InternalAddIndex(const AName, AFields: string; AOptions: TIndexOptions;
      const ADescFields: string; const ACaseInsFields: string): TBufDatasetIndex; virtual;
    procedure BeforeRefreshOpenCursor; virtual;
    procedure DoFilterRecord(out Acceptable: Boolean); virtual;
    procedure SetReadOnly(AValue: Boolean); virtual;
    function IsReadFromPacket: Boolean;
    { Reads the next PacketRecords records; how many there were }
    function GetNextPacket: Integer;
    function GetPacketReader(const Format: TDataPacketFormat; const AStream: TStream): TDataPacketReader;
      virtual;
    { For a descendant that gets its records from somewhere: the next record, one field of it (False: null)
      and a blob }
    function Fetch: Boolean; virtual;
    function LoadField(FieldDef: TFieldDef; Buffer: Pointer; out CreateBlob: Boolean): Boolean; virtual;
    procedure LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField); virtual; abstract;
    function DoLocate(const KeyFields: string; const KeyValues: Variant; Options: TLocateOptions;
      DoEvents: Boolean): Boolean;
    property Refreshing: Boolean read FRefreshing;
    property ClientRules: Boolean read FClientRules write FClientRules;
    { The records whose values of the current index's first fields are those of the master's }
    procedure SetLinkRange(MasterFields: TList);
    procedure EndLinkRange;
    { Each change to ApplyRecUpdate, all or none of them; the result: how many had errors }
    function ApplyChanges(MaxErrors: Integer): Integer;
    procedure ApplyStart; virtual;
    { What ApplyRecUpdate has changed in the record stays }
    procedure KeepShownRecord;
    procedure ApplyFinish(Commit: Boolean); virtual;
    function OnReconcileUpdate(E: EUpdateError; Kind: TUpdateKind): TBufReconcile; virtual;
    { The changes alone, each record as it was and as it is }
    procedure GetDeltaPacket(AWriter: TDataPacketReader);
    procedure SaveOnClose; virtual;
    { Whether FileName is to be read now }
    function LoadsFile: Boolean; virtual;
    procedure CloseCursor; override;
    { Proc for each record that is seen, its fields having their values. Level: only those with the same values
      as the current one in so many of the index's first fields }
    procedure EachRecord(Level: Integer; Proc: TBufEachProc);
    { Another number when other records are to be seen }
    function SeenVersion: Int64;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    function GetFieldData(Field: TField; Buffer: Pointer; NativeFormat: Boolean): Boolean; override;
    function GetFieldData(Field: TField; Buffer: Pointer): Boolean; override;
    procedure SetFieldData(Field: TField; Buffer: Pointer; NativeFormat: Boolean); override;
    procedure SetFieldData(Field: TField; Buffer: Pointer); override;
    procedure ApplyUpdates; overload; virtual;
    procedure ApplyUpdates(MaxErrors: Integer); overload; virtual;
    procedure MergeChangeLog;
    procedure RevertRecord;
    procedure CancelUpdates; virtual;
    function Locate(const KeyFields: string; const KeyValues: Variant; Options: TLocateOptions): Boolean;
      override;
    function Lookup(const KeyFields: string; const KeyValues: Variant; const ResultFields: string): Variant;
      override;
    function UpdateStatus: TUpdateStatus; override;
    function CreateBlobStream(Field: TField; Mode: TBlobStreamMode): TStream; override;
    procedure AddIndex(const AName, AFields: string; AOptions: TIndexOptions; const ADescFields: string = '';
      const ACaseInsFields: string = ''); virtual;
    procedure ClearIndexes;
    procedure SetDatasetPacket(AReader: TDataPacketReader);
    procedure GetDatasetPacket(AWriter: TDataPacketReader);
    procedure LoadFromStream(AStream: TStream; Format: TDataPacketFormat = dfDefault);
    procedure SaveToStream(AStream: TStream; Format: TDataPacketFormat = dfBinary);
    procedure LoadFromFile(AFileName: string = ''; Format: TDataPacketFormat = dfDefault);
    procedure SaveToFile(AFileName: string = ''; Format: TDataPacketFormat = dfBinary);
    { An empty dataset with the fields of FieldDefs, or of Fields }
    procedure CreateDataset;
    { Closes it, and takes the fields away }
    procedure Clear;
    function BookmarkValid(ABookmark: TBookmark): Boolean; override;
    function CompareBookmarks(Bookmark1, Bookmark2: TBookmark): LongInt; override;
    procedure CopyFromDataset(DataSet: TDataSet; CopyData: Boolean = True);
    procedure Post; override;
    procedure Cancel; override;
    { The records of Source, seen on their own: what one changes, the other has }
    procedure CloneCursor(Source: TCustomBufDataset; Reset: Boolean; KeepSettings: Boolean = False); virtual;
    procedure DeleteIndex(const AName: string);
    function GetGroupState(Level: Integer): TGroupPosInds;
    { On the current index: the record with these values in its first fields }
    function FindKey(const KeyValues: array of const): Boolean;
    procedure FindNearest(const KeyValues: array of const);
    { The fields are the key's until GotoKey, GotoNearest, Post or Cancel }
    procedure SetKey;
    procedure EditKey;
    function GotoKey: Boolean;
    procedure GotoNearest;
    { Only the records from Start to End }
    procedure SetRange(const StartValues, EndValues: array of const);
    procedure SetRangeStart;
    procedure SetRangeEnd;
    procedure EditRangeStart;
    procedure EditRangeEnd;
    procedure ApplyRange;
    procedure CancelRange;
    function UndoLastChange(FollowChange: Boolean): Boolean;
    procedure EmptyDataSet;
    { How many steps there are to undo; setting it goes back to where there were so many }
    property SavePoint: Integer read GetSavePoint write SetSavePoint;
    property LogChanges: Boolean read GetLogChanges write SetLogChanges;
    { Only the records with one of these states, those deleted too; [] is all that there are now }
    property StatusFilter: TUpdateStatusSet read FStatusFilter write SetStatusFilter;
    property KeyExclusive: Boolean read GetKeyExclusive write SetKeyExclusive;
    property KeyFieldCount: Integer read GetKeyFieldCount write SetKeyFieldCount;
    property IndexFieldCount: Integer read GetIndexFieldCount;
    property IndexFields[I: Integer]: TField read GetIndexField;
    { Values that are saved with the records (only in XML) }
    property PacketParams: TStrings read GetPacketParams;
    property ChangeCount: Integer read GetChangeCount;
    property MaxIndexesCount: Integer read FMaxIndexesCount write SetMaxIndexesCount default 2;
    property ReadOnly: Boolean read FReadOnly write SetReadOnly default False;
    property ManualMergeChangeLog: Boolean read FManualMerge write FManualMerge default False;
  published
    { Loaded from this file when it is opened, saved there when it is closed }
    property FileName: TFileName read FFileName write FFileName;
    property PacketRecords: Integer read FPacketRecords write SetPacketRecords default 10;
    property OnUpdateError: TResolverErrorEvent read FOnUpdateError write SetOnUpdateError;
    property IndexDefs: TIndexDefs read GetIndexDefs;
    property IndexName: string read GetIndexName write SetIndexName;
    property IndexFieldNames: string read GetIndexFieldNames write SetIndexFieldNames;
    property UniDirectional: Boolean read GetBufUniDirectional write SetBufUniDirectional default False;
  end;

  TBufDataset = class(TCustomBufDataset)
  published
    property MaxIndexesCount;
    property FieldDefs;
    property Active;
    property AutoCalcFields;
    property Filter;
    property Filtered;
    property ReadOnly;
    property AfterCancel;
    property AfterClose;
    property AfterDelete;
    property AfterEdit;
    property AfterInsert;
    property AfterOpen;
    property AfterPost;
    property AfterScroll;
    property BeforeCancel;
    property BeforeClose;
    property BeforeDelete;
    property BeforeEdit;
    property BeforeInsert;
    property BeforeOpen;
    property BeforePost;
    property BeforeScroll;
    property OnCalcFields;
    property OnDeleteError;
    property OnEditError;
    property OnFilterRecord;
    property OnNewRecord;
    property OnPostError;
  end;

procedure RegisterDatapacketReader(ADatapacketReaderClass: TDatapacketReaderClass; AFormat: TDataPacketFormat);

implementation

uses
  Variants, DBConst, FmtBCD;

const
  SDefaultIndex = 'DEFAULT_ORDER';
  SCustomIndex = 'CUSTOM_ORDER';
  SDesc = ' DESC';
  SKeyViolation = 'Key violation.';
  STooManyLinks = 'MasterFields has more fields than the index';

type
  TPacketReaderEntry = record
    ReaderClass: TDatapacketReaderClass;
    Format: TDataPacketFormat;
  end;

  TBufBlobStream = class(TStream)
  private
    FField: TBlobField;
    FDataSet: TCustomBufDataset;
    FBlob: PBlobBuffer;
    FPosition: Int64;
    FModified: Boolean;
  protected
    function GetSize: Int64; override;
  public
    constructor Create(Field: TBlobField; Mode: TBlobStreamMode);
    destructor Destroy; override;
    function Seek(const Offset: Int64; Origin: TSeekOrigin): Int64; override;
    function Read(var Buffer; Count: LongInt): LongInt; override;
    function Write(const Buffer; Count: LongInt): LongInt; override;
  end;

var
  PacketReaders: array of TPacketReaderEntry;

{ --- small helpers --- }

function Aligned(N, Size: Integer): Integer;
begin
  Result := (N + Size - 1) div Size * Size;
end;

{ the null bits: 1 is null }
function IsNull(Data: TRecordBuffer; I: Integer): Boolean;
begin
  Result := Ord(Data[I shr 3]) and (1 shl (I and 7)) <> 0;
end;

procedure SetNull(Data: TRecordBuffer; I: Integer; Value: Boolean);
begin
  if Value then
    Data[I shr 3] := AnsiChar(Ord(Data[I shr 3]) or (1 shl (I and 7)))
  else
    Data[I shr 3] := AnsiChar(Ord(Data[I shr 3]) and not (1 shl (I and 7)));
end;

{$I bufrecords.inc}
{$I bufindexes.inc}
{$I bufupdates.inc}
{$I bufpackets.inc}
{$I bufkeys.inc}

initialization

finalization
  PacketReaders := nil;
end.
