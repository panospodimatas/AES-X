unit DB;
{ gxPascal's DB: datasets, their fields, indexes and parameters, data sources and what connections
  build on, as Delphi's and Free Pascal's DB has them (Free Pascal 3.2.2's names). TBufDataset in
  BufDataset is a dataset in memory, TSQLQuery in SQLDB one of a database.
  Strings are UTF-8, WideStrings too; a TWideStringField has UTF-16 in its record. Currency is a
  Double here, and so are its values in records. }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, SysUtils, Variants, FmtBCD, MaskUtils;

const
  dsMaxBufferCount = MaxInt div 8;
  dsMaxStringSize = 8192;
  YesNoChars: array[Boolean] of Char = ('N', 'Y');
  SQLDelimiterCharacters = [';', ',', ' ', '(', ')', #13, #10, #9];

type
  LargeInt = Int64;
  PLargeInt = ^LargeInt;
  TStringFieldBuffer = array[0..dsMaxStringSize] of AnsiChar;
  TDataSetState = (dsInactive, dsBrowse, dsEdit, dsInsert, dsSetKey,
    dsCalcFields, dsFilter, dsNewValue, dsOldValue, dsCurValue, dsBlockRead,
    dsInternalCalc, dsOpening, dsRefreshFields);
  TDataEvent = (deFieldChange, deRecordChange, deDataSetChange,
    deDataSetScroll, deLayoutChange, deUpdateRecord, deUpdateState,
    deCheckBrowseMode, dePropertyChange, deFieldListChange, deFocusControl,
    deParentScroll, deConnectChange, deReconcileError, deDisabledStateChange);
  TUpdateStatus = (usUnmodified, usModified, usInserted, usDeleted);
  TUpdateStatusSet = set of TUpdateStatus;
  TUpdateMode = (upWhereAll, upWhereChanged, upWhereKeyOnly);
  TResolverResponse = (rrSkip, rrAbort, rrMerge, rrApply, rrIgnore);
  TProviderFlag = (pfInUpdate, pfInWhere, pfInKey, pfHidden, pfRefreshOnInsert, pfRefreshOnUpdate);
  TProviderFlags = set of TProviderFlag;
  TFieldDef = class;
  TFieldDefs = class;
  TField = class;
  TFields = class;
  TDataSet = class;
  TDatabase = class;
  TDataSource = class;
  TDataLink = class;
  TDBTransaction = class;

  EDatabaseError = class(Exception);

  EUpdateError = class(EDatabaseError)
  private
    FContext: string;
    FErrorCode, FPreviousError: Integer;
    FOriginalException: Exception;
  public
    constructor Create(NativeError, Context: string; ErrCode, PrevError: Integer; E: Exception);
    destructor Destroy; override;
    property Context: string read FContext;
    property ErrorCode: Integer read FErrorcode;
    property OriginalException: Exception read FOriginalException;
    property PreviousError: Integer read FPreviousError;
  end;

  TFieldClass = class of TField;
  TFieldType = (ftUnknown, ftString, ftSmallint, ftInteger, ftWord,
    ftBoolean, ftFloat, ftCurrency, ftBCD, ftDate, ftTime, ftDateTime,
    ftBytes, ftVarBytes, ftAutoInc, ftBlob, ftMemo, ftGraphic, ftFmtMemo,
    ftParadoxOle, ftDBaseOle, ftTypedBinary, ftCursor, ftFixedChar,
    ftWideString, ftLargeint, ftADT, ftArray, ftReference,
    ftDataSet, ftOraBlob, ftOraClob, ftVariant, ftInterface,
    ftIDispatch, ftGuid, ftTimeStamp, ftFMTBcd, ftFixedWideChar, ftWideMemo);
  TFieldMap = array[TFieldType] of Byte;
  TDateTimeAlias = type TDateTime;
  PDateTimeRec = ^TdateTimeRec;
  TDateTimeRec = record
    case TFieldType of
      ftDate: (Date: LongInt);
      ftTime: (Time: LongInt);
      ftDateTime: (DateTime: TDateTimeAlias);
  end;

  TFieldAttribute = (faHiddenCol, faReadonly, faRequired, faLink, faUnNamed, faFixed);
  TFieldAttributes = set of TFieldAttribute;

  TNamedItem = class(TCollectionItem)
  private
    FName: string;
  protected
    function GetDisplayName: string; override;
    procedure SetDisplayName(const AValue: string); override;
  public
    property DisplayName: string read GetDisplayName write SetDisplayName;
  published
    property Name: string read FName write SetDisplayName;
  end;

  TDefCollection = class(TOwnedCollection)
  private
    FDataSet: TDataSet;
    FUpdated: Boolean;
  protected
    procedure SetItemName(AItem: TCollectionItem); override;
  public
    { Not for programs: the dataset that the items are for }
    procedure SetDataSet(ADataSet: TDataSet);
    constructor create(ADataset: TDataSet; AOwner: TPersistent; AClass: TCollectionItemClass);
    function Find(const AName: string): TNamedItem;
    procedure GetItemNames(List: TStrings);
    function IndexOf(const AName: string): LongInt;
    property DataSet: TDataSet read FDataSet;
    property Updated: Boolean read FUpdated write FUpdated;
  end;

  TFieldDef = class(TNamedItem)
  private
    FDataType: TFieldType;
    FSize, FPrecision, FFieldNo: Integer;
    FRequired, FInternalCalcField: Boolean;
    FAttributes: TFieldAttributes;
    FCodePage: TSystemCodePage;
    function GetCharSize: Word;
    function GetFieldClass: TFieldClass;
    procedure SetAttributes(AValue: TFieldAttributes);
    procedure SetDataType(AValue: TFieldType);
    procedure SetPrecision(const AValue: LongInt);
    procedure SetRequired(const AValue: Boolean);
    procedure SetSize(const AValue: Integer);
  public
    constructor Create(ACollection: TCollection); override;
    constructor Create(AOwner: TFieldDefs; const AName: string; ADataType: TFieldType; ASize: Integer;
      ARequired: Boolean; AFieldNo: LongInt; ACodePage: TSystemCodePage = CP_ACP); overload;
    destructor Destroy; override;
    procedure Assign(APersistent: TPersistent); override;
    function CreateField(AOwner: TComponent): TField;
    property FieldClass: TFieldClass read GetFieldClass;
    property FieldNo: LongInt read FFieldNo;
    property CharSize: Word read GetCharSize;
    property InternalCalcField: Boolean read FInternalCalcField write FInternalCalcField;
    property Required: Boolean read FRequired write SetRequired;
    property Codepage: TSystemCodePage read FCodePage;
  published
    property Attributes: TFieldAttributes read FAttributes write SetAttributes default [];
    property DataType: TFieldType read FDataType write SetDataType;
    property Precision: LongInt read FPrecision write SetPrecision default 0;
    property Size: Integer read FSize write SetSize default 0;
  end;

  TFieldDefClass = class of TFieldDef;

  TFieldDefs = class(TDefCollection)
  private
    FHiddenFields: Boolean;
    function GetItem(Index: LongInt): TFieldDef;
    procedure SetItem(Index: LongInt; const AValue: TFieldDef);
  protected
    class function FieldDefClass: TFieldDefClass; virtual;
  public
    constructor Create(ADataSet: TDataSet);
    function Add(const AName: string; ADataType: TFieldType; ASize, APrecision: Integer; ARequired,
      AReadOnly: Boolean; AFieldNo: Integer; ACodePage: TSystemCodePage): TFieldDef; overload;
    function Add(const AName: string; ADataType: TFieldType; ASize: Word; ARequired: Boolean; AFieldNo:
      Integer): TFieldDef; overload;
    procedure Add(const AName: string; ADataType: TFieldType; ASize: Word; ARequired: Boolean); overload;
    procedure Add(const AName: string; ADataType: TFieldType; ASize: Word); overload;
    procedure Add(const AName: string; ADataType: TFieldType); overload;
    function AddFieldDef: TFieldDef;
    procedure Assign(FieldDefs: TFieldDefs); overload;
    function Find(const AName: string): TFieldDef;
    procedure Update; overload;
    function MakeNameUnique(const AName: string): string; virtual;
    property HiddenFields: Boolean read FHiddenFields write FHiddenFields;
    property Items[Index: LongInt]: TFieldDef read GetItem write SetItem; default;
  end;

  TFieldDefsClass = class of TFieldDefs;
  TFieldKind = (fkData, fkCalculated, fkLookup, fkInternalCalc, fkAggregate);
  TFieldKinds = set of TFieldKind;
  TFieldNotifyEvent = procedure(Sender: TField) of object;
  TFieldGetTextEvent = procedure(Sender: TField; var aText: string;
    DisplayText: Boolean) of object;
  TFieldSetTextEvent = procedure(Sender: TField; const aText: string) of object;
  TFieldRef = ^TField;
  TFieldChars = set of Char;
  PLookupListRec = ^TLookupListRec;
  TLookupListRec = record
    Key: Variant;
    Value: Variant;
  end;

  TLookupList = class(TObject)
  private
    FList: TFPList;
  public
    constructor Create;
    destructor Destroy; override;
    procedure Add(const AKey, AValue: Variant);
    procedure Clear;
    function FirstKeyByValue(const AValue: Variant): Variant;
    function ValueOfKey(const AKey: Variant): Variant;
    procedure ValuesToStrings(AStrings: TStrings);
  end;

  TField = class(TComponent)
  private
    FDataSet: TDataSet;
    FFields: TFields;
    FFieldDef: TFieldDef;
    FFieldName, FDisplayLabel, FOrigin, FAttributeSet: string;
    FFieldNo, FDisplayWidth, FSize: Integer;
    FDataType: TFieldType;
    FFieldKind: TFieldKind;
    FAlignment: TAlignment;
    FProviderFlags: TProviderFlags;
    FReadOnly, FRequired, FVisible, FCalculated, FIsIndexField: Boolean;
    { where it is: a calculated field's in the record's part for them, a blob's its number }
    FOffset: Word;
    { what OnValidate's handler sees as the field's value }
    FValidating: Boolean;
    FValueBuffer: Pointer;
    FValidChars: TFieldChars;
    FEditMask: TEditMask;
    FHasConstraints: Boolean;
    FDefaultExpression, FCustomConstraint, FImportedConstraint, FConstraintErrorMessage: string;
    FKeyFields, FLookupKeyFields, FLookupResultField: string;
    FLookupDataSet: TDataSet;
    FLookupCache: Boolean;
    FLookupList: TLookupList;
    FOnChange, FOnValidate: TFieldNotifyEvent;
    FOnGetText: TFieldGetTextEvent;
    FOnSetText: TFieldSetTextEvent;
    procedure CalcLookupValue;
    function GetDisplayText: string;
    function GetDisplayWidth: Integer;
    function GetEditText: string;
    function GetIndex: LongInt;
    function GetLookup: Boolean;
    function GetLookupList: TLookupList;
    function IsDisplayLabelStored: Boolean;
    function IsDisplayWidthStored: Boolean;
    procedure SetAlignment(const AValue: TAlignment);
    procedure SetDisplayLabel(const AValue: string);
    procedure SetDisplayWidth(const AValue: LongInt);
    procedure SetEditText(const AValue: string);
    procedure SetIndex(const AValue: LongInt);
    procedure SetLookup(const AValue: Boolean);
    procedure SetReadOnly(const AValue: Boolean);
    procedure SetVisible(const AValue: Boolean);
    function ValueInState(AState: TDataSetState): Variant;
  protected
    function AccessError(const TypeName: string): EDatabaseError;
    procedure CheckInactive;
    class procedure CheckTypeSize(AValue: LongInt); virtual;
    procedure Change; virtual;
    procedure Bind(Binding: Boolean); virtual;
    procedure DataChanged;
    procedure FreeBuffers; virtual;
    function GetAsBCD: TBCD; virtual;
    function GetAsBoolean: Boolean; virtual;
    function GetAsBytes: TBytes; virtual;
    function GetAsCurrency: Currency; virtual;
    function GetAsLargeInt: LargeInt; virtual;
    function GetAsDateTime: TDateTime; virtual;
    function GetAsFloat: Double; virtual;
    function GetAsLongint: LongInt; virtual;
    function GetAsInteger: LongInt; virtual;
    function GetAsVariant: Variant; virtual;
    function GetOldValue: Variant; virtual;
    function GetAsString: string; virtual;
    function GetAsAnsiString: AnsiString; virtual;
    function GetAsUnicodeString: UnicodeString; virtual;
    function GetAsUTF8String: UTF8String; virtual;
    function GetAsWideString: WideString; virtual;
    function GetCanModify: Boolean; virtual;
    function GetClassDesc: string; virtual;
    function GetDataSize: Integer; virtual;
    function GetDefaultWidth: LongInt; virtual;
    function GetDisplayName: string;
    function GetCurValue: Variant; virtual;
    function GetNewValue: Variant; virtual;
    function GetIsNull: Boolean; virtual;
    function GetParentComponent: TComponent; override;
    procedure GetText(var AText: string; ADisplayText: Boolean); virtual;
    function HasParent: Boolean; override;
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    procedure PropertyChanged(LayoutAffected: Boolean);
    procedure ReadState(Reader: TReader); override;
    procedure SetAsBCD(const AValue: TBCD); virtual;
    procedure SetAsBoolean(AValue: Boolean); virtual;
    procedure SetAsBytes(const AValue: TBytes); virtual;
    procedure SetAsCurrency(AValue: Currency); virtual;
    procedure SetAsDateTime(AValue: TDateTime); virtual;
    procedure SetAsFloat(AValue: Double); virtual;
    procedure SetAsLongint(AValue: LongInt); virtual;
    procedure SetAsInteger(AValue: LongInt); virtual;
    procedure SetAsLargeInt(AValue: LargeInt); virtual;
    procedure SetAsVariant(const AValue: Variant); virtual;
    procedure SetAsString(const AValue: string); virtual;
    procedure SetAsAnsiString(const AValue: AnsiString); virtual;
    procedure SetAsUnicodeString(const AValue: UnicodeString); virtual;
    procedure SetAsUTF8String(const AValue: UTF8String); virtual;
    procedure SetAsWideString(const AValue: WideString); virtual;
    procedure SetDataSet(AValue: TDataSet); virtual;
    procedure SetDataType(AValue: TFieldType);
    procedure SetNewValue(const AValue: Variant);
    procedure SetSize(AValue: Integer); virtual;
    procedure SetParentComponent(AParent: TComponent); override;
    procedure SetText(const AValue: string); virtual;
    procedure SetVarValue(const AValue: Variant); virtual;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    procedure AssignValue(const AValue: TVarRec);
    procedure Clear; virtual;
    procedure FocusControl;
    function GetData(Buffer: Pointer): Boolean; overload;
    function GetData(Buffer: Pointer; NativeFormat: Boolean): Boolean; overload;
    class function IsBlob: Boolean; virtual;
    function IsValidChar(InputChar: Char): Boolean; virtual;
    procedure RefreshLookupList;
    procedure SetData(Buffer: Pointer); overload;
    procedure SetData(Buffer: Pointer; NativeFormat: Boolean); overload;
    procedure SetFieldType(AValue: TFieldType); virtual;
    procedure Validate(Buffer: Pointer);
    property AsBCD: TBCD read GetAsBCD write SetAsBCD;
    property AsBoolean: Boolean read GetAsBoolean write SetAsBoolean;
    property AsBytes: TBytes read GetAsBytes write SetAsBytes;
    property AsCurrency: Currency read GetAsCurrency write SetAsCurrency;
    property AsDateTime: TDateTime read GetAsDateTime write SetAsDateTime;
    property AsFloat: Double read GetAsFloat write SetAsFloat;
    property AsLongint: LongInt read GetAsLongint write SetAsLongint;
    property AsLargeInt: LargeInt read GetAsLargeInt write SetAsLargeInt;
    property AsInteger: LongInt read GetAsInteger write SetAsInteger;
    property AsString: string read GetAsString write SetAsString;
    property AsAnsiString: AnsiString read GetAsAnsiString write SetAsAnsiString;
    property AsUnicodeString: UnicodeString read GetAsUnicodeString write SetAsUnicodeString;
    property AsUTF8String: UTF8String read GetAsUTF8String write SetAsUTF8String;
    property AsWideString: WideString read GetAsWideString write SetAsWideString;
    property AsVariant: Variant read GetAsVariant write SetAsVariant;
    property AttributeSet: string read FAttributeSet write FAttributeSet;
    property Calculated: Boolean read FCalculated write FCalculated;
    property CanModify: Boolean read GetCanModify;
    property CurValue: Variant read GetCurValue;
    property DataSet: TDataSet read FDataSet write SetDataSet;
    property DataSize: Integer read GetDataSize;
    property DataType: TFieldType read FDataType;
    property DisplayName: string read GetDisplayName;
    property DisplayText: string read GetDisplayText;
    property EditMask: TEditMask read FEditMask write FEditMask;
    property EditMaskPtr: TEditMask read FEditMask;
    property FieldNo: LongInt read FFieldNo;
    property IsIndexField: Boolean read FIsIndexField;
    property IsNull: Boolean read GetIsNull;
    property NewValue: Variant read GetNewValue write SetNewValue;
    property Offset: word read FOffset;
    property Size: Integer read FSize write SetSize;
    property Text: string read GetEditText write SetEditText;
    property ValidChars: TFieldChars read FValidChars write FValidChars;
    property Value: Variant read GetAsVariant write SetAsVariant;
    property OldValue: Variant read GetOldValue;
    property LookupList: TLookupList read GetLookupList;
    property FieldDef: TFieldDef read FFieldDef;
  published
    property Alignment: TAlignment read FAlignment write SetAlignment default taLeftJustify;
    property CustomConstraint: string read FCustomConstraint write FCustomConstraint;
    property ConstraintErrorMessage: string read FConstraintErrorMessage write FConstraintErrorMessage;
    property DefaultExpression: string read FDefaultExpression write FDefaultExpression;
    property DisplayLabel: string read GetDisplayName write SetDisplayLabel stored IsDisplayLabelStored;
    property DisplayWidth: LongInt read GetDisplayWidth write SetDisplayWidth stored IsDisplayWidthStored;
    property FieldKind: TFieldKind read FFieldKind write FFieldKind;
    property FieldName: string read FFieldName write FFieldName;
    property HasConstraints: Boolean read FHasConstraints;
    property Index: LongInt read GetIndex write SetIndex;
    property ImportedConstraint: string read FImportedConstraint write FImportedConstraint;
    property KeyFields: string read FKeyFields write FKeyFields;
    property LookupCache: Boolean read FLookupCache write FLookupCache;
    property LookupDataSet: TDataSet read FLookupDataSet write FLookupDataSet;
    property LookupKeyFields: string read FLookupKeyFields write FLookupKeyFields;
    property LookupResultField: string read FLookupResultField write FLookupResultField;
    property Lookup: Boolean read GetLookup write SetLookup stored false;
    property Origin: string read FOrigin write FOrigin;
    property ProviderFlags: TProviderFlags read FProviderFlags write FProviderFlags;
    property ReadOnly: Boolean read FReadOnly write SetReadOnly;
    property Required: Boolean read FRequired write FRequired;
    property Visible: Boolean read FVisible write SetVisible default True;
    property OnChange: TFieldNotifyEvent read FOnChange write FOnChange;
    property OnGetText: TFieldGetTextEvent read FOnGetText write FOnGetText;
    property OnSetText: TFieldSetTextEvent read FOnSetText write FOnSetText;
    property OnValidate: TFieldNotifyEvent read FOnValidate write FOnValidate;
  end;

  TStringField = class(TField)
  private
    FCodePage: TSystemCodePage;
    FFixedChar, FTransliterate: Boolean;
  protected
    class procedure CheckTypeSize(AValue: LongInt); override;
    function GetAsBoolean: Boolean; override;
    function GetAsDateTime: TDateTime; override;
    function GetAsFloat: Double; override;
    function GetAsInteger: LongInt; override;
    function GetAsLargeInt: LargeInt; override;
    function GetAsString: string; override;
    function GetAsAnsiString: AnsiString; override;
    function GetAsUTF8String: UTF8String; override;
    function GetAsVariant: Variant; override;
    function GetDataSize: Integer; override;
    function GetDefaultWidth: LongInt; override;
    procedure GetText(var AText: string; ADisplayText: Boolean); override;
    function GetValue(out AValue: RawByteString): Boolean;
    procedure SetAsBoolean(AValue: Boolean); override;
    procedure SetAsDateTime(AValue: TDateTime); override;
    procedure SetAsFloat(AValue: Double); override;
    procedure SetAsInteger(AValue: LongInt); override;
    procedure SetAsLargeInt(AValue: LargeInt); override;
    procedure SetAsString(const AValue: string); override;
    procedure SetAsAnsiString(const AValue: AnsiString); override;
    procedure SetAsUTF8String(const AValue: UTF8String); override;
    procedure SetVarValue(const AValue: Variant); override;
    procedure SetValue(AValue: RawByteString);
  public
    constructor Create(AOwner: TComponent); override;
    procedure SetFieldType(AValue: TFieldType); override;
    property CodePage: TSystemCodePage read FCodePage;
    property FixedChar: Boolean read FFixedChar write FFixedChar;
    property Transliterate: Boolean read FTransliterate write FTransliterate;
    property Value: string read GetAsString write SetAsString;
  published
    property EditMask;
    property Size default 20;
  end;

  TWideStringField = class(TStringField)
  protected
    class procedure CheckTypeSize(AValue: Integer); override;
    function GetValue(out AValue: UnicodeString): Boolean;
    function GetAsString: string; override;
    procedure SetAsString(const AValue: string); override;
    function GetAsVariant: Variant; override;
    procedure SetVarValue(const AValue: Variant); override;
    function GetAsWideString: WideString; override;
    procedure SetAsWideString(const AValue: WideString); override;
    function GetAsUnicodeString: UnicodeString; override;
    procedure SetAsUnicodeString(const AValue: UnicodeString); override;
    function GetAsUTF8String: UTF8String; override;
    procedure SetAsUTF8String(const AValue: UTF8String); override;
    function GetDataSize: Integer; override;
  public
    constructor Create(AOwner: TComponent); override;
    procedure SetFieldType(AValue: TFieldType); override;
    property Value: WideString read GetAsWideString write SetAsWideString;
  end;

  TNumericField = class(TField)
  private
    FDisplayFormat, FEditFormat: string;
    { the format there is for this use, or '' }
    function FormatFor(ADisplayText: Boolean): string;
  protected
    class procedure CheckTypeSize(AValue: LongInt); override;
    procedure RangeError(AValue, Min, Max: Double);
    procedure SetDisplayFormat(const AValue: string);
    procedure SetEditFormat(const AValue: string);
    function GetAsBoolean: Boolean; override;
    procedure SetAsBoolean(AValue: Boolean); override;
  public
    constructor Create(AOwner: TComponent); override;
  published
    property Alignment default taRightJustify;
    property DisplayFormat: string read FDisplayFormat write SetDisplayFormat;
    property EditFormat: string read FEditFormat write SetEditFormat;
  end;

  TLongintField = class(TNumericField)
  private
    FMinValue, FMaxValue, FMinRange, FMaxRange: LongInt;
    procedure CheckLimit(AValue: LongInt);
    procedure SetMinValue(AValue: LongInt);
    procedure SetMaxValue(AValue: LongInt);
  protected
    function GetAsFloat: Double; override;
    function GetAsInteger: LongInt; override;
    function GetAsString: string; override;
    function GetAsVariant: Variant; override;
    function GetDataSize: Integer; override;
    procedure GetText(var AText: string; ADisplayText: Boolean); override;
    function GetValue(var AValue: LongInt): Boolean;
    procedure SetAsFloat(AValue: Double); override;
    procedure SetAsInteger(AValue: LongInt); override;
    procedure SetAsString(const AValue: string); override;
    procedure SetVarValue(const AValue: Variant); override;
    function GetAsLargeInt: LargeInt; override;
    procedure SetAsLargeInt(AValue: LargeInt); override;
  public
    constructor Create(AOwner: TComponent); override;
    function CheckRange(AValue: LongInt): Boolean;
    property Value: LongInt read GetAsInteger write SetAsInteger;
  published
    property MaxValue: LongInt read FMaxValue write SetMaxValue default 0;
    property MinValue: LongInt read FMinValue write SetMinValue default 0;
  end;

  TIntegerField = class(TLongintField);

  TLargeintField = class(TNumericField)
  private
    FMinValue, FMaxValue: LargeInt;
    procedure SetMinValue(AValue: LargeInt);
    procedure SetMaxValue(AValue: LargeInt);
  protected
    function GetAsFloat: Double; override;
    function GetAsInteger: LongInt; override;
    function GetAsLargeInt: LargeInt; override;
    function GetAsString: string; override;
    function GetAsVariant: Variant; override;
    function GetDataSize: Integer; override;
    procedure GetText(var AText: string; ADisplayText: Boolean); override;
    function GetValue(var AValue: LargeInt): Boolean;
    procedure SetAsFloat(AValue: Double); override;
    procedure SetAsInteger(AValue: LongInt); override;
    procedure SetAsLargeInt(AValue: LargeInt); override;
    procedure SetAsString(const AValue: string); override;
    procedure SetVarValue(const AValue: Variant); override;
  public
    constructor Create(AOwner: TComponent); override;
    function CheckRange(AValue: LargeInt): Boolean;
    property Value: LargeInt read GetAsLargeInt write SetAsLargeInt;
  published
    property MaxValue: LargeInt read FMaxValue write SetMaxValue default 0;
    property MinValue: LargeInt read FMinValue write SetMinValue default 0;
  end;

  TSmallintField = class(TLongintField)
  protected
    function GetDataSize: Integer; override;
  public
    constructor Create(AOwner: TComponent); override;
  end;

  TWordField = class(TLongintField)
  protected
    function GetDataSize: Integer; override;
  public
    constructor Create(AOwner: TComponent); override;
  end;

  TAutoIncField = class(TLongintField)
  protected
    procedure SetAsInteger(AValue: LongInt); override;
  public
    constructor Create(AOwner: TComponent); override;
  end;

  TFloatField = class(TNumericField)
  private
    FCurrency: Boolean;
    FMinValue, FMaxValue: Double;
    FPrecision: LongInt;
    procedure SetCurrency(const AValue: Boolean);
    procedure SetPrecision(const AValue: LongInt);
  protected
    function GetAsBCD: TBCD; override;
    function GetAsFloat: Double; override;
    function GetAsLargeInt: LargeInt; override;
    function GetAsInteger: LongInt; override;
    function GetAsVariant: Variant; override;
    function GetAsString: string; override;
    function GetDataSize: Integer; override;
    procedure GetText(var AText: string; ADisplayText: Boolean); override;
    procedure SetAsBCD(const AValue: TBCD); override;
    procedure SetAsFloat(AValue: Double); override;
    procedure SetAsLargeInt(AValue: LargeInt); override;
    procedure SetAsInteger(AValue: LongInt); override;
    procedure SetAsString(const AValue: string); override;
    procedure SetVarValue(const AValue: Variant); override;
  public
    constructor Create(AOwner: TComponent); override;
    function CheckRange(AValue: Double): Boolean;
    property Value: Double read GetAsFloat write SetAsFloat;
  published
    property Currency: Boolean read FCurrency write SetCurrency default False;
    property MaxValue: Double read FMaxValue write FMaxValue;
    property MinValue: Double read FMinValue write FMinValue;
    property Precision: LongInt read FPrecision write SetPrecision default 15;
  end;

  TCurrencyField = class(TFloatField)
  public
    constructor Create(AOwner: TComponent); override;
  published
    property Currency default True;
  end;

  TBooleanField = class(TField)
  private
    FDisplayValues: string;
    FText: array[Boolean] of string;
    procedure SetDisplayValues(const AValue: string);
  protected
    function GetAsBoolean: Boolean; override;
    function GetAsString: string; override;
    function GetAsVariant: Variant; override;
    function GetAsInteger: LongInt; override;
    function GetDataSize: Integer; override;
    function GetDefaultWidth: LongInt; override;
    procedure SetAsBoolean(AValue: Boolean); override;
    procedure SetAsString(const AValue: string); override;
    procedure SetAsInteger(AValue: LongInt); override;
    procedure SetVarValue(const AValue: Variant); override;
  public
    constructor Create(AOwner: TComponent); override;
    property Value: Boolean read GetAsBoolean write SetAsBoolean;
  published
    property DisplayValues: string read FDisplayValues write SetDisplayValues;
  end;

  TDateTimeField = class(TField)
  private
    FDisplayFormat: string;
    procedure SetDisplayFormat(const AValue: string);
  protected
    function GetAsDateTime: TDateTime; override;
    function GetAsFloat: Double; override;
    function GetAsString: string; override;
    function GetAsVariant: Variant; override;
    function GetDataSize: Integer; override;
    procedure GetText(var AText: string; ADisplayText: Boolean); override;
    procedure SetAsDateTime(AValue: TDateTime); override;
    procedure SetAsFloat(AValue: Double); override;
    procedure SetAsString(const AValue: string); override;
    procedure SetVarValue(const AValue: Variant); override;
  public
    constructor Create(AOwner: TComponent); override;
    property Value: TDateTime read GetAsDateTime write SetAsDateTime;
  published
    property DisplayFormat: string read FDisplayFormat write SetDisplayFormat;
    property EditMask;
  end;

  TDateField = class(TDateTimeField)
  public
    constructor Create(AOwner: TComponent); override;
  end;

  TTimeField = class(TDateTimeField)
  protected
    procedure SetAsString(const AValue: string); override;
  public
    constructor Create(AOwner: TComponent); override;
  end;

  TBinaryField = class(TField)
  protected
    class procedure CheckTypeSize(AValue: LongInt); override;
    function GetAsBytes: TBytes; override;
    function GetAsString: string; override;
    function GetAsVariant: Variant; override;
    function GetValue(var AValue: TBytes): Boolean;
    procedure SetAsBytes(const AValue: TBytes); override;
    procedure SetAsString(const AValue: string); override;
    procedure SetVarValue(const AValue: Variant); override;
  public
    constructor Create(AOwner: TComponent); override;
  published
    property Size default 16;
  end;

  TBytesField = class(TBinaryField)
  protected
    function GetDataSize: Integer; override;
  public
    constructor Create(AOwner: TComponent); override;
  end;

  TVarBytesField = class(TBytesField)
  protected
    function GetDataSize: Integer; override;
  public
    constructor Create(AOwner: TComponent); override;
  end;

  TBCDField = class(TNumericField)
  private
    FMinValue, FMaxValue: Double;
    FPrecision: LongInt;
    FCurrency: Boolean;
  protected
    class procedure CheckTypeSize(AValue: LongInt); override;
    function GetAsBCD: TBCD; override;
    function GetAsCurrency: Double; override;
    function GetAsFloat: Double; override;
    function GetAsInteger: LongInt; override;
    function GetAsString: string; override;
    function GetValue(var AValue: Double): Boolean;
    function GetAsVariant: Variant; override;
    function GetDataSize: Integer; override;
    function GetDefaultWidth: LongInt; override;
    procedure GetText(var AText: string; ADisplayText: Boolean); override;
    procedure SetAsBCD(const AValue: TBCD); override;
    procedure SetAsFloat(AValue: Double); override;
    procedure SetAsInteger(AValue: LongInt); override;
    procedure SetAsString(const AValue: string); override;
    procedure SetAsCurrency(AValue: Double); override;
    procedure SetVarValue(const AValue: Variant); override;
  public
    constructor Create(AOwner: TComponent); override;
    function CheckRange(AValue: Double): Boolean;
    property Value: Double read GetAscurrency write SetAscurrency;
  published
    property Precision: LongInt read FPrecision write FPrecision;
    property Currency: Boolean read FCurrency write FCurrency;
    property MaxValue: Double read FMaxValue write FMaxValue;
    property MinValue: Double read FMinValue write FMinValue;
    property Size default 4;
  end;

  TFMTBCDField = class(TNumericField)
  private
    FMinValue, FMaxValue: TBCD;
    FPrecision: LongInt;
    FCurrency: Boolean;
    function GetMaxValue: string;
    function GetMinValue: string;
    procedure SetMaxValue(const AValue: string);
    procedure SetMinValue(const AValue: string);
  protected
    class procedure CheckTypeSize(AValue: LongInt); override;
    function GetAsBCD: TBCD; override;
    function GetAsCurrency: Double; override;
    function GetAsFloat: Double; override;
    function GetAsLargeInt: LargeInt; override;
    function GetAsInteger: LongInt; override;
    function GetAsString: string; override;
    function GetAsVariant: Variant; override;
    function GetDataSize: Integer; override;
    function GetDefaultWidth: LongInt; override;
    procedure GetText(var AText: string; ADisplayText: Boolean); override;
    procedure SetAsBCD(const AValue: TBCD); override;
    procedure SetAsFloat(AValue: Double); override;
    procedure SetAsLargeInt(AValue: LargeInt); override;
    procedure SetAsInteger(AValue: LongInt); override;
    procedure SetAsString(const AValue: string); override;
    procedure SetAsCurrency(AValue: Double); override;
    procedure SetVarValue(const AValue: Variant); override;
  public
    constructor Create(AOwner: TComponent); override;
    function CheckRange(AValue: TBCD): Boolean;
    property Value: TBCD read GetAsBCD write SetAsBCD;
  published
    property Precision: LongInt read FPrecision write FPrecision default 18;
    property Currency: Boolean read FCurrency write FCurrency;
    property MaxValue: string read GetMaxValue write SetMaxValue;
    property MinValue: string read GetMinValue write SetMinValue;
    property Size default 4;
  end;

  TBlobStreamMode = (bmRead, bmWrite, bmReadWrite);
  TBlobType = ftBlob..ftWideMemo;

  TBlobField = class(TField)
  private
    FModified, FTransliterate: Boolean;
    function GetBlobStream(Mode: TBlobStreamMode): TStream;
    function GetBlobType: TBlobType;
    procedure SetBlobType(AValue: TBlobType);
    procedure WriteBlob(Data: Pointer; Len: Integer);
  protected
    procedure FreeBuffers; override;
    function GetAsBytes: TBytes; override;
    function GetAsString: string; override;
    function GetAsAnsiString: AnsiString; override;
    function GetAsUnicodeString: UnicodeString; override;
    function GetAsVariant: Variant; override;
    function GetBlobSize: LongInt; virtual;
    function GetIsNull: Boolean; override;
    procedure GetText(var AText: string; ADisplayText: Boolean); override;
    procedure SetAsBytes(const AValue: TBytes); override;
    procedure SetAsString(const AValue: string); override;
    procedure SetAsAnsiString(const AValue: AnsiString); override;
    procedure SetAsUnicodeString(const AValue: UnicodeString); override;
    procedure SetVarValue(const AValue: Variant); override;
  public
    constructor Create(AOwner: TComponent); override;
    procedure Clear; override;
    class function IsBlob: Boolean; override;
    procedure LoadFromFile(const FileName: string);
    procedure LoadFromStream(Stream: TStream);
    procedure SaveToFile(const FileName: string);
    procedure SaveToStream(Stream: TStream);
    procedure SetFieldType(AValue: TFieldType); override;
    property BlobSize: LongInt read GetBlobSize;
    property Modified: Boolean read FModified write FModified;
    property Value: string read GetAsString write SetAsString;
    property Transliterate: Boolean read FTransliterate write FTransliterate;
  published
    property BlobType: TBlobType read GetBlobType write SetBlobType default ftBlob;
    property Size default 0;
  end;

  TMemoField = class(TBlobField)
  private
    FCodePage: TSystemCodePage;
  protected
    function GetAsAnsiString: AnsiString; override;
    procedure SetAsAnsiString(const AValue: AnsiString); override;
    function GetAsUnicodeString: UnicodeString; override;
    procedure SetAsUnicodeString(const AValue: UnicodeString); override;
    function GetAsUTF8String: UTF8String; override;
    procedure SetAsUTF8String(const AValue: UTF8String); override;
  public
    constructor Create(AOwner: TComponent); override;
    property CodePage: TSystemCodePage read FCodePage;
  published
    property Transliterate default True;
  end;

  TWideMemoField = class(TBlobField)
  protected
    function GetAsVariant: Variant; override;
    procedure SetVarValue(const AValue: Variant); override;
    function GetAsString: string; override;
    procedure SetAsString(const AValue: string); override;
    function GetAsAnsiString: AnsiString; override;
    procedure SetAsAnsiString(const AValue: AnsiString); override;
    function GetAsUTF8String: UTF8String; override;
    procedure SetAsUTF8String(const AValue: UTF8String); override;
  public
    constructor Create(aOwner: TComponent); override;
    property Value: WideString read GetAsWideString write SetAsWideString;
  published
  end;

  TGraphicField = class(TBlobField)
  public
    constructor Create(AOwner: TComponent); override;
  end;

  TVariantField = class(TField)
  protected
    class procedure CheckTypeSize(aValue: Integer); override;
    function GetAsBoolean: Boolean; override;
    procedure SetAsBoolean(aValue: Boolean); override;
    function GetAsDateTime: TDateTime; override;
    procedure SetAsDateTime(aValue: TDateTime); override;
    function GetAsFloat: Double; override;
    procedure SetAsFloat(aValue: Double); override;
    function GetAsInteger: LongInt; override;
    procedure SetAsInteger(AValue: LongInt); override;
    function GetAsString: string; override;
    procedure SetAsString(const aValue: string); override;
    function GetAsWideString: WideString; override;
    procedure SetAsWideString(const aValue: WideString); override;
    function GetAsVariant: Variant; override;
    procedure SetVarValue(const aValue: Variant); override;
    function GetDefaultWidth: Integer; override;
  public
    constructor Create(AOwner: TComponent); override;
  end;

  { A value made of many records, such as Sum(Price * Count): TClientDataSet calculates it. It is in the
    dataset's AggFields, not in its Fields }
  TAggregateField = class(TField)
  private
    FActive, FCurrency: Boolean;
    FDisplayFormat, FExpression, FIndexName: string;
    FGroupingLevel, FPrecision: Integer;
    FResultType: TFieldType;
    procedure SetActive(AValue: Boolean);
    procedure SetCurrency(AValue: Boolean);
    procedure SetDisplayFormat(const AValue: string);
    procedure SetExpression(const AValue: string);
  protected
    function GetAsBoolean: Boolean; override;
    function GetAsDateTime: TDateTime; override;
    function GetAsFloat: Double; override;
    function GetAsInteger: LongInt; override;
    function GetAsString: string; override;
    function GetAsVariant: Variant; override;
    function GetCanModify: Boolean; override;
    function GetIsNull: Boolean; override;
    procedure GetText(var AText: string; ADisplayText: Boolean); override;
  public
    constructor Create(AOwner: TComponent); override;
    property ResultType: TFieldType read FResultType write FResultType;
  published
    property Active: Boolean read FActive write SetActive default False;
    property Currency: Boolean read FCurrency write SetCurrency default False;
    property DisplayFormat: string read FDisplayFormat write SetDisplayFormat;
    property Expression: string read FExpression write SetExpression;
    property GroupingLevel: Integer read FGroupingLevel write FGroupingLevel default 0;
    property IndexName: string read FIndexName write FIndexName;
    property Precision: Integer read FPrecision write FPrecision default 15;
  end;

  TGuidField = class(TStringField)
  protected
    class procedure CheckTypeSize(AValue: LongInt); override;
    function GetDefaultWidth: LongInt; override;
    function GetAsGuid: TGUID;
    procedure SetAsGuid(const AValue: TGUID);
  public
    constructor Create(AOwner: TComponent); override;
    property AsGuid: TGUID read GetAsGuid write SetAsGuid;
  end;

  TIndexDefs = class;
  TIndexOption = (ixPrimary, ixUnique, ixDescending, ixCaseInsensitive,
    ixExpression, ixNonMaintained);
  TIndexOptions = set of TIndexOption;

  TIndexDef = class(TNamedItem)
  private
    FFields, FCaseInsFields, FDescFields, FExpression, FSource: string;
    FOptions: TIndexOptions;
  protected
    procedure Assign(Source: TPersistent); override;
    function GetExpression: string;
    procedure SetCaseInsFields(const AValue: string); virtual;
    procedure SetDescFields(const AValue: string);
    procedure SetExpression(const AValue: string);
  public
    constructor Create(Owner: TIndexDefs; const AName, TheFields: string; TheOptions: TIndexOptions);
      overload;
  published
    property Expression: string read GetExpression write SetExpression;
    property Fields: string read FFields write FFields;
    property CaseInsFields: string read FCaseinsFields write SetCaseInsFields;
    property DescFields: string read FDescFields write SetDescFields;
    property Options: TIndexOptions read FOptions write FOptions;
    property Source: string read FSource write FSource;
  end;

  TIndexDefs = class(TDefCollection)
  private
    function GetItem(Index: Integer): TIndexDef;
    procedure SetItem(Index: Integer; Value: TIndexDef);
  public
    constructor Create(ADataSet: TDataSet); virtual; overload;
    procedure Add(const Name, Fields: string; Options: TIndexOptions); overload;
    function AddIndexDef: TIndexDef;
    function Find(const IndexName: string): TIndexDef;
    function FindIndexForFields(const Fields: string): TIndexDef;
    function GetIndexForFields(const Fields: string; CaseInsensitive: Boolean): TIndexDef;
    procedure Update; overload; virtual;
    property Items[Index: Integer]: TIndexDef read GetItem write SetItem; default;
  end;

  TCheckConstraint = class(TCollectionItem)
  private
    FCustomConstraint, FImportedConstraint, FErrorMessage: string;
    FFromDictionary: Boolean;
  public
    procedure Assign(Source: TPersistent); override;
  published
    property CustomConstraint: string read FCustomConstraint write FCustomConstraint;
    property ErrorMessage: string read FErrorMessage write FErrorMessage;
    property FromDictionary: Boolean read FFromDictionary write FFromDictionary;
    property ImportedConstraint: string read FImportedConstraint write FImportedConstraint;
  end;

  TCheckConstraints = class(TCollection)
  private
    FOwner: TPersistent;
    function GetItem(Index: LongInt): TCheckConstraint;
    procedure SetItem(Index: LongInt; Value: TCheckConstraint);
  protected
    function GetOwner: TPersistent; override;
  public
    constructor Create(AOwner: TPersistent);
    function Add: TCheckConstraint;
    property Items[Index: LongInt]: TCheckConstraint read GetItem write SetItem; default;
  end;

  TFieldsEnumerator = class
  private
    FFields: TFields;
    FPosition: Integer;
    function GetCurrent: TField;
  public
    constructor Create(AFields: TFields);
    function MoveNext: Boolean;
    property Current: TField read GetCurrent;
  end;

  TFields = class(TObject)
  private
    FDataSet: TDataSet;
    FFieldList: TFPList;
    FValidFieldKinds: TFieldKinds;
    FOnChange: TNotifyEvent;
  protected
    procedure ClearFieldDefs;
    procedure Changed;
    procedure CheckfieldKind(Fieldkind: TFieldKind; Field: TField);
    function GetCount: LongInt;
    function GetField(Index: Integer): TField;
    procedure SetField(Index: Integer; Value: TField);
    procedure SetFieldIndex(Field: TField;Value: Integer);
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
    property ValidFieldKinds: TFieldKinds read FValidFieldKinds;
  public
    constructor Create(ADataset: TDataSet);
    destructor Destroy; override;
    procedure Add(Field: TField);
    procedure CheckFieldName(const Value: string);
    procedure CheckFieldNames(const Value: string);
    procedure Clear;
    function FindField(const Value: string): TField;
    function FieldByName(const Value: string): TField;
    function FieldByNumber(FieldNo: Integer): TField;
    function GetEnumerator: TFieldsEnumerator;
    procedure GetFieldNames(Values: TStrings);
    function IndexOf(Field: TField): LongInt;
    procedure Remove(Value: TField);
    property Count: Integer read GetCount;
    property DataSet: TDataSet read FDataSet;
    property Fields[Index: Integer]: TField read GetField write SetField; default;
  end;

  TFieldsClass = class of TFields;
  TBlobData = TBytes;
  TParamBinding = array of Integer;
  TParamType = (ptUnknown, ptInput, ptOutput, ptInputOutput, ptResult);
  TParamTypes = set of TParamType;
  TParamStyle = (psInterbase, psPostgreSQL, psSimulated);
  TParams = class;

  TParam = class(TCollectionItem)
  private
    FName, FNativeStr: string;
    FDataType: TFieldType;
    FParamType: TParamType;
    FValue: Variant;
    FBound: Boolean;
    FSize, FPrecision, FNumericScale: Integer;
    procedure SetTyped(AType: TFieldType; const AValue: Variant);
    function GetDataSet: TDataSet;
    function IsParamStored: Boolean;
  protected
    procedure AssignParam(Param: TParam);
    procedure AssignTo(Dest: TPersistent); override;
    function GetAsBoolean: Boolean;
    function GetAsBytes: TBytes;
    function GetAsCurrency: Currency;
    function GetAsDateTime: TDateTime;
    function GetAsFloat: Double;
    function GetAsInteger: LongInt;
    function GetAsLargeInt: LargeInt;
    function GetAsMemo: string;
    function GetAsString: string;
    function GetAsAnsiString: AnsiString;
    function GetAsUnicodeString: UnicodeString;
    function GetAsUTF8String: UTF8String;
    function GetAsWideString: WideString;
    function GetAsVariant: Variant;
    function GetAsFMTBCD: TBCD;
    function GetDisplayName: string; override;
    function GetIsNull: Boolean;
    function IsEqual(AValue: TParam): Boolean;
    procedure SetAsBCD(const AValue: Currency);
    procedure SetAsBlob(const AValue: TBlobData);
    procedure SetAsBoolean(AValue: Boolean);
    procedure SetAsBytes(const AValue: TBytes);
    procedure SetAsCurrency(const AValue: Currency);
    procedure SetAsDate(const AValue: TDateTime);
    procedure SetAsDateTime(const AValue: TDateTime);
    procedure SetAsFloat(const AValue: Double);
    procedure SetAsInteger(AValue: LongInt);
    procedure SetAsLargeInt(AValue: LargeInt);
    procedure SetAsMemo(const AValue: string);
    procedure SetAsSmallInt(AValue: LongInt);
    procedure SetAsString(const AValue: string);
    procedure SetAsAnsiString(const AValue: AnsiString);
    procedure SetAsUTF8String(const AValue: UTF8String);
    procedure SetAsUnicodeString(const AValue: UnicodeString);
    procedure SetAsWideString(const AValue: WideString);
    procedure SetAsTime(const AValue: TDateTime);
    procedure SetAsVariant(const AValue: Variant);
    procedure SetAsWord(AValue: LongInt);
    procedure SetAsFMTBCD(const AValue: TBCD);
    procedure SetDataType(AValue: TFieldType);
    procedure SetText(const AValue: string);
  public
    constructor Create(ACollection: TCollection); overload; override;
    constructor Create(AParams: TParams; AParamType: TParamType); reintroduce; overload;
    procedure Assign(Source: TPersistent); override;
    procedure AssignField(Field: TField);
    procedure AssignToField(Field: TField);
    procedure AssignFieldValue(Field: TField; const AValue: Variant);
    procedure AssignFromField(Field: TField);
    procedure Clear;
    procedure GetData(Buffer: Pointer);
    function GetDataSize: Integer;
    procedure LoadFromFile(const FileName: string; BlobType: TBlobType);
    procedure LoadFromStream(Stream: TStream; BlobType: TBlobType);
    procedure SetBlobData(Buffer: Pointer; ASize: Integer);
    procedure SetData(Buffer: Pointer);
    property AsBCD: Currency read GetAsCurrency write SetAsBCD;
    property AsBlob: TBlobData read GetAsBytes write SetAsBlob;
    property AsBoolean: Boolean read GetAsBoolean write SetAsBoolean;
    property AsBytes: TBytes read GetAsBytes write SetAsBytes;
    property AsCurrency: Currency read GetAsCurrency write SetAsCurrency;
    property AsDate: TDateTime read GetAsDateTime write SetAsDate;
    property AsDateTime: TDateTime read GetAsDateTime write SetAsDateTime;
    property AsFloat: Double read GetAsFloat write SetAsFloat;
    property AsInteger: LongInt read GetAsInteger write SetAsInteger;
    property AsLargeInt: LargeInt read GetAsLargeInt write SetAsLargeInt;
    property AsMemo: string read GetAsMemo write SetAsMemo;
    property AsSmallInt: LongInt read GetAsInteger write SetAsSmallInt;
    property AsString: string read GetAsString write SetAsString;
    property AsAnsiString: AnsiString read GetAsAnsiString write SetAsAnsiString;
    property AsUTF8String: UTF8String read GetAsUTF8String write SetAsUTF8String;
    property AsUnicodeString: UnicodeString read GetAsUnicodeString write SetAsUnicodeString;
    property AsTime: TDateTime read GetAsDateTime write SetAsTime;
    property AsWord: LongInt read GetAsInteger write SetAsWord;
    property AsFMTBCD: TBCD read GetAsFMTBCD write SetAsFMTBCD;
    property Bound: Boolean read FBound write FBound;
    property DataSet: TDataSet read GetDataSet;
    property IsNull: Boolean read GetIsNull;
    property NativeStr: string read FNativeStr write FNativeStr;
    property Text: string read GetAsString write SetText;
    property AsWideString: WideString read GetAsWideString write SetAsWideString;
  published
    property DataType: TFieldType read FDataType write SetDataType;
    property Name: string read FName write FName;
    property NumericScale: Integer read FNumericScale write FNumericScale default 0;
    property ParamType: TParamType read FParamType write FParamType;
    property Precision: Integer read FPrecision write FPrecision default 0;
    property Size: Integer read FSize write FSize default 0;
    property Value: Variant read GetAsVariant write SetAsVariant stored IsParamStored;
  end;

  TParamClass = class of TParam;

  TParamsEnumerator = class
  private
    FParams: TParams;
    FPosition: Integer;
    function GetCurrent: TParam;
  public
    constructor Create(AParams: TParams);
    function MoveNext: Boolean;
    property Current: TParam read GetCurrent;
  end;

  TSQLParseOption = (spoCreate, spoEscapeSlash, spoEscapeRepeat, spoUseMacro);
  TSQLParseOptions = set of TSQLParseOption;

  TParams = class(TCollection)
  private
    FOwner: TPersistent;
    function GetItem(Index: Integer): TParam;
    function GetParamValue(const ParamName: string): Variant;
    procedure SetItem(Index: Integer; Value: TParam);
    procedure SetParamValue(const ParamName: string; const Value: Variant);
  protected
    function CreateParseOpts(DoCreate, EscapeSlash, EscapeRepeat: Boolean): TSQLParseOptions;
    function DoParseSQL(SQL: string; Options: TSQLParseOptions; ParameterStyle: TParamStyle; out
      ParamBinding: TParamBinding; MacroChar: Char; out ReplaceString: string): string; virtual;
    procedure AssignTo(Dest: TPersistent); override;
    function GetDataSet: TDataSet;
    function GetOwner: TPersistent; override;
    class function ParamClass: TParamClass; virtual;
  public
    constructor Create(AOwner: TPersistent; AItemClass: TCollectionItemClass); overload;
    constructor Create(AOwner: TPersistent); overload;
    constructor Create; overload;
    procedure AddParam(Value: TParam);
    procedure AssignValues(Value: TParams);
    function CreateParam(FldType: TFieldType; const ParamName: string; ParamType: TParamType): TParam;
    function FindParam(const Value: string): TParam;
    procedure GetParamList(List: TList; const ParamNames: string);
    function IsEqual(Value: TParams): Boolean;
    function GetEnumerator: TParamsEnumerator;
    function ParamByName(const Value: string): TParam;
    function ParseSQL(SQL: string; DoCreate: Boolean): string; overload;
    function ParseSQL(SQL: string; DoCreate, EscapeSlash, EscapeRepeat: Boolean; ParameterStyle:
      TParamStyle): string; overload;
    function ParseSQL(SQL: string; DoCreate, EscapeSlash, EscapeRepeat: Boolean; ParameterStyle:
      TParamStyle; out ParamBinding: TParamBinding): string; overload;
    function ParseSQL(SQL: string; DoCreate, EscapeSlash, EscapeRepeat: Boolean; ParameterStyle:
      TParamStyle; out ParamBinding: TParamBinding; out ReplaceString: string): string; overload;
    function ParseSQL(SQL: string; Options: TSQLParseOptions; ParameterStyle: TParamStyle; out ParamBinding:
      TParamBinding; MacroChar: Char; out ReplaceString: string): string;
    procedure RemoveParam(Value: TParam);
    procedure CopyParamValuesFromDataset(ADataset: TDataSet; CopyBound: Boolean);
    property DataSet: TDataSet read GetDataSet;
    property Items[Index: Integer]: TParam read GetItem write SetItem; default;
    property ParamValues[const ParamName: string]: Variant read GetParamValue write SetParamValue;
  end;

  TBookmark = TBytes;
  TBookmarkStr = ansistring;
  PBookmarkFlag = ^TBookmarkFlag;
  TBookmarkFlag = (bfCurrent, bfBOF, bfEOF, bfInserted);
  TRecordBufferBaseType = AnsiChar;
  TRecordBuffer = PAnsiChar;
  PBufferList = ^TBufferList;
  TBufferList = array[0..dsMaxBufferCount - 1] of TRecordBuffer;
  TBufferArray = ^TRecordBuffer;
  TGetMode = (gmCurrent, gmNext, gmPrior);
  TGetResult = (grOK, grBOF, grEOF, grError);
  TResyncMode = set of(rmExact, rmCenter);
  TDataAction = (daFail, daAbort, daRetry);
  TUpdateAction = (uaFail, uaAbort, uaSkip, uaRetry, uaApplied);
  TUpdateKind = (ukModify, ukInsert, ukDelete);
  TLocateOption = (loCaseInsensitive, loPartialKey);
  TLocateOptions = set of TLocateOption;
  TDataOperation = procedure of object;
  TDataSetNotifyEvent = procedure(DataSet: TDataSet) of object;
  TDataSetErrorEvent = procedure(DataSet: TDataSet; E: EDatabaseError;
    var DataAction: TDataAction) of object;
  TFilterOption = (foCaseInsensitive, foNoPartialCompare);
  TFilterOptions = set of TFilterOption;
  TFilterRecordEvent = procedure(DataSet: TDataSet;
    var Accept: Boolean) of object;
  TDatasetClass = class of TDataSet;
  TPSCommandType = (
    ctUnknown,
    ctQuery,
    ctTable,
    ctStoredProc,
    ctSelect,
    ctInsert,
    ctUpdate,
    ctDelete,
    ctDDL
    );

  IProviderSupport = interface
    procedure PSEndTransaction(ACommit: Boolean);
    procedure PSExecute;
    function PSExecuteStatement(const ASQL: string; AParams: TParams; ResultSet: Pointer = nil): Integer;
    procedure PSGetAttributes(List: TList);
    function PSGetCommandText: string;
    function PSGetCommandType: TPSCommandType;
    function PSGetDefaultOrder: TIndexDef;
    function PSGetIndexDefs(IndexTypes: TIndexOptions = [ixPrimary..ixNonMaintained]): TIndexDefs;
    function PSGetKeyFields: string;
    function PSGetParams: TParams;
    function PSGetQuoteChar: string;
    function PSGetTableName: string;
    function PSGetUpdateException(E: Exception; Prev: EUpdateError): EUpdateError;
    function PSInTransaction: Boolean;
    function PSIsSQLBased: Boolean;
    function PSIsSQLSupported: Boolean;
    procedure PSReset;
    procedure PSSetCommandText(const CommandText: string);
    procedure PSSetParams(AParams: TParams);
    procedure PSStartTransaction;
    function PSUpdateRecord(UpdateKind: TUpdateKind; Delta: TDataSet): Boolean;
  end;

  TDataSet = class(TComponent)
  private
    FState: TDataSetState;
    FBOF, FEOF, FModified, FFound, FDefaultFields, FIsUniDirectional: Boolean;
    FOpenAfterRead, FInternalOpenComplete, FInternalCalcFields, FAutoCalcFields: Boolean;
    { The records in memory: FBuffers[0..FRecordCount - 1], FActiveRecord the current one, and one more,
      FBuffers[FBufferCount], that the next one is read into. FCurrentRecord: the one the descendant's
      cursor is on, -1 when that isn't known. FBufferCount is -1 without any }
    FBuffers: array of TRecordBuffer;
    FBufferCount, FRecordCount, FActiveRecord, FCurrentRecord: LongInt;
    FCalcBuffer: TRecordBuffer;
    FCalcFieldsSize, FBlobFieldCount, FBookmarkSize, FBlockReadSize: LongInt;
    FDataSources: TFPList;
    FFieldList, FAggFields: TFields;
    FFieldDefs: TFieldDefs;
    FConstraints: TCheckConstraints;
    FFiltered: Boolean;
    FFilterText: string;
    FFilterOptions: TFilterOptions;
    FOnFilterRecord: TFilterRecordEvent;
    FDisableControlsCount: Integer;
    FDisableControlsState: TDataSetState;
    FEnableControlsEvent: TDataEvent;
    FBeforeOpen, FAfterOpen, FBeforeClose, FAfterClose, FBeforeInsert, FAfterInsert, FBeforeEdit, FAfterEdit,
      FBeforePost, FAfterPost, FBeforeCancel, FAfterCancel, FBeforeDelete, FAfterDelete, FBeforeScroll,
      FAfterScroll, FBeforeRefresh, FAfterRefresh, FOnCalcFields, FOnNewRecord: TDataSetNotifyEvent;
    FOnDeleteError, FOnEditError, FOnPostError: TDataSetErrorEvent;
    procedure DoInternalOpen;
    procedure InsertBuffer(DoAppend: Boolean);
    procedure DoInsertAppend(DoAppend: Boolean);
    procedure DoInsertAppendRecord(const Values: array of const; DoAppend: Boolean);
    procedure HandleFieldChange(AField: TField);
    function ScrollForward(Distance: Integer; out Moved: Integer): Integer;
    function ScrollBackward(Distance: Integer; out Moved: Integer): Integer;
    procedure ShiftBuffersBackward;
    procedure ShiftBuffersForward;
    function TryDoing(P: TDataOperation; Ev: TDataSetErrorEvent): Boolean;
    procedure NoProvider;
    function GetActive: Boolean;
    function GetBuffer(Index: LongInt): TRecordBuffer;
    function GetDataSourceCount: Integer;
    function GetDataSources(AIndex: Integer): TDataSource;
    procedure RegisterDataSource(ADataSource: TDataSource);
    procedure UnRegisterDataSource(ADataSource: TDataSource);
    procedure SetBlockReadSize(AValue: Integer); virtual;
    procedure SetConstraints(Value: TCheckConstraints);
    procedure SetFieldDefs(AFieldDefs: TFieldDefs);
    function GetAggFields: TFields;
  protected
    procedure RecalcBufListSize;
    procedure ActivateBuffers; virtual;
    procedure BindFields(Binding: Boolean);
    procedure BlockReadNext; virtual;
    function BookmarkAvailable: Boolean;
    procedure CalculateFields(Buffer: TRecordBuffer); virtual;
    procedure CheckActive; virtual;
    procedure CheckInactive; virtual;
    procedure CheckBiDirectional;
    procedure Loaded; override;
    procedure ClearBuffers; virtual;
    procedure ClearCalcFields(Buffer: TRecordBuffer); virtual;
    procedure CloseBlob(Field: TField); virtual;
    procedure CloseCursor; virtual;
    procedure CreateFields; virtual;
    procedure DataEvent(Event: TDataEvent; Info: PtrInt); virtual;
    procedure DestroyFields; virtual;
    procedure DoAfterCancel; virtual;
    procedure DoAfterClose; virtual;
    procedure DoAfterDelete; virtual;
    procedure DoAfterEdit; virtual;
    procedure DoAfterInsert; virtual;
    procedure DoAfterOpen; virtual;
    procedure DoAfterPost; virtual;
    procedure DoAfterScroll; virtual;
    procedure DoAfterRefresh; virtual;
    procedure DoBeforeCancel; virtual;
    procedure DoBeforeClose; virtual;
    procedure DoBeforeDelete; virtual;
    procedure DoBeforeEdit; virtual;
    procedure DoBeforeInsert; virtual;
    procedure DoBeforeOpen; virtual;
    procedure DoBeforePost; virtual;
    procedure DoBeforeScroll; virtual;
    procedure DoBeforeRefresh; virtual;
    procedure DoOnCalcFields; virtual;
    procedure DoOnNewRecord; virtual;
    function FieldByNumber(FieldNo: LongInt): TField;
    function FindRecord(Restart, GoForward: Boolean): Boolean; virtual;
    procedure FreeFieldBuffers; virtual;
    function GetBookmarkStr: TBookmarkStr; virtual;
    procedure GetCalcFields(Buffer: TRecordBuffer); virtual;
    function GetCanModify: Boolean; virtual;
    procedure GetChildren(Proc: TGetChildProc; Root: TComponent); override;
    function GetFieldClass(FieldType: TFieldType): TFieldClass; virtual;
    function GetfieldCount: Integer;
    function GetAggregateValue(Field: TField): Variant; virtual;
    function GetFieldValues(const FieldName: string): Variant; virtual;
    function GetIsIndexField(Field: TField): Boolean; virtual;
    function GetIndexDefs(IndexDefs: TIndexDefs; IndexTypes: TIndexOptions): TIndexDefs;
    function GetNextRecords: LongInt; virtual;
    function GetNextRecord: Boolean; virtual;
    function GetPriorRecords: LongInt; virtual;
    function GetPriorRecord: Boolean; virtual;
    function GetRecordCount: LongInt; virtual;
    function GetRecNo: LongInt; virtual;
    procedure InitFieldDefs; virtual;
    procedure InitFieldDefsFromFields;
    procedure InitRecord(Buffer: TRecordBuffer); virtual;
    procedure InternalCancel; virtual;
    procedure InternalEdit; virtual;
    procedure InternalInsert; virtual;
    procedure InternalRefresh; virtual;
    procedure OpenCursor(InfoQuery: Boolean); virtual;
    procedure OpenCursorcomplete; virtual;
    procedure RefreshInternalCalcFields(Buffer: TRecordBuffer); virtual;
    procedure RestoreState(const Value: TDataSetState);
    procedure SetActive(Value: Boolean); virtual;
    procedure SetBookmarkStr(const Value: TBookmarkStr); virtual;
    procedure SetBufListSize(Value: LongInt); virtual;
    procedure SetChildOrder(Component: TComponent; Order: LongInt); override;
    procedure SetCurrentRecord(Index: LongInt); virtual;
    procedure SetDefaultFields(const Value: Boolean);
    procedure SetFiltered(Value: Boolean); virtual;
    procedure SetFilterOptions(Value: TFilterOptions); virtual;
    procedure SetFilterText(const Value: string); virtual;
    procedure SetFieldValues(const FieldName: string; Value: Variant); virtual;
    procedure SetFound(const Value: Boolean); virtual;
    procedure SetModified(Value: Boolean);
    procedure SetName(const Value: TComponentName); override;
    procedure SetOnFilterRecord(const Value: TFilterRecordEvent); virtual;
    procedure SetRecNo(Value: LongInt); virtual;
    procedure SetState(Value: TDataSetState);
    function SetTempState(const Value: TDataSetState): TDataSetState;
    function TempBuffer: TRecordBuffer;
    procedure UpdateIndexDefs; virtual;
    property ActiveRecord: LongInt read FActiveRecord;
    property CurrentRecord: LongInt read FCurrentRecord;
    property BlobFieldCount: LongInt read FBlobFieldCount;
    property BookmarkSize: LongInt read FBookmarkSize write FBookmarkSize;
    property Buffers[Index: LongInt]: TRecordBuffer read GetBuffer;
    property BufferCount: LongInt read FBufferCount;
    property CalcBuffer: TRecordBuffer read FCalcBuffer;
    property CalcFieldsSize: LongInt read FCalcFieldsSize;
    property InternalCalcFields: Boolean read FInternalCalcFields;
    property Constraints: TCheckConstraints read FConstraints write SetConstraints;
    function AllocRecordBuffer: TRecordBuffer; virtual;
    procedure FreeRecordBuffer(var Buffer: TRecordBuffer); virtual;
    procedure GetBookmarkData(Buffer: TRecordBuffer; Data: Pointer); virtual;
    function GetBookmarkFlag(Buffer: TRecordBuffer): TBookmarkFlag; virtual;
    function GetDataSource: TDataSource; virtual;
    function GetRecordSize: Word; virtual;
    procedure InternalAddRecord(Buffer: Pointer; AAppend: Boolean); virtual;
    procedure InternalDelete; virtual;
    procedure InternalFirst; virtual;
    procedure InternalGotoBookmark(ABookmark: Pointer); virtual;
    procedure InternalHandleException; virtual;
    procedure InternalInitRecord(Buffer: TRecordBuffer); virtual;
    procedure InternalLast; virtual;
    procedure InternalPost; virtual;
    procedure InternalSetToRecord(Buffer: TRecordBuffer); virtual;
    procedure SetBookmarkFlag(Buffer: TRecordBuffer; Value: TBookmarkFlag); virtual;
    procedure SetBookmarkData(Buffer: TRecordBuffer; Data: Pointer); virtual;
    procedure SetUniDirectional(const Value: Boolean);
    class function FieldDefsClass: TFieldDefsClass; virtual;
    class function FieldsClass: TFieldsClass; virtual;
    property MyDataSources[aIndex: Integer]: TDataSource read GetDatasources;
    property MyDataSourceCount: Integer read GetDatasourceCount;
    function GetRecord(Buffer: TRecordBuffer; GetMode: TGetMode; DoCheck: Boolean): TGetResult; virtual;
      abstract;
    procedure InternalClose; virtual; abstract;
    procedure InternalOpen; virtual; abstract;
    procedure InternalInitFieldDefs; virtual; abstract;
    function IsCursorOpen: Boolean; virtual; abstract;
    procedure PSEndTransaction(Commit: Boolean); virtual;
    procedure PSExecute; virtual;
    function PSExecuteStatement(const ASQL: string; AParams: TParams; ResultSet: Pointer = nil): Integer;
      virtual;
    procedure PSGetAttributes(List: TList); virtual;
    function PSGetCommandText: string; virtual;
    function PSGetCommandType: TPSCommandType; virtual;
    function PSGetDefaultOrder: TIndexDef; virtual;
    function PSGetIndexDefs(IndexTypes: TIndexOptions = [ixPrimary..ixNonMaintained]): TIndexDefs; virtual;
    function PSGetKeyFields: string; virtual;
    function PSGetParams: TParams; virtual;
    function PSGetQuoteChar: string; virtual;
    function PSGetTableName: string; virtual;
    function PSGetUpdateException(E: Exception; Prev: EUpdateError): EUpdateError; virtual;
    function PSInTransaction: Boolean; virtual;
    function PSIsSQLBased: Boolean; virtual;
    function PSIsSQLSupported: Boolean; virtual;
    procedure PSReset; virtual;
    procedure PSSetCommandText(const CommandText: string); virtual;
    procedure PSSetParams(AParams: TParams); virtual;
    procedure PSStartTransaction; virtual;
    function PSUpdateRecord(UpdateKind: TUpdateKind; Delta: TDataSet): Boolean; virtual;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    function ActiveBuffer: TRecordBuffer;
    function GetFieldData(Field: TField; Buffer: Pointer): Boolean; overload; virtual;
    function GetFieldData(Field: TField; Buffer: Pointer; NativeFormat: Boolean): Boolean; overload;
      virtual;
    procedure SetFieldData(Field: TField; Buffer: Pointer); overload; virtual;
    procedure SetFieldData(Field: TField; Buffer: Pointer; NativeFormat: Boolean); overload; virtual;
    procedure Append;
    procedure AppendRecord(const Values: array of const);
    function BookmarkValid(ABookmark: TBookmark): Boolean; virtual;
    procedure Cancel; virtual;
    procedure CheckBrowseMode;
    procedure ClearFields;
    procedure Close;
    function ControlsDisabled: Boolean;
    function CompareBookmarks(Bookmark1, Bookmark2: TBookmark): LongInt; virtual;
    function CreateBlobStream(Field: TField; Mode: TBlobStreamMode): TStream; virtual;
    procedure CursorPosChanged;
    procedure DataConvert(aField: TField; aSource, aDest: Pointer; aToNative: Boolean); virtual;
    procedure Delete; virtual;
    procedure DisableControls;
    procedure Edit;
    procedure EnableControls;
    function FieldByName(const FieldName: string): TField;
    function FindField(const FieldName: string): TField;
    function FindFirst: Boolean; virtual;
    function FindLast: Boolean; virtual;
    function FindNext: Boolean; virtual;
    function FindPrior: Boolean; virtual;
    procedure First;
    procedure FreeBookmark(ABookmark: TBookmark); virtual;
    function GetBookmark: TBookmark; virtual;
    function GetCurrentRecord(Buffer: TRecordBuffer): Boolean; virtual;
    procedure GetFieldList(List: TList; const FieldNames: string);
    procedure GetFieldNames(List: TStrings);
    procedure GotoBookmark(const ABookmark: TBookmark);
    procedure Insert;
    procedure InsertRecord(const Values: array of const);
    function IsEmpty: Boolean;
    function IsLinkedTo(ADataSource: TDataSource): Boolean;
    function IsSequenced: Boolean; virtual;
    procedure Last;
    function Locate(const KeyFields: string; const KeyValues: Variant; Options: TLocateOptions): Boolean;
      virtual;
    function Lookup(const KeyFields: string; const KeyValues: Variant; const ResultFields: string): Variant;
      virtual;
    function MoveBy(Distance: LongInt): LongInt;
    procedure Next;
    procedure Open;
    procedure Post; virtual;
    procedure Prior;
    procedure Refresh;
    procedure Resync(Mode: TResyncMode); virtual;
    procedure SetFields(const Values: array of const);
    function Translate(Src, Dest: PChar; ToOem: Boolean): Integer; virtual;
    procedure UpdateCursorPos;
    procedure UpdateRecord;
    function UpdateStatus: TUpdateStatus; virtual;
    property AggFields: TFields read GetAggFields;
    property BlockReadSize: Integer read FBlockReadSize write SetBlockReadSize;
    property BOF: Boolean read FBOF;
    property Bookmark: TBookmark read GetBookmark write GotoBookmark;
    property CanModify: Boolean read GetCanModify;
    property DataSource: TDataSource read GetDataSource;
    property DefaultFields: Boolean read FDefaultFields;
    property EOF: Boolean read FEOF;
    property FieldCount: LongInt read GetFieldCount;
    property FieldDefs: TFieldDefs read FFieldDefs write SetFieldDefs;
    property Found: Boolean read FFound;
    property Modified: Boolean read FModified;
    property IsUniDirectional: Boolean read FIsUniDirectional default False;
    property RecordCount: LongInt read GetRecordCount;
    property RecNo: LongInt read GetRecNo write SetRecNo;
    property RecordSize: Word read GetRecordSize;
    property State: TDataSetState read FState;
    property Fields: TFields read FFieldList;
    property FieldValues[FieldName: string]: Variant read GetFieldValues write SetFieldValues; default;
    property Filter: string read FFilterText write SetFilterText;
    property Filtered: Boolean read FFiltered write SetFiltered default False;
    property FilterOptions: TFilterOptions read FFilterOptions write SetFilterOptions;
    property Active: Boolean read GetActive write SetActive default False;
    property AutoCalcFields: Boolean read FAutoCalcFields write FAutoCalcFields default true;
    property BeforeOpen: TDataSetNotifyEvent read FBeforeOpen write FBeforeOpen;
    property AfterOpen: TDataSetNotifyEvent read FAfterOpen write FAfterOpen;
    property BeforeClose: TDataSetNotifyEvent read FBeforeClose write FBeforeClose;
    property AfterClose: TDataSetNotifyEvent read FAfterClose write FAfterClose;
    property BeforeInsert: TDataSetNotifyEvent read FBeforeInsert write FBeforeInsert;
    property AfterInsert: TDataSetNotifyEvent read FAfterInsert write FAfterInsert;
    property BeforeEdit: TDataSetNotifyEvent read FBeforeEdit write FBeforeEdit;
    property AfterEdit: TDataSetNotifyEvent read FAfterEdit write FAfterEdit;
    property BeforePost: TDataSetNotifyEvent read FBeforePost write FBeforePost;
    property AfterPost: TDataSetNotifyEvent read FAfterPost write FAfterPost;
    property BeforeCancel: TDataSetNotifyEvent read FBeforeCancel write FBeforeCancel;
    property AfterCancel: TDataSetNotifyEvent read FAfterCancel write FAfterCancel;
    property BeforeDelete: TDataSetNotifyEvent read FBeforeDelete write FBeforeDelete;
    property AfterDelete: TDataSetNotifyEvent read FAfterDelete write FAfterDelete;
    property BeforeScroll: TDataSetNotifyEvent read FBeforeScroll write FBeforeScroll;
    property AfterScroll: TDataSetNotifyEvent read FAfterScroll write FAfterScroll;
    property BeforeRefresh: TDataSetNotifyEvent read FBeforeRefresh write FBeforeRefresh;
    property AfterRefresh: TDataSetNotifyEvent read FAfterRefresh write FAfterRefresh;
    property OnCalcFields: TDataSetNotifyEvent read FOnCalcFields write FOnCalcFields;
    property OnDeleteError: TDataSetErrorEvent read FOnDeleteError write FOnDeleteError;
    property OnEditError: TDataSetErrorEvent read FOnEditError write FOnEditError;
    property OnFilterRecord: TFilterRecordEvent read FOnFilterRecord write SetOnFilterRecord;
    property OnNewRecord: TDataSetNotifyEvent read FOnNewRecord write FOnNewRecord;
    property OnPostError: TDataSetErrorEvent read FOnPostError write FOnPostError;
  end;

  TDataSetEnumerator = class
  private
    FDataSet: TDataSet;
    FBOF: Boolean;
    function GetCurrent: TFields;
  public
    constructor Create(ADataSet: TDataSet);
    function MoveNext: Boolean;
    property Current: TFields read GetCurrent;
  end;

  TDataLink = class(TPersistent)
  private
    FDataSource: TDataSource;
    { the dataset's buffers this link shows: FBufferCount of them from FFirstRecord }
    FFirstRecord, FBufferCount: Integer;
    FActive, FEditing, FReadOnly, FVisualControl, FDataSourceFixed, FUpdatingRecord: Boolean;
    function CalcFirstRecord(Index: Integer): Integer;
    procedure CalcRange;
    procedure CheckActiveAndEditing;
    function GetDataSet: TDataSet;
    procedure SetActive(AActive: Boolean);
    procedure SetDataSource(Value: TDataSource);
    procedure SetReadOnly(Value: Boolean);
  protected
    procedure ActiveChanged; virtual;
    procedure CheckBrowseMode; virtual;
    procedure DataEvent(Event: TDataEvent; Info: PtrInt); virtual;
    procedure DataSetChanged; virtual;
    procedure DataSetScrolled(Distance: Integer); virtual;
    procedure EditingChanged; virtual;
    procedure FocusControl(Field: TFieldRef); virtual;
    function GetActiveRecord: Integer; virtual;
    function GetBOF: Boolean; virtual;
    function GetBufferCount: Integer; virtual;
    function GetEOF: Boolean; virtual;
    function GetRecordCount: Integer; virtual;
    procedure LayoutChanged; virtual;
    function MoveBy(Distance: Integer): Integer; virtual;
    procedure RecordChanged(Field: TField); virtual;
    procedure SetActiveRecord(Value: Integer); virtual;
    procedure SetBufferCount(Value: Integer); virtual;
    procedure UpdateData; virtual;
    property VisualControl: Boolean read FVisualControl write FVisualControl;
    property FirstRecord: Integer read FFirstRecord write FFirstRecord;
  public
    constructor Create;
    destructor Destroy; override;
    function Edit: Boolean;
    procedure UpdateRecord;
    function ExecuteAction(Action: TBasicAction): Boolean; virtual;
    function UpdateAction(Action: TBasicAction): Boolean; virtual;
    property Active: Boolean read FActive;
    property ActiveRecord: Integer read GetActiveRecord write SetActiveRecord;
    property BOF: Boolean read GetBOF;
    property BufferCount: Integer read GetBufferCount write SetBufferCount;
    property DataSet: TDataSet read GetDataSet;
    property DataSource: TDataSource read FDataSource write SetDataSource;
    property DataSourceFixed: Boolean read FDataSourceFixed write FDataSourceFixed;
    property Editing: Boolean read FEditing;
    property Eof: Boolean read GetEOF;
    property ReadOnly: Boolean read FReadOnly write SetReadOnly;
    property RecordCount: Integer read GetRecordCount;
  end;

  TDetailDataLink = class(TDataLink)
  protected
    function GetDetailDataSet: TDataSet; virtual;
  public
    property DetailDataSet: TDataSet read GetDetailDataSet;
  end;

  TMasterDataLink = class(TDetailDataLink)
  private
    FDetailDataSet: TDataSet;
    FFieldNames: string;
    FFields: TList;
    FOnMasterChange, FOnMasterDisable: TNotifyEvent;
    procedure SetFieldNames(const Value: string);
  protected
    procedure ActiveChanged; override;
    procedure CheckBrowseMode; override;
    function GetDetailDataSet: TDataSet; override;
    procedure LayoutChanged; override;
    procedure RecordChanged(Field: TField); override;
    procedure DoMasterDisable; virtual;
    procedure DoMasterChange; virtual;
  public
    constructor Create(ADataSet: TDataSet); virtual;
    destructor Destroy; override;
    property FieldNames: string read FFieldNames write SetFieldNames;
    property Fields: TList read FFields;
    property OnMasterChange: TNotifyEvent read FOnMasterChange write FOnMasterChange;
    property OnMasterDisable: TNotifyEvent read FOnMasterDisable write FOnMasterDisable;
  end;

  TMasterParamsDataLink = class(TMasterDataLink)
  private
    FParams: TParams;
    procedure SetParams(AValue: TParams);
  protected
    procedure DoMasterDisable; override;
    procedure DoMasterChange; override;
  public
    constructor Create(ADataSet: TDataSet); override;
    procedure RefreshParamNames; virtual;
    procedure CopyParamsFromMaster(CopyBound: Boolean); virtual;
    property Params: TParams read FParams write SetParams;
  end;

  TDataChangeEvent = procedure(Sender: TObject; Field: TField) of object;

  TDataSource = class(TComponent)
  private
    FDataSet: TDataSet;
    FDataLinks: TList;
    FState: TDataSetState;
    FEnabled, FAutoEdit: Boolean;
    FOnStateChange, FOnUpdateData: TNotifyEvent;
    FOnDataChange: TDataChangeEvent;
    procedure DistributeEvent(Event: TDataEvent; Info: PtrInt);
    function GetLink(AIndex: Integer): TDataLink;
    function GetLinkCount: Integer;
    procedure ProcessEvent(Event: TDataEvent; Info: PtrInt);
    procedure RegisterDataLink(DataLink: TDataLink);
    procedure UnregisterDataLink(DataLink: TDataLink);
    procedure SetDataSet(ADataSet: TDataSet);
    procedure SetEnabled(Value: Boolean);
  protected
    procedure DoDataChange(Info: Pointer); virtual;
    procedure DoStateChange; virtual;
    procedure DoUpdateData;
    property DataLinks: TList read FDataLinks;
    property DataLink[AIndex: Integer]: TDataLink read GetLink;
    property DataLinkCount: Integer read GetLinkCount;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Edit;
    function IsLinkedTo(ADataset: TDataSet): Boolean;
    property State: TDataSetState read FState;
  published
    property AutoEdit: Boolean read FAutoEdit write FAutoEdit default True;
    property DataSet: TDataSet read FDataSet write SetDataSet;
    property Enabled: Boolean read FEnabled write SetEnabled default True;
    property OnStateChange: TNotifyEvent read FOnStateChange write FOnStateChange;
    property OnDataChange: TDataChangeEvent read FOnDataChange write FOnDataChange;
    property OnUpdateData: TNotifyEvent read FOnUpdateData write FOnUpdateData;
  end;

  TDBDatasetClass = class of TDBDataSet;

  TDBDataSet = class(TDataSet)
  private
    FDatabase: TDatabase;
    FTransaction: TDBTransaction;
  protected
    procedure SetDatabase(Value: TDatabase); virtual;
    procedure SetTransaction(Value: TDBTransaction); virtual;
    procedure CheckDatabase;
  public
    destructor destroy; override;
    property DataBase: TDatabase read FDatabase write SetDatabase;
    property Transaction: TDBTransaction read FTransaction write SetTransaction;
  end;

  TDBTransactionClass = class of TDBTransaction;

  TDBTransaction = class(TComponent)
  private
    FActive, FOpenAfterRead: Boolean;
    FDatabase: TDatabase;
    FDataSets: TThreadList;
    function GetDataSetCount: LongInt;
    function GetDataSet(Index: LongInt): TDBDataSet;
    procedure RemoveDataSets;
    procedure SetActive(Value: Boolean);
  protected
    function AllowClose(DS: TDBDataSet): Boolean; virtual;
    procedure SetDatabase(Value: TDatabase); virtual;
    procedure CloseTrans;
    procedure OpenTrans;
    procedure CheckDatabase;
    procedure CheckActive;
    procedure CheckInactive;
    procedure Commit; virtual;
    procedure CommitRetaining; virtual;
    procedure Rollback; virtual;
    procedure RollbackRetaining; virtual;
    procedure EndTransaction; virtual; abstract;
    procedure StartTransaction; virtual; abstract;
    procedure InternalHandleException; virtual;
    procedure Loaded; override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure CloseDataSets;
    property DataBase: TDatabase read FDatabase write SetDatabase;
  published
    property Active: Boolean read FActive write SetActive;
  end;

  TLoginEvent = procedure(Sender: TObject; Username, Password: string) of object;

  TCustomConnection = class(TComponent)
  private
    FForcedClose, FLoginPrompt, FStreamedConnected: Boolean;
    FBeforeConnect, FAfterConnect, FBeforeDisconnect, FAfterDisconnect: TNotifyEvent;
    FOnLogin: TLoginEvent;
  protected
    procedure DoLoginPrompt; virtual;
    procedure DoConnect; virtual;
    procedure DoDisconnect; virtual;
    function GetConnected: Boolean; virtual;
    function GetDataSet(Index: LongInt): TDataSet; virtual;
    function GetDataSetCount: LongInt; virtual;
    procedure GetLoginParams(out ADatabaseName, AUserName, APassword: string); virtual;
    procedure InternalHandleException; virtual;
    procedure Loaded; override;
    procedure SetConnected(Value: Boolean); virtual;
    procedure SetLoginParams(const ADatabaseName, AUserName, APassword: string); virtual;
    property ForcedClose: Boolean read FForcedClose write FForcedClose;
    property StreamedConnected: Boolean read FStreamedConnected write FStreamedConnected;
  public
    procedure Close(ForceClose: Boolean = False);
    destructor Destroy; override;
    procedure Open;
    property DataSetCount: LongInt read GetDataSetCount;
    property DataSets[Index: LongInt]: TDataSet read GetDataSet;
  published
    property Connected: Boolean read GetConnected write SetConnected;
    property LoginPrompt: Boolean read FLoginPrompt write FLoginPrompt;
    property AfterConnect: TNotifyEvent read FAfterConnect write FAfterConnect;
    property AfterDisconnect: TNotifyEvent read FAfterDisconnect write FAfterDisconnect;
    property BeforeConnect: TNotifyEvent read FBeforeConnect write FBeforeConnect;
    property BeforeDisconnect: TNotifyEvent read FBeforeDisconnect write FBeforeDisconnect;
    property OnLogin: TLoginEvent read FOnLogin write FOnLogin;
  end;

  TDatabaseClass = class of TDatabase;

  TDatabase = class(TCustomConnection)
  private
    FConnected, FKeepConnection, FSQLBased, FOpenAfterRead: Boolean;
    FDatabaseName, FDirectory: string;
    FParams: TStrings;
    FDataSets, FTransactions: TThreadList;
    function GetTransactionCount: LongInt;
    function GetTransaction(Index: LongInt): TDBTransaction;
    procedure RemoveDataSets;
    procedure RemoveTransactions;
    procedure SetParams(AValue: TStrings);
  protected
    procedure CheckConnected;
    procedure CheckDisConnected;
    procedure DoConnect; override;
    procedure DoDisconnect; override;
    function GetConnected: Boolean; override;
    function GetDataSet(Index: LongInt): TDataSet; override;
    function GetDataSetCount: LongInt; override;
    procedure DoInternalConnect; virtual; abstract;
    procedure DoInternalDisConnect; virtual; abstract;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure CloseDataSets;
    procedure CloseTransactions;
    procedure StartTransaction; virtual; abstract;
    procedure EndTransaction; virtual; abstract;
    property TransactionCount: LongInt read GetTransactionCount;
    property Transactions[Index: LongInt]: TDBTransaction read GetTransaction;
    property Directory: string read FDirectory write FDirectory;
    property IsSQLBased: Boolean read FSQLBased;
  published
    property Connected: Boolean read FConnected write SetConnected;
    property DatabaseName: string read FDatabaseName write FDatabaseName;
    property KeepConnection: Boolean read FKeepConnection write FKeepConnection;
    property Params: TStrings read FParams write SetParams;
  end;

const
  { by TFieldType: a value's type in a Variant, the type's name, the class of its fields }
  FieldTypetoVariantMap: array[TFieldType] of Integer = (
    varError, varOleStr, varSmallint, varInteger, varSmallint, varBoolean, varDouble, varCurrency,
    varCurrency, varDate, varDate, varDate, varOleStr, varOleStr, varInteger, varOleStr, varOleStr,
    varOleStr, varOleStr, varOleStr, varOleStr, varOleStr, varError, varOleStr, varOleStr, varInt64,
    varError, varError, varError, varError, varOleStr, varOleStr, varVariant, varUnknown, varDispatch,
    varOleStr, varOleStr, varDouble, varOleStr, varOleStr);
  Fieldtypenames: array[TFieldType] of string[15] = (
    'Unknown', 'String', 'Smallint', 'Integer', 'Word', 'Boolean', 'Float', 'Currency', 'BCD', 'Date',
    'Time', 'DateTime', 'Bytes', 'VarBytes', 'AutoInc', 'Blob', 'Memo', 'Graphic', 'FmtMemo',
    'ParadoxOle', 'DBaseOle', 'TypedBinary', 'Cursor', 'FixedChar', 'WideString', 'Largeint', 'ADT',
    'Array', 'Reference', 'DataSet', 'OraBlob', 'OraClob', 'Variant', 'Interface', 'IDispatch', 'Guid',
    'TimeStamp', 'FMTBcd', 'FixedWideChar', 'WideMemo');
  DefaultFieldClasses: array[TFieldType] of TFieldClass = (
    TField, TStringField, TSmallintField, TLongintField, TWordField, TBooleanField, TFloatField,
    TCurrencyField, TBCDField, TDateField, TTimeField, TDateTimeField, TBytesField, TVarBytesField,
    TAutoIncField, TBlobField, TMemoField, TGraphicField, TBlobField, TBlobField, TBlobField, TBlobField,
    nil, TStringField, TWideStringField, TLargeintField, nil, nil, nil, nil, TBlobField, TMemoField,
    TVariantField, nil, nil, TGuidField, nil, TFMTBCDField, TWideStringField, TWideMemoField);

  dsEditModes = [dsEdit, dsInsert, dsSetKey];
  dsWriteModes = [dsEdit, dsInsert, dsSetKey, dsCalcFields, dsFilter, dsNewValue, dsInternalCalc,
    dsRefreshFields];
  ftBlobTypes = [ftBlob, ftMemo, ftGraphic, ftFmtMemo, ftParadoxOle, ftDBaseOle, ftTypedBinary, ftOraBlob,
    ftOraClob, ftWideMemo];

var
  { asks for the name and the password when a connection's LoginPrompt is set }
  LoginDialogExProc: function(const ADatabaseName: string; var AUserName, APassword: string;
    UserNameReadOnly: Boolean): Boolean = nil;

procedure DatabaseError(const Msg: string); overload;
procedure DatabaseError(const Msg: string; Comp: TComponent); overload;
procedure DatabaseErrorFmt(const Fmt: string; const Args: array of const); overload;
procedure DatabaseErrorFmt(const Fmt: string; const Args: array of const; Comp: TComponent); overload;
{ The name at Pos in 'a;b;c', Pos then after its ; }
function ExtractFieldName(const Fields: string; var Pos: Integer): string;
function DateTimeRecToDateTime(DT: TFieldType; Data: TDateTimeRec): TDateTime;
function DateTimeToDateTimeRec(DT: TFieldType; Data: TDateTime): TDateTimeRec;
procedure DisposeMem(var Buffer; Size: Integer);
function BuffersEqual(Buf1, Buf2: Pointer; Size: Integer): Boolean;
function SkipComments(var P: PChar; EscapeSlash, EscapeRepeat: Boolean): Boolean;

operator Enumerator(ADataSet: TDataSet): TDataSetEnumerator;

implementation

uses
  DBConst, TypInfo;

{ --- small things --- }

procedure DatabaseError(const Msg: string);
begin
  raise EDatabaseError.Create(Msg);
end;

procedure DatabaseError(const Msg: string; Comp: TComponent);
begin
  if (Comp <> nil) and (Comp.Name <> '') then
    raise EDatabaseError.Create(Comp.Name + ' : ' + Msg);
  raise EDatabaseError.Create(Msg);
end;

procedure DatabaseErrorFmt(const Fmt: string; const Args: array of const);
begin
  raise EDatabaseError.Create(Format(Fmt, Args));
end;

procedure DatabaseErrorFmt(const Fmt: string; const Args: array of const; Comp: TComponent);
begin
  if (Comp <> nil) and (Comp.Name <> '') then
    raise EDatabaseError.Create(Comp.Name + ' : ' + Format(Fmt, Args));
  raise EDatabaseError.Create(Format(Fmt, Args));
end;

constructor EUpdateError.Create(NativeError, Context: string; ErrCode, PrevError: Integer; E: Exception);
begin
  inherited CreateFmt(NativeError, [Context]);
  FContext := Context;
  FErrorCode := ErrCode;
  FPreviousError := PrevError;
  FOriginalException := E;
end;

destructor EUpdateError.Destroy;
begin
  FOriginalException.Free;
  inherited Destroy;
end;

function ExtractFieldName(const Fields: string; var Pos: Integer): string;
var
  I: Integer;
begin
  I := Pos;
  while (I <= Length(Fields)) and (Fields[I] <> ';') do
    Inc(I);
  Result := Trim(Copy(Fields, Pos, I - Pos));
  Pos := I;
  if I <= Length(Fields) then
    Inc(Pos);
end;

function DateTimeRecToDateTime(DT: TFieldType; Data: TDateTimeRec): TDateTime;
var
  Stamp: TTimeStamp;
begin
  Stamp.Time := 0;
  Stamp.Date := DateDelta;
  case DT of
    ftDate: Stamp.Date := Data.Date;
    ftTime: Stamp.Time := Data.Time;
  else
    Stamp := MSecsToTimeStamp(Trunc(Data.DateTime));
  end;
  Result := TimeStampToDateTime(Stamp);
end;

function DateTimeToDateTimeRec(DT: TFieldType; Data: TDateTime): TDateTimeRec;
var
  Stamp: TTimeStamp;
begin
  Stamp := DateTimeToTimeStamp(Data);
  case DT of
    ftDate: Result.Date := Stamp.Date;
    ftTime: Result.Time := Stamp.Time;
  else
    Result.DateTime := TimeStampToMSecs(Stamp);
  end;
end;

procedure DisposeMem(var Buffer; Size: Integer);
begin
  if Pointer(Buffer) <> nil then
  begin
    FreeMem(Pointer(Buffer));
    Pointer(Buffer) := nil;
  end;
end;

function BuffersEqual(Buf1, Buf2: Pointer; Size: Integer): Boolean;
begin
  Result := CompareMem(Buf1, Buf2, Size);
end;

{$I dbfields.inc}
{$I dbdataset.inc}
{$I dbparams.inc}
{$I dblinks.inc}

operator Enumerator(ADataSet: TDataSet): TDataSetEnumerator;
begin
  Result := TDataSetEnumerator.Create(ADataSet);
end;

end.
