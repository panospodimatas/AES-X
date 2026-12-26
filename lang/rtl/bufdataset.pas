unit BufDataset;
{ gxPascal's BufDataset, with the names of Free Pascal's: a dataset whose records are all in memory.
  TBufDataset works on its own (CreateDataset, SaveToFile and LoadFromFile), TCustomBufDataset is what
  SQLDB's queries are made of. It has indexes (AddIndex, IndexName, IndexFieldNames 'a;b DESC'), filters,
  Locate and Lookup, and it knows what has changed since the records came: CancelUpdates, RevertRecord,
  ApplyUpdates and MergeChangeLog.

  Files are Free Pascal's binary format 2.0. dfXML needs a reader of its own, as in Free Pascal
  (RegisterDatapacketReader). }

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

  TBufIndexKind = (itNormal, itDefault, itCustom);
  TBufDatasetIndex = class(TIndexDef)
  private
    FSlot: Integer;
    FKind: TBufIndexKind;
    FDiscardOnClose: Boolean;
    { Whether it has the records, and whether the links' Numbers are right }
    FReady, FNumbered: Boolean;
    FFirst, FLast: PBufRecord;
    FCompares: TBufCompares;
  public
    destructor Destroy; override;
  end;
  TBufDatasetIndexDefs = class(TIndexDefs)
  private
    function GetBufIndex(AIndex: Integer): TBufDatasetIndex;
  public
    constructor Create(ADataSet: TDataSet); override;
    { nil when there is none }
    function FindIndex(const IndexName: string): TBufDatasetIndex;
    property BufIndexDefs[AIndex: Integer]: TBufDatasetIndex read GetBufIndex;
  end;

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
    FIndexes: TBufDatasetIndexDefs;
    FDefaultIndex, FCurrentIndex: TBufDatasetIndex;
    FIndexFieldNames, FIndexName: string;
    { where the record being compared, filtered, read or written is }
    FFilterBuffer: TRecordBuffer;
    FCount: Integer;
    FReadOnly, FOpen, FAllFetched, FRefreshing, FManualMerge: Boolean;
    FSavedState: TDataSetState;
    FPacketRecords: Integer;
    { the parts of a record: links and all, null bits, null bits and data }
    FSlots, FHeaderSize, FNullSize, FRecordSize: Integer;
    FPositions: array of Integer;
    { the field numbers of the blobs }
    FBlobFields: array of Integer;
    { the current index's current record; or before the first one or after the last }
    FCursor: PBufRecord;
    FPlace: (bpBefore, bpRecord, bpAfter);
    FUpdates: TFPList;
    { all TBlobBuffers, each at its OrgBufID, and those the present edit made }
    FBlobs, FEditBlobs: TFPList;
    FAutoIncValue: LongInt;
    FAutoIncField: TAutoIncField;
    FParser: TBufDatasetParser;
    FOnUpdateError: TResolverErrorEvent;
    { records }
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
    function CompareData(const C: TBufCompares; A, B: TRecordBuffer): Integer;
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
    function FindKey(const KeyFields: string; const KeyValues: Variant; Options: TLocateOptions): PBufRecord;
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

initialization

finalization
  PacketReaders := nil;
end.
