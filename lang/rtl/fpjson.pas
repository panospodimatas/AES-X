unit fpjson;

{ gxPascal's RTL: Free Pascal's fpjson unit -- JSON data as objects. TJSONData and its kinds (TJSONIntegerNumber,
  TJSONInt64Number, TJSONQWordNumber, TJSONFloatNumber, TJSONString, TJSONBoolean, TJSONNull, TJSONArray,
  TJSONObject), their conversions, AsJSON and FormatJSON, FindPath, for-in, CreateJSON..., and GetJSON (which
  needs the jsonparser unit in the program: its initialization installs the parser). Text is UTF-8.
  Written from Free Pascal's documentation and the behaviour of its fcl-json. }

{$MODE OBJFPC}{$H+}

interface

uses
  Variants, SysUtils, Classes;

type
  TJSONtype = (jtUnknown, jtNumber, jtString, jtBoolean, jtNull, jtArray, jtObject);
  TJSONInstanceType = (jitUnknown, jitNumberInteger, jitNumberInt64, jitNumberQWord, jitNumberFloat, jitString,
    jitBoolean, jitNull, jitArray, jitObject);
  TJSONFloat = Double;
  TJSONStringType = UTF8String;
  TJSONUnicodeStringType = UnicodeString;
  TJSONCharType = AnsiChar;
  PJSONCharType = ^TJSONCharType;
  TJSONVariant = Variant;
  TFPJSStream = TMemoryStream;
  TJSONLargeInt = Int64;

  TFormatOption = (foSingleLineArray, foSingleLineObject, foDoNotQuoteMembers, foUseTabchar, foSkipWhiteSpace,
    foSkipWhiteSpaceOnlyLeading);
  TFormatOptions = set of TFormatOption;

const
  DefaultIndentSize = 2;
  DefaultFormat = [];
  AsJSONFormat = [foSingleLineArray, foSingleLineObject];
  AsCompressedJSON = [foSingleLineArray, foSingleLineObject, foSkipWhiteSpace];
  AsCompactJSON = [foSingleLineArray, foSingleLineObject, foSkipWhiteSpace, foDoNotQuoteMembers];
  ValueJSONTypes = [jtNumber, jtString, jtBoolean, jtNull];
  ActualValueJSONTypes = [jtNumber, jtString, jtBoolean];
  StructuredJSONTypes = [jtArray, jtObject];
  jitNumberLargeInt = jitNumberInt64;

type
  TJSONData = class;

  TJSONEnum = record
    Key: TJSONStringType;
    KeyNum: Integer;
    Value: TJSONData;
  end;

  TBaseJSONEnumerator = class
  public
    function GetCurrent: TJSONEnum; virtual; abstract;
    function MoveNext: Boolean; virtual; abstract;
    property Current: TJSONEnum read GetCurrent;
  end;

  TJSONData = class(TObject)
  private
    class var FCompressedJSON: Boolean;
    class function GetCompressedJSON: Boolean; static;
    class procedure SetCompressedJSON(AValue: Boolean); static;
  protected
    class procedure DoError(const Msg: string); overload;
    class procedure DoError(const Fmt: string; const Args: array of const); overload;
    function DoFindPath(const APath: TJSONStringType; out NotFound: TJSONStringType): TJSONData; virtual;
    function GetAsBoolean: Boolean; virtual; abstract;
    function GetAsFloat: TJSONFloat; virtual; abstract;
    function GetAsInteger: Integer; virtual; abstract;
    function GetIsNull: Boolean; virtual;
    function GetAsInt64: Int64; virtual; abstract;
    function GetAsQWord: QWord; virtual; abstract;
    function GetAsUnicodeString: TJSONUnicodeStringType; virtual;
    procedure SetAsInt64(const AValue: Int64); virtual; abstract;
    procedure SetAsQword(const AValue: QWord); virtual; abstract;
    procedure SetAsUnicodeString(const AValue: TJSONUnicodeStringType); virtual;
    procedure SetAsBoolean(const AValue: Boolean); virtual; abstract;
    procedure SetAsFloat(const AValue: TJSONFloat); virtual; abstract;
    procedure SetAsInteger(const AValue: Integer); virtual; abstract;
    function GetAsJSON: TJSONStringType; virtual; abstract;
    function GetAsString: TJSONStringType; virtual; abstract;
    procedure SetAsString(const AValue: TJSONStringType); virtual; abstract;
    function GetValue: TJSONVariant; virtual; abstract;
    procedure SetValue(const AValue: TJSONVariant); virtual; abstract;
    function GetItem(Index: Integer): TJSONData; virtual;
    procedure SetItem(Index: Integer; const AValue: TJSONData); virtual;
    function DoFormatJSON(Options: TFormatOptions; CurrentIndent, Indent: Integer): TJSONStringType; virtual;
    function GetCount: Integer; virtual;
  public
    class function JSONType: TJSONType; virtual;
    class property CompressedJSON: Boolean read GetCompressedJSON write SetCompressedJSON;
  public
    constructor Create; virtual;
    procedure Clear; virtual; abstract;
    procedure DumpJSON(S: TFPJSStream);
    function GetEnumerator: TBaseJSONEnumerator; virtual;
    function FindPath(const APath: TJSONStringType): TJSONData;
    function GetPath(const APath: TJSONStringType): TJSONData;
    function Clone: TJSONData; virtual; abstract;
    function FormatJSON(Options: TFormatOptions = DefaultFormat; Indentsize: Integer = DefaultIndentSize): TJSONStringType;
    property Count: Integer read GetCount;
    property Items[Index: Integer]: TJSONData read GetItem write SetItem;
    property Value: TJSONVariant read GetValue write SetValue;
    property AsString: TJSONStringType read GetAsString write SetAsString;
    property AsUnicodeString: TJSONUnicodeStringType read GetAsUnicodeString write SetAsUnicodeString;
    property AsInt64: Int64 read GetAsInt64 write SetAsInt64;
    property AsQWord: QWord read GetAsQWord write SetAsQword;
    property AsLargeInt: TJSONLargeInt read GetAsInt64 write SetAsInt64;
    property AsFloat: TJSONFloat read GetAsFloat write SetAsFloat;
    property AsInteger: Integer read GetAsInteger write SetAsInteger;
    property AsBoolean: Boolean read GetAsBoolean write SetAsBoolean;
    property IsNull: Boolean read GetIsNull;
    property AsJSON: TJSONStringType read GetAsJSON;
  end;

  TJSONDataClass = class of TJSONData;
  TJSONNumberType = (ntFloat, ntInteger, ntInt64, ntQWord);

  TJSONNumber = class(TJSONData)
  public
    class function JSONType: TJSONType; override;
    class function NumberType: TJSONNumberType; virtual; abstract;
  end;

  TJSONFloatNumber = class(TJSONNumber)
  private
    FValue: TJSONFloat;
  protected
    function GetAsBoolean: Boolean; override;
    function GetAsFloat: TJSONFloat; override;
    function GetAsInteger: Integer; override;
    function GetAsJSON: TJSONStringType; override;
    function GetAsString: TJSONStringType; override;
    function GetValue: TJSONVariant; override;
    function GetAsInt64: Int64; override;
    function GetAsQWord: QWord; override;
    procedure SetAsInt64(const AValue: Int64); override;
    procedure SetAsQword(const AValue: QWord); override;
    procedure SetAsBoolean(const AValue: Boolean); override;
    procedure SetAsFloat(const AValue: TJSONFloat); override;
    procedure SetAsInteger(const AValue: Integer); override;
    procedure SetAsString(const AValue: TJSONStringType); override;
    procedure SetValue(const AValue: TJSONVariant); override;
  public
    constructor Create(AValue: TJSONFloat); reintroduce;
    class function NumberType: TJSONNumberType; override;
    procedure Clear; override;
    function Clone: TJSONData; override;
  end;
  TJSONFloatNumberClass = class of TJSONFloatNumber;

  TJSONIntegerNumber = class(TJSONNumber)
  private
    FValue: Integer;
  protected
    function GetAsBoolean: Boolean; override;
    function GetAsFloat: TJSONFloat; override;
    function GetAsInteger: Integer; override;
    function GetAsInt64: Int64; override;
    function GetAsQWord: QWord; override;
    procedure SetAsInt64(const AValue: Int64); override;
    procedure SetAsQword(const AValue: QWord); override;
    procedure SetAsBoolean(const AValue: Boolean); override;
    procedure SetAsFloat(const AValue: TJSONFloat); override;
    procedure SetAsInteger(const AValue: Integer); override;
    function GetAsJSON: TJSONStringType; override;
    function GetAsString: TJSONStringType; override;
    procedure SetAsString(const AValue: TJSONStringType); override;
    function GetValue: TJSONVariant; override;
    procedure SetValue(const AValue: TJSONVariant); override;
  public
    constructor Create(AValue: Integer); reintroduce;
    class function NumberType: TJSONNumberType; override;
    procedure Clear; override;
    function Clone: TJSONData; override;
  end;
  TJSONIntegerNumberClass = class of TJSONIntegerNumber;

  TJSONInt64Number = class(TJSONNumber)
  private
    FValue: Int64;
  protected
    function GetAsBoolean: Boolean; override;
    function GetAsFloat: TJSONFloat; override;
    function GetAsInteger: Integer; override;
    function GetAsInt64: Int64; override;
    function GetAsQWord: QWord; override;
    procedure SetAsBoolean(const AValue: Boolean); override;
    procedure SetAsFloat(const AValue: TJSONFloat); override;
    procedure SetAsInteger(const AValue: Integer); override;
    procedure SetAsInt64(const AValue: Int64); override;
    procedure SetAsQword(const AValue: QWord); override;
    function GetAsJSON: TJSONStringType; override;
    function GetAsString: TJSONStringType; override;
    procedure SetAsString(const AValue: TJSONStringType); override;
    function GetValue: TJSONVariant; override;
    procedure SetValue(const AValue: TJSONVariant); override;
  public
    constructor Create(AValue: Int64); reintroduce;
    class function NumberType: TJSONNumberType; override;
    procedure Clear; override;
    function Clone: TJSONData; override;
  end;
  TJSONInt64NumberClass = class of TJSONInt64Number;
  TJSONLargeIntNumber = TJSONInt64Number;
  TJSONLargeIntNumberClass = TJSONInt64NumberClass;

  TJSONQWordNumber = class(TJSONNumber)
  private
    FValue: QWord;
  protected
    function GetAsBoolean: Boolean; override;
    function GetAsFloat: TJSONFloat; override;
    function GetAsInteger: Integer; override;
    function GetAsInt64: Int64; override;
    function GetAsQWord: QWord; override;
    procedure SetAsBoolean(const AValue: Boolean); override;
    procedure SetAsFloat(const AValue: TJSONFloat); override;
    procedure SetAsInteger(const AValue: Integer); override;
    procedure SetAsInt64(const AValue: Int64); override;
    procedure SetAsQword(const AValue: QWord); override;
    function GetAsJSON: TJSONStringType; override;
    function GetAsString: TJSONStringType; override;
    procedure SetAsString(const AValue: TJSONStringType); override;
    function GetValue: TJSONVariant; override;
    procedure SetValue(const AValue: TJSONVariant); override;
  public
    constructor Create(AValue: QWord); reintroduce;
    class function NumberType: TJSONNumberType; override;
    procedure Clear; override;
    function Clone: TJSONData; override;
  end;
  TJSONQWordNumberClass = class of TJSONQWordNumber;

  TJSONString = class(TJSONData)
  private
    FValue: TJSONStringType;
  protected
    function GetValue: TJSONVariant; override;
    procedure SetValue(const AValue: TJSONVariant); override;
    function GetAsBoolean: Boolean; override;
    function GetAsFloat: TJSONFloat; override;
    function GetAsInteger: Integer; override;
    function GetAsInt64: Int64; override;
    function GetAsQWord: QWord; override;
    procedure SetAsInt64(const AValue: Int64); override;
    procedure SetAsQword(const AValue: QWord); override;
    procedure SetAsBoolean(const AValue: Boolean); override;
    procedure SetAsFloat(const AValue: TJSONFloat); override;
    procedure SetAsInteger(const AValue: Integer); override;
    function GetAsJSON: TJSONStringType; override;
    function GetAsString: TJSONStringType; override;
    procedure SetAsString(const AValue: TJSONStringType); override;
  public
    class var StrictEscaping: Boolean;
  public
    constructor Create(const AValue: TJSONStringType); reintroduce;
    class function JSONType: TJSONType; override;
    procedure Clear; override;
    function Clone: TJSONData; override;
  end;
  TJSONStringClass = class of TJSONString;

  TJSONBoolean = class(TJSONData)
  private
    FValue: Boolean;
  protected
    function GetValue: TJSONVariant; override;
    procedure SetValue(const AValue: TJSONVariant); override;
    function GetAsBoolean: Boolean; override;
    function GetAsFloat: TJSONFloat; override;
    function GetAsInteger: Integer; override;
    function GetAsInt64: Int64; override;
    function GetAsQWord: QWord; override;
    procedure SetAsInt64(const AValue: Int64); override;
    procedure SetAsQword(const AValue: QWord); override;
    procedure SetAsBoolean(const AValue: Boolean); override;
    procedure SetAsFloat(const AValue: TJSONFloat); override;
    procedure SetAsInteger(const AValue: Integer); override;
    function GetAsJSON: TJSONStringType; override;
    function GetAsString: TJSONStringType; override;
    procedure SetAsString(const AValue: TJSONStringType); override;
  public
    constructor Create(AValue: Boolean); reintroduce;
    class function JSONType: TJSONType; override;
    procedure Clear; override;
    function Clone: TJSONData; override;
  end;
  TJSONBooleanClass = class of TJSONBoolean;

  TJSONNull = class(TJSONData)
  protected
    procedure Converterror(From: Boolean);
    function GetAsBoolean: Boolean; override;
    function GetAsFloat: TJSONFloat; override;
    function GetAsInteger: Integer; override;
    function GetIsNull: Boolean; override;
    function GetAsJSON: TJSONStringType; override;
    function GetAsString: TJSONStringType; override;
    function GetValue: TJSONVariant; override;
    function GetAsInt64: Int64; override;
    function GetAsQWord: QWord; override;
    procedure SetAsInt64(const AValue: Int64); override;
    procedure SetAsQword(const AValue: QWord); override;
    procedure SetAsBoolean(const AValue: Boolean); override;
    procedure SetAsFloat(const AValue: TJSONFloat); override;
    procedure SetAsInteger(const AValue: Integer); override;
    procedure SetAsString(const AValue: TJSONStringType); override;
    procedure SetValue(const AValue: TJSONVariant); override;
  public
    class function JSONType: TJSONType; override;
    procedure Clear; override;
    function Clone: TJSONData; override;
  end;
  TJSONNullClass = class of TJSONNull;

  TJSONArrayIterator = procedure(Item: TJSONData; Data: TObject; var Continue: Boolean) of object;

  TJSONObject = class;

  TJSONArray = class(TJSONData)
  private
    FList: array of TJSONData;
    FListCount: Integer;
    procedure ListCheck(Index: Integer);
    procedure ListInsert(Index: Integer; Item: TJSONData);
    procedure ListRemoveAt(Index: Integer);
    function GetArrays(Index: Integer): TJSONArray;
    function GetBooleans(Index: Integer): Boolean;
    function GetFloats(Index: Integer): TJSONFloat;
    function GetIntegers(Index: Integer): Integer;
    function GetNulls(Index: Integer): Boolean;
    function GetObjects(Index: Integer): TJSONObject;
    function GetStrings(Index: Integer): TJSONStringType;
    function GetTypes(Index: Integer): TJSONType;
    function GetInt64s(Index: Integer): Int64;
    function GetQWords(Index: Integer): QWord;
    function GetUnicodeStrings(Index: Integer): TJSONUnicodeStringType;
    procedure SetInt64s(Index: Integer; const AValue: Int64);
    procedure SetQWords(Index: Integer; AValue: QWord);
    procedure SetUnicodeStrings(Index: Integer; const AValue: TJSONUnicodeStringType);
    procedure SetArrays(Index: Integer; const AValue: TJSONArray);
    procedure SetBooleans(Index: Integer; const AValue: Boolean);
    procedure SetFloats(Index: Integer; const AValue: TJSONFloat);
    procedure SetIntegers(Index: Integer; const AValue: Integer);
    procedure SetObjects(Index: Integer; const AValue: TJSONObject);
    procedure SetStrings(Index: Integer; const AValue: TJSONStringType);
  protected
    function DoFindPath(const APath: TJSONStringType; out NotFound: TJSONStringType): TJSONData; override;
    procedure Converterror(From: Boolean);
    function GetAsBoolean: Boolean; override;
    function GetAsFloat: TJSONFloat; override;
    function GetAsInteger: Integer; override;
    function GetAsInt64: Int64; override;
    function GetAsQWord: QWord; override;
    procedure SetAsInt64(const AValue: Int64); override;
    procedure SetAsQword(const AValue: QWord); override;
    procedure SetAsBoolean(const AValue: Boolean); override;
    procedure SetAsFloat(const AValue: TJSONFloat); override;
    procedure SetAsInteger(const AValue: Integer); override;
    function GetAsJSON: TJSONStringType; override;
    function GetAsString: TJSONStringType; override;
    procedure SetAsString(const AValue: TJSONStringType); override;
    function GetValue: TJSONVariant; override;
    procedure SetValue(const AValue: TJSONVariant); override;
    function GetCount: Integer; override;
    function GetItem(Index: Integer): TJSONData; override;
    procedure SetItem(Index: Integer; const AValue: TJSONData); override;
    function DoFormatJSON(Options: TFormatOptions; CurrentIndent, Indent: Integer): TJSONStringType; override;
  public
    constructor Create; overload; reintroduce;
    constructor Create(const Elements: array of const); overload;
    destructor Destroy; override;
    class function JSONType: TJSONType; override;
    function Clone: TJSONData; override;
    procedure Iterate(Iterator: TJSONArrayIterator; Data: TObject);
    function IndexOf(obj: TJSONData): Integer;
    function GetEnumerator: TBaseJSONEnumerator; override;
    procedure Clear; override;
    function Add(Item: TJSONData): Integer; overload;
    function Add(I: Integer): Integer; overload;
    function Add(I: Int64): Int64; overload;
    function Add(I: QWord): QWord; overload;
    function Add(const S: string): Integer; overload;
    function Add: Integer; overload;
    function Add(F: TJSONFloat): Integer; overload;
    function Add(B: Boolean): Integer; overload;
    function Add(AnArray: TJSONArray): Integer; overload;
    function Add(AnObject: TJSONObject): Integer; overload;
    procedure Delete(Index: Integer);
    procedure Exchange(Index1, Index2: Integer);
    function Extract(Item: TJSONData): TJSONData; overload;
    function Extract(Index: Integer): TJSONData; overload;
    procedure Insert(Index: Integer); overload;
    procedure Insert(Index: Integer; Item: TJSONData); overload;
    procedure Insert(Index: Integer; I: Integer); overload;
    procedure Insert(Index: Integer; I: Int64); overload;
    procedure Insert(Index: Integer; I: QWord); overload;
    procedure Insert(Index: Integer; const S: string); overload;
    procedure Insert(Index: Integer; F: TJSONFloat); overload;
    procedure Insert(Index: Integer; B: Boolean); overload;
    procedure Insert(Index: Integer; AnArray: TJSONArray); overload;
    procedure Insert(Index: Integer; AnObject: TJSONObject); overload;
    procedure Move(CurIndex, NewIndex: Integer);
    procedure Remove(Item: TJSONData);
    procedure Sort(Compare: TListSortCompare);
    property Items[Index: Integer]: TJSONData read GetItem write SetItem; default;
    property Types[Index: Integer]: TJSONType read GetTypes;
    property Nulls[Index: Integer]: Boolean read GetNulls;
    property Integers[Index: Integer]: Integer read GetIntegers write SetIntegers;
    property Int64s[Index: Integer]: Int64 read GetInt64s write SetInt64s;
    property LargeInts[Index: Integer]: TJSONLargeInt read GetInt64s write SetInt64s;
    property QWords[Index: Integer]: QWord read GetQWords write SetQWords;
    property UnicodeStrings[Index: Integer]: TJSONUnicodeStringType read GetUnicodeStrings write SetUnicodeStrings;
    property Strings[Index: Integer]: TJSONStringType read GetStrings write SetStrings;
    property Floats[Index: Integer]: TJSONFloat read GetFloats write SetFloats;
    property Booleans[Index: Integer]: Boolean read GetBooleans write SetBooleans;
    property Arrays[Index: Integer]: TJSONArray read GetArrays write SetArrays;
    property Objects[Index: Integer]: TJSONObject read GetObjects write SetObjects;
  end;
  TJSONArrayClass = class of TJSONArray;

  TJSONObjectIterator = procedure(const AName: TJSONStringType; Item: TJSONData; Data: TObject;
    var Continue: Boolean) of object;

  TJSONObject = class(TJSONData)
  private
    class var FUnquotedMemberNames: Boolean;
  private
    { the members in order, and a hash of their names (Buckets: first index + 1 per slot; Chain: the next) }
    FNames: array of TJSONStringType;
    FValues: array of TJSONData;
    FMemberCount: Integer;
    FBuckets: array of Integer;
    FChain: array of Integer;
    procedure MemberCheck(Index: Integer);
    procedure Rehash;
    function HashIndexOf(const AName: TJSONStringType): Integer;
    function MemberAdd(const AName: TJSONStringType; AValue: TJSONData): Integer;
    procedure MemberRemoveAt(Index: Integer);
    function DoAdd(const AName: TJSONStringType; AValue: TJSONData; FreeOnError: Boolean = True): Integer;
    function GetArrays(const AName: string): TJSONArray;
    function GetBooleans(const AName: string): Boolean;
    function GetElements(const AName: string): TJSONData;
    function GetFloats(const AName: string): TJSONFloat;
    function GetIntegers(const AName: string): Integer;
    function GetIsNull(const AName: string): Boolean; reintroduce;
    function GetNameOf(Index: Integer): TJSONStringType;
    function GetObjects(const AName: string): TJSONObject;
    function GetStrings(const AName: string): TJSONStringType;
    function GetTypes(const AName: string): TJSONType;
    procedure SetArrays(const AName: string; const AValue: TJSONArray);
    procedure SetBooleans(const AName: string; const AValue: Boolean);
    procedure SetElements(const AName: string; const AValue: TJSONData);
    procedure SetFloats(const AName: string; const AValue: TJSONFloat);
    procedure SetIntegers(const AName: string; const AValue: Integer);
    function GetInt64s(const AName: string): Int64;
    function GetUnicodeStrings(const AName: string): TJSONUnicodeStringType;
    function GetQWords(AName: string): QWord;
    procedure SetInt64s(const AName: string; const AValue: Int64);
    procedure SetQWords(AName: string; AValue: QWord);
    procedure SetUnicodeStrings(const AName: string; const AValue: TJSONUnicodeStringType);
    procedure SetIsNull(const AName: string; const AValue: Boolean);
    procedure SetObjects(const AName: string; const AValue: TJSONObject);
    procedure SetStrings(const AName: string; const AValue: TJSONStringType);
    class function GetUnquotedMemberNames: Boolean; static;
    class procedure SetUnquotedMemberNames(AValue: Boolean); static;
  protected
    function DoFindPath(const APath: TJSONStringType; out NotFound: TJSONStringType): TJSONData; override;
    procedure Converterror(From: Boolean);
    function GetAsBoolean: Boolean; override;
    function GetAsFloat: TJSONFloat; override;
    function GetAsInteger: Integer; override;
    function GetAsInt64: Int64; override;
    function GetAsQWord: QWord; override;
    procedure SetAsInt64(const AValue: Int64); override;
    procedure SetAsQword(const AValue: QWord); override;
    procedure SetAsBoolean(const AValue: Boolean); override;
    procedure SetAsFloat(const AValue: TJSONFloat); override;
    procedure SetAsInteger(const AValue: Integer); override;
    function GetAsJSON: TJSONStringType; override;
    function GetAsString: TJSONStringType; override;
    procedure SetAsString(const AValue: TJSONStringType); override;
    function GetValue: TJSONVariant; override;
    procedure SetValue(const AValue: TJSONVariant); override;
    function GetCount: Integer; override;
    function GetItem(Index: Integer): TJSONData; override;
    procedure SetItem(Index: Integer; const AValue: TJSONData); override;
    function DoFormatJSON(Options: TFormatOptions; CurrentIndent, Indent: Integer): TJSONStringType; override;
  public
    constructor Create; overload; reintroduce;
    constructor Create(const Elements: array of const); overload;
    destructor Destroy; override;
    class function JSONType: TJSONType; override;
    class property UnquotedMemberNames: Boolean read GetUnquotedMemberNames write SetUnquotedMemberNames;
    function Clone: TJSONData; override;
    function GetEnumerator: TBaseJSONEnumerator; override;
    procedure Iterate(Iterator: TJSONObjectIterator; Data: TObject);
    function IndexOf(Item: TJSONData): Integer;
    function IndexOfName(const AName: TJSONStringType; CaseInsensitive: Boolean = False): Integer;
    function Find(const AName: string): TJSONData; overload;
    function Find(const AName: string; AType: TJSONType): TJSONData; overload;
    function Find(const key: TJSONStringType; out AValue: TJSONData): Boolean; overload;
    function Find(const key: TJSONStringType; out AValue: TJSONObject): Boolean; overload;
    function Find(const key: TJSONStringType; out AValue: TJSONArray): Boolean; overload;
    function Find(const key: TJSONStringType; out AValue: TJSONString): Boolean; overload;
    function Find(const key: TJSONStringType; out AValue: TJSONBoolean): Boolean; overload;
    function Find(const key: TJSONStringType; out AValue: TJSONNumber): Boolean; overload;
    function Get(const AName: string): TJSONVariant; overload;
    function Get(const AName: string; ADefault: TJSONFloat): TJSONFloat; overload;
    function Get(const AName: string; ADefault: Integer): Integer; overload;
    function Get(const AName: string; ADefault: Int64): Int64; overload;
    function Get(const AName: string; ADefault: QWord): QWord; overload;
    function Get(const AName: string; ADefault: Boolean): Boolean; overload;
    function Get(const AName: string; ADefault: TJSONStringType): TJSONStringType; overload;
    function Get(const AName: string; ADefault: TJSONArray): TJSONArray; overload;
    function Get(const AName: string; ADefault: TJSONObject): TJSONObject; overload;
    procedure Clear; override;
    function Add(const AName: TJSONStringType; AValue: TJSONData): Integer; overload;
    function Add(const AName: TJSONStringType; AValue: Boolean): Integer; overload;
    function Add(const AName: TJSONStringType; AValue: TJSONFloat): Integer; overload;
    function Add(const AName, AValue: TJSONStringType): Integer; overload;
    function Add(const AName: TJSONStringType; AValue: Int64): Integer; overload;
    function Add(const AName: TJSONStringType; AValue: QWord): Integer; overload;
    function Add(const AName: TJSONStringType; AValue: Integer): Integer; overload;
    function Add(const AName: TJSONStringType): Integer; overload;
    function Add(const AName: TJSONStringType; AValue: TJSONArray): Integer; overload;
    procedure Delete(Index: Integer); overload;
    procedure Delete(const AName: string); overload;
    procedure Remove(Item: TJSONData);
    function Extract(Index: Integer): TJSONData; overload;
    function Extract(const AName: string): TJSONData; overload;
    property Names[Index: Integer]: TJSONStringType read GetNameOf;
    property Elements[AName: string]: TJSONData read GetElements write SetElements; default;
    property Types[AName: string]: TJSONType read GetTypes;
    property Nulls[AName: string]: Boolean read GetIsNull write SetIsNull;
    property Floats[AName: string]: TJSONFloat read GetFloats write SetFloats;
    property Integers[AName: string]: Integer read GetIntegers write SetIntegers;
    property Int64s[AName: string]: Int64 read GetInt64s write SetInt64s;
    property QWords[AName: string]: QWord read GetQWords write SetQWords;
    property LargeInts[AName: string]: TJSONLargeInt read GetInt64s write SetInt64s;
    property UnicodeStrings[AName: string]: TJSONUnicodeStringType read GetUnicodeStrings write SetUnicodeStrings;
    property Strings[AName: string]: TJSONStringType read GetStrings write SetStrings;
    property Booleans[AName: string]: Boolean read GetBooleans write SetBooleans;
    property Arrays[AName: string]: TJSONArray read GetArrays write SetArrays;
    property Objects[AName: string]: TJSONObject read GetObjects write SetObjects;
  end;
  TJSONObjectClass = class of TJSONObject;

  EJSON = class(Exception);

  TJSONParserHandler = procedure(AStream: TStream; const AUseUTF8: Boolean; out Data: TJSONData);
  TJSONStringParserHandler = procedure(const aJSON: TJSONStringType; const AUseUTF8: Boolean; out Data: TJSONData);

function SetJSONInstanceType(AType: TJSONInstanceType; AClass: TJSONDataClass): TJSONDataClass;
function GetJSONInstanceType(AType: TJSONInstanceType): TJSONDataClass;

function StringToJSONString(const S: TJSONStringType; Strict: Boolean = False): TJSONStringType;
function JSONStringToString(const S: TJSONStringType): TJSONStringType;
function JSONTypeName(JSONType: TJSONType): string;

{ these make the instance class SetJSONInstanceType chose }
function CreateJSON: TJSONNull; overload;
function CreateJSON(Data: Boolean): TJSONBoolean; overload;
function CreateJSON(Data: Integer): TJSONIntegerNumber; overload;
function CreateJSON(Data: Int64): TJSONInt64Number; overload;
function CreateJSON(Data: QWord): TJSONQWordNumber; overload;
function CreateJSON(Data: TJSONFloat): TJSONFloatNumber; overload;
function CreateJSON(const Data: TJSONStringType): TJSONString; overload;
function CreateJSONArray(const Data: array of const): TJSONArray;
function CreateJSONObject(const Data: array of const): TJSONObject;

{ these need a parser handler: the jsonparser unit installs one }
function GetJSON(const JSON: TJSONStringType; const UseUTF8: Boolean = True): TJSONData; overload;
function GetJSON(const JSON: TStream; const UseUTF8: Boolean = True): TJSONData; overload;
function SetJSONParserHandler(AHandler: TJSONParserHandler): TJSONParserHandler;
function SetJSONStringParserHandler(AHandler: TJSONStringParserHandler): TJSONStringParserHandler;
function GetJSONParserHandler: TJSONParserHandler;
function GetJSONStringParserHandler: TJSONStringParserHandler;

implementation

resourcestring
  SErrCannotConvertFromNull = 'Cannot convert data from Null value';
  SErrCannotConvertToNull = 'Cannot convert data to Null value';
  SErrCannotConvertFromArray = 'Cannot convert data from array value';
  SErrCannotConvertToArray = 'Cannot convert data to array value';
  SErrCannotConvertFromObject = 'Cannot convert data from object value';
  SErrCannotConvertToObject = 'Cannot convert data to object value';
  SErrInvalidFloat = 'Invalid float value : %s';
  SErrCannotSetNotIsNull = 'IsNull cannot be set to False';
  SErrCannotAddArrayTwice = 'Adding an array object to an array twice is not allowed';
  SErrCannotAddObjectTwice = 'Adding an object to an array twice is not allowed';
  SErrUnknownTypeInConstructor = 'Unknown type in JSON%s constructor: %d';
  SErrNotJSONData = 'Cannot add object of type %s to TJSON%s';
  SErrOddNumber = 'TJSONObject must be constructed with name,value pairs';
  SErrNameMustBeString = 'TJSONObject constructor element name at pos %d is not a string';
  SErrDuplicateValue = 'Duplicate object member: "%s"';
  SErrNonexistentElement = 'Unknown object member: "%s"';
  SErrPathElementNotFound = 'Path "%s" invalid: element "%s" not found.';
  SErrWrongInstanceClass = 'Cannot set instance class: %s does not descend from %s.';
  SErrPointerNotNil = 'Cannot add non-nil pointer to JSON%s';
  SErrNoParserHandler = 'No JSON parser handler installed. Recompile your project with the jsonparser unit included';
  SErrListIndex = 'List index (%d) out of bounds';
  SErrInvalidInteger = '"%s" is an invalid integer';
  SErrInvalidBoolean = '"%s" is not a valid boolean.';
  SErrInvalidTypeCast = 'Invalid type cast';

const
  JSONTypeNames: array[TJSONType] of string = ('jtUnknown', 'jtNumber', 'jtString', 'jtBoolean', 'jtNull',
    'jtArray', 'jtObject');
  HexDigits: string = '0123456789ABCDEF';

var
  InstanceTypes: array[TJSONInstanceType] of TJSONDataClass;
  ParserHandler: TJSONParserHandler;
  StringParserHandler: TJSONStringParserHandler;

{ the classes each instance type must descend from }
function BaseInstanceType(AType: TJSONInstanceType): TJSONDataClass;
begin
  case AType of
    jitNumberInteger: Result := TJSONIntegerNumber;
    jitNumberInt64: Result := TJSONInt64Number;
    jitNumberQWord: Result := TJSONQWordNumber;
    jitNumberFloat: Result := TJSONFloatNumber;
    jitString: Result := TJSONString;
    jitBoolean: Result := TJSONBoolean;
    jitNull: Result := TJSONNull;
    jitArray: Result := TJSONArray;
    jitObject: Result := TJSONObject;
  else
    Result := TJSONData;
  end;
end;

procedure ListIndexError(Index: Integer);
begin
  raise EListError.CreateFmt(SErrListIndex, [Index]);
end;

{ ---- numbers and text ---- }

{ A > B as unsigned numbers (spelt out: gxPascal compares and divides QWords as signed ones) }
function QWordAbove(A, B: QWord): Boolean;
begin
  Result := Int64(A xor QWord($8000000000000000)) > Int64(B xor QWord($8000000000000000));
end;

{ Free Pascal's Val for an unsigned 64-bit number: spaces before, '+', and $ x 0x % & bases }
function TextToQWord(const S: string; out Value: QWord): Boolean;
var
  I, L, Base, D, LastMax: Integer;
  Limit: QWord;
begin
  Result := False;
  Value := 0;
  L := Length(S);
  I := 1;
  while (I <= L) and ((S[I] = ' ') or (S[I] = #9)) do
    Inc(I);
  if (I <= L) and (S[I] = '-') then
    Exit;
  if (I <= L) and (S[I] = '+') then
    Inc(I);
  Base := 10;
  if I <= L then
    case S[I] of
      '$', 'x', 'X':
        begin
          Base := 16;
          Inc(I);
        end;
      '%':
        begin
          Base := 2;
          Inc(I);
        end;
      '&':
        begin
          Base := 8;
          Inc(I);
        end;
      '0':
        if (I < L) and ((S[I + 1] = 'x') or (S[I + 1] = 'X')) then
        begin
          Base := 16;
          Inc(I, 2);
        end;
    end;
  if I > L then
    Exit;
  { High(QWord) div Base, and the last digit allowed after it }
  case Base of
    2:
      begin
        Limit := 9223372036854775807;
        LastMax := 1;
      end;
    8:
      begin
        Limit := 2305843009213693951;
        LastMax := 7;
      end;
    16:
      begin
        Limit := 1152921504606846975;
        LastMax := 15;
      end;
  else
    Limit := 1844674407370955161;
    LastMax := 5;
  end;
  while I <= L do
  begin
    case S[I] of
      '0'..'9': D := Ord(S[I]) - Ord('0');
      'A'..'F': D := Ord(S[I]) - Ord('A') + 10;
      'a'..'f': D := Ord(S[I]) - Ord('a') + 10;
    else
      Exit;
    end;
    if D >= Base then
      Exit;
    if QWordAbove(Value, Limit) or ((Value = Limit) and (D > LastMax)) then
      Exit;
    Value := Value * QWord(Base) + QWord(D);
    Inc(I);
  end;
  Result := True;
end;

function TextToQWordOrError(const S: string): QWord;
begin
  if not TextToQWord(S, Result) then
    raise EConvertError.CreateFmt(SErrInvalidInteger, [S]);
end;

{ Free Pascal's Val for a signed number, to 64 bits (spaces before, a sign, $ x 0x % & bases; a decimal one
  in Int64's range, another in QWord's) }
function TextToInt64(const S: string; out Value: Int64): Boolean;
var
  I, L, Base, D: Integer;
  Neg: Boolean;
  Acc, Prev, MaxPrev, MaxNew: QWord;
begin
  Result := False;
  Value := 0;
  L := Length(S);
  I := 1;
  while (I <= L) and ((S[I] = ' ') or (S[I] = #9)) do
    Inc(I);
  Neg := False;
  if I <= L then
    case S[I] of
      '-':
        begin
          Neg := True;
          Inc(I);
        end;
      '+': Inc(I);
    end;
  Base := 10;
  if I <= L then
    case S[I] of
      '$', 'x', 'X':
        begin
          Base := 16;
          Inc(I);
        end;
      '%':
        begin
          Base := 2;
          Inc(I);
        end;
      '&':
        begin
          Base := 8;
          Inc(I);
        end;
      '0':
        if (I < L) and ((S[I + 1] = 'x') or (S[I + 1] = 'X')) then
        begin
          Base := 16;
          Inc(I, 2);
        end;
    end;
  if I > L then
    Exit;
  case Base of
    2: MaxPrev := 9223372036854775807;
    8: MaxPrev := 2305843009213693951;
    16: MaxPrev := 1152921504606846975;
  else
    MaxPrev := 1844674407370955161;
  end;
  if Base = 10 then
    MaxNew := QWord(High(Int64)) + QWord(Ord(Neg))
  else
    MaxNew := High(QWord);
  Acc := 0;
  while I <= L do
  begin
    case S[I] of
      '0'..'9': D := Ord(S[I]) - Ord('0');
      'A'..'F': D := Ord(S[I]) - Ord('A') + 10;
      'a'..'f': D := Ord(S[I]) - Ord('a') + 10;
    else
      D := 16;
    end;
    Prev := Acc;
    Acc := Acc * QWord(Base);
    if (D >= Base) or QWordAbove(Acc, MaxNew - QWord(D)) or QWordAbove(Prev, MaxPrev) then
      Exit;
    Acc := Acc + QWord(D);
    Inc(I);
  end;
  Value := Int64(Acc);
  if Neg then
    Value := -Value;
  Result := True;
end;

{ Free Pascal's StrToInt (the 64-bit number cut to 32 bits), StrToInt64, StrToIntDef and StrToBool }
function FPCStrToInt(const S: string): Integer;
var
  V: Int64;
begin
  if not TextToInt64(S, V) then
    raise EConvertError.CreateFmt(SErrInvalidInteger, [S]);
  Result := Integer(V);
end;

function FPCStrToInt64(const S: string): Int64;
begin
  if not TextToInt64(S, Result) then
    raise EConvertError.CreateFmt(SErrInvalidInteger, [S]);
end;

function FPCStrToIntDef(const S: string; Default: Integer): Integer;
var
  V: Int64;
begin
  if TextToInt64(S, V) then
    Result := Integer(V)
  else
    Result := Default;
end;

function FPCStrToBool(const S: string): Boolean;
var
  D: Double;
  Code: Integer;
  U: string;
begin
  U := UpperCase(S);
  Val(U, D, Code);
  if (Code = 0) or TryStrToFloat(S, D) then
    Result := D <> 0
  else if U = 'TRUE' then
    Result := True
  else if U = 'FALSE' then
    Result := False
  else
    raise EConvertError.CreateFmt(SErrInvalidBoolean, [S]);
end;

{ "as" with Free Pascal's message }
function CastTo(D: TJSONData; C: TClass): TJSONData;
begin
  if (D <> nil) and not D.InheritsFrom(C) then
    raise EInvalidCast.Create(SErrInvalidTypeCast);
  Result := D;
end;

{ Free Pascal's Str of a Double: ' d.ddddddddddddddddE+ddd', 17 significant digits of the exact value,
  ties to even; ' +Inf' ' -Inf' ' Nan' right-aligned in the same 24 places }
function FloatToJSONText(Value: Double): string;
const
  Pow5x13 = 1220703125;
  Billion = 1000000000;
var
  Bits, Mant, T, Carry: QWord;
  BExp, DExp, I, N, K, Last: Integer;
  Limbs: array of LongWord;
  Digits, Part: string;
  Neg, Up: Boolean;

  { Limbs (base 1e9, lowest first) times M }
  procedure Times(M: LongWord);
  var
    J: Integer;
  begin
    Carry := 0;
    for J := 0 to N - 1 do
    begin
      T := QWord(Limbs[J]) * QWord(M) + Carry;
      Limbs[J] := LongWord(T mod Billion);
      Carry := T div Billion;
    end;
    while Carry <> 0 do
    begin
      if N = Length(Limbs) then
        SetLength(Limbs, N * 2 + 4);
      Limbs[N] := LongWord(Carry mod Billion);
      Carry := Carry div Billion;
      Inc(N);
    end;
  end;

begin
  System.Move(Value, Bits, SizeOf(Bits));
  Neg := (Bits shr 63) <> 0;
  BExp := Integer((Bits shr 52) and $7FF);
  Mant := Bits and QWord($000FFFFFFFFFFFFF);
  if BExp = $7FF then
  begin
    if Mant <> 0 then
      Result := StringOfChar(' ', 21) + 'Nan'
    else if Neg then
      Result := StringOfChar(' ', 20) + '-Inf'
    else
      Result := StringOfChar(' ', 20) + '+Inf';
    Exit;
  end;
  if Neg then
    Result := '-'
  else
    Result := ' ';
  if (BExp = 0) and (Mant = 0) then
  begin
    Result := Result + '0.0000000000000000E+000';
    Exit;
  end;
  if BExp = 0 then
    BExp := -1074
  else
  begin
    Mant := Mant or (QWord(1) shl 52);
    BExp := BExp - 1075;
  end;
  { Value = Mant * 2^BExp: its digits are those of Mant * 2^BExp, or of Mant * 5^-BExp }
  SetLength(Limbs, 8);
  N := 0;
  while Mant <> 0 do
  begin
    Limbs[N] := LongWord(Mant mod Billion);
    Mant := Mant div Billion;
    Inc(N);
  end;
  if BExp >= 0 then
  begin
    I := BExp;
    while I >= 29 do
    begin
      Times(LongWord(1) shl 29);
      Dec(I, 29);
    end;
    if I > 0 then
      Times(LongWord(1) shl I);
  end
  else
  begin
    I := -BExp;
    while I >= 13 do
    begin
      Times(Pow5x13);
      Dec(I, 13);
    end;
    K := 1;
    while I > 0 do
    begin
      K := K * 5;
      Dec(I);
    end;
    if K > 1 then
      Times(LongWord(K));
  end;
  Digits := IntToStr(Integer(Limbs[N - 1]));
  for I := N - 2 downto 0 do
  begin
    Part := IntToStr(Integer(Limbs[I]));
    Digits := Digits + StringOfChar('0', 9 - Length(Part)) + Part;
  end;
  if BExp >= 0 then
    DExp := Length(Digits) - 1
  else
    DExp := Length(Digits) - 1 + BExp;
  if Length(Digits) > 17 then
  begin
    Up := False;
    if Digits[18] > '5' then
      Up := True
    else if Digits[18] = '5' then
    begin
      Up := Odd(Ord(Digits[17]));
      for I := 19 to Length(Digits) do
        if Digits[I] <> '0' then
        begin
          Up := True;
          Break;
        end;
    end;
    SetLength(Digits, 17);
    if Up then
    begin
      Last := 17;
      while (Last > 0) and (Digits[Last] = '9') do
      begin
        Digits[Last] := '0';
        Dec(Last);
      end;
      if Last = 0 then
      begin
        Digits := '1' + Copy(Digits, 1, 16);
        Inc(DExp);
      end
      else
        Digits[Last] := Chr(Ord(Digits[Last]) + 1);
    end;
  end
  else
    Digits := Digits + StringOfChar('0', 17 - Length(Digits));
  Result := Result + Digits[1] + '.' + Copy(Digits, 2, 16) + 'E';
  if DExp < 0 then
  begin
    Result := Result + '-';
    DExp := -DExp;
  end
  else
    Result := Result + '+';
  Part := IntToStr(DExp);
  Result := Result + StringOfChar('0', 3 - Length(Part)) + Part;
end;

{ UTF-16 units as UTF-8: a high and a low surrogate one character; a surrogate alone nothing }
function UTF16ToUTF8(const Units: array of Word): TJSONStringType;
var
  I: Integer;
  C: LongWord;
begin
  Result := '';
  I := 0;
  while I <= High(Units) do
  begin
    C := Units[I];
    if (C >= $D800) and (C <= $DBFF) and (I < High(Units)) and (Units[I + 1] >= $DC00) and
      (Units[I + 1] <= $DFFF) then
    begin
      C := $10000 + ((C - $D800) shl 10) + (LongWord(Units[I + 1]) - $DC00);
      Inc(I);
    end
    else if (C >= $D800) and (C <= $DFFF) then
    begin
      Inc(I);
      Continue;
    end;
    if C < $80 then
      Result := Result + Chr(C)
    else if C < $800 then
      Result := Result + Chr($C0 or (C shr 6)) + Chr($80 or (C and $3F))
    else if C < $10000 then
      Result := Result + Chr($E0 or (C shr 12)) + Chr($80 or ((C shr 6) and $3F)) + Chr($80 or (C and $3F))
    else
      Result := Result + Chr($F0 or (C shr 18)) + Chr($80 or ((C shr 12) and $3F)) +
        Chr($80 or ((C shr 6) and $3F)) + Chr($80 or (C and $3F));
    Inc(I);
  end;
end;

function StringToJSONString(const S: TJSONStringType; Strict: Boolean = False): TJSONStringType;
var
  I, From: Integer;
  C: Char;
begin
  Result := '';
  From := 1;
  for I := 1 to Length(S) do
  begin
    C := S[I];
    if (C = '"') or (C = '\') or (C = '/') or (C < ' ') then
    begin
      if C = '/' then
      begin
        if not Strict then
          Continue;
      end;
      Result := Result + Copy(S, From, I - From);
      case C of
        '\': Result := Result + '\\';
        '/': Result := Result + '\/';
        '"': Result := Result + '\"';
        #8: Result := Result + '\b';
        #9: Result := Result + '\t';
        #10: Result := Result + '\n';
        #12: Result := Result + '\f';
        #13: Result := Result + '\r';
      else
        Result := Result + '\u00' + HexDigits[Ord(C) shr 4 + 1] + HexDigits[Ord(C) and 15 + 1];
      end;
      From := I + 1;
    end;
  end;
  Result := Result + Copy(S, From, MaxInt);
end;

{ the escapes undone. As Free Pascal's: a \u waits for the next one (the pair is one character), and an
  unknown escape is dropped }
function JSONStringToString(const S: TJSONStringType): TJSONStringType;
var
  I, From, L, Pending, U, K, D: Integer;
  App: TJSONStringType;

  procedure FlushPending;
  begin
    if Pending <> 0 then
    begin
      Result := Result + UTF16ToUTF8([Word(Pending)]);
      Pending := 0;
    end;
  end;

begin
  Result := '';
  L := Length(S);
  From := 1;
  Pending := 0;
  I := 1;
  while I <= L do
  begin
    if S[I] = '\' then
    begin
      Result := Result + Copy(S, From, I - From);
      if I < L then
      begin
        Inc(I);
        App := '';
        case S[I] of
          '\', '"', '/': App := S[I];
          'b': App := #8;
          't': App := #9;
          'n': App := #10;
          'f': App := #12;
          'r': App := #13;
          'u':
            begin
              U := 0;
              for K := 1 to 4 do
              begin
                if I + K > L then
                  D := -1
                else
                  case S[I + K] of
                    '0'..'9': D := Ord(S[I + K]) - Ord('0');
                    'a'..'f': D := Ord(S[I + K]) - Ord('a') + 10;
                    'A'..'F': D := Ord(S[I + K]) - Ord('A') + 10;
                  else
                    D := -1;
                  end;
                if D < 0 then
                  raise EJSON.Create('Invalid unicode hex code: ' + Copy(S, I + 1, 4));
                U := U * 16 + D;
              end;
              Inc(I, 4);
              if Pending <> 0 then
                { the pending one stays pending: it goes before the pair (Free Pascal's way) }
                App := UTF16ToUTF8([Word(Pending), Word(U)])
              else
                Pending := U;
            end;
        end;
        if App <> '' then
        begin
          FlushPending;
          Result := Result + App;
        end;
      end;
      From := I + 1;
    end
    else
      FlushPending;
    Inc(I);
  end;
  FlushPending;
  Result := Result + Copy(S, From, MaxInt);
end;

function JSONTypeName(JSONType: TJSONType): string;
begin
  Result := JSONTypeNames[JSONType];
end;

function SetJSONInstanceType(AType: TJSONInstanceType; AClass: TJSONDataClass): TJSONDataClass;
begin
  if AClass = nil then
    TJSONData.DoError(SErrWrongInstanceClass, ['Nil', BaseInstanceType(AType).ClassName]);
  if not AClass.InheritsFrom(BaseInstanceType(AType)) then
    TJSONData.DoError(SErrWrongInstanceClass, [AClass.ClassName, BaseInstanceType(AType).ClassName]);
  Result := InstanceTypes[AType];
  InstanceTypes[AType] := AClass;
end;

function GetJSONInstanceType(AType: TJSONInstanceType): TJSONDataClass;
begin
  Result := InstanceTypes[AType];
end;

function CreateJSON: TJSONNull;
begin
  Result := TJSONNullClass(InstanceTypes[jitNull]).Create;
end;

function CreateJSON(Data: Boolean): TJSONBoolean;
begin
  Result := TJSONBooleanClass(InstanceTypes[jitBoolean]).Create(Data);
end;

function CreateJSON(Data: Integer): TJSONIntegerNumber;
begin
  Result := TJSONIntegerNumberClass(InstanceTypes[jitNumberInteger]).Create(Data);
end;

function CreateJSON(Data: Int64): TJSONInt64Number;
begin
  Result := TJSONInt64NumberClass(InstanceTypes[jitNumberInt64]).Create(Data);
end;

function CreateJSON(Data: QWord): TJSONQWordNumber;
begin
  Result := TJSONQWordNumberClass(InstanceTypes[jitNumberQWord]).Create(Data);
end;

function CreateJSON(Data: TJSONFloat): TJSONFloatNumber;
begin
  Result := TJSONFloatNumberClass(InstanceTypes[jitNumberFloat]).Create(Data);
end;

function CreateJSON(const Data: TJSONStringType): TJSONString;
begin
  Result := TJSONStringClass(InstanceTypes[jitString]).Create(Data);
end;

function CreateJSONArray(const Data: array of const): TJSONArray;
begin
  Result := TJSONArrayClass(InstanceTypes[jitArray]).Create(Data);
end;

function CreateJSONObject(const Data: array of const): TJSONObject;
begin
  Result := TJSONObjectClass(InstanceTypes[jitObject]).Create(Data);
end;

function GetJSON(const JSON: TJSONStringType; const UseUTF8: Boolean = True): TJSONData;
var
  SS: TStringStream;
begin
  if Assigned(StringParserHandler) then
    StringParserHandler(JSON, UseUTF8, Result)
  else
  begin
    SS := TStringStream.Create(JSON);
    try
      Result := GetJSON(SS, UseUTF8);
    finally
      SS.Free;
    end;
  end;
end;

function GetJSON(const JSON: TStream; const UseUTF8: Boolean = True): TJSONData;
begin
  Result := nil;
  if Assigned(ParserHandler) then
    ParserHandler(JSON, UseUTF8, Result)
  else if not Assigned(StringParserHandler) then
    TJSONData.DoError(SErrNoParserHandler);
  { with only a string handler, Free Pascal reads the stream and returns nil: so do we }
end;

function SetJSONParserHandler(AHandler: TJSONParserHandler): TJSONParserHandler;
begin
  Result := ParserHandler;
  ParserHandler := AHandler;
end;

function SetJSONStringParserHandler(AHandler: TJSONStringParserHandler): TJSONStringParserHandler;
begin
  Result := StringParserHandler;
  StringParserHandler := AHandler;
end;

function GetJSONParserHandler: TJSONParserHandler;
begin
  Result := ParserHandler;
end;

function GetJSONStringParserHandler: TJSONStringParserHandler;
begin
  Result := StringParserHandler;
end;

{ ---- enumerators ---- }

type
  { a value alone: itself, once }
  TJSONValueEnumerator = class(TBaseJSONEnumerator)
  private
    FData: TJSONData;
  public
    constructor Create(AData: TJSONData);
    function GetCurrent: TJSONEnum; override;
    function MoveNext: Boolean; override;
  end;

  TJSONArrayEnumerator = class(TBaseJSONEnumerator)
  private
    FData: TJSONArray;
    FPos: Integer;
  public
    constructor Create(AData: TJSONArray);
    function GetCurrent: TJSONEnum; override;
    function MoveNext: Boolean; override;
  end;

  TJSONObjectEnumerator = class(TBaseJSONEnumerator)
  private
    FData: TJSONObject;
    FPos: Integer;
  public
    constructor Create(AData: TJSONObject);
    function GetCurrent: TJSONEnum; override;
    function MoveNext: Boolean; override;
  end;

constructor TJSONValueEnumerator.Create(AData: TJSONData);
begin
  inherited Create;
  FData := AData;
end;

function TJSONValueEnumerator.GetCurrent: TJSONEnum;
begin
  Result.Key := '';
  Result.KeyNum := 0;
  Result.Value := FData;
  FData := nil;
end;

function TJSONValueEnumerator.MoveNext: Boolean;
begin
  Result := FData <> nil;
end;

constructor TJSONArrayEnumerator.Create(AData: TJSONArray);
begin
  inherited Create;
  FData := AData;
  FPos := -1;
end;

function TJSONArrayEnumerator.GetCurrent: TJSONEnum;
begin
  Result.KeyNum := FPos;
  Result.Key := IntToStr(FPos);
  Result.Value := FData.Items[FPos];
end;

function TJSONArrayEnumerator.MoveNext: Boolean;
begin
  Inc(FPos);
  Result := FPos < FData.Count;
end;

constructor TJSONObjectEnumerator.Create(AData: TJSONObject);
begin
  inherited Create;
  FData := AData;
  FPos := -1;
end;

function TJSONObjectEnumerator.GetCurrent: TJSONEnum;
begin
  Result.KeyNum := FPos;
  Result.Key := FData.Names[FPos];
  Result.Value := FData.Items[FPos];
end;

function TJSONObjectEnumerator.MoveNext: Boolean;
begin
  Inc(FPos);
  Result := FPos < FData.Count;
end;

{ ---- TJSONData ---- }

constructor TJSONData.Create;
begin
  inherited Create;
  Clear;
end;

class function TJSONData.GetCompressedJSON: Boolean;
begin
  Result := FCompressedJSON;
end;

class procedure TJSONData.SetCompressedJSON(AValue: Boolean);
begin
  FCompressedJSON := AValue;
end;

class procedure TJSONData.DoError(const Msg: string);
begin
  raise EJSON.Create(Msg);
end;

class procedure TJSONData.DoError(const Fmt: string; const Args: array of const);
begin
  raise EJSON.CreateFmt(Fmt, Args);
end;

function TJSONData.DoFindPath(const APath: TJSONStringType; out NotFound: TJSONStringType): TJSONData;
begin
  if APath <> '' then
  begin
    NotFound := APath;
    Result := nil;
  end
  else
    Result := Self;
end;

function TJSONData.GetIsNull: Boolean;
begin
  Result := False;
end;

function TJSONData.GetAsUnicodeString: TJSONUnicodeStringType;
begin
  Result := UTF8Decode(AsString);
end;

procedure TJSONData.SetAsUnicodeString(const AValue: TJSONUnicodeStringType);
begin
  AsString := UTF8Encode(AValue);
end;

function TJSONData.GetItem(Index: Integer): TJSONData;
begin
  Result := nil;
end;

procedure TJSONData.SetItem(Index: Integer; const AValue: TJSONData);
begin
end;

function TJSONData.DoFormatJSON(Options: TFormatOptions; CurrentIndent, Indent: Integer): TJSONStringType;
begin
  Result := AsJSON;
end;

function TJSONData.GetCount: Integer;
begin
  Result := 0;
end;

class function TJSONData.JSONType: TJSONType;
begin
  Result := jtUnknown;
end;

procedure TJSONData.DumpJSON(S: TFPJSStream);

  procedure Put(const T: TJSONStringType);
  begin
    if T <> '' then
      S.WriteBuffer(PChar(T)^, Length(T));
  end;

var
  I: Integer;
  O: TJSONObject;
begin
  case JSONType of
    jtObject:
      begin
        O := TJSONObject(Self);
        Put('{');
        for I := 0 to O.Count - 1 do
        begin
          if I > 0 then
            Put(',');
          Put('"');
          Put(StringToJSONString(O.Names[I], False));
          Put('":');
          O.Items[I].DumpJSON(S);
        end;
        Put('}');
      end;
    jtArray:
      begin
        Put('[');
        for I := 0 to Count - 1 do
        begin
          if I > 0 then
            Put(',');
          Items[I].DumpJSON(S);
        end;
        Put(']');
      end;
  else
    Put(AsJSON);
  end;
end;

function TJSONData.GetEnumerator: TBaseJSONEnumerator;
begin
  Result := TJSONValueEnumerator.Create(Self);
end;

function TJSONData.FindPath(const APath: TJSONStringType): TJSONData;
var
  Rest: TJSONStringType;
begin
  Result := DoFindPath(APath, Rest);
end;

function TJSONData.GetPath(const APath: TJSONStringType): TJSONData;
var
  Rest: TJSONStringType;
begin
  Result := DoFindPath(APath, Rest);
  if Result = nil then
    DoError(SErrPathElementNotFound, [APath, Rest]);
end;

function TJSONData.FormatJSON(Options: TFormatOptions = DefaultFormat; Indentsize: Integer = DefaultIndentSize): TJSONStringType;
begin
  Result := DoFormatJSON(Options, 0, Indentsize);
end;

{ ---- TJSONNumber ---- }

class function TJSONNumber.JSONType: TJSONType;
begin
  Result := jtNumber;
end;

{ ---- TJSONFloatNumber ---- }

constructor TJSONFloatNumber.Create(AValue: TJSONFloat);
begin
  FValue := AValue;
end;

class function TJSONFloatNumber.NumberType: TJSONNumberType;
begin
  Result := ntFloat;
end;

procedure TJSONFloatNumber.Clear;
begin
  FValue := 0;
end;

function TJSONFloatNumber.Clone: TJSONData;
begin
  Result := TJSONFloatNumberClass(ClassType).Create(FValue);
end;

function TJSONFloatNumber.GetAsBoolean: Boolean;
begin
  Result := FValue <> 0;
end;

function TJSONFloatNumber.GetAsFloat: TJSONFloat;
begin
  Result := FValue;
end;

function TJSONFloatNumber.GetAsInteger: Integer;
begin
  Result := Integer(Round(FValue));
end;

function TJSONFloatNumber.GetAsInt64: Int64;
begin
  Result := Round(FValue);
end;

function TJSONFloatNumber.GetAsQWord: QWord;
begin
  Result := QWord(Round(FValue));
end;

procedure TJSONFloatNumber.SetAsInt64(const AValue: Int64);
begin
  FValue := AValue;
end;

procedure TJSONFloatNumber.SetAsQword(const AValue: QWord);
begin
  FValue := AValue;
end;

procedure TJSONFloatNumber.SetAsBoolean(const AValue: Boolean);
begin
  FValue := Ord(AValue);
end;

procedure TJSONFloatNumber.SetAsFloat(const AValue: TJSONFloat);
begin
  FValue := AValue;
end;

procedure TJSONFloatNumber.SetAsInteger(const AValue: Integer);
begin
  FValue := AValue;
end;

function TJSONFloatNumber.GetAsJSON: TJSONStringType;
begin
  Result := AsString;
end;

function TJSONFloatNumber.GetAsString: TJSONStringType;
begin
  Result := FloatToJSONText(FValue);
  if (Result <> '') and (Result[1] = ' ') then
    System.Delete(Result, 1, 1);
end;

procedure TJSONFloatNumber.SetAsString(const AValue: TJSONStringType);
var
  Code: Integer;
begin
  Val(AValue, FValue, Code);
  if Code <> 0 then
    raise EConvertError.CreateFmt(SErrInvalidFloat, [AValue]);
end;

function TJSONFloatNumber.GetValue: TJSONVariant;
begin
  Result := FValue;
end;

procedure TJSONFloatNumber.SetValue(const AValue: TJSONVariant);
begin
  FValue := AValue;
end;

{ ---- TJSONIntegerNumber ---- }

constructor TJSONIntegerNumber.Create(AValue: Integer);
begin
  FValue := AValue;
end;

class function TJSONIntegerNumber.NumberType: TJSONNumberType;
begin
  Result := ntInteger;
end;

procedure TJSONIntegerNumber.Clear;
begin
  FValue := 0;
end;

function TJSONIntegerNumber.Clone: TJSONData;
begin
  Result := TJSONIntegerNumberClass(ClassType).Create(FValue);
end;

function TJSONIntegerNumber.GetAsBoolean: Boolean;
begin
  Result := FValue <> 0;
end;

function TJSONIntegerNumber.GetAsFloat: TJSONFloat;
begin
  Result := FValue;
end;

function TJSONIntegerNumber.GetAsInteger: Integer;
begin
  Result := FValue;
end;

function TJSONIntegerNumber.GetAsInt64: Int64;
begin
  Result := FValue;
end;

function TJSONIntegerNumber.GetAsQWord: QWord;
begin
  Result := QWord(Int64(FValue));
end;

procedure TJSONIntegerNumber.SetAsInt64(const AValue: Int64);
begin
  FValue := Integer(AValue);
end;

procedure TJSONIntegerNumber.SetAsQword(const AValue: QWord);
begin
  FValue := Integer(AValue);
end;

procedure TJSONIntegerNumber.SetAsBoolean(const AValue: Boolean);
begin
  FValue := Ord(AValue);
end;

procedure TJSONIntegerNumber.SetAsFloat(const AValue: TJSONFloat);
begin
  FValue := Integer(Round(AValue));
end;

procedure TJSONIntegerNumber.SetAsInteger(const AValue: Integer);
begin
  FValue := AValue;
end;

function TJSONIntegerNumber.GetAsJSON: TJSONStringType;
begin
  Result := AsString;
end;

function TJSONIntegerNumber.GetAsString: TJSONStringType;
begin
  Result := IntToStr(FValue);
end;

procedure TJSONIntegerNumber.SetAsString(const AValue: TJSONStringType);
begin
  FValue := FPCStrToInt(AValue);
end;

function TJSONIntegerNumber.GetValue: TJSONVariant;
begin
  Result := FValue;
end;

procedure TJSONIntegerNumber.SetValue(const AValue: TJSONVariant);
begin
  FValue := AValue;
end;

{ ---- TJSONInt64Number ---- }

constructor TJSONInt64Number.Create(AValue: Int64);
begin
  FValue := AValue;
end;

class function TJSONInt64Number.NumberType: TJSONNumberType;
begin
  Result := ntInt64;
end;

procedure TJSONInt64Number.Clear;
begin
  FValue := 0;
end;

function TJSONInt64Number.Clone: TJSONData;
begin
  Result := TJSONInt64NumberClass(ClassType).Create(FValue);
end;

function TJSONInt64Number.GetAsBoolean: Boolean;
begin
  Result := FValue <> 0;
end;

function TJSONInt64Number.GetAsFloat: TJSONFloat;
begin
  Result := FValue;
end;

function TJSONInt64Number.GetAsInteger: Integer;
begin
  Result := Integer(FValue);
end;

function TJSONInt64Number.GetAsInt64: Int64;
begin
  Result := FValue;
end;

function TJSONInt64Number.GetAsQWord: QWord;
begin
  Result := QWord(FValue);
end;

procedure TJSONInt64Number.SetAsBoolean(const AValue: Boolean);
begin
  FValue := Ord(AValue);
end;

procedure TJSONInt64Number.SetAsFloat(const AValue: TJSONFloat);
begin
  FValue := Round(AValue);
end;

procedure TJSONInt64Number.SetAsInteger(const AValue: Integer);
begin
  FValue := AValue;
end;

procedure TJSONInt64Number.SetAsInt64(const AValue: Int64);
begin
  FValue := AValue;
end;

procedure TJSONInt64Number.SetAsQword(const AValue: QWord);
begin
  FValue := Int64(AValue);
end;

function TJSONInt64Number.GetAsJSON: TJSONStringType;
begin
  Result := AsString;
end;

function TJSONInt64Number.GetAsString: TJSONStringType;
begin
  Result := IntToStr(FValue);
end;

procedure TJSONInt64Number.SetAsString(const AValue: TJSONStringType);
begin
  FValue := FPCStrToInt64(AValue);
end;

function TJSONInt64Number.GetValue: TJSONVariant;
begin
  Result := FValue;
end;

procedure TJSONInt64Number.SetValue(const AValue: TJSONVariant);
begin
  FValue := AValue;
end;

{ ---- TJSONQWordNumber ---- }

constructor TJSONQWordNumber.Create(AValue: QWord);
begin
  FValue := AValue;
end;

class function TJSONQWordNumber.NumberType: TJSONNumberType;
begin
  Result := ntQWord;
end;

procedure TJSONQWordNumber.Clear;
begin
  FValue := 0;
end;

function TJSONQWordNumber.Clone: TJSONData;
begin
  Result := TJSONQWordNumberClass(ClassType).Create(FValue);
end;

function TJSONQWordNumber.GetAsBoolean: Boolean;
begin
  Result := FValue <> 0;
end;

function TJSONQWordNumber.GetAsFloat: TJSONFloat;
begin
  Result := FValue;
end;

function TJSONQWordNumber.GetAsInteger: Integer;
begin
  Result := Integer(FValue);
end;

function TJSONQWordNumber.GetAsInt64: Int64;
begin
  Result := Int64(FValue);
end;

function TJSONQWordNumber.GetAsQWord: QWord;
begin
  Result := FValue;
end;

procedure TJSONQWordNumber.SetAsBoolean(const AValue: Boolean);
begin
  FValue := Ord(AValue);
end;

procedure TJSONQWordNumber.SetAsFloat(const AValue: TJSONFloat);
begin
  FValue := QWord(Round(AValue));
end;

procedure TJSONQWordNumber.SetAsInteger(const AValue: Integer);
begin
  FValue := QWord(Int64(AValue));
end;

procedure TJSONQWordNumber.SetAsInt64(const AValue: Int64);
begin
  FValue := QWord(AValue);
end;

procedure TJSONQWordNumber.SetAsQword(const AValue: QWord);
begin
  FValue := AValue;
end;

function TJSONQWordNumber.GetAsJSON: TJSONStringType;
begin
  Result := AsString;
end;

function TJSONQWordNumber.GetAsString: TJSONStringType;
begin
  Result := UIntToStr(FValue);
end;

procedure TJSONQWordNumber.SetAsString(const AValue: TJSONStringType);
begin
  FValue := TextToQWordOrError(AValue);
end;

function TJSONQWordNumber.GetValue: TJSONVariant;
begin
  Result := FValue;
end;

procedure TJSONQWordNumber.SetValue(const AValue: TJSONVariant);
begin
  FValue := AValue;
end;

{ ---- TJSONString ---- }

constructor TJSONString.Create(const AValue: TJSONStringType);
begin
  FValue := AValue;
end;

class function TJSONString.JSONType: TJSONType;
begin
  Result := jtString;
end;

procedure TJSONString.Clear;
begin
  FValue := '';
end;

function TJSONString.Clone: TJSONData;
begin
  Result := TJSONStringClass(ClassType).Create(FValue);
end;

function TJSONString.GetValue: TJSONVariant;
var
  V: Variant;
begin
  { a wide string, as Free Pascal's (varOleStr) }
  V := FValue;
  Result := VarAsType(V, varOleStr);
end;

procedure TJSONString.SetValue(const AValue: TJSONVariant);
var
  S: string;
begin
  S := AValue;
  FValue := S;
end;

function TJSONString.GetAsBoolean: Boolean;
begin
  Result := FPCStrToBool(FValue);
end;

function TJSONString.GetAsFloat: TJSONFloat;
var
  Code: Integer;
begin
  Val(FValue, Result, Code);
  if Code <> 0 then
    if not TryStrToFloat(FValue, Result) then
      raise EConvertError.CreateFmt(SErrInvalidFloat, [FValue]);
end;

function TJSONString.GetAsInteger: Integer;
begin
  Result := FPCStrToInt(FValue);
end;

function TJSONString.GetAsInt64: Int64;
begin
  Result := FPCStrToInt64(FValue);
end;

function TJSONString.GetAsQWord: QWord;
begin
  Result := TextToQWordOrError(FValue);
end;

procedure TJSONString.SetAsInt64(const AValue: Int64);
begin
  FValue := IntToStr(AValue);
end;

procedure TJSONString.SetAsQword(const AValue: QWord);
begin
  FValue := UIntToStr(AValue);
end;

procedure TJSONString.SetAsBoolean(const AValue: Boolean);
begin
  FValue := BoolToStr(AValue);
end;

procedure TJSONString.SetAsFloat(const AValue: TJSONFloat);
begin
  FValue := FloatToStr(AValue);
end;

procedure TJSONString.SetAsInteger(const AValue: Integer);
begin
  FValue := IntToStr(AValue);
end;

function TJSONString.GetAsJSON: TJSONStringType;
begin
  Result := '"' + StringToJSONString(FValue, StrictEscaping) + '"';
end;

function TJSONString.GetAsString: TJSONStringType;
begin
  Result := FValue;
end;

procedure TJSONString.SetAsString(const AValue: TJSONStringType);
begin
  FValue := AValue;
end;

{ ---- TJSONBoolean ---- }

constructor TJSONBoolean.Create(AValue: Boolean);
begin
  FValue := AValue;
end;

class function TJSONBoolean.JSONType: TJSONType;
begin
  Result := jtBoolean;
end;

procedure TJSONBoolean.Clear;
begin
  FValue := False;
end;

function TJSONBoolean.Clone: TJSONData;
begin
  Result := TJSONBooleanClass(ClassType).Create(FValue);
end;

function TJSONBoolean.GetValue: TJSONVariant;
begin
  Result := FValue;
end;

procedure TJSONBoolean.SetValue(const AValue: TJSONVariant);
begin
  FValue := Boolean(AValue);
end;

function TJSONBoolean.GetAsBoolean: Boolean;
begin
  Result := FValue;
end;

function TJSONBoolean.GetAsFloat: TJSONFloat;
begin
  Result := Ord(FValue);
end;

function TJSONBoolean.GetAsInteger: Integer;
begin
  Result := Ord(FValue);
end;

function TJSONBoolean.GetAsInt64: Int64;
begin
  Result := Ord(FValue);
end;

function TJSONBoolean.GetAsQWord: QWord;
begin
  Result := Ord(FValue);
end;

procedure TJSONBoolean.SetAsInt64(const AValue: Int64);
begin
  FValue := AValue <> 0;
end;

procedure TJSONBoolean.SetAsQword(const AValue: QWord);
begin
  FValue := AValue <> 0;
end;

procedure TJSONBoolean.SetAsBoolean(const AValue: Boolean);
begin
  FValue := AValue;
end;

procedure TJSONBoolean.SetAsFloat(const AValue: TJSONFloat);
begin
  FValue := AValue <> 0;
end;

procedure TJSONBoolean.SetAsInteger(const AValue: Integer);
begin
  FValue := AValue <> 0;
end;

function TJSONBoolean.GetAsJSON: TJSONStringType;
begin
  if FValue then
    Result := 'true'
  else
    Result := 'false';
end;

function TJSONBoolean.GetAsString: TJSONStringType;
begin
  Result := BoolToStr(FValue, True);
end;

procedure TJSONBoolean.SetAsString(const AValue: TJSONStringType);
begin
  FValue := FPCStrToBool(AValue);
end;

{ ---- TJSONNull ---- }

procedure TJSONNull.Converterror(From: Boolean);
begin
  if From then
    DoError(SErrCannotConvertFromNull)
  else
    DoError(SErrCannotConvertToNull);
end;

class function TJSONNull.JSONType: TJSONType;
begin
  Result := jtNull;
end;

procedure TJSONNull.Clear;
begin
end;

function TJSONNull.Clone: TJSONData;
begin
  Result := TJSONNullClass(ClassType).Create;
end;

function TJSONNull.GetIsNull: Boolean;
begin
  Result := True;
end;

function TJSONNull.GetAsJSON: TJSONStringType;
begin
  Result := 'null';
end;

function TJSONNull.GetValue: TJSONVariant;
begin
  Result := Null;
end;

function TJSONNull.GetAsBoolean: Boolean;
begin
  Converterror(True);
  Result := False;
end;

function TJSONNull.GetAsFloat: TJSONFloat;
begin
  Converterror(True);
  Result := 0;
end;

function TJSONNull.GetAsInteger: Integer;
begin
  Converterror(True);
  Result := 0;
end;

function TJSONNull.GetAsInt64: Int64;
begin
  Converterror(True);
  Result := 0;
end;

function TJSONNull.GetAsQWord: QWord;
begin
  Converterror(True);
  Result := 0;
end;

function TJSONNull.GetAsString: TJSONStringType;
begin
  Converterror(True);
  Result := '';
end;

procedure TJSONNull.SetAsInt64(const AValue: Int64);
begin
  Converterror(False);
end;

procedure TJSONNull.SetAsQword(const AValue: QWord);
begin
  Converterror(False);
end;

procedure TJSONNull.SetAsBoolean(const AValue: Boolean);
begin
  Converterror(False);
end;

procedure TJSONNull.SetAsFloat(const AValue: TJSONFloat);
begin
  Converterror(False);
end;

procedure TJSONNull.SetAsInteger(const AValue: Integer);
begin
  Converterror(False);
end;

procedure TJSONNull.SetAsString(const AValue: TJSONStringType);
begin
  { Free Pascal says "from" here }
  Converterror(True);
end;

procedure TJSONNull.SetValue(const AValue: TJSONVariant);
begin
  Converterror(False);
end;

{ ---- array of const ---- }

{ (the element by its index: gxPascal reads a string in a TVarRec only from the open array itself) }
{ element I's AnsiString, shared (gxPascal: string(VAnsiString) would not count the reference) }
function VarRecString(const Elements: array of const; I: Integer): string;
var
  S: string;
begin
  Pointer(S) := Elements[I].VAnsiString;
  Result := S;
  Pointer(S) := nil;
end;

function VarRecToJSON(const Elements: array of const; I: Integer; const SourceType: string): TJSONData;
begin
  Result := nil;
  case Elements[I].VType of
    vtInteger: Result := CreateJSON(Elements[I].VInteger);
    vtBoolean: Result := CreateJSON(Elements[I].VBoolean);
    vtChar: Result := CreateJSON(TJSONStringType(Elements[I].VChar));
    vtExtended: Result := CreateJSON(TJSONFloat(Elements[I].VExtended));
    vtString: Result := CreateJSON(TJSONStringType(PShortString(Elements[I].VString)^));
    vtAnsiString: Result := CreateJSON(TJSONStringType(VarRecString(Elements, I)));
    vtPChar: Result := CreateJSON(TJSONStringType(StrPas(Elements[I].VPChar)));
    vtPointer:
      if Elements[I].VPointer <> nil then
        TJSONData.DoError(SErrPointerNotNil, [SourceType])
      else
        Result := CreateJSON;
    vtInt64: Result := CreateJSON(Int64(Elements[I].VInt64));
    vtObject:
      if TObject(Elements[I].VObject) is TJSONData then
        Result := TJSONData(Elements[I].VObject)
      else
        TJSONData.DoError(SErrNotJSONData, [TObject(Elements[I].VObject).ClassName, SourceType]);
  else
    TJSONData.DoError(SErrUnknownTypeInConstructor, [SourceType, Elements[I].VType]);
  end;
end;

{ ---- TJSONArray ---- }

constructor TJSONArray.Create;
begin
  FListCount := 0;
end;

constructor TJSONArray.Create(const Elements: array of const);
var
  I: Integer;
begin
  Create;
  for I := Low(Elements) to High(Elements) do
    Add(VarRecToJSON(Elements, I, 'Array'));
end;

destructor TJSONArray.Destroy;
begin
  Clear;
  inherited Destroy;
end;

procedure TJSONArray.ListCheck(Index: Integer);
begin
  if (Index < 0) or (Index >= FListCount) then
    ListIndexError(Index);
end;

procedure TJSONArray.ListInsert(Index: Integer; Item: TJSONData);
var
  I: Integer;
begin
  if (Index < 0) or (Index > FListCount) then
    ListIndexError(Index);
  if FListCount = Length(FList) then
    SetLength(FList, FListCount * 2 + 4);
  for I := FListCount downto Index + 1 do
    FList[I] := FList[I - 1];
  FList[Index] := Item;
  Inc(FListCount);
end;

procedure TJSONArray.ListRemoveAt(Index: Integer);
var
  I: Integer;
begin
  ListCheck(Index);
  for I := Index to FListCount - 2 do
    FList[I] := FList[I + 1];
  Dec(FListCount);
  FList[FListCount] := nil;
end;

class function TJSONArray.JSONType: TJSONType;
begin
  Result := jtArray;
end;

function TJSONArray.Clone: TJSONData;
var
  A: TJSONArray;
  I: Integer;
begin
  A := TJSONArrayClass(ClassType).Create;
  try
    for I := 0 to Count - 1 do
      A.Add(Items[I].Clone);
    Result := A;
  except
    A.Free;
    raise;
  end;
end;

procedure TJSONArray.Iterate(Iterator: TJSONArrayIterator; Data: TObject);
var
  I: Integer;
  Cont: Boolean;
begin
  I := 0;
  Cont := True;
  while (I < FListCount) and Cont do
  begin
    Iterator(Items[I], Data, Cont);
    Inc(I);
  end;
end;

function TJSONArray.IndexOf(obj: TJSONData): Integer;
begin
  Result := 0;
  while (Result < FListCount) and (FList[Result] <> obj) do
    Inc(Result);
  if Result >= FListCount then
    Result := -1;
end;

function TJSONArray.GetEnumerator: TBaseJSONEnumerator;
begin
  Result := TJSONArrayEnumerator.Create(Self);
end;

procedure TJSONArray.Clear;
var
  I: Integer;
begin
  for I := 0 to FListCount - 1 do
    FList[I].Free;
  FListCount := 0;
  SetLength(FList, 0);
end;

function TJSONArray.Add(Item: TJSONData): Integer;
begin
  Result := FListCount;
  ListInsert(FListCount, Item);
end;

function TJSONArray.Add(I: Integer): Integer;
begin
  Result := Add(TJSONData(CreateJSON(I)));
end;

function TJSONArray.Add(I: Int64): Int64;
begin
  Result := Add(TJSONData(CreateJSON(I)));
end;

function TJSONArray.Add(I: QWord): QWord;
begin
  Result := Add(TJSONData(CreateJSON(I)));
end;

function TJSONArray.Add(const S: string): Integer;
begin
  Result := Add(TJSONData(CreateJSON(TJSONStringType(S))));
end;

function TJSONArray.Add: Integer;
begin
  Result := Add(TJSONData(CreateJSON));
end;

function TJSONArray.Add(F: TJSONFloat): Integer;
begin
  Result := Add(TJSONData(CreateJSON(F)));
end;

function TJSONArray.Add(B: Boolean): Integer;
begin
  Result := Add(TJSONData(CreateJSON(B)));
end;

function TJSONArray.Add(AnArray: TJSONArray): Integer;
begin
  if IndexOf(AnArray) <> -1 then
    DoError(SErrCannotAddArrayTwice);
  Result := Add(TJSONData(AnArray));
end;

function TJSONArray.Add(AnObject: TJSONObject): Integer;
begin
  if IndexOf(AnObject) <> -1 then
    DoError(SErrCannotAddObjectTwice);
  Result := Add(TJSONData(AnObject));
end;

procedure TJSONArray.Delete(Index: Integer);
var
  D: TJSONData;
begin
  ListCheck(Index);
  D := FList[Index];
  D.Free;
  ListRemoveAt(Index);
end;

procedure TJSONArray.Exchange(Index1, Index2: Integer);
var
  D: TJSONData;
begin
  ListCheck(Index1);
  ListCheck(Index2);
  D := FList[Index1];
  FList[Index1] := FList[Index2];
  FList[Index2] := D;
end;

function TJSONArray.Extract(Item: TJSONData): TJSONData;
var
  I: Integer;
begin
  I := IndexOf(Item);
  if I >= 0 then
  begin
    Result := Item;
    ListRemoveAt(I);
  end
  else
    Result := nil;
end;

function TJSONArray.Extract(Index: Integer): TJSONData;
begin
  ListCheck(Index);
  Result := Extract(FList[Index]);
end;

procedure TJSONArray.Insert(Index: Integer);
begin
  Insert(Index, TJSONData(CreateJSON));
end;

procedure TJSONArray.Insert(Index: Integer; Item: TJSONData);
begin
  ListInsert(Index, Item);
end;

procedure TJSONArray.Insert(Index: Integer; I: Integer);
begin
  ListInsert(Index, CreateJSON(I));
end;

procedure TJSONArray.Insert(Index: Integer; I: Int64);
begin
  ListInsert(Index, CreateJSON(I));
end;

procedure TJSONArray.Insert(Index: Integer; I: QWord);
begin
  ListInsert(Index, CreateJSON(I));
end;

procedure TJSONArray.Insert(Index: Integer; const S: string);
begin
  ListInsert(Index, CreateJSON(TJSONStringType(S)));
end;

procedure TJSONArray.Insert(Index: Integer; F: TJSONFloat);
begin
  ListInsert(Index, CreateJSON(F));
end;

procedure TJSONArray.Insert(Index: Integer; B: Boolean);
begin
  ListInsert(Index, CreateJSON(B));
end;

procedure TJSONArray.Insert(Index: Integer; AnArray: TJSONArray);
begin
  if IndexOf(AnArray) <> -1 then
    DoError(SErrCannotAddArrayTwice);
  ListInsert(Index, AnArray);
end;

procedure TJSONArray.Insert(Index: Integer; AnObject: TJSONObject);
begin
  if IndexOf(AnObject) <> -1 then
    DoError(SErrCannotAddObjectTwice);
  ListInsert(Index, AnObject);
end;

procedure TJSONArray.Move(CurIndex, NewIndex: Integer);
var
  D: TJSONData;
  I: Integer;
begin
  ListCheck(CurIndex);
  ListCheck(NewIndex);
  D := FList[CurIndex];
  if NewIndex > CurIndex then
    for I := CurIndex to NewIndex - 1 do
      FList[I] := FList[I + 1]
  else
    for I := CurIndex downto NewIndex + 1 do
      FList[I] := FList[I - 1];
  FList[NewIndex] := D;
end;

procedure TJSONArray.Remove(Item: TJSONData);
var
  I: Integer;
begin
  I := IndexOf(Item);
  if I <> -1 then
    Delete(I);
end;

procedure TJSONArray.Sort(Compare: TListSortCompare);

  { Hoare's quicksort, the middle item the pivot: the order equal items end in is Free Pascal's }
  procedure QSort(L, R: Integer);
  var
    I, J: Integer;
    P, T: TJSONData;
  begin
    repeat
      I := L;
      J := R;
      P := FList[(L + R) div 2];
      repeat
        while Compare(Pointer(P), Pointer(FList[I])) > 0 do
          Inc(I);
        while Compare(Pointer(P), Pointer(FList[J])) < 0 do
          Dec(J);
        if I <= J then
        begin
          T := FList[I];
          FList[I] := FList[J];
          FList[J] := T;
          Inc(I);
          Dec(J);
        end;
      until I > J;
      if J - L < R - I then
      begin
        if L < J then
          QSort(L, J);
        L := I;
      end
      else
      begin
        if I < R then
          QSort(I, R);
        R := J;
      end;
    until L >= R;
  end;

begin
  if FListCount > 1 then
    QSort(0, FListCount - 1);
end;

function TJSONArray.GetCount: Integer;
begin
  Result := FListCount;
end;

function TJSONArray.GetItem(Index: Integer): TJSONData;
begin
  ListCheck(Index);
  Result := FList[Index];
end;

procedure TJSONArray.SetItem(Index: Integer; const AValue: TJSONData);
begin
  if Index = FListCount then
    Add(AValue)
  else
  begin
    ListCheck(Index);
    FList[Index].Free;
    FList[Index] := AValue;
  end;
end;

function TJSONArray.GetArrays(Index: Integer): TJSONArray;
begin
  Result := TJSONArray(CastTo(Items[Index], TJSONArray));
end;

function TJSONArray.GetBooleans(Index: Integer): Boolean;
begin
  Result := Items[Index].AsBoolean;
end;

function TJSONArray.GetFloats(Index: Integer): TJSONFloat;
begin
  Result := Items[Index].AsFloat;
end;

function TJSONArray.GetIntegers(Index: Integer): Integer;
begin
  Result := Items[Index].AsInteger;
end;

function TJSONArray.GetNulls(Index: Integer): Boolean;
begin
  Result := Items[Index].IsNull;
end;

function TJSONArray.GetObjects(Index: Integer): TJSONObject;
begin
  Result := TJSONObject(CastTo(Items[Index], TJSONObject));
end;

function TJSONArray.GetStrings(Index: Integer): TJSONStringType;
begin
  Result := Items[Index].AsString;
end;

function TJSONArray.GetTypes(Index: Integer): TJSONType;
begin
  Result := Items[Index].JSONType;
end;

function TJSONArray.GetInt64s(Index: Integer): Int64;
begin
  Result := Items[Index].AsInt64;
end;

function TJSONArray.GetQWords(Index: Integer): QWord;
begin
  Result := Items[Index].AsQWord;
end;

function TJSONArray.GetUnicodeStrings(Index: Integer): TJSONUnicodeStringType;
begin
  Result := Items[Index].AsUnicodeString;
end;

procedure TJSONArray.SetInt64s(Index: Integer; const AValue: Int64);
begin
  Items[Index] := CreateJSON(AValue);
end;

procedure TJSONArray.SetQWords(Index: Integer; AValue: QWord);
begin
  Items[Index] := CreateJSON(AValue);
end;

procedure TJSONArray.SetUnicodeStrings(Index: Integer; const AValue: TJSONUnicodeStringType);
begin
  Items[Index] := CreateJSON(TJSONStringType(UTF8Encode(AValue)));
end;

procedure TJSONArray.SetArrays(Index: Integer; const AValue: TJSONArray);
begin
  Items[Index] := AValue;
end;

procedure TJSONArray.SetBooleans(Index: Integer; const AValue: Boolean);
begin
  Items[Index] := CreateJSON(AValue);
end;

procedure TJSONArray.SetFloats(Index: Integer; const AValue: TJSONFloat);
begin
  Items[Index] := CreateJSON(AValue);
end;

procedure TJSONArray.SetIntegers(Index: Integer; const AValue: Integer);
begin
  Items[Index] := CreateJSON(AValue);
end;

procedure TJSONArray.SetObjects(Index: Integer; const AValue: TJSONObject);
begin
  Items[Index] := AValue;
end;

procedure TJSONArray.SetStrings(Index: Integer; const AValue: TJSONStringType);
begin
  Items[Index] := CreateJSON(AValue);
end;

function TJSONArray.DoFindPath(const APath: TJSONStringType; out NotFound: TJSONStringType): TJSONData;
var
  P, I: Integer;
  Rest: TJSONStringType;
begin
  if (APath <> '') and (APath[1] = '[') then
  begin
    P := Pos(']', APath);
    I := -1;
    if P > 2 then
      I := FPCStrToIntDef(Copy(APath, 2, P - 2), -1);
    if (I >= 0) and (I < Count) then
    begin
      Rest := Copy(APath, P + 1, MaxInt);
      Result := Items[I].DoFindPath(Rest, NotFound);
    end
    else
    begin
      Result := nil;
      if P > 0 then
        NotFound := Copy(APath, 1, P)
      else
        NotFound := APath;
    end;
  end
  else
    Result := inherited DoFindPath(APath, NotFound);
end;

procedure TJSONArray.Converterror(From: Boolean);
begin
  if From then
    DoError(SErrCannotConvertFromArray)
  else
    DoError(SErrCannotConvertToArray);
end;

function TJSONArray.GetAsBoolean: Boolean;
begin
  Converterror(True);
  Result := False;
end;

function TJSONArray.GetAsFloat: TJSONFloat;
begin
  Converterror(True);
  Result := 0;
end;

function TJSONArray.GetAsInteger: Integer;
begin
  Converterror(True);
  Result := 0;
end;

function TJSONArray.GetAsInt64: Int64;
begin
  Converterror(True);
  Result := 0;
end;

function TJSONArray.GetAsQWord: QWord;
begin
  Converterror(True);
  Result := 0;
end;

procedure TJSONArray.SetAsInt64(const AValue: Int64);
begin
  Converterror(False);
end;

procedure TJSONArray.SetAsQword(const AValue: QWord);
begin
  Converterror(False);
end;

procedure TJSONArray.SetAsBoolean(const AValue: Boolean);
begin
  Converterror(False);
end;

procedure TJSONArray.SetAsFloat(const AValue: TJSONFloat);
begin
  Converterror(False);
end;

procedure TJSONArray.SetAsInteger(const AValue: Integer);
begin
  Converterror(False);
end;

function TJSONArray.GetAsString: TJSONStringType;
begin
  Converterror(True);
  Result := '';
end;

procedure TJSONArray.SetAsString(const AValue: TJSONStringType);
begin
  Converterror(False);
end;

function TJSONArray.GetValue: TJSONVariant;
begin
  Converterror(True);
  Result := 0;
end;

procedure TJSONArray.SetValue(const AValue: TJSONVariant);
begin
  Converterror(False);
end;

function TJSONArray.GetAsJSON: TJSONStringType;
var
  I: Integer;
  Sep: string;
begin
  if FCompressedJSON then
    Sep := ','
  else
    Sep := ', ';
  Result := '[';
  for I := 0 to Count - 1 do
  begin
    if Items[I] <> nil then
      Result := Result + Items[I].AsJSON
    else
      Result := Result + 'null';
    if I < Count - 1 then
      Result := Result + Sep;
  end;
  Result := Result + ']';
end;

function IndentString(Options: TFormatOptions; Indent: Integer): TJSONStringType;
begin
  if foUseTabchar in Options then
    Result := StringOfChar(#9, Indent)
  else
    Result := StringOfChar(' ', Indent);
end;

function TJSONArray.DoFormatJSON(Options: TFormatOptions; CurrentIndent, Indent: Integer): TJSONStringType;
var
  I: Integer;
  MultiLine: Boolean;
  Ind: TJSONStringType;
begin
  Result := '[';
  MultiLine := not (foSingleLineArray in Options);
  Ind := IndentString(Options, CurrentIndent + Indent);
  if MultiLine then
    Result := Result + sLineBreak;
  for I := 0 to Count - 1 do
  begin
    if MultiLine then
      Result := Result + Ind;
    if Items[I] = nil then
      Result := Result + 'null'
    else
      Result := Result + Items[I].DoFormatJSON(Options, CurrentIndent + Indent, Indent);
    if I < Count - 1 then
    begin
      if MultiLine then
        Result := Result + ','
      else if foSkipWhiteSpace in Options then
        Result := Result + ','
      else
        Result := Result + ', ';
    end;
    if MultiLine then
      Result := Result + sLineBreak;
  end;
  if MultiLine then
    Result := Result + IndentString(Options, CurrentIndent);
  Result := Result + ']';
end;

{ ---- TJSONObject ---- }

constructor TJSONObject.Create;
begin
  FMemberCount := 0;
end;

constructor TJSONObject.Create(const Elements: array of const);
var
  I: Integer;
  AName: TJSONStringType;
  J: TJSONData;
begin
  Create;
  if ((High(Elements) - Low(Elements)) mod 2) = 0 then
    DoError(SErrOddNumber);
  I := Low(Elements);
  while I <= High(Elements) do
  begin
    case Elements[I].VType of
      vtChar: AName := TJSONStringType(Elements[I].VChar);
      vtString: AName := TJSONStringType(PShortString(Elements[I].VString)^);
      vtAnsiString: AName := TJSONStringType(VarRecString(Elements, I));
      vtPChar: AName := TJSONStringType(StrPas(Elements[I].VPChar));
    else
      DoError(SErrNameMustBeString, [I + 1]);
    end;
    if AName = '' then
      DoError(SErrNameMustBeString, [I + 1]);
    Inc(I);
    J := VarRecToJSON(Elements, I, 'Object');
    Add(AName, J);
    Inc(I);
  end;
end;

destructor TJSONObject.Destroy;
begin
  Clear;
  inherited Destroy;
end;

procedure TJSONObject.MemberCheck(Index: Integer);
begin
  if (Index < 0) or (Index >= FMemberCount) then
    ListIndexError(Index);
end;

function NameHash(const S: TJSONStringType): LongWord;
var
  I: Integer;
begin
  Result := 2166136261;
  for I := 1 to Length(S) do
    Result := (Result xor Ord(S[I])) * 16777619;
end;

procedure TJSONObject.Rehash;
var
  I, Size: Integer;
  H: LongWord;
begin
  if FMemberCount < 8 then
  begin
    SetLength(FBuckets, 0);
    SetLength(FChain, 0);
    Exit;
  end;
  Size := 16;
  while Size < FMemberCount * 2 do
    Size := Size * 2;
  SetLength(FBuckets, Size);
  SetLength(FChain, Length(FNames));
  for I := 0 to Size - 1 do
    FBuckets[I] := -1;
  for I := 0 to FMemberCount - 1 do
  begin
    H := NameHash(FNames[I]) and LongWord(Size - 1);
    FChain[I] := FBuckets[H];
    FBuckets[H] := I;
  end;
end;

function TJSONObject.HashIndexOf(const AName: TJSONStringType): Integer;
var
  I, Best: Integer;
begin
  if Length(FBuckets) = 0 then
  begin
    for I := 0 to FMemberCount - 1 do
      if FNames[I] = AName then
        Exit(I);
    Exit(-1);
  end;
  { a chain runs from the newest to the oldest: the first one added wins }
  Best := -1;
  I := FBuckets[NameHash(AName) and LongWord(Length(FBuckets) - 1)];
  while I >= 0 do
  begin
    if FNames[I] = AName then
      Best := I;
    I := FChain[I];
  end;
  Result := Best;
end;

function TJSONObject.MemberAdd(const AName: TJSONStringType; AValue: TJSONData): Integer;
var
  H: LongWord;
begin
  if FMemberCount = Length(FNames) then
  begin
    SetLength(FNames, FMemberCount * 2 + 4);
    SetLength(FValues, FMemberCount * 2 + 4);
    if Length(FBuckets) > 0 then
      SetLength(FChain, FMemberCount * 2 + 4);
  end;
  Result := FMemberCount;
  FNames[Result] := AName;
  FValues[Result] := AValue;
  Inc(FMemberCount);
  if (Length(FBuckets) = 0) or (FMemberCount * 2 > Length(FBuckets)) then
    Rehash
  else
  begin
    H := NameHash(AName) and LongWord(Length(FBuckets) - 1);
    FChain[Result] := FBuckets[H];
    FBuckets[H] := Result;
  end;
end;

procedure TJSONObject.MemberRemoveAt(Index: Integer);
var
  I: Integer;
begin
  MemberCheck(Index);
  for I := Index to FMemberCount - 2 do
  begin
    FNames[I] := FNames[I + 1];
    FValues[I] := FValues[I + 1];
  end;
  Dec(FMemberCount);
  FNames[FMemberCount] := '';
  FValues[FMemberCount] := nil;
  Rehash;
end;

function TJSONObject.DoAdd(const AName: TJSONStringType; AValue: TJSONData; FreeOnError: Boolean = True): Integer;
begin
  if IndexOfName(AName) <> -1 then
  begin
    if FreeOnError then
      FreeAndNil(AValue);
    DoError(SErrDuplicateValue, [AName]);
  end;
  Result := MemberAdd(AName, AValue);
end;

class function TJSONObject.JSONType: TJSONType;
begin
  Result := jtObject;
end;

class function TJSONObject.GetUnquotedMemberNames: Boolean;
begin
  Result := FUnquotedMemberNames;
end;

class procedure TJSONObject.SetUnquotedMemberNames(AValue: Boolean);
begin
  FUnquotedMemberNames := AValue;
end;

function TJSONObject.Clone: TJSONData;
var
  O: TJSONObject;
  I: Integer;
begin
  O := TJSONObjectClass(ClassType).Create;
  try
    for I := 0 to Count - 1 do
      O.Add(Names[I], Items[I].Clone);
    Result := O;
  except
    FreeAndNil(O);
    raise;
  end;
end;

function TJSONObject.GetEnumerator: TBaseJSONEnumerator;
begin
  Result := TJSONObjectEnumerator.Create(Self);
end;

procedure TJSONObject.Iterate(Iterator: TJSONObjectIterator; Data: TObject);
var
  I: Integer;
  Cont: Boolean;
begin
  I := 0;
  Cont := True;
  while (I < FMemberCount) and Cont do
  begin
    Iterator(Names[I], Items[I], Data, Cont);
    Inc(I);
  end;
end;

function TJSONObject.IndexOf(Item: TJSONData): Integer;
begin
  Result := 0;
  while (Result < FMemberCount) and (FValues[Result] <> Item) do
    Inc(Result);
  if Result >= FMemberCount then
    Result := -1;
end;

function TJSONObject.IndexOfName(const AName: TJSONStringType; CaseInsensitive: Boolean = False): Integer;
begin
  Result := HashIndexOf(AName);
  if (Result < 0) and CaseInsensitive then
  begin
    Result := Count - 1;
    while (Result >= 0) and (CompareText(Names[Result], AName) <> 0) do
      Dec(Result);
  end;
end;

function TJSONObject.Find(const AName: string): TJSONData;
var
  I: Integer;
begin
  I := IndexOfName(AName);
  if I <> -1 then
    Result := Items[I]
  else
    Result := nil;
end;

function TJSONObject.Find(const AName: string; AType: TJSONType): TJSONData;
begin
  Result := Find(AName);
  if Assigned(Result) and (Result.JSONType <> AType) then
    Result := nil;
end;

function TJSONObject.Find(const key: TJSONStringType; out AValue: TJSONData): Boolean;
begin
  AValue := Find(key);
  Result := Assigned(AValue);
end;

function TJSONObject.Find(const key: TJSONStringType; out AValue: TJSONObject): Boolean;
var
  D: TJSONData;
begin
  D := Find(key);
  Result := Assigned(D) and (D.JSONType = jtObject);
  if Result then
    AValue := TJSONObject(D);
end;

function TJSONObject.Find(const key: TJSONStringType; out AValue: TJSONArray): Boolean;
var
  D: TJSONData;
begin
  D := Find(key);
  Result := Assigned(D) and (D.JSONType = jtArray);
  if Result then
    AValue := TJSONArray(D);
end;

function TJSONObject.Find(const key: TJSONStringType; out AValue: TJSONString): Boolean;
var
  D: TJSONData;
begin
  D := Find(key);
  Result := Assigned(D) and (D.JSONType = jtString);
  if Result then
    AValue := TJSONString(D);
end;

function TJSONObject.Find(const key: TJSONStringType; out AValue: TJSONBoolean): Boolean;
var
  D: TJSONData;
begin
  D := Find(key);
  Result := Assigned(D) and (D.JSONType = jtBoolean);
  if Result then
    AValue := TJSONBoolean(D);
end;

function TJSONObject.Find(const key: TJSONStringType; out AValue: TJSONNumber): Boolean;
var
  D: TJSONData;
begin
  D := Find(key);
  Result := Assigned(D) and (D.JSONType = jtNumber);
  if Result then
    AValue := TJSONNumber(D);
end;

function TJSONObject.Get(const AName: string): TJSONVariant;
var
  I: Integer;
begin
  I := IndexOfName(AName);
  if I <> -1 then
    Result := Items[I].Value
  else
    Result := Null;
end;

function TJSONObject.Get(const AName: string; ADefault: TJSONFloat): TJSONFloat;
var
  D: TJSONData;
begin
  D := Find(AName, jtNumber);
  if D <> nil then
    Result := D.AsFloat
  else
    Result := ADefault;
end;

function TJSONObject.Get(const AName: string; ADefault: Integer): Integer;
var
  D: TJSONData;
begin
  D := Find(AName, jtNumber);
  if D <> nil then
    Result := D.AsInteger
  else
    Result := ADefault;
end;

function TJSONObject.Get(const AName: string; ADefault: Int64): Int64;
var
  D: TJSONData;
begin
  D := Find(AName, jtNumber);
  if D <> nil then
    Result := D.AsInt64
  else
    Result := ADefault;
end;

function TJSONObject.Get(const AName: string; ADefault: QWord): QWord;
var
  D: TJSONData;
begin
  D := Find(AName, jtNumber);
  if D <> nil then
    Result := D.AsQWord
  else
    Result := ADefault;
end;

function TJSONObject.Get(const AName: string; ADefault: Boolean): Boolean;
var
  D: TJSONData;
begin
  D := Find(AName, jtBoolean);
  if D <> nil then
    Result := D.AsBoolean
  else
    Result := ADefault;
end;

function TJSONObject.Get(const AName: string; ADefault: TJSONStringType): TJSONStringType;
var
  D: TJSONData;
begin
  D := Find(AName, jtString);
  if D <> nil then
    Result := D.AsString
  else
    Result := ADefault;
end;

function TJSONObject.Get(const AName: string; ADefault: TJSONArray): TJSONArray;
var
  D: TJSONData;
begin
  D := Find(AName, jtArray);
  if D <> nil then
    Result := TJSONArray(D)
  else
    Result := ADefault;
end;

function TJSONObject.Get(const AName: string; ADefault: TJSONObject): TJSONObject;
var
  D: TJSONData;
begin
  D := Find(AName, jtObject);
  if D <> nil then
    Result := TJSONObject(D)
  else
    Result := ADefault;
end;

procedure TJSONObject.Clear;
var
  I: Integer;
begin
  for I := 0 to FMemberCount - 1 do
    FValues[I].Free;
  FMemberCount := 0;
  SetLength(FNames, 0);
  SetLength(FValues, 0);
  SetLength(FBuckets, 0);
  SetLength(FChain, 0);
end;

function TJSONObject.Add(const AName: TJSONStringType; AValue: TJSONData): Integer;
begin
  Result := DoAdd(AName, AValue, False);
end;

function TJSONObject.Add(const AName: TJSONStringType; AValue: Boolean): Integer;
begin
  Result := DoAdd(AName, CreateJSON(AValue));
end;

function TJSONObject.Add(const AName: TJSONStringType; AValue: TJSONFloat): Integer;
begin
  Result := DoAdd(AName, CreateJSON(AValue));
end;

function TJSONObject.Add(const AName, AValue: TJSONStringType): Integer;
begin
  Result := DoAdd(AName, CreateJSON(AValue));
end;

function TJSONObject.Add(const AName: TJSONStringType; AValue: Int64): Integer;
begin
  Result := DoAdd(AName, CreateJSON(AValue));
end;

function TJSONObject.Add(const AName: TJSONStringType; AValue: QWord): Integer;
begin
  Result := DoAdd(AName, CreateJSON(AValue));
end;

function TJSONObject.Add(const AName: TJSONStringType; AValue: Integer): Integer;
begin
  Result := DoAdd(AName, CreateJSON(AValue));
end;

function TJSONObject.Add(const AName: TJSONStringType): Integer;
begin
  Result := DoAdd(AName, CreateJSON);
end;

function TJSONObject.Add(const AName: TJSONStringType; AValue: TJSONArray): Integer;
begin
  Result := DoAdd(AName, TJSONData(AValue), False);
end;

procedure TJSONObject.Delete(Index: Integer);
begin
  MemberCheck(Index);
  FValues[Index].Free;
  MemberRemoveAt(Index);
end;

procedure TJSONObject.Delete(const AName: string);
var
  I: Integer;
begin
  I := IndexOfName(AName);
  if I <> -1 then
    Delete(I);
end;

procedure TJSONObject.Remove(Item: TJSONData);
var
  I: Integer;
begin
  I := IndexOf(Item);
  if I <> -1 then
    Delete(I);
end;

function TJSONObject.Extract(Index: Integer): TJSONData;
var
  I: Integer;
begin
  Result := Items[Index];
  I := IndexOf(Result);
  if I >= 0 then
    MemberRemoveAt(I);
end;

function TJSONObject.Extract(const AName: string): TJSONData;
var
  I: Integer;
begin
  I := IndexOfName(AName);
  if I <> -1 then
    Result := Extract(I)
  else
    Result := nil;
end;

function TJSONObject.GetCount: Integer;
begin
  Result := FMemberCount;
end;

function TJSONObject.GetItem(Index: Integer): TJSONData;
begin
  MemberCheck(Index);
  Result := FValues[Index];
end;

procedure TJSONObject.SetItem(Index: Integer; const AValue: TJSONData);
begin
  MemberCheck(Index);
  FValues[Index].Free;
  FValues[Index] := AValue;
end;

function TJSONObject.GetNameOf(Index: Integer): TJSONStringType;
begin
  MemberCheck(Index);
  Result := FNames[Index];
end;

function TJSONObject.GetElements(const AName: string): TJSONData;
var
  I: Integer;
begin
  Result := nil;
  I := HashIndexOf(AName);
  if I >= 0 then
    Result := FValues[I];
  if Result = nil then
    DoError(SErrNonexistentElement, [AName]);
end;

procedure TJSONObject.SetElements(const AName: string; const AValue: TJSONData);
var
  I: Integer;
begin
  I := HashIndexOf(AName);
  if I = -1 then
    MemberAdd(AName, AValue)
  else
  begin
    FValues[I].Free;
    FValues[I] := AValue;
  end;
end;

function TJSONObject.GetArrays(const AName: string): TJSONArray;
begin
  Result := TJSONArray(CastTo(GetElements(AName), TJSONArray));
end;

function TJSONObject.GetBooleans(const AName: string): Boolean;
begin
  Result := GetElements(AName).AsBoolean;
end;

function TJSONObject.GetFloats(const AName: string): TJSONFloat;
begin
  Result := GetElements(AName).AsFloat;
end;

function TJSONObject.GetIntegers(const AName: string): Integer;
begin
  Result := GetElements(AName).AsInteger;
end;

function TJSONObject.GetIsNull(const AName: string): Boolean;
begin
  Result := GetElements(AName).IsNull;
end;

function TJSONObject.GetObjects(const AName: string): TJSONObject;
begin
  Result := TJSONObject(CastTo(GetElements(AName), TJSONObject));
end;

function TJSONObject.GetStrings(const AName: string): TJSONStringType;
begin
  Result := GetElements(AName).AsString;
end;

function TJSONObject.GetTypes(const AName: string): TJSONType;
begin
  Result := GetElements(AName).JSONType;
end;

function TJSONObject.GetInt64s(const AName: string): Int64;
begin
  Result := GetElements(AName).AsInt64;
end;

function TJSONObject.GetUnicodeStrings(const AName: string): TJSONUnicodeStringType;
begin
  Result := GetElements(AName).AsUnicodeString;
end;

function TJSONObject.GetQWords(AName: string): QWord;
begin
  Result := GetElements(AName).AsQWord;
end;

procedure TJSONObject.SetArrays(const AName: string; const AValue: TJSONArray);
begin
  SetElements(AName, AValue);
end;

procedure TJSONObject.SetBooleans(const AName: string; const AValue: Boolean);
begin
  SetElements(AName, CreateJSON(AValue));
end;

procedure TJSONObject.SetFloats(const AName: string; const AValue: TJSONFloat);
begin
  SetElements(AName, CreateJSON(AValue));
end;

procedure TJSONObject.SetIntegers(const AName: string; const AValue: Integer);
begin
  SetElements(AName, CreateJSON(AValue));
end;

procedure TJSONObject.SetInt64s(const AName: string; const AValue: Int64);
begin
  SetElements(AName, CreateJSON(AValue));
end;

procedure TJSONObject.SetQWords(AName: string; AValue: QWord);
begin
  SetElements(AName, CreateJSON(AValue));
end;

procedure TJSONObject.SetUnicodeStrings(const AName: string; const AValue: TJSONUnicodeStringType);
begin
  SetElements(AName, CreateJSON(TJSONStringType(UTF8Encode(AValue))));
end;

procedure TJSONObject.SetIsNull(const AName: string; const AValue: Boolean);
begin
  if not AValue then
    DoError(SErrCannotSetNotIsNull);
  SetElements(AName, CreateJSON);
end;

procedure TJSONObject.SetObjects(const AName: string; const AValue: TJSONObject);
begin
  SetElements(AName, AValue);
end;

procedure TJSONObject.SetStrings(const AName: string; const AValue: TJSONStringType);
begin
  SetElements(AName, CreateJSON(AValue));
end;

function TJSONObject.DoFindPath(const APath: TJSONStringType; out NotFound: TJSONStringType): TJSONData;
var
  N: TJSONStringType;
  L, P, P2: Integer;
begin
  if APath = '' then
    Exit(Self);
  L := Length(APath);
  P := 1;
  while (P < L) and (APath[P] = '.') do
    Inc(P);
  P2 := P;
  while (P2 <= L) and (APath[P2] <> '.') and (APath[P2] <> '[') do
    Inc(P2);
  N := Copy(APath, P, P2 - P);
  if N = '' then
    Result := Self
  else
  begin
    Result := Find(N);
    if Result = nil then
      { (Free Pascal's: the last character of the rest is left out) }
      NotFound := N + Copy(APath, P2, L - P2)
    else
      Result := Result.DoFindPath(Copy(APath, P2, L - P2 + 1), NotFound);
  end;
end;

procedure TJSONObject.Converterror(From: Boolean);
begin
  if From then
    DoError(SErrCannotConvertFromObject)
  else
    DoError(SErrCannotConvertToObject);
end;

function TJSONObject.GetAsBoolean: Boolean;
begin
  Converterror(True);
  Result := False;
end;

function TJSONObject.GetAsFloat: TJSONFloat;
begin
  Converterror(True);
  Result := 0;
end;

function TJSONObject.GetAsInteger: Integer;
begin
  Converterror(True);
  Result := 0;
end;

function TJSONObject.GetAsInt64: Int64;
begin
  Converterror(True);
  Result := 0;
end;

function TJSONObject.GetAsQWord: QWord;
begin
  Converterror(True);
  Result := 0;
end;

procedure TJSONObject.SetAsInt64(const AValue: Int64);
begin
  Converterror(False);
end;

procedure TJSONObject.SetAsQword(const AValue: QWord);
begin
  Converterror(False);
end;

procedure TJSONObject.SetAsBoolean(const AValue: Boolean);
begin
  Converterror(False);
end;

procedure TJSONObject.SetAsFloat(const AValue: TJSONFloat);
begin
  Converterror(False);
end;

procedure TJSONObject.SetAsInteger(const AValue: Integer);
begin
  Converterror(False);
end;

function TJSONObject.GetAsString: TJSONStringType;
begin
  Converterror(True);
  Result := '';
end;

procedure TJSONObject.SetAsString(const AValue: TJSONStringType);
begin
  Converterror(False);
end;

function TJSONObject.GetValue: TJSONVariant;
begin
  Converterror(True);
  Result := 0;
end;

procedure TJSONObject.SetValue(const AValue: TJSONVariant);
begin
  Converterror(False);
end;

function TJSONObject.GetAsJSON: TJSONStringType;
var
  I: Integer;
  Sep, NameStart, NameEnd, V: TJSONStringType;
begin
  if FCompressedJSON then
    Sep := ','
  else
    Sep := ', ';
  if FUnquotedMemberNames then
  begin
    NameStart := '';
    if FCompressedJSON then
      NameEnd := ':'
    else
      NameEnd := ' : ';
  end
  else
  begin
    NameStart := '"';
    if FCompressedJSON then
      NameEnd := '":'
    else
      NameEnd := '" : ';
  end;
  Result := '';
  for I := 0 to Count - 1 do
  begin
    if Result <> '' then
      Result := Result + Sep;
    if Items[I] <> nil then
      V := Items[I].AsJSON
    else
      V := 'null';
    Result := Result + NameStart + StringToJSONString(Names[I]) + NameEnd + V;
  end;
  if Result <> '' then
  begin
    if FCompressedJSON then
      Result := '{' + Result + '}'
    else
      Result := '{ ' + Result + ' }';
  end
  else
    Result := '{}';
end;

function TJSONObject.DoFormatJSON(Options: TFormatOptions; CurrentIndent, Indent: Integer): TJSONStringType;
var
  I: Integer;
  S, V, NSep, Sep, Ind: TJSONStringType;
  MultiLine, SkipWhiteSpace: Boolean;
begin
  Result := '';
  MultiLine := not (foSingleLineObject in Options);
  SkipWhiteSpace := foSkipWhiteSpace in Options;
  CurrentIndent := CurrentIndent + Indent;
  Ind := IndentString(Options, CurrentIndent);
  if SkipWhiteSpace then
  begin
    if foSkipWhiteSpaceOnlyLeading in Options then
      NSep := ': '
    else
      NSep := ':';
  end
  else
    NSep := ' : ';
  if MultiLine then
    Sep := ',' + sLineBreak + Ind
  else if SkipWhiteSpace then
    Sep := ','
  else
    Sep := ', ';
  for I := 0 to Count - 1 do
  begin
    if I > 0 then
      Result := Result + Sep
    else if MultiLine then
      Result := Result + Ind;
    S := StringToJSONString(Names[I]);
    if not (foDoNotQuoteMembers in Options) then
      S := '"' + S + '"';
    if Items[I] = nil then
      V := 'null'
    else
      V := Items[I].DoFormatJSON(Options, CurrentIndent, Indent);
    Result := Result + S + NSep + V;
  end;
  if Result <> '' then
  begin
    if MultiLine then
      Result := '{' + sLineBreak + Result + sLineBreak + IndentString(Options, CurrentIndent - Indent) + '}'
    else if SkipWhiteSpace then
      Result := '{' + Result + '}'
    else
      Result := '{ ' + Result + ' }';
  end
  else
    Result := '{}';
end;

var
  IT: TJSONInstanceType;

initialization
  for IT := Low(TJSONInstanceType) to High(TJSONInstanceType) do
    InstanceTypes[IT] := BaseInstanceType(IT);
end.
