unit SQLDB;
{ gxPascal's SQLDB: SQL databases, by Free Pascal's names. A TSQLConnection (TSQLite3Connection of
  SQLite3Conn) is the database, a TSQLTransaction holds the work done on it together, a TSQLQuery is a dataset
  of what a SELECT gives, whose changes ApplyUpdates writes back, and a TSQLScript runs many statements }

{$MODE DELPHI}
{$H+}

interface

uses
  SysUtils, Classes, DB, BufDataset, SQLScript, SQLTypes;

type
  TSchemaType = SQLTypes.TSchemaType;
  TStatementType = SQLTypes.TStatementType;
  TDBEventType = SQLTypes.TDBEventType;
  TDBEventTypes = SQLTypes.TDBEventTypes;
  TQuoteChars = SQLTypes.TQuoteChars;
  TRowsCount = LargeInt;

const
  { the word a statement of each type starts with }
  StatementTokens: array[TStatementType] of string = ('(unknown)', 'select', 'insert', 'update', 'delete',
    'create', 'get', 'put', 'execute', 'start', 'commit', 'rollback', '?');
  { the field with the name, when a schema is asked for }
  TSchemaObjectNames: array[TSchemaType] of string = ('???', 'table_name', '???', 'procedure_name',
    'column_name', 'param_name', 'index_name', 'package_name', 'schema_name', 'sequence');
  SingleQuotes: TQuoteChars = ('''', '''');
  DoubleQuotes: TQuoteChars = ('"', '"');
  LogAllEvents = [detCustom, detPrepare, detExecute, detFetch, detCommit, detRollBack];
  LogAllEventsExtra = [detCustom, detPrepare, detExecute, detFetch, detCommit, detRollBack, detParamValue,
    detActualSQL];

  stNoSchema = SQLTypes.stNoSchema;
  stTables = SQLTypes.stTables;
  stSysTables = SQLTypes.stSysTables;
  stProcedures = SQLTypes.stProcedures;
  stColumns = SQLTypes.stColumns;
  stProcedureParams = SQLTypes.stProcedureParams;
  stIndexes = SQLTypes.stIndexes;
  stPackages = SQLTypes.stPackages;
  stSchemata = SQLTypes.stSchemata;
  stSequences = SQLTypes.stSequences;

  stUnknown = SQLTypes.stUnknown;
  stSelect = SQLTypes.stSelect;
  stInsert = SQLTypes.stInsert;
  stUpdate = SQLTypes.stUpdate;
  stDelete = SQLTypes.stDelete;
  stDDL = SQLTypes.stDDL;
  stGetSegment = SQLTypes.stGetSegment;
  stPutSegment = SQLTypes.stPutSegment;
  stExecProcedure = SQLTypes.stExecProcedure;
  stStartTrans = SQLTypes.stStartTrans;
  stCommit = SQLTypes.stCommit;
  stRollback = SQLTypes.stRollback;
  stSelectForUpd = SQLTypes.stSelectForUpd;

  detCustom = SQLTypes.detCustom;
  detPrepare = SQLTypes.detPrepare;
  detExecute = SQLTypes.detExecute;
  detFetch = SQLTypes.detFetch;
  detCommit = SQLTypes.detCommit;
  detRollBack = SQLTypes.detRollBack;
  detParamValue = SQLTypes.detParamValue;
  detActualSQL = SQLTypes.detActualSQL;

  DefaultMacroChar = '%';

type
  { What a statement is, as far as SQLDB reads it }
  TSQLStatementInfo = record
    StatementType: TStatementType;
    { a SELECT's only table; '' and not Updateable when it has more }
    TableName: string;
    Updateable: Boolean;
    { where the condition after WHERE is, for ServerFilter; without a WHERE, where one would go }
    WhereStartPos, WhereStopPos: Integer;
  end;

  TSQLConnection = class;
  TSQLTransaction = class;
  TCustomSQLQuery = class;
  TCustomSQLStatement = class;
  TSQLQuery = class;
  TSQLScript = class;

  { What a connection keeps for a transaction or a statement }
  TSQLHandle = class(TObject)
  end;

  TSQLCursor = class(TSQLHandle)
  public
    FDirect: Boolean;
    FPrepared: Boolean;
    FSelectable: Boolean;
    FInitFieldDef: Boolean;
    FStatementType: TStatementType;
    FSchemaType: TSchemaType;
  end;

  ESQLDatabaseError = class(EDatabaseError)
  public
    { the database's own }
    ErrorCode: Integer;
    SQLState: string;
    constructor CreateFmt(const Fmt: string; const Args: array of const; Comp: TComponent;
      AErrorCode: Integer; ASQLState: string); overload;
  end;

  TSQLDBFieldDef = class(TFieldDef)
  private
    FData: Pointer;
  public
    property SQLDBData: Pointer read FData write FData;
  end;

  TSQLDBFieldDefs = class(TFieldDefs)
  protected
    class function FieldDefClass: TFieldDefClass; override;
  end;

  TSQLDBParam = class(TParam)
  private
    FFieldDef: TFieldDef;
    FData: Pointer;
  public
    property FieldDef: TFieldDef read FFieldDef write FFieldDef;
    property SQLDBData: Pointer read FData write FData;
  end;

  TSQLDBParams = class(TParams)
  protected
    class function ParamClass: TParamClass; override;
  end;

  { The indexes of a query's table, in the database }
  TServerIndexDefs = class(TIndexDefs)
  public
    constructor Create(ADataSet: TDataSet); override;
    procedure Update; override;
  end;

  TDBLogNotifyEvent = procedure(Sender: TSQLConnection; EventType: TDBEventType; const Msg: string) of object;

  { What a kind of database can do }
  TConnOption = (sqSupportParams, sqSupportEmptyDatabaseName, sqEscapeSlash, sqEscapeRepeat,
    sqImplicitTransaction, sqLastInsertID, sqSupportReturning, sqSequences);
  TConnOptions = set of TConnOption;

  TSQLConnectionOption = (scoExplicitConnect, scoApplyUpdatesChecksRowsAffected);
  TSQLConnectionOptions = set of TSQLConnectionOption;

  TConnInfoType = (citAll = -1, citServerType, citServerVersion, citServerVersionString, citClientName,
    citClientVersion);

  TSQLConnection = class(TDatabase)
  private
    FFieldNameQuoteChars: TQuoteChars;
    FOptions: TSQLConnectionOptions;
    FTransaction: TSQLTransaction;
    FUserName, FPassword, FHostName, FCharSet, FRole: string;
    FCodePage: TSystemCodePage;
    FStatements: TThreadList;
    FLogEvents: TDBEventTypes;
    FOnLog: TDBLogNotifyEvent;
    function GetPort: Cardinal;
    procedure SetPort(const AValue: Cardinal);
    function AttemptCommit(Trans: TSQLHandle): Boolean;
    function AttemptRollBack(Trans: TSQLHandle): Boolean;
    function QuotedName(const AName: string): string;
    function FieldNames(Query: TCustomSQLQuery; Flag: TProviderFlag): string;
    procedure AddReturning(var SQL: string; Query: TCustomSQLQuery; Flag: TProviderFlag; var Wanted: Boolean);
    function ConstructWhere(Query: TCustomSQLQuery; const Statement: string): string;
    function UpdateStatementFor(Query: TCustomSQLQuery; UpdateKind: TUpdateKind; out Returning: Boolean):
      TCustomSQLQuery;
    procedure SetUpdateParam(Query: TCustomSQLQuery; P: TParam);
  protected
    FConnOptions: TConnOptions;
    FSQLFormatSettings: TFormatSettings;
    { the statements that write a query's changes; a kind of database can have its own }
    procedure AddFieldToUpdateWherePart(var SQL_Where: string; UpdateMode: TUpdateMode; F: TField); virtual;
    function ConstructInsertSQL(Query: TCustomSQLQuery; var ReturningClause: Boolean): string; virtual;
    function ConstructUpdateSQL(Query: TCustomSQLQuery; var ReturningClause: Boolean): string; virtual;
    function ConstructDeleteSQL(Query: TCustomSQLQuery): string; virtual;
    function ConstructRefreshSQL(Query: TCustomSQLQuery; UpdateKind: TUpdateKind): string; virtual;
    function CreateCustomQuery(AOwner: TComponent): TCustomSQLQuery; virtual;
    function InitialiseUpdateStatement(Query: TCustomSQLQuery; var Qry: TCustomSQLQuery): TCustomSQLQuery;
    procedure ApplyFieldUpdate(C: TSQLCursor; P: TSQLDBParam; F: TField; UseOldValue: Boolean); virtual;
    procedure ApplyRecUpdate(Query: TCustomSQLQuery; UpdateKind: TUpdateKind); virtual;
    function RefreshLastInsertID(Query: TCustomSQLQuery; Field: TField): Boolean; virtual;
    procedure GetDBInfo(const ASchemaType: TSchemaType; const ASchemaObjectName, AReturnField: string;
      AList: TStrings);
    function GetConnectionCharSet: string; virtual;
    procedure SetTransaction(Value: TSQLTransaction); virtual;
    procedure DoConnect; override;
    procedure DoInternalConnect; override;
    procedure DoInternalDisconnect; override;
    function GetAsString(Param: TParam): RawByteString;
    function GetAsSQLText(Field: TField): string; overload; virtual;
    function GetAsSQLText(Param: TParam): string; overload; virtual;
    function GetHandle: Pointer; virtual;
    function LogEvent(EventType: TDBEventType): Boolean;
    procedure LogParams(const AParams: TParams); virtual;
    procedure Log(EventType: TDBEventType; const Msg: string); virtual;
    procedure RegisterStatement(S: TCustomSQLStatement);
    procedure UnRegisterStatement(S: TCustomSQLStatement);
    { statements }
    function AllocateCursorHandle: TSQLCursor; virtual; abstract;
    procedure DeAllocateCursorHandle(var Cursor: TSQLCursor); virtual; abstract;
    function StrToStatementType(S: string): TStatementType; virtual;
    procedure PrepareStatement(Cursor: TSQLCursor; ATransaction: TSQLTransaction; Buf: string;
      AParams: TParams); virtual; abstract;
    procedure UnPrepareStatement(Cursor: TSQLCursor); virtual; abstract;
    procedure Execute(Cursor: TSQLCursor; ATransaction: TSQLTransaction; AParams: TParams); virtual; abstract;
    function RowsAffected(Cursor: TSQLCursor): TRowsCount; virtual;
    { the next row, one field of it (False: null) and a blob }
    function Fetch(Cursor: TSQLCursor): Boolean; virtual; abstract;
    procedure AddFieldDefs(Cursor: TSQLCursor; FieldDefs: TFieldDefs); virtual; abstract;
    function AddFieldDef(AFieldDefs: TFieldDefs; AFieldNo: LongInt; const AName: string;
      ADataType: TFieldType; ASize, APrecision: Integer; AByteSize, ARequired, AReadOnly: Boolean): TFieldDef;
    function LoadField(Cursor: TSQLCursor; FieldDef: TFieldDef; Buffer: Pointer; out CreateBlob: Boolean):
      Boolean; virtual; abstract;
    procedure LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField; Cursor: TSQLCursor;
      ATransaction: TSQLTransaction); virtual; abstract;
    procedure FreeFldBuffers(Cursor: TSQLCursor); virtual;
    { transactions }
    function AllocateTransactionHandle: TSQLHandle; virtual; abstract;
    function GetTransactionHandle(Trans: TSQLHandle): Pointer; virtual; abstract;
    function Commit(Trans: TSQLHandle): Boolean; virtual; abstract;
    function RollBack(Trans: TSQLHandle): Boolean; virtual; abstract;
    function StartImplicitTransaction(Trans: TSQLHandle; AParams: string): Boolean; virtual;
    function StartDBTransaction(Trans: TSQLHandle; AParams: string): Boolean; virtual; abstract;
    procedure CommitRetaining(Trans: TSQLHandle); virtual; abstract;
    procedure RollBackRetaining(Trans: TSQLHandle); virtual; abstract;
    { the database about itself }
    procedure UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string); virtual;
    function GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern: string): string;
      virtual;
    function GetNextValueSQL(const SequenceName: string; IncrementBy: Integer): string; virtual;
    { gxPascal's own, around a statement that may fail without ending the transaction's work (PostgreSQL's
      does): True when EndStep is to be called }
    function StartStep(ATransaction: TSQLTransaction): Boolean; virtual;
    procedure EndStep(ATransaction: TSQLTransaction; Failed: Boolean); virtual;
    procedure MaybeConnect;
    property Statements: TThreadList read FStatements;
    property Port: Cardinal read GetPort write SetPort;
    property CodePage: TSystemCodePage read FCodePage;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure StartTransaction; override;
    procedure EndTransaction; override;
    { Runs a statement without results }
    procedure ExecuteDirect(SQL: string); overload; virtual;
    procedure ExecuteDirect(SQL: string; ATransaction: TSQLTransaction); overload; virtual;
    { The names, with their schemas; how many }
    function GetObjectNames(ASchemaType: TSchemaType; AList: TSqlObjectIdentifierList): Integer; virtual;
    procedure GetTableNames(List: TStrings; SystemTables: Boolean = False); virtual;
    procedure GetProcedureNames(List: TStrings); virtual;
    procedure GetFieldNames(const TableName: string; List: TStrings); virtual;
    procedure GetSchemaNames(List: TStrings); virtual;
    procedure GetSequenceNames(List: TStrings); virtual;
    function GetConnectionInfo(InfoType: TConnInfoType): string; virtual;
    function GetStatementInfo(const ASQL: string): TSQLStatementInfo; virtual;
    procedure CreateDB; virtual;
    procedure DropDB; virtual;
    function GetNextValue(const SequenceName: string; IncrementBy: Integer = 1): Int64; virtual;
    property ConnOptions: TConnOptions read FConnOptions;
    property Handle: Pointer read GetHandle;
    property FieldNameQuoteChars: TQuoteChars read FFieldNameQuoteChars write FFieldNameQuoteChars;
  published
    property Password: string read FPassword write FPassword;
    property Transaction: TSQLTransaction read FTransaction write SetTransaction;
    property UserName: string read FUserName write FUserName;
    property CharSet: string read FCharSet write FCharSet;
    property HostName: string read FHostName write FHostName;
    property OnLog: TDBLogNotifyEvent read FOnLog write FOnLog;
    property LogEvents: TDBEventTypes read FLogEvents write FLogEvents default LogAllEvents;
    property Options: TSQLConnectionOptions read FOptions write FOptions default [];
    property Role: string read FRole write FRole;
    property Connected;
    property DatabaseName;
    property KeepConnection;
    property LoginPrompt;
    property Params;
    property OnLogin;
  end;

  TCommitRollbackAction = (caNone, caCommit, caCommitRetaining, caRollback, caRollbackRetaining);

  TSQLTransactionOption = (stoUseImplicit, stoExplicitStart);
  TSQLTransactionOptions = set of TSQLTransactionOption;

  TSQLTransaction = class(TDBTransaction)
  private
    FOptions: TSQLTransactionOptions;
    FTrans: TSQLHandle;
    FAction: TCommitRollbackAction;
    FParams: TStringList;
    function GetSQLConnection: TSQLConnection;
    procedure SetSQLConnection(AValue: TSQLConnection);
    procedure SetOptions(AValue: TSQLTransactionOptions);
    procedure SetParams(const AValue: TStringList);
    procedure CheckImplicit(Value: TSQLConnection; AOptions: TSQLTransactionOptions);
    procedure Ended;
  protected
    procedure MaybeStartTransaction;
    function AllowClose(DS: TDBDataSet): Boolean; override;
    function GetHandle: Pointer; virtual;
    procedure SetDatabase(Value: TDatabase); override;
    function LogEvent(EventType: TDBEventType): Boolean;
    procedure Log(EventType: TDBEventType; const Msg: string); virtual;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    { ends it, and closes its queries; the Retaining ones go on with a new one }
    procedure Commit; override;
    procedure CommitRetaining; override;
    procedure Rollback; override;
    procedure RollbackRetaining; override;
    procedure StartTransaction; override;
    { ends it as Action says }
    procedure EndTransaction; override;
    property Handle: Pointer read GetHandle;
    property SQLConnection: TSQLConnection read GetSQLConnection write SetSQLConnection;
  published
    property Action: TCommitRollbackAction read FAction write FAction default caRollback;
    property Database;
    property Params: TStringList read FParams write SetParams;
    property Options: TSQLTransactionOptions read FOptions write SetOptions default [];
  end;

  TCustomSQLStatement = class(TComponent)
  private
    FCursor: TSQLCursor;
    FDatabase: TSQLConnection;
    FTransaction: TSQLTransaction;
    FParams, FMacros: TParams;
    FParamCheck, FMacroCheck, FParseSQL: Boolean;
    FMacroChar: Char;
    FSQL: TStrings;
    { as it goes to the database, but for the parameters }
    FServerSQL: string;
    { prepared only for this once }
    FDoUnPrepare: Boolean;
    FDataLink: TDataLink;
    FRowsAffected: TRowsCount;
    function ExpandMacros(const OrigSQL: string): string;
    procedure SetDatabase(AValue: TSQLConnection);
    procedure SetTransaction(AValue: TSQLTransaction);
    procedure SetSQL(AValue: TStrings);
    procedure SetParams(AValue: TParams);
    procedure SetMacros(AValue: TParams);
    procedure SetMacroChar(AValue: Char);
    procedure SetMacroCheck(AValue: Boolean);
    function ParseOptions(Macro: Boolean): TSQLParseOptions;
    procedure ReadParams(Into: TParams; Macro: Boolean);
    procedure RecreateMacros;
    function GetPrepared: Boolean;
    procedure CheckPrepare;
    procedure CheckUnprepare;
  protected
    function CreateDataLink: TDataLink; virtual;
    procedure OnChangeSQL(Sender: TObject); virtual;
    function GetDataSource: TDataSource; virtual;
    procedure SetDataSource(AValue: TDataSource); virtual;
    procedure CopyParamsFromMaster(CopyBound: Boolean); virtual;
    procedure AllocateCursor;
    procedure DeAllocateCursor;
    function GetSchemaType: TSchemaType; virtual;
    function GetSchemaObjectName: string; virtual;
    function GetSchemaPattern: string; virtual;
    function IsSelectable: Boolean; virtual;
    procedure GetStatementInfo(var ASQL: string; out Info: TSQLStatementInfo); virtual;
    procedure DoExecute; virtual;
    procedure DoPrepare; virtual;
    procedure DoUnPrepare; virtual;
    function CreateParams: TSQLDBParams; virtual;
    function LogEvent(EventType: TDBEventType): Boolean;
    procedure Log(EventType: TDBEventType; const Msg: string); virtual;
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    property Cursor: TSQLCursor read FCursor;
    property Database: TSQLConnection read FDatabase write SetDatabase;
    property Transaction: TSQLTransaction read FTransaction write SetTransaction;
    property SQL: TStrings read FSQL write SetSQL;
    { :name in the SQL }
    property Params: TParams read FParams write SetParams;
    { %name in the SQL, replaced by the text }
    property Macros: TParams read FMacros write SetMacros;
    property MacroChar: Char read FMacroChar write SetMacroChar default DefaultMacroChar;
    { parameters without a value get it from the fields of the same names }
    property DataSource: TDataSource read GetDataSource write SetDataSource;
    property ParseSQL: Boolean read FParseSQL write FParseSQL;
    property ParamCheck: Boolean read FParamCheck write FParamCheck default True;
    property MacroCheck: Boolean read FMacroCheck write SetMacroCheck default False;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Prepare;
    procedure Execute;
    procedure Unprepare;
    function ParamByName(const AParamName: string): TParam;
    function RowsAffected: TRowsCount; virtual;
    property Prepared: Boolean read GetPrepared;
  end;

  { A statement without results }
  TSQLStatement = class(TCustomSQLStatement)
  published
    property Database;
    property DataSource;
    property ParamCheck;
    property Params;
    property MacroCheck;
    property Macros;
    property ParseSQL;
    property SQL;
    property Transaction;
  end;

  TSQLSequenceApplyEvent = (saeOnNewRecord, saeOnPost);

  { Gives a field of new records its value from a sequence }
  TSQLSequence = class(TPersistent)
  private
    FQuery: TCustomSQLQuery;
    FFieldName, FSequenceName: string;
    FIncrementBy: Integer;
    FApplyEvent: TSQLSequenceApplyEvent;
  public
    constructor Create(AQuery: TCustomSQLQuery);
    procedure Assign(Source: TPersistent); override;
    procedure Apply;
    function GetNextValue: Int64;
  published
    property FieldName: string read FFieldName write FFieldName;
    property SequenceName: string read FSequenceName write FSequenceName;
    property IncrementBy: Integer read FIncrementBy write FIncrementBy default 1;
    property ApplyEvent: TSQLSequenceApplyEvent read FApplyEvent write FApplyEvent default saeOnNewRecord;
  end;

  TSQLQueryOption = (sqoKeepOpenOnCommit, sqoAutoApplyUpdates, sqoAutoCommit, sqoCancelUpdatesOnRefresh,
    sqoRefreshUsingSelect);
  TSQLQueryOptions = set of TSQLQueryOption;

  TCustomSQLQuery = class(TCustomBufDataset)
  private
    FStatement: TCustomSQLStatement;
    FOptions: TSQLQueryOptions;
    FUpdateable, FAtEnd, FReadingDefs, FDoUnPrepare, FUsePrimaryKeyAsKey: Boolean;
    FTableName: string;
    FInsertSQL, FUpdateSQL, FDeleteSQL, FRefreshSQL: TStringList;
    { the queries that write the changes }
    FInsertQry, FUpdateQry, FDeleteQry: TCustomSQLQuery;
    FUpdateMode: TUpdateMode;
    FWhereStartPos, FWhereStopPos: Integer;
    FServerFilterText: string;
    FServerFiltered: Boolean;
    FServerIndexDefs: TServerIndexDefs;
    FSchemaType: TSchemaType;
    FSchemaObjectName, FSchemaPattern: string;
    FSequence: TSQLSequence;
    procedure CheckPrepare;
    procedure CheckUnPrepare;
    procedure FreeFldBuffers;
    procedure Execute;
    procedure ApplyFilter;
    function AddFilter(SQLStr: string): string;
    function NewModifySQL: TStringList;
    procedure ModifySQLChanged(Sender: TObject);
    procedure MarkPrimaryKey;
    function NeedLastInsertID: TField;
    function GetMacroChar: Char;
    procedure SetMacroChar(AValue: Char);
    function GetMacroCheck: Boolean;
    procedure SetMacroCheck(AValue: Boolean);
    function GetMacros: TParams;
    procedure SetMacros(AValue: TParams);
    function GetParamCheck: Boolean;
    procedure SetParamCheck(AValue: Boolean);
    function GetParams: TParams;
    procedure SetParams(AValue: TParams);
    function GetParseSQL: Boolean;
    procedure SetParseSQL(AValue: Boolean);
    function GetSQL: TStringList;
    procedure SetSQL(const AValue: TStringList);
    procedure SetInsertSQL(const AValue: TStringList);
    procedure SetUpdateSQL(const AValue: TStringList);
    procedure SetDeleteSQL(const AValue: TStringList);
    procedure SetRefreshSQL(const AValue: TStringList);
    function GetSQLConnection: TSQLConnection;
    procedure SetSQLConnection(AValue: TSQLConnection);
    function GetSQLTransaction: TSQLTransaction;
    procedure SetSQLTransaction(AValue: TSQLTransaction);
    function GetStatementType: TStatementType;
    procedure SetOptions(AValue: TSQLQueryOptions);
    procedure SetUsePrimaryKeyAsKey(AValue: Boolean);
  protected
    procedure OpenCursor(InfoQuery: Boolean); override;
    function CreateSQLStatement(AOwner: TComponent): TCustomSQLStatement; virtual;
    function CreateParams: TSQLDBParams; virtual;
    function RefreshLastInsertID(Field: TField): Boolean; virtual;
    function NeedRefreshRecord(UpdateKind: TUpdateKind): Boolean; virtual;
    function RefreshRecord(UpdateKind: TUpdateKind): Boolean; virtual;
    procedure ApplyReturningResult(Q: TCustomSQLQuery; UpdateKind: TUpdateKind);
    function Cursor: TSQLCursor;
    function LogEvent(EventType: TDBEventType): Boolean;
    procedure Log(EventType: TDBEventType; const Msg: string); virtual;
    function Fetch: Boolean; override;
    function LoadField(FieldDef: TFieldDef; Buffer: Pointer; out CreateBlob: Boolean): Boolean; override;
    procedure LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField); override;
    procedure ApplyRecUpdate(UpdateKind: TUpdateKind); override;
    procedure SetPacketRecords(AValue: Integer); override;
    procedure UpdateServerIndexDefs; virtual;
    procedure SetDatabase(Value: TDatabase); override;
    procedure SetTransaction(Value: TDBTransaction); override;
    procedure InternalAddRecord(Buffer: Pointer; AAppend: Boolean); override;
    procedure InternalClose; override;
    procedure InternalInitFieldDefs; override;
    procedure InternalOpen; override;
    procedure InternalRefresh; override;
    function GetCanModify: Boolean; override;
    function IsPrepared: Boolean; virtual;
    procedure SetServerFiltered(Value: Boolean); virtual;
    procedure SetServerFilterText(const Value: string); virtual;
    function GetDataSource: TDataSource; override;
    procedure SetDataSource(AValue: TDataSource);
    procedure BeforeRefreshOpenCursor; override;
    procedure SetReadOnly(AValue: Boolean); override;
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    procedure DoOnNewRecord; override;
    procedure DoBeforePost; override;
    class function FieldDefsClass: TFieldDefsClass; override;
    function PSGetUpdateException(E: Exception; Prev: EUpdateError): EUpdateError; override;
    function PSGetTableName: string; override;
    procedure PSEndTransaction(Commit: Boolean); override;
    procedure PSExecute; override;
    procedure ExecStep(Q: TCustomSQLQuery);
    function PSExecuteStatement(const ASQL: string; AParams: TParams; ResultSet: Pointer = nil): Integer; override;
    function PSGetCommandText: string; override;
    function PSGetCommandType: TPSCommandType; override;
    function PSGetKeyFields: string; override;
    function PSGetParams: TParams; override;
    function PSGetQuoteChar: string; override;
    function PSInTransaction: Boolean; override;
    function PSIsSQLBased: Boolean; override;
    function PSIsSQLSupported: Boolean; override;
    procedure PSSetCommandText(const CommandText: string); override;
    procedure PSSetParams(AParams: TParams); override;
    procedure PSStartTransaction; override;
    function PSUpdateRecord(UpdateKind: TUpdateKind; Delta: TDataSet): Boolean; override;
    property TableName: string read FTableName write FTableName;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Prepare; virtual;
    procedure UnPrepare; virtual;
    { Runs a statement without results }
    procedure ExecSQL; virtual;
    { Asks the database about itself in place of the SQL }
    procedure SetSchemaInfo(ASchemaType: TSchemaType; ASchemaObjectName, ASchemaPattern: string); virtual;
    function RowsAffected: TRowsCount; virtual;
    function ParamByName(const AParamName: string): TParam;
    function MacroByName(const AParamName: string): TParam;
    property Prepared: Boolean read IsPrepared;
    property SQLConnection: TSQLConnection read GetSQLConnection write SetSQLConnection;
    property SQLTransaction: TSQLTransaction read GetSQLTransaction write SetSQLTransaction;
    procedure ApplyUpdates(MaxErrors: Integer); overload; override;
    procedure Post; override;
    procedure Delete; override;
  protected
    property Active;
    property Filter;
    property Filtered;
    property BeforeOpen;
    property AfterOpen;
    property BeforeClose;
    property AfterClose;
    property BeforeInsert;
    property AfterInsert;
    property BeforeEdit;
    property AfterEdit;
    property BeforePost;
    property AfterPost;
    property BeforeCancel;
    property AfterCancel;
    property BeforeDelete;
    property AfterDelete;
    property BeforeRefresh;
    property AfterRefresh;
    property BeforeScroll;
    property AfterScroll;
    property OnCalcFields;
    property OnDeleteError;
    property OnEditError;
    property OnFilterRecord;
    property OnNewRecord;
    property OnPostError;
    property AutoCalcFields;
    property Database;
    property Transaction;
    property SchemaType: TSchemaType read FSchemaType default stNoSchema;
    property SQL: TStringList read GetSQL write SetSQL;
    { what writes the changes (:name a field's value, :OLD_name what it was); made from SQL when empty }
    property InsertSQL: TStringList read FInsertSQL write SetInsertSQL;
    property UpdateSQL: TStringList read FUpdateSQL write SetUpdateSQL;
    property DeleteSQL: TStringList read FDeleteSQL write SetDeleteSQL;
    { reads a record again after it was written }
    property RefreshSQL: TStringList read FRefreshSQL write SetRefreshSQL;
    property Options: TSQLQueryOptions read FOptions write SetOptions default [];
    property Params: TParams read GetParams write SetParams;
    property ParamCheck: Boolean read GetParamCheck write SetParamCheck default True;
    property Macros: TParams read GetMacros write SetMacros;
    property MacroCheck: Boolean read GetMacroCheck write SetMacroCheck default False;
    property MacroChar: Char read GetMacroChar write SetMacroChar default DefaultMacroChar;
    property ParseSQL: Boolean read GetParseSQL write SetParseSQL default True;
    property UpdateMode: TUpdateMode read FUpdateMode write FUpdateMode default upWhereKeyOnly;
    property UsePrimaryKeyAsKey: Boolean read FUsePrimaryKeyAsKey write SetUsePrimaryKeyAsKey default True;
    property StatementType: TStatementType read GetStatementType;
    property DataSource: TDataSource read GetDataSource write SetDataSource;
    property Sequence: TSQLSequence read FSequence write FSequence;
    { a condition the database applies, besides the SQL's own }
    property ServerFilter: string read FServerFilterText write SetServerFilterText;
    property ServerFiltered: Boolean read FServerFiltered write SetServerFiltered default False;
    property ServerIndexDefs: TServerIndexDefs read FServerIndexDefs;
  end;

  TSQLQuery = class(TCustomSQLQuery)
  public
    property SchemaType;
    property StatementType;
  published
    property MaxIndexesCount;
    property FieldDefs;
    property Active;
    property AutoCalcFields;
    property Filter;
    property Filtered;
    property AfterCancel;
    property AfterClose;
    property AfterDelete;
    property AfterEdit;
    property AfterInsert;
    property AfterOpen;
    property AfterPost;
    property AfterRefresh;
    property AfterScroll;
    property BeforeCancel;
    property BeforeClose;
    property BeforeDelete;
    property BeforeEdit;
    property BeforeInsert;
    property BeforeOpen;
    property BeforePost;
    property BeforeRefresh;
    property BeforeScroll;
    property OnCalcFields;
    property OnDeleteError;
    property OnEditError;
    property OnFilterRecord;
    property OnNewRecord;
    property OnPostError;
    property Database;
    property Transaction;
    property ReadOnly;
    property SQL;
    property InsertSQL;
    property UpdateSQL;
    property DeleteSQL;
    property RefreshSQL;
    property IndexDefs;
    property Options;
    property Params;
    property ParamCheck;
    property Macros;
    property MacroCheck;
    property MacroChar;
    property ParseSQL;
    property UpdateMode;
    property UsePrimaryKeyAsKey;
    property DataSource;
    property Sequence;
    property ServerFilter;
    property ServerFiltered;
    property ServerIndexDefs;
  end;

  { A script run on a database }
  TSQLScript = class(TCustomSQLScript)
  private
    FQuery: TCustomSQLQuery;
    FDatabase: TDatabase;
    FTransaction: TDBTransaction;
    FOnDirective: TSQLScriptDirectiveEvent;
  protected
    procedure ExecuteStatement(SQLStatement: TStrings; var StopExecution: Boolean); override;
    procedure ExecuteDirective(Directive, Argument: string; var StopExecution: Boolean); override;
    procedure ExecuteCommit(CommitRetaining: Boolean = True); override;
    procedure SetDatabase(Value: TDatabase); virtual;
    procedure SetTransaction(Value: TDBTransaction); virtual;
    procedure CheckDatabase;
    function CreateQuery: TCustomSQLQuery; virtual;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Execute; override;
    procedure ExecuteScript;
    property Aborted;
    property Line;
  published
    property DataBase: TDatabase read FDatabase write SetDatabase;
    property Transaction: TDBTransaction read FTransaction write SetTransaction;
    property OnDirective: TSQLScriptDirectiveEvent read FOnDirective write FOnDirective;
    property AutoCommit;
    property UseDollarString;
    property DollarStrings;
    property Directives;
    property Defines;
    property Script;
    property Terminator;
    property CommentsInSQL;
    property UseSetTerm;
    property UseCommit;
    property UseDefines;
    property OnException;
  end;

  { A connection of the kind ConnectorType names ('SQLite3'), which another connection inside it does }
  TSQLConnector = class(TSQLConnection)
  private
    FProxy: TSQLConnection;
    FConnectorType: string;
    procedure SetConnectorType(const AValue: string);
  protected
    procedure SetTransaction(Value: TSQLTransaction); override;
    procedure DoInternalConnect; override;
    procedure DoInternalDisconnect; override;
    procedure CheckProxy;
    procedure CreateProxy; virtual;
    procedure FreeProxy; virtual;
    function StrToStatementType(S: string): TStatementType; override;
    function GetAsSQLText(Field: TField): string; overload; override;
    function GetAsSQLText(Param: TParam): string; overload; override;
    function GetHandle: Pointer; override;
    function GetConnectionCharSet: string; override;
    function RefreshLastInsertID(Query: TCustomSQLQuery; Field: TField): Boolean; override;
    function AllocateCursorHandle: TSQLCursor; override;
    procedure DeAllocateCursorHandle(var Cursor: TSQLCursor); override;
    function AllocateTransactionHandle: TSQLHandle; override;
    procedure PrepareStatement(Cursor: TSQLCursor; ATransaction: TSQLTransaction; Buf: string;
      AParams: TParams); override;
    procedure Execute(Cursor: TSQLCursor; ATransaction: TSQLTransaction; AParams: TParams); override;
    function RowsAffected(Cursor: TSQLCursor): TRowsCount; override;
    function Fetch(Cursor: TSQLCursor): Boolean; override;
    procedure AddFieldDefs(Cursor: TSQLCursor; FieldDefs: TFieldDefs); override;
    procedure UnPrepareStatement(Cursor: TSQLCursor); override;
    function LoadField(Cursor: TSQLCursor; FieldDef: TFieldDef; Buffer: Pointer; out CreateBlob: Boolean):
      Boolean; override;
    procedure LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField; Cursor: TSQLCursor;
      ATransaction: TSQLTransaction); override;
    procedure FreeFldBuffers(Cursor: TSQLCursor); override;
    function GetNextValueSQL(const SequenceName: string; IncrementBy: Integer): string; override;
    function StartStep(ATransaction: TSQLTransaction): Boolean; override;
    procedure EndStep(ATransaction: TSQLTransaction; Failed: Boolean); override;
    function GetTransactionHandle(Trans: TSQLHandle): Pointer; override;
    function Commit(Trans: TSQLHandle): Boolean; override;
    function RollBack(Trans: TSQLHandle): Boolean; override;
    function StartDBTransaction(Trans: TSQLHandle; AParams: string): Boolean; override;
    procedure CommitRetaining(Trans: TSQLHandle); override;
    procedure RollBackRetaining(Trans: TSQLHandle); override;
    procedure UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string); override;
    function GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern: string): string;
      override;
    property Proxy: TSQLConnection read FProxy;
  public
    destructor Destroy; override;
    procedure GetFieldNames(const TableName: string; List: TStrings); override;
  published
    property ConnectorType: string read FConnectorType write SetConnectorType;
  end;

  TSQLConnectionClass = class of TSQLConnection;

  { What a kind of connection says of itself, for TSQLConnector }
  TLibraryLoadFunction = function(const S: AnsiString): Integer;
  TLibraryUnLoadFunction = procedure;
  TConnectionDef = class(TPersistent)
    class function TypeName: string; virtual;
    class function ConnectionClass: TSQLConnectionClass; virtual;
    class function Description: string; virtual;
    class function DefaultLibraryName: string; virtual;
    class function LoadFunction: TLibraryLoadFunction; virtual;
    class function UnLoadFunction: TLibraryUnLoadFunction; virtual;
    class function LoadedLibraryName: string; virtual;
    procedure ApplyParams(Params: TStrings; AConnection: TSQLConnection); virtual;
  end;
  TConnectionDefClass = class of TConnectionDef;

var
  { told of what every connection does, with its name }
  GlobalDBLogHook: TDBLogNotifyEvent;

  { Free Pascal's is a constant }
  DefaultSQLFormatSettings: TFormatSettings;

procedure RegisterConnection(Def: TConnectionDefClass);
procedure UnRegisterConnection(Def: TConnectionDefClass); overload;
procedure UnRegisterConnection(ConnectionName: string); overload;
{ nil when there is none }
function GetConnectionDef(ConnectorName: string): TConnectionDef;
procedure GetConnectionList(List: TStrings);

implementation

uses
  Variants, DateUtils, DBConst;

const
  { the fields a query reads again after a change }
  RefreshFlags: array[ukModify..ukInsert] of TProviderFlag = (pfRefreshOnUpdate, pfRefreshOnInsert);

constructor ESQLDatabaseError.CreateFmt(const Fmt: string; const Args: array of const; Comp: TComponent;
  AErrorCode: Integer; ASQLState: string);
var
  S: string;
begin
  S := Fmt;
  if Length(Args) > 0 then
    S := Format(Fmt, Args);
  if Comp <> nil then
    if Comp.Name <> '' then
      S := Comp.Name + ' : ' + S
    else
      S := Comp.ClassName + ' : ' + S;
  inherited Create(S);
  ErrorCode := AErrorCode;
  SQLState := ASQLState;
end;

class function TSQLDBFieldDefs.FieldDefClass: TFieldDefClass;
begin
  Result := TSQLDBFieldDef;
end;

class function TSQLDBParams.ParamClass: TParamClass;
begin
  Result := TSQLDBParam;
end;

constructor TServerIndexDefs.Create(ADataSet: TDataSet);
begin
  if not (ADataSet is TCustomSQLQuery) then
    DatabaseErrorFmt(SErrNotASQLQuery, [ADataSet.Name]);
  inherited Create(ADataSet);
end;

procedure TServerIndexDefs.Update;
begin
  if Updated or (DataSet = nil) then
    Exit;
  TCustomSQLQuery(DataSet).UpdateServerIndexDefs;
  Updated := True;
end;

{$I sqlparse.inc}
{$I sqlconnection.inc}
{$I sqlupdates.inc}
{$I sqltransaction.inc}
{$I sqlstatement.inc}
{$I sqlquery.inc}
{$I sqlconnector.inc}

initialization
  FillFormatSettings;

finalization
  ConnDefs.Free;
end.
