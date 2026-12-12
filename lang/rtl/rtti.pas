unit Rtti;
{ gxPascal's Rtti: Delphi's extended run-time type information -- TRttiContext and the types it
  gives (TRttiType and its kinds: ordinal, enumeration, float, string, set, record, class,
  interface, pointer, array, dynamic array, procedure, method), their members (TRttiField,
  TRttiProperty, TRttiIndexedProperty, TRttiMethod and its TRttiParameter), their attributes, and
  TValue, a value of any type with its type. Free Pascal's names where its Rtti has them.

  The compiler writes, when a program uses this unit, each named class's and record's members as
  tables (np_RTTIX_<n>: the TNPX* records below), and hidden routines that call each method and
  read and write each property; TypInfo's information (TypeInfo(T)) is the rest. Which members:
  the RTTI directive's, as Delphi's (by default the methods and properties that are public or
  published, and all fields). Written from Delphi's and Free Pascal's documentation. }

{$MODE DELPHI}

interface

uses
  SysUtils, TypInfo;

type
  TRttiObject = class;
  TRttiType = class;
  TRttiMethod = class;
  TRttiField = class;
  TRttiProperty = class;
  TRttiIndexedProperty = class;
  TRttiParameter = class;
  TRttiInstanceType = class;
  TRttiOrdinalType = class;
  TRttiRecordType = class;
  TRttiSetType = class;

  ERtti = class(Exception);
  EInsufficientRtti = class(ERtti);
  EInvocationError = class(ERtti);
  ENonPublicType = class(ERtti);

  TMemberVisibility = (mvPrivate, mvProtected, mvPublic, mvPublished);
  TDispatchKind = (dkStatic, dkVtable, dkDynamic, dkMessage, dkInterface, dkMessageString);
  TCallConv = (ccReg, ccCdecl, ccPascal, ccStdCall, ccSafeCall, ccCppdecl, ccFar16, ccOldFPCCall,
    ccInternProc, ccSysCall, ccSoftFloat, ccMWPascal);
  TRttiStringKind = (skShortString, skAnsiString, skWideString, skUnicodeString);
  TInterfaceType = (itRefCounted, itRaw);

  { a value's data (the value itself, its copy kept here) }
  IValueData = interface
    ['{5A8C1D60-3E57-4F2B-9C0A-7B1D2E3F4A51}']
    procedure ExtractRawData(ABuffer: Pointer);
    procedure ExtractRawDataNoCopy(ABuffer: Pointer);
    function GetDataSize: SizeInt;
    function GetReferenceToRawData: Pointer;
  end;

  { a value of any type, with its type: what a field, a property, a parameter holds }
  TValue = record
  private
    FTypeInfo: PTypeInfo;
    FValueData: IValueData;
    function GetDataSize: SizeInt;
    function GetTypeDataProp: PTypeData;
    function GetTypeKind: TTypeKind;
    function GetIsEmpty: Boolean;
    function NPRef: Pointer;
  public
    class function Empty: TValue; static;
    class procedure Make(ABuffer: Pointer; ATypeInfo: PTypeInfo; out Result: TValue); overload; static;
    class procedure Make(AValue: NativeInt; ATypeInfo: PTypeInfo; out Result: TValue); overload; static;
    class procedure MakeWithoutCopy(ABuffer: Pointer; ATypeInfo: PTypeInfo; out Result: TValue); static;
    class function From<T>(const Value: T): TValue; static;
    class function FromOrdinal(ATypeInfo: PTypeInfo; AValue: Int64): TValue; static;
    class function FromArray(ArrayTypeInfo: PTypeInfo; const Values: array of TValue): TValue; static;
    class function FromVariant(const Value: Variant): TValue; static;
    function IsType<T>: Boolean; overload;
    function IsType(ATypeInfo: PTypeInfo): Boolean; overload;
    function AsType<T>: T;
    function TryAsType<T>(out AResult: T): Boolean;
    function Cast<T>: TValue; overload;
    function Cast(ATypeInfo: PTypeInfo): TValue; overload;
    function TryCast(ATypeInfo: PTypeInfo; out AResult: TValue): Boolean;
    function IsObject: Boolean;
    function IsClass: Boolean;
    function IsOrdinal: Boolean;
    function IsArray: Boolean;
    function IsInstanceOf(AClass: TClass): Boolean;
    function AsObject: TObject;
    function AsClass: TClass;
    function AsOrdinal: Int64;
    function TryAsOrdinal(out AResult: Int64): Boolean;
    function AsInteger: Integer;
    function AsInt64: Int64;
    function AsUInt64: UInt64;
    function AsBoolean: Boolean;
    function AsExtended: Extended;
    function AsCurrency: Currency;
    function AsString: string;
    function AsAnsiString: AnsiString;
    function AsUnicodeString: UnicodeString;
    function AsChar: Char;
    function AsAnsiChar: AnsiChar;
    function AsWideChar: WideChar;
    function AsInterface: IInterface;
    function AsPointer: Pointer;
    function AsVariant: Variant;
    function ToString: string;
    function GetArrayLength: SizeInt;
    function GetArrayElement(AIndex: SizeInt): TValue;
    procedure SetArrayElement(AIndex: SizeInt; const AValue: TValue);
    function GetReferenceToRawData: Pointer;
    procedure ExtractRawData(ABuffer: Pointer);
    procedure ExtractRawDataNoCopy(ABuffer: Pointer);
    class operator Implicit(const AValue: string): TValue;
    class operator Implicit(AValue: Integer): TValue;
    class operator Implicit(AValue: Int64): TValue;
    class operator Implicit(AValue: UInt64): TValue;
    class operator Implicit(AValue: Single): TValue;
    class operator Implicit(AValue: Double): TValue;
    class operator Implicit(AValue: Boolean): TValue;
    class operator Implicit(AValue: TObject): TValue;
    class operator Implicit(AValue: TClass): TValue;
    class operator Implicit(const AValue: IInterface): TValue;
    property Kind: TTypeKind read GetTypeKind;
    property TypeInfo: PTypeInfo read FTypeInfo;
    property TypeData: PTypeData read GetTypeDataProp;
    property IsEmpty: Boolean read GetIsEmpty;
    property DataSize: SizeInt read GetDataSize;
  end;
  PValue = ^TValue;
  TValueArray = TArray<TValue>;

  { what the Rtti unit's objects come from: kept while the program runs }
  TRttiContext = record
  private
    FContextToken: IInterface;
  public
    class function Create: TRttiContext; static;
    procedure Free;
    function GetType(ATypeInfo: Pointer): TRttiType; overload;
    function GetType(AClass: TClass): TRttiType; overload;
    function GetTypes: TArray<TRttiType>;
    function FindType(const AQualifiedName: string): TRttiType;
  end;

  TRttiObject = class
  private
    FAttrs: TArray<TCustomAttribute>;
    FAttrsMade: Boolean;
    FAttrCount: NativeInt;
    FAttrList: Pointer;
  protected
    function GetHandle: Pointer; virtual;
  public
    destructor Destroy; override;
    function GetAttributes: TArray<TCustomAttribute>; virtual;
    function GetAttribute(AAttrClass: TClass): TCustomAttribute; overload;
    function GetAttribute<T: TCustomAttribute>: T; overload;
    function HasAttribute(AAttrClass: TClass): Boolean; overload;
    function HasAttribute<T: TCustomAttribute>: Boolean; overload;
    property Handle: Pointer read GetHandle;
  end;

  TRttiNamedObject = class(TRttiObject)
  protected
    FName: string;
    function GetName: string; virtual;
  public
    property Name: string read GetName;
  end;

  TRttiType = class(TRttiNamedObject)
  private
    FTypeInfo: PTypeInfo;
    FExt: Pointer;
    FFields: TArray<TRttiField>;
    FMethods: TArray<TRttiMethod>;
    FProps: TArray<TRttiProperty>;
    FIndexed: TArray<TRttiIndexedProperty>;
    FMembersMade: Boolean;
    procedure MakeMembers;
    function GetAsInstance: TRttiInstanceType;
    function GetAsOrdinal: TRttiOrdinalType;
    function GetAsRecord: TRttiRecordType;
    function GetAsSet: TRttiSetType;
    function GetQualifiedName: string;
    function GetTypeDataP: PTypeData;
  protected
    function GetName: string; override;
    function GetHandle: Pointer; override;
    function GetIsInstance: Boolean; virtual;
    function GetIsManaged: Boolean; virtual;
    function GetIsOrdinal: Boolean; virtual;
    function GetIsRecord: Boolean; virtual;
    function GetIsSet: Boolean; virtual;
    function GetIsPublicType: Boolean; virtual;
    function GetTypeKind: TTypeKind; virtual;
    function GetTypeSize: Integer; virtual;
    function GetBaseType: TRttiType; virtual;
  public
    constructor Create(ATypeInfo: PTypeInfo);
    destructor Destroy; override;
    function ToString: string; override;
    function GetFields: TArray<TRttiField>; virtual;
    function GetField(const AName: string): TRttiField; virtual;
    function GetDeclaredFields: TArray<TRttiField>; virtual;
    function GetMethods: TArray<TRttiMethod>; overload; virtual;
    function GetMethods(const AName: string): TArray<TRttiMethod>; overload; virtual;
    function GetMethod(const AName: string): TRttiMethod; virtual;
    function GetDeclaredMethods: TArray<TRttiMethod>; virtual;
    function GetProperties: TArray<TRttiProperty>; virtual;
    function GetProperty(const AName: string): TRttiProperty; virtual;
    function GetDeclaredProperties: TArray<TRttiProperty>; virtual;
    function GetIndexedProperties: TArray<TRttiIndexedProperty>; virtual;
    function GetIndexedProperty(const AName: string): TRttiIndexedProperty; virtual;
    function GetDeclaredIndexedProperties: TArray<TRttiIndexedProperty>; virtual;
    property Name: string read GetName;
    property QualifiedName: string read GetQualifiedName;
    property TypeKind: TTypeKind read GetTypeKind;
    property TypeSize: Integer read GetTypeSize;
    property TypeData: PTypeData read GetTypeDataP;
    property IsInstance: Boolean read GetIsInstance;
    property IsManaged: Boolean read GetIsManaged;
    property IsOrdinal: Boolean read GetIsOrdinal;
    property IsRecord: Boolean read GetIsRecord;
    property IsSet: Boolean read GetIsSet;
    property IsPublicType: Boolean read GetIsPublicType;
    property BaseType: TRttiType read GetBaseType;
    property AsInstance: TRttiInstanceType read GetAsInstance;
    property AsOrdinal: TRttiOrdinalType read GetAsOrdinal;
    property AsRecord: TRttiRecordType read GetAsRecord;
    property AsSet: TRttiSetType read GetAsSet;
  end;
  TRttiTypeClass = class of TRttiType;

  TRttiOrdinalType = class(TRttiType)
  private
    function GetOrdType: TOrdType;
    function GetMinValue: Int64;
    function GetMaxValue: Int64;
  protected
    function GetTypeSize: Integer; override;
  public
    property OrdType: TOrdType read GetOrdType;
    property MinValue: Int64 read GetMinValue;
    property MaxValue: Int64 read GetMaxValue;
  end;

  TRttiEnumerationType = class(TRttiOrdinalType)
  private
    function GetUnderlyingType: TRttiType;
  public
    function GetNames: TArray<string>;
    class function GetName<T>(AValue: T): string; static;
    class function GetValue<T>(const AName: string): T; static;
    property UnderlyingType: TRttiType read GetUnderlyingType;
  end;

  TRttiInt64Type = class(TRttiType)
  private
    function GetMinValue: Int64;
    function GetMaxValue: Int64;
    function GetUnsigned: Boolean;
  protected
    function GetTypeSize: Integer; override;
  public
    property MinValue: Int64 read GetMinValue;
    property MaxValue: Int64 read GetMaxValue;
    property Unsigned: Boolean read GetUnsigned;
  end;

  TRttiFloatType = class(TRttiType)
  private
    function GetFloatType: TFloatType;
  protected
    function GetTypeSize: Integer; override;
  public
    property FloatType: TFloatType read GetFloatType;
  end;

  TRttiStringType = class(TRttiType)
  private
    function GetStringKind: TRttiStringKind;
  public
    property StringKind: TRttiStringKind read GetStringKind;
  end;

  TRttiAnsiStringType = class(TRttiStringType)
  private
    function GetCodePage: Word;
  public
    property CodePage: Word read GetCodePage;
  end;

  TRttiSetType = class(TRttiType)
  private
    function GetElementType: TRttiType;
  protected
    function GetTypeSize: Integer; override;
  public
    property ElementType: TRttiType read GetElementType;
  end;

  TRttiPointerType = class(TRttiType)
  private
    function GetReferredType: TRttiType;
  public
    property ReferredType: TRttiType read GetReferredType;
  end;

  TRttiArrayType = class(TRttiType)
  private
    function GetElementType: TRttiType;
    function GetTotalElementCount: Integer;
    function GetDimensionCount: Integer;
    function GetDimension(AIndex: Integer): TRttiType;
  public
    property ElementType: TRttiType read GetElementType;
    property TotalElementCount: Integer read GetTotalElementCount;
    property DimensionCount: Integer read GetDimensionCount;
    property Dimensions[AIndex: Integer]: TRttiType read GetDimension;
  end;

  TRttiDynamicArrayType = class(TRttiType)
  private
    function GetElementType: TRttiType;
    function GetElementSize: Integer;
    function GetDeclaringUnitName: string;
  public
    property ElementType: TRttiType read GetElementType;
    property ElementSize: Integer read GetElementSize;
    property DeclaringUnitName: string read GetDeclaringUnitName;
  end;

  TRttiClassRefType = class(TRttiType)
  private
    function GetInstanceType: TRttiInstanceType;
    function GetMetaclassType: TClass;
  public
    property InstanceType: TRttiInstanceType read GetInstanceType;
    property MetaclassType: TClass read GetMetaclassType;
  end;

  TRttiStructuredType = class(TRttiType)
  end;

  TRttiRecordType = class(TRttiStructuredType)
  private
    function GetManagedFields: TArray<TRttiField>;
  protected
    function GetTypeSize: Integer; override;
  public
    property ManagedFields: TArray<TRttiField> read GetManagedFields;
  end;

  TRttiInstanceType = class(TRttiStructuredType)
  private
    function GetMetaclassType: TClass;
    function GetDeclaringUnitName: string;
    function GetBaseTyped: TRttiInstanceType;
  protected
    function GetIsInstance: Boolean; override;
    function GetTypeSize: Integer; override;
    function GetBaseType: TRttiType; override;
  public
    property MetaclassType: TClass read GetMetaclassType;
    property DeclaringUnitName: string read GetDeclaringUnitName;
    property BaseType: TRttiInstanceType read GetBaseTyped;
  end;

  TRttiInterfaceType = class(TRttiStructuredType)
  private
    function GetGUID: TGUID;
    function GetIntfFlags: TIntfFlags;
    function GetDeclaringUnitName: string;
    function GetBaseTyped: TRttiInterfaceType;
    function GetIntfType: TInterfaceType;
  protected
    function GetBaseType: TRttiType; override;
  public
    property GUID: TGUID read GetGUID;
    property IntfFlags: TIntfFlags read GetIntfFlags;
    property IntfType: TInterfaceType read GetIntfType;
    property DeclaringUnitName: string read GetDeclaringUnitName;
    property BaseType: TRttiInterfaceType read GetBaseTyped;
  end;

  TRttiInvokableType = class(TRttiType)
  private
    FParams: TArray<TRttiParameter>;
    FParamsMade: Boolean;
    function GetReturnType: TRttiType;
    function GetCallingConvention: TCallConv;
  public
    destructor Destroy; override;
    function GetParameters: TArray<TRttiParameter>; virtual;
    function Invoke(const ACallable: TValue; const AArgs: array of TValue): TValue; virtual;
    property ReturnType: TRttiType read GetReturnType;
    property CallingConvention: TCallConv read GetCallingConvention;
  end;

  TRttiMethodType = class(TRttiInvokableType)
  private
    function GetMethodKind: TMethodKind;
  public
    property MethodKind: TMethodKind read GetMethodKind;
  end;

  TRttiProcedureType = class(TRttiInvokableType)
  end;

  { a type's member: a field, a property, a method }
  TRttiMember = class(TRttiNamedObject)
  private
    FParent: TRttiType;
    FVisibility: TMemberVisibility;
  protected
    function GetVisibility: TMemberVisibility; virtual;
  public
    property Parent: TRttiType read FParent;
    property Visibility: TMemberVisibility read GetVisibility;
  end;

  TRttiField = class(TRttiMember)
  private
    FFieldType: PTypeInfo;
    FOffset: Integer;
    function GetFieldType: TRttiType;
  public
    function GetValue(Instance: Pointer): TValue;
    procedure SetValue(Instance: Pointer; const AValue: TValue);
    function ToString: string; override;
    property FieldType: TRttiType read GetFieldType;
    property Offset: Integer read FOffset;
  end;

  TRttiProperty = class(TRttiMember)
  private
    FPropType: PTypeInfo;
    FGetter, FSetter: Pointer;
    FPropInfo: PPropInfo;
    function GetPropertyType: TRttiType;
  protected
    function GetIsReadable: Boolean; virtual;
    function GetIsWritable: Boolean; virtual;
  public
    function GetValue(Instance: Pointer): TValue; virtual;
    procedure SetValue(Instance: Pointer; const AValue: TValue); virtual;
    function ToString: string; override;
    property PropertyType: TRttiType read GetPropertyType;
    property IsReadable: Boolean read GetIsReadable;
    property IsWritable: Boolean read GetIsWritable;
  end;

  { a published property: TypInfo's information too }
  TRttiInstanceProperty = class(TRttiProperty)
  private
    function GetIndex: Integer;
    function GetDefault: Integer;
    function GetNameIndex: SmallInt;
  public
    property PropInfo: PPropInfo read FPropInfo;
    property Index: Integer read GetIndex;
    property Default: Integer read GetDefault;
    property NameIndex: SmallInt read GetNameIndex;
  end;

  { an array property: Items[I] }
  TRttiIndexedProperty = class(TRttiMember)
  private
    FPropType: PTypeInfo;
    FGetter, FSetter: Pointer;
    FIsDefault: Boolean;
    FParams: TArray<TRttiParameter>;
    function GetPropertyType: TRttiType;
    function GetIsReadable: Boolean;
    function GetIsWritable: Boolean;
  public
    destructor Destroy; override;
    function GetValue(Instance: Pointer; const AArgs: array of TValue): TValue;
    procedure SetValue(Instance: Pointer; const AArgs: array of TValue; const AValue: TValue);
    function GetParameters: TArray<TRttiParameter>;
    function ToString: string; override;
    property PropertyType: TRttiType read GetPropertyType;
    property IsReadable: Boolean read GetIsReadable;
    property IsWritable: Boolean read GetIsWritable;
    property IsDefault: Boolean read FIsDefault;
  end;

  TRttiParameter = class(TRttiNamedObject)
  private
    FParamType: PTypeInfo;
    FFlags: TParamFlags;
    function GetParamType: TRttiType;
  public
    function ToString: string; override;
    property ParamType: TRttiType read GetParamType;
    property Flags: TParamFlags read FFlags;
  end;

  TRttiMethod = class(TRttiMember)
  private
    FX: Pointer;
    FParams: TArray<TRttiParameter>;
    function GetMethodKind: TMethodKind;
    function GetReturnType: TRttiType;
    function GetCodeAddress: Pointer;
    function GetIsConstructor: Boolean;
    function GetIsDestructor: Boolean;
    function GetIsClassMethod: Boolean;
    function GetIsStatic: Boolean;
    function GetDispatchKind: TDispatchKind;
    function GetVirtualIndex: SmallInt;
    function GetCallingConvention: TCallConv;
    function GetHasExtendedInfo: Boolean;
  public
    destructor Destroy; override;
    function GetParameters: TArray<TRttiParameter>;
    function Invoke(Instance: TObject; const Args: array of TValue): TValue; overload;
    function Invoke(Instance: TClass; const Args: array of TValue): TValue; overload;
    function Invoke(Instance: TValue; const Args: array of TValue): TValue; overload;
    function ToString: string; override;
    property MethodKind: TMethodKind read GetMethodKind;
    property ReturnType: TRttiType read GetReturnType;
    property CodeAddress: Pointer read GetCodeAddress;
    property IsConstructor: Boolean read GetIsConstructor;
    property IsDestructor: Boolean read GetIsDestructor;
    property IsClassMethod: Boolean read GetIsClassMethod;
    property IsStatic: Boolean read GetIsStatic;
    property DispatchKind: TDispatchKind read GetDispatchKind;
    property VirtualIndex: SmallInt read GetVirtualIndex;
    property CallingConvention: TCallConv read GetCallingConvention;
    property HasExtendedInfo: Boolean read GetHasExtendedInfo;
  end;

{ A value's type is managed: strings, interfaces, dynamic arrays, Variants, records and arrays holding them }
function IsManaged(TypeInfo: PTypeInfo): Boolean;

{ Free Pascal's: a routine's call by its address, the arguments' types its own }
function Invoke(ACodeAddress: Pointer; const AArgs: TValueArray; ACallConv: TCallConv;
  AResultType: PTypeInfo; AIsStatic: Boolean; AIsConstructor: Boolean): TValue;

implementation

uses
  Variants;

{ ------------------------------------------------------------------------------------------- }
{ The compiler's tables (emit.c's i_rttix): lists of pointer-sized words }

type
  PNPXAttr = ^TNPXAttr;
  TNPXAttr = record
    AttrType: PTypeInfo;
    Make: Pointer;
  end;
  TNPXAttrs = array[0..65535] of TNPXAttr;
  PNPXAttrs = ^TNPXAttrs;

  TNPXField = record
    Name: PAnsiChar;
    FieldType: PTypeInfo;
    Offset: NativeInt;
    Visibility: NativeInt;
    AttrCount: NativeInt;
    Attrs: PNPXAttrs;
  end;
  TNPXFields = array[0..65535] of TNPXField;
  PNPXFields = ^TNPXFields;

  TNPXParam = record
    Name: PAnsiChar;
    ParamType: PTypeInfo;
    Flags: NativeInt;
    AttrCount: NativeInt;
    Attrs: PNPXAttrs;
  end;
  PNPXParam = ^TNPXParam;
  TNPXParams = array[0..255] of TNPXParam;
  PNPXParams = ^TNPXParams;

  TNPXMethod = record
    Name: PAnsiChar;
    Code: Pointer;
    Call: Pointer;
    Kind: NativeInt;
    Visibility: NativeInt;
    Flags: NativeInt;
    VirtualIndex: NativeInt;
    ResultType: PTypeInfo;
    ParamCount: NativeInt;
    Params: PNPXParams;
    AttrCount: NativeInt;
    Attrs: PNPXAttrs;
  end;
  PNPXMethod = ^TNPXMethod;
  TNPXMethods = array[0..65535] of TNPXMethod;
  PNPXMethods = ^TNPXMethods;

  TNPXProp = record
    Name: PAnsiChar;
    PropType: PTypeInfo;
    Getter: Pointer;
    Setter: Pointer;
    Visibility: NativeInt;
    Flags: NativeInt;
    Index: NativeInt;
    ParamCount: NativeInt;
    Params: PNPXParams;
    AttrCount: NativeInt;
    Attrs: PNPXAttrs;
  end;
  TNPXProps = array[0..65535] of TNPXProp;
  PNPXProps = ^TNPXProps;

  TNPXType = record
    TypeInfo: PTypeInfo;
    Fini: Pointer;
    Ref: Pointer;
    Size: NativeInt;
    FieldCount: NativeInt;
    Fields: PNPXFields;
    MethodCount: NativeInt;
    Methods: PNPXMethods;
    PropCount: NativeInt;
    Props: PNPXProps;
    AttrCount: NativeInt;
    Attrs: PNPXAttrs;
  end;
  PNPXType = ^TNPXType;
  TNPXList = array[0..1 shl 20] of PNPXType;
  PNPXList = ^TNPXList;

  TNPCall = procedure(I: Pointer; A: PNPRttiArgs; R: Pointer);
  TNPOp = procedure(P: Pointer);
  TNPMake = function: TObject;

const
  { TNPXMethod.Flags }
  mfStatic = 1;
  mfVirtual = 2;
  mfAbstract = 4;
  mfClass = 8;
  mfRecordCtor = 16;
  { TNPXProp.Flags }
  pfClassProp = 1;
  pfDefault = 2;

function np_rttix: PNPXList; external;
procedure np_rtti_sref(P: Pointer); external;
procedure np_rtti_sfree(P: Pointer); external;
procedure np_rtti_iref(P: Pointer); external;
procedure np_rtti_ifree(P: Pointer); external;
procedure np_rtti_dref(P: Pointer); external;
procedure np_rtti_dfree(P: Pointer; ElSize: Int64; Ops: Pointer); external;
procedure np_rtti_dsetlength(P: Pointer; N: Int64; ElSize: Int64; Ops: Pointer); external;
function np_rtti_dlength(A: Pointer): Int64; external;
function np_rtti_ops(Which: LongInt): Pointer; external;

const
  SErrInvalidTypecast = 'Invalid class typecast';
  SErrNoRtti = 'No extended run-time type information for %s';
  SErrNotCallable = '%s cannot be called through Rtti';
  SErrArgCount = 'Invalid number of parameters';
  SErrReadOnly = 'The property %s cannot be written';
  SErrWriteOnly = 'The property %s cannot be read';
  SErrNoInstance = 'The method %s needs an instance';

{ ------------------------------------------------------------------------------------------- }
{ The types' tables, by their PTypeInfo }

var
  GExt: array of PNPXType;     { open addressing, by the PTypeInfo's address }
  GExtMade: Boolean;

function HashPtr(P: Pointer; Mask: NativeInt): NativeInt;
begin
  Result := NativeInt((NativeUInt(P) shr 4) * 2654435761) and Mask;
end;

procedure MakeExt;
var
  L: PNPXList;
  N, Size, I, H: NativeInt;
begin
  GExtMade := True;
  L := np_rttix;
  N := 0;
  while L^[N] <> nil do
    Inc(N);
  Size := 64;
  while Size < N * 2 do
    Size := Size * 2;
  SetLength(GExt, Size);
  for I := 0 to N - 1 do
  begin
    H := HashPtr(L^[I]^.TypeInfo, Size - 1);
    while GExt[H] <> nil do
      H := (H + 1) and (Size - 1);
    GExt[H] := L^[I];
  end;
end;

function ExtOf(TI: PTypeInfo): PNPXType;
var
  H, Mask: NativeInt;
begin
  Result := nil;
  if TI = nil then
    Exit;
  if not GExtMade then
    MakeExt;
  Mask := Length(GExt) - 1;
  H := HashPtr(TI, Mask);
  while GExt[H] <> nil do
  begin
    if GExt[H]^.TypeInfo = TI then
      Exit(GExt[H]);
    H := (H + 1) and Mask;
  end;
end;

{ ------------------------------------------------------------------------------------------- }
{ Values by their type: size, reference, release }

function ValueSize(TI: PTypeInfo): SizeInt; forward;

{ (A12) an ordinal held wider (Size bytes at P) as a TI's value: its low bytes -- on a big-endian CPU (m68k) its last }
function OrdAt(P: Pointer; Size: SizeInt; TI: PTypeInfo): Pointer;
var
  N: SizeInt;
begin
  Result := P;
{$IFDEF ENDIAN_BIG}
  N := ValueSize(TI);
  if (N > 0) and (N < Size) then
    Result := Pointer(PtrUInt(P) + PtrUInt(Size - N));
{$ENDIF}
end;

function ValueSize(TI: PTypeInfo): SizeInt;
var
  TD: PTypeData;
  X: PNPXType;
begin
  Result := 0;
  if TI = nil then
    Exit;
  TD := GetTypeData(TI);
  case TI^.Kind of
    tkInteger, tkChar, tkEnumeration, tkBool, tkWChar:
      case TD^.OrdType of
        otSByte, otUByte: Result := 1;
        otSWord, otUWord: Result := 2;
        otSLong, otULong: Result := 4;
      else
        Result := 8;
      end;
    tkInt64, tkQWord: Result := 8;
    tkFloat:
      if TD^.FloatType = ftSingle then
        Result := 4
      else
        Result := 8;
    tkSet: Result := 32; { a set's value: 32 bytes (SizeOf may say fewer, Free Pascal's) }
    tkSString: Result := TD^.MaxLength + 1;
    tkAString, tkLString, tkWString, tkUString, tkClass, tkClassRef, tkPointer, tkDynArray, tkProcVar:
      Result := SizeOf(Pointer);
    tkMethod, tkInterface: Result := 2 * SizeOf(Pointer);
    tkVariant: Result := SizeOf(Variant);
    tkArray:
      begin
        Result := TD^.ArrayData.Size;
        X := ExtOf(TI);
        if (Result = 0) and (X <> nil) then
          Result := X^.Size;
      end;
  else
    begin
      X := ExtOf(TI);
      if X <> nil then
        Result := X^.Size
      else if TI^.Kind = tkRecord then
        Result := TD^.RecSize;
    end;
  end;
end;

function IsManaged(TypeInfo: PTypeInfo): Boolean;
var
  X: PNPXType;
begin
  Result := False;
  if TypeInfo = nil then
    Exit;
  case TypeInfo^.Kind of
    tkAString, tkLString, tkWString, tkUString, tkInterface, tkDynArray, tkVariant:
      Result := True;
    tkArray:
      Result := IsManaged(GetTypeData(TypeInfo)^.ArrayData.ElType);
    tkRecord, tkObject:
      begin
        X := ExtOf(TypeInfo);
        Result := ((X <> nil) and (X^.Fini <> nil)) or (GetTypeData(TypeInfo)^.TotalFieldCount > 0);
      end;
  end;
end;

{ What a dynamic array's elements need (np_dfree's), nil when nothing }
function ElOps(ElType: PTypeInfo): Pointer;
var
  X: PNPXType;
begin
  Result := nil;
  if (ElType = nil) or not IsManaged(ElType) then
    Exit;
  case ElType^.Kind of
    tkAString, tkLString, tkWString, tkUString: Result := np_rtti_ops(0);
    tkInterface: Result := np_rtti_ops(1);
  else
    begin
      X := ExtOf(ElType);
      if (X <> nil) and (X^.Fini <> nil) then
        Result := @X^.Fini
      else
        raise EInsufficientRtti.CreateFmt(SErrNoRtti, [string(ElType^.Name)]);
    end;
  end;
end;

{ A reference more for the value at P (just copied there byte by byte) }
procedure ValueRef(TI: PTypeInfo; P: Pointer);
var
  X: PNPXType;
  TD: PTypeData;
  I, ES: SizeInt;
begin
  if (TI = nil) or (P = nil) then
    Exit;
  case TI^.Kind of
    tkAString, tkLString, tkWString, tkUString: np_rtti_sref(P);
    tkInterface: np_rtti_iref(P);
    tkDynArray: np_rtti_dref(P);
    tkArray:
      begin
        TD := GetTypeData(TI);
        if IsManaged(TD^.ArrayData.ElType) and (TD^.ArrayData.ElCount > 0) then
        begin
          ES := TD^.ArrayData.Size div TD^.ArrayData.ElCount;
          for I := 0 to TD^.ArrayData.ElCount - 1 do
            ValueRef(TD^.ArrayData.ElType, PByte(P) + I * ES);
        end;
      end;
    tkRecord, tkObject, tkVariant:
      begin
        X := ExtOf(TI);
        if (X <> nil) and (X^.Ref <> nil) then
          TNPOp(X^.Ref)(P)
        else if IsManaged(TI) then
          raise EInsufficientRtti.CreateFmt(SErrNoRtti, [string(TI^.Name)]);
      end;
  end;
end;

{ The value at P released (its place left empty) }
procedure ValueFini(TI: PTypeInfo; P: Pointer);
var
  X: PNPXType;
  TD: PTypeData;
  I, ES: SizeInt;
begin
  if (TI = nil) or (P = nil) then
    Exit;
  case TI^.Kind of
    tkAString, tkLString, tkWString, tkUString: np_rtti_sfree(P);
    tkInterface: np_rtti_ifree(P);
    tkDynArray:
      begin
        TD := GetTypeData(TI);
        np_rtti_dfree(P, TD^.elSize, ElOps(TD^.ElType2));
      end;
    tkArray:
      begin
        TD := GetTypeData(TI);
        if IsManaged(TD^.ArrayData.ElType) and (TD^.ArrayData.ElCount > 0) then
        begin
          ES := TD^.ArrayData.Size div TD^.ArrayData.ElCount;
          for I := 0 to TD^.ArrayData.ElCount - 1 do
            ValueFini(TD^.ArrayData.ElType, PByte(P) + I * ES);
        end;
      end;
    tkRecord, tkObject, tkVariant:
      begin
        X := ExtOf(TI);
        if (X <> nil) and (X^.Fini <> nil) then
          TNPOp(X^.Fini)(P);
      end;
  end;
end;

{ Dst := Src (Dst holding a value of the type, released first) }
procedure ValueAssign(TI: PTypeInfo; Dst, Src: Pointer);
var
  N: SizeInt;
begin
  if Dst = Src then
    Exit;
  N := ValueSize(TI);
  if IsManaged(TI) then
  begin
    ValueRef(TI, Src);
    ValueFini(TI, Dst);
  end;
  Move(Src^, Dst^, N);
end;

{ ------------------------------------------------------------------------------------------- }
{ A value's data: its own copy, released with it }

type
  TNPValueData = class(TInterfacedObject, IValueData)
  private
    FTI: PTypeInfo;
    FSize: SizeInt;
    FData: Pointer;
  public
    { a copy of the value at Src (nil: an empty one, zeros) }
    constructor Create(ATypeInfo: PTypeInfo; Src: Pointer; NoCopy: Boolean = False);
    destructor Destroy; override;
    procedure ExtractRawData(ABuffer: Pointer);
    procedure ExtractRawDataNoCopy(ABuffer: Pointer);
    function GetDataSize: SizeInt;
    function GetReferenceToRawData: Pointer;
  end;

  { a value From<T> made: the compiler copies and releases it }
  TNPValueOf<T> = class(TInterfacedObject, IValueData)
  private
    FValue: T;
  public
    procedure ExtractRawData(ABuffer: Pointer);
    procedure ExtractRawDataNoCopy(ABuffer: Pointer);
    function GetDataSize: SizeInt;
    function GetReferenceToRawData: Pointer;
  end;

constructor TNPValueData.Create(ATypeInfo: PTypeInfo; Src: Pointer; NoCopy: Boolean);
begin
  inherited Create;
  FTI := ATypeInfo;
  FSize := ValueSize(ATypeInfo);
  GetMem(FData, FSize + 8);
  FillChar(FData^, FSize + 8, 0);
  if Src <> nil then
  begin
    Move(Src^, FData^, FSize);
    if not NoCopy then
      ValueRef(FTI, FData);
  end;
end;

destructor TNPValueData.Destroy;
begin
  ValueFini(FTI, FData);
  FreeMem(FData);
  inherited Destroy;
end;

procedure TNPValueData.ExtractRawData(ABuffer: Pointer);
begin
  Move(FData^, ABuffer^, FSize);
  ValueRef(FTI, ABuffer);
end;

procedure TNPValueData.ExtractRawDataNoCopy(ABuffer: Pointer);
begin
  Move(FData^, ABuffer^, FSize);
end;

function TNPValueData.GetDataSize: SizeInt;
begin
  Result := FSize;
end;

function TNPValueData.GetReferenceToRawData: Pointer;
begin
  Result := FData;
end;

procedure TNPValueOf<T>.ExtractRawData(ABuffer: Pointer);
begin
  FillChar(ABuffer^, SizeOf(T), 0);
  T(ABuffer^) := FValue;
end;

procedure TNPValueOf<T>.ExtractRawDataNoCopy(ABuffer: Pointer);
begin
  Move(FValue, ABuffer^, SizeOf(T));
end;

function TNPValueOf<T>.GetDataSize: SizeInt;
begin
  Result := SizeOf(T);
end;

function TNPValueOf<T>.GetReferenceToRawData: Pointer;
begin
  Result := @FValue;
end;

type
  PNPString = ^AnsiString;

{ A UTF-16 unit's character as UTF-8 text }
function NPCharText(C: Word): string;
begin
  if C < $80 then
    Result := Chr(C)
  else if C < $800 then
    Result := Chr($C0 or (C shr 6)) + Chr($80 or (C and $3F))
  else
    Result := Chr($E0 or (C shr 12)) + Chr($80 or ((C shr 6) and $3F)) + Chr($80 or (C and $3F));
end;

function NPTypeInfoOf<T>: PTypeInfo;
begin
  Result := System.TypeInfo(T);
end;

{ ------------------------------------------------------------------------------------------- }
{ TValue }

class function TValue.Empty: TValue;
begin
  Result.FTypeInfo := nil;
  Result.FValueData := nil;
end;

class procedure TValue.Make(ABuffer: Pointer; ATypeInfo: PTypeInfo; out Result: TValue);
begin
  Result.FTypeInfo := ATypeInfo;
  if ATypeInfo = nil then
    Result.FValueData := nil
  else
    Result.FValueData := TNPValueData.Create(ATypeInfo, ABuffer);
end;

class procedure TValue.Make(AValue: NativeInt; ATypeInfo: PTypeInfo; out Result: TValue);
begin
  TValue.Make(OrdAt(@AValue, SizeOf(AValue), ATypeInfo), ATypeInfo, Result);
end;

class procedure TValue.MakeWithoutCopy(ABuffer: Pointer; ATypeInfo: PTypeInfo; out Result: TValue);
begin
  Result.FTypeInfo := ATypeInfo;
  if ATypeInfo = nil then
    Result.FValueData := nil
  else
    Result.FValueData := TNPValueData.Create(ATypeInfo, ABuffer, True);
end;

class function TValue.From<T>(const Value: T): TValue;
var
  D: TNPValueOf<T>;
begin
  D := TNPValueOf<T>.Create;
  D.FValue := Value;
  Result.FTypeInfo := NPTypeInfoOf<T>;
  Result.FValueData := D;
end;

class function TValue.FromOrdinal(ATypeInfo: PTypeInfo; AValue: Int64): TValue;
begin
  if (ATypeInfo = nil) or not (ATypeInfo^.Kind in [tkInteger, tkChar, tkEnumeration, tkBool, tkWChar, tkInt64, tkQWord]) then
    raise EInvalidCast.Create(SErrInvalidTypecast);
  TValue.Make(OrdAt(@AValue, SizeOf(AValue), ATypeInfo), ATypeInfo, Result);
end;

class function TValue.FromArray(ArrayTypeInfo: PTypeInfo; const Values: array of TValue): TValue;
var
  I: Integer;
begin
  if (ArrayTypeInfo = nil) or not (ArrayTypeInfo^.Kind in [tkArray, tkDynArray]) then
    raise EInvalidCast.Create(SErrInvalidTypecast);
  TValue.Make(nil, ArrayTypeInfo, Result);
  if ArrayTypeInfo^.Kind = tkDynArray then
    np_rtti_dsetlength(Result.NPRef, Length(Values), GetTypeData(ArrayTypeInfo)^.elSize, ElOps(GetTypeData(ArrayTypeInfo)^.ElType2));
  for I := 0 to High(Values) do
    Result.SetArrayElement(I, Values[I]);
end;

class function TValue.FromVariant(const Value: Variant): TValue;
begin
  case VarType(Value) of
    varEmpty, varNull: Result := TValue.Empty;
    varSmallint, varInteger, varShortInt, varByte, varWord: Result := TValue.From<Integer>(Value);
    varLongWord, varInt64: Result := TValue.From<Int64>(Value);
    varUInt64: Result := TValue.From<UInt64>(Value);
    varSingle, varDouble, varCurrency, varDate: Result := TValue.From<Double>(Value);
    varBoolean: Result := TValue.From<Boolean>(Value);
    varString, varOleStr, varUString: Result := TValue.From<string>(Value);
  else
    Result := TValue.From<Variant>(Value);
  end;
end;

function TValue.NPRef: Pointer;
begin
  if FValueData = nil then
    Result := nil
  else
    Result := FValueData.GetReferenceToRawData;
end;

function TValue.GetDataSize: SizeInt;
begin
  if FValueData = nil then
    Result := 0
  else
    Result := FValueData.GetDataSize;
end;

function TValue.GetTypeDataProp: PTypeData;
begin
  if FTypeInfo = nil then
    Result := nil
  else
    Result := GetTypeData(FTypeInfo);
end;

function TValue.GetTypeKind: TTypeKind;
begin
  if FTypeInfo = nil then
    Result := tkUnknown
  else
    Result := FTypeInfo^.Kind;
end;

function TValue.GetIsEmpty: Boolean;
begin
  if FTypeInfo = nil then
    Exit(True);
  case Kind of
    tkClass, tkClassRef, tkPointer, tkProcVar: Result := PPointer(NPRef)^ = nil;
    tkInterface: Result := PPointer(NPRef)^ = nil;
    tkDynArray: Result := PPointer(NPRef)^ = nil;
  else
    Result := False;
  end;
end;

function TValue.IsType<T>: Boolean;
begin
  Result := IsType(NPTypeInfoOf<T>);
end;

function TValue.IsType(ATypeInfo: PTypeInfo): Boolean;
var
  V: TValue;
begin
  Result := TryCast(ATypeInfo, V);
end;

function TValue.AsType<T>: T;
begin
  if not TryAsType<T>(Result) then
    raise EInvalidCast.Create(SErrInvalidTypecast);
end;

function TValue.TryAsType<T>(out AResult: T): Boolean;
var
  V: TValue;
begin
  Result := TryCast(NPTypeInfoOf<T>, V);
  if Result then
  begin
    if V.FValueData = nil then
    begin
      AResult := Default(T);
      Exit;
    end;
    AResult := T(V.FValueData.GetReferenceToRawData^);
  end;
end;

function TValue.Cast<T>: TValue;
begin
  Result := Cast(NPTypeInfoOf<T>);
end;

function TValue.Cast(ATypeInfo: PTypeInfo): TValue;
begin
  if not TryCast(ATypeInfo, Result) then
    raise EInvalidCast.Create(SErrInvalidTypecast);
end;

function IsOrdKind(K: TTypeKind): Boolean;
begin
  Result := K in [tkInteger, tkChar, tkEnumeration, tkBool, tkWChar, tkInt64, tkQWord];
end;

function IsStrKind(K: TTypeKind): Boolean;
begin
  Result := K in [tkSString, tkAString, tkLString, tkWString, tkUString];
end;

function TValue.TryCast(ATypeInfo: PTypeInfo; out AResult: TValue): Boolean;
var
  K: TTypeKind;
  O: TObject;
  C: TClass;
  I64: Int64;
  D: Double;
  S: string;
  SS: ShortString;
  F: Single;
begin
  Result := True;
  if (ATypeInfo = nil) or (ATypeInfo = FTypeInfo) then
  begin
    AResult := Self;
    if ATypeInfo = nil then
      Result := IsEmpty;
    Exit;
  end;
  K := ATypeInfo^.Kind;
  if FTypeInfo = nil then
  begin
    { empty: the type's zero (nil) }
    TValue.Make(nil, ATypeInfo, AResult);
    Exit;
  end;
  if IsOrdKind(Kind) and IsOrdKind(K) then
  begin
    if (K in [tkEnumeration, tkBool]) <> (Kind in [tkEnumeration, tkBool]) then
      Exit(False);
    if (K in [tkChar, tkWChar]) <> (Kind in [tkChar, tkWChar]) then
      Exit(False);
    if (K = tkEnumeration) and (Kind = tkEnumeration) and (GetTypeData(ATypeInfo)^.BaseType <> GetTypeData(FTypeInfo)^.BaseType) then
      Exit(False);
    I64 := AsOrdinal;
    TValue.Make(OrdAt(@I64, SizeOf(I64), ATypeInfo), ATypeInfo, AResult);
    Exit;
  end;
  if K = tkFloat then
  begin
    if Kind = tkFloat then
      D := AsExtended
    else if Kind in [tkInteger, tkInt64, tkQWord] then
      D := AsInt64
    else
      Exit(False);
    if GetTypeData(ATypeInfo)^.FloatType = ftSingle then
    begin
      F := D;
      TValue.Make(@F, ATypeInfo, AResult);
    end
    else
      TValue.Make(@D, ATypeInfo, AResult);
    Exit;
  end;
  if IsStrKind(K) and (IsStrKind(Kind) or (Kind in [tkChar, tkWChar])) then
  begin
    S := AsString;
    if K = tkSString then
    begin
      SS := S;
      TValue.Make(@SS, ATypeInfo, AResult);
    end
    else
      TValue.Make(@S, ATypeInfo, AResult);
    Exit;
  end;
  if (K = tkClass) and (Kind = tkClass) then
  begin
    O := AsObject;
    if (O <> nil) and not O.InheritsFrom(GetTypeData(ATypeInfo)^.ClassType) then
      Exit(False);
    TValue.Make(@O, ATypeInfo, AResult);
    Exit;
  end;
  if (K = tkClassRef) and (Kind = tkClassRef) then
  begin
    C := AsClass;
    if (C <> nil) and (GetTypeData(ATypeInfo)^.InstanceType <> nil) and
      not C.InheritsFrom(GetTypeData(GetTypeData(ATypeInfo)^.InstanceType)^.ClassType) then
      Exit(False);
    TValue.Make(@C, ATypeInfo, AResult);
    Exit;
  end;
  if (K = tkPointer) and (Kind in [tkPointer, tkClass, tkClassRef]) then
  begin
    TValue.Make(NPRef, ATypeInfo, AResult);
    Exit;
  end;
  if (K = tkInterface) and (Kind = tkInterface) and (ATypeInfo = System.TypeInfo(IInterface)) then
  begin
    TValue.Make(NPRef, ATypeInfo, AResult);
    Exit;
  end;
  if K = tkVariant then
  begin
    AResult := TValue.From<Variant>(AsVariant);
    Exit;
  end;
  if (Kind = tkVariant) then
  begin
    Result := TValue.FromVariant(AsVariant).TryCast(ATypeInfo, AResult);
    Exit;
  end;
  Result := False;
end;

{ (an empty value is an object's, a class's and an ordinal's, as Delphi and Free Pascal say) }
function TValue.IsObject: Boolean;
begin
  Result := (FTypeInfo = nil) or (Kind = tkClass);
end;

function TValue.IsClass: Boolean;
begin
  Result := (FTypeInfo = nil) or (Kind = tkClassRef);
end;

function TValue.IsOrdinal: Boolean;
begin
  Result := (FTypeInfo = nil) or IsOrdKind(Kind) or ((Kind in [tkPointer, tkClass, tkClassRef]) and (PPointer(NPRef)^ = nil));
end;

function TValue.IsArray: Boolean;
begin
  Result := Kind in [tkArray, tkDynArray];
end;

function TValue.IsInstanceOf(AClass: TClass): Boolean;
begin
  Result := (Kind = tkClass) and (AsObject <> nil) and AsObject.InheritsFrom(AClass);
end;

function TValue.AsObject: TObject;
begin
  if Kind = tkClass then
    Result := TObject(PPointer(NPRef)^)
  else if FTypeInfo = nil then
    Result := nil
  else
    raise EInvalidCast.Create(SErrInvalidTypecast);
end;

function TValue.AsClass: TClass;
begin
  if Kind = tkClassRef then
    Result := TClass(PPointer(NPRef)^)
  else if FTypeInfo = nil then
    Result := nil
  else
    raise EInvalidCast.Create(SErrInvalidTypecast);
end;

function TValue.TryAsOrdinal(out AResult: Int64): Boolean;
var
  P: Pointer;
begin
  Result := IsOrdinal;
  if not Result then
    Exit;
  if not IsOrdKind(Kind) then
  begin
    { empty, nil }
    AResult := 0;
    Exit;
  end;
  P := NPRef;
  case Kind of
    tkInt64, tkQWord: AResult := PInt64(P)^;
  else
    case TypeData^.OrdType of
      otSByte: AResult := PShortInt(P)^;
      otUByte: AResult := PByte(P)^;
      otSWord: AResult := PSmallInt(P)^;
      otUWord: AResult := PWord(P)^;
      otSLong: AResult := PLongInt(P)^;
      otULong: AResult := PLongWord(P)^;
    else
      AResult := PInt64(P)^;
    end;
  end;
end;

function TValue.AsOrdinal: Int64;
begin
  if not TryAsOrdinal(Result) then
    raise EInvalidCast.Create(SErrInvalidTypecast);
end;

function TValue.AsInteger: Integer;
begin
  if not (Kind in [tkInteger, tkInt64, tkQWord]) then
    raise EInvalidCast.Create(SErrInvalidTypecast);
  Result := Integer(AsOrdinal);
end;

function TValue.AsInt64: Int64;
begin
  if Kind in [tkInteger, tkInt64, tkQWord] then
    Result := AsOrdinal
  else if (Kind = tkFloat) and (TypeData^.FloatType = ftComp) then
    Result := Trunc(PDouble(NPRef)^)
  else
    raise EInvalidCast.Create(SErrInvalidTypecast);
end;

function TValue.AsUInt64: UInt64;
begin
  Result := UInt64(AsInt64);
end;

function TValue.AsBoolean: Boolean;
begin
  if Kind <> tkBool then
    raise EInvalidCast.Create(SErrInvalidTypecast);
  Result := AsOrdinal <> 0;
end;

function TValue.AsExtended: Extended;
begin
  case Kind of
    tkFloat:
      if TypeData^.FloatType = ftSingle then
        Result := PSingle(NPRef)^
      else
        Result := PDouble(NPRef)^;
    tkInteger, tkInt64, tkQWord:
      Result := AsInt64;
  else
    raise EInvalidCast.Create(SErrInvalidTypecast);
  end;
end;

function TValue.AsCurrency: Currency;
begin
  Result := AsExtended;
end;

function TValue.AsString: string;
begin
  case Kind of
    tkSString: Result := PShortString(NPRef)^;
    tkAString, tkLString, tkWString, tkUString: Result := PNPString(NPRef)^;
    tkChar: Result := PChar(NPRef)^;
    tkWChar: Result := NPCharText(Ord(PWideChar(NPRef)^));
    tkUnknown: Result := '';
  else
    raise EInvalidCast.Create(SErrInvalidTypecast);
  end;
end;

function TValue.AsAnsiString: AnsiString;
begin
  Result := AsString;
end;

function TValue.AsUnicodeString: UnicodeString;
begin
  Result := AsString;
end;

function TValue.AsChar: Char;
begin
  if Kind <> tkChar then
    raise EInvalidCast.Create(SErrInvalidTypecast);
  Result := PChar(NPRef)^;
end;

function TValue.AsAnsiChar: AnsiChar;
begin
  Result := AsChar;
end;

function TValue.AsWideChar: WideChar;
begin
  if Kind = tkWChar then
    Result := PWideChar(NPRef)^
  else if Kind = tkChar then
    Result := WideChar(Ord(PChar(NPRef)^))
  else
    raise EInvalidCast.Create(SErrInvalidTypecast);
end;

function TValue.AsInterface: IInterface;
begin
  if Kind = tkInterface then
    Result := IInterface(NPRef^)
  else if (Kind in [tkClass, tkClassRef, tkUnknown]) and ((FTypeInfo = nil) or (PPointer(NPRef)^ = nil)) then
    Result := nil
  else
    raise EInvalidCast.Create(SErrInvalidTypecast);
end;

function TValue.AsPointer: Pointer;
begin
  if Kind in [tkPointer, tkClass, tkClassRef, tkProcVar, tkDynArray, tkAString, tkUString] then
    Result := PPointer(NPRef)^
  else if FTypeInfo = nil then
    Result := nil
  else
    raise EInvalidCast.Create(SErrInvalidTypecast);
end;

function TValue.AsVariant: Variant;
begin
  case Kind of
    tkUnknown: Result := Unassigned;
    tkInteger, tkChar, tkWChar, tkEnumeration: Result := AsOrdinal;
    tkInt64: Result := AsInt64;
    tkQWord: Result := AsUInt64;
    tkBool: Result := AsBoolean;
    tkFloat: Result := Double(AsExtended);
    tkSString, tkAString, tkLString, tkWString, tkUString: Result := AsString;
    tkVariant: Result := Variant(NPRef^);
    tkInterface: Result := AsInterface;
  else
    raise EInvalidCast.Create(SErrInvalidTypecast);
  end;
end;

function TValue.ToString: string;
var
  O: TObject;
begin
  case Kind of
    tkUnknown: Result := '(empty)';
    tkSString, tkAString, tkLString, tkWString, tkUString: Result := AsString;
    tkInteger: Result := IntToStr(AsInteger);
    tkInt64: Result := IntToStr(AsInt64);
    tkQWord: Result := UIntToStr(AsUInt64);
    tkBool: Result := BoolToStr(AsBoolean, True);
    tkEnumeration: Result := GetEnumName(FTypeInfo, Integer(AsOrdinal));
    tkChar: Result := AsChar;
    tkWChar: Result := AsString;
    tkFloat: Result := FloatToStr(AsExtended);
    tkSet: Result := SetToString(FTypeInfo, NPRef, True);
    tkPointer: Result := '(pointer @ ' + HexStr(PtrUInt(PPointer(NPRef)^), 16) + ')';
    tkInterface: Result := '(interface @ ' + HexStr(PtrUInt(PPointer(NPRef)^), 16) + ')';
    tkClass:
      begin
        O := AsObject;
        if O = nil then
          Result := '(nil)'
        else
          Result := '(' + O.ClassName + ' @ ' + HexStr(PtrUInt(Pointer(O)), 16) + ')';
      end;
    tkClassRef:
      if AsClass = nil then
        Result := '(nil)'
      else
        Result := '(class ''' + AsClass.ClassName + ''' @ ' + HexStr(PtrUInt(Pointer(AsClass)), 16) + ')';
    tkRecord: Result := '(record)';
    tkArray: Result := '(array)';
    tkDynArray: Result := '(dynamic array)';
    tkVariant: Result := VarToStr(AsVariant);
    tkMethod, tkProcVar: Result := '(method)';
  else
    Result := '(unknown)';
  end;
end;

function TValue.GetArrayLength: SizeInt;
begin
  case Kind of
    tkDynArray: Result := np_rtti_dlength(PPointer(NPRef)^);
    tkArray: Result := TypeData^.ArrayData.ElCount;
  else
    raise EInvalidCast.Create(SErrInvalidTypecast);
  end;
end;

function TValue.GetArrayElement(AIndex: SizeInt): TValue;
var
  TD: PTypeData;
  P: PByte;
begin
  if (AIndex < 0) or (AIndex >= GetArrayLength) then
    raise ERangeError.Create('Range check error');
  TD := TypeData;
  case Kind of
    tkDynArray:
      begin
        P := PPointer(NPRef)^;
        TValue.Make(P + AIndex * TD^.elSize, TD^.ElType2, Result);
      end;
  else
    begin
      P := NPRef;
      TValue.Make(P + AIndex * (TD^.ArrayData.Size div TD^.ArrayData.ElCount), TD^.ArrayData.ElType, Result);
    end;
  end;
end;

procedure TValue.SetArrayElement(AIndex: SizeInt; const AValue: TValue);
var
  TD: PTypeData;
  P: PByte;
  ET: PTypeInfo;
  V: TValue;
begin
  if (AIndex < 0) or (AIndex >= GetArrayLength) then
    raise ERangeError.Create('Range check error');
  TD := TypeData;
  if Kind = tkDynArray then
  begin
    ET := TD^.ElType2;
    P := PByte(PPointer(NPRef)^) + AIndex * TD^.elSize;
  end
  else
  begin
    ET := TD^.ArrayData.ElType;
    P := PByte(NPRef) + AIndex * (TD^.ArrayData.Size div TD^.ArrayData.ElCount);
  end;
  V := AValue.Cast(ET);
  ValueAssign(ET, P, V.NPRef);
end;

function TValue.GetReferenceToRawData: Pointer;
begin
  Result := NPRef;
end;

procedure TValue.ExtractRawData(ABuffer: Pointer);
begin
  if FValueData <> nil then
    FValueData.ExtractRawData(ABuffer);
end;

procedure TValue.ExtractRawDataNoCopy(ABuffer: Pointer);
begin
  if FValueData <> nil then
    FValueData.ExtractRawDataNoCopy(ABuffer);
end;

class operator TValue.Implicit(const AValue: string): TValue;
begin
  Result := TValue.From<string>(AValue);
end;

class operator TValue.Implicit(AValue: Integer): TValue;
begin
  Result := TValue.From<Integer>(AValue);
end;

class operator TValue.Implicit(AValue: Int64): TValue;
begin
  Result := TValue.From<Int64>(AValue);
end;

class operator TValue.Implicit(AValue: UInt64): TValue;
begin
  Result := TValue.From<UInt64>(AValue);
end;

class operator TValue.Implicit(AValue: Single): TValue;
begin
  Result := TValue.From<Single>(AValue);
end;

class operator TValue.Implicit(AValue: Double): TValue;
begin
  Result := TValue.From<Double>(AValue);
end;

class operator TValue.Implicit(AValue: Boolean): TValue;
begin
  Result := TValue.From<Boolean>(AValue);
end;

class operator TValue.Implicit(AValue: TObject): TValue;
var
  TI: PTypeInfo;
begin
  if AValue = nil then
    TI := System.TypeInfo(TObject)
  else
    TI := AValue.ClassInfo;
  TValue.Make(@AValue, TI, Result);
end;

class operator TValue.Implicit(AValue: TClass): TValue;
begin
  Result := TValue.From<TClass>(AValue);
end;

class operator TValue.Implicit(const AValue: IInterface): TValue;
begin
  Result := TValue.From<IInterface>(AValue);
end;

{ ------------------------------------------------------------------------------------------- }
{ A dynamic array's copy }

function NPCopyOf<T>(const A: array of T): TArray<T>;
var
  I: Integer;
begin
  SetLength(Result, Length(A));
  for I := 0 to High(A) do
    Result[I] := A[I];
end;

{ ------------------------------------------------------------------------------------------- }
{ The pool: one object per type, made when first asked for, kept while the program runs }

var
  GTypes: TArray<TRttiType>;      { open addressing by PTypeInfo }
  GTypeCount: Integer;
  GAll: TArray<TRttiType>;

function NewTypeObject(TI: PTypeInfo): TRttiType;
var
  C: TRttiTypeClass;
begin
  case TI^.Kind of
    tkInteger, tkChar, tkWChar, tkBool: C := TRttiOrdinalType;
    tkEnumeration: C := TRttiEnumerationType;
    tkInt64, tkQWord: C := TRttiInt64Type;
    tkFloat: C := TRttiFloatType;
    tkAString: C := TRttiAnsiStringType;
    tkSString, tkLString, tkWString, tkUString: C := TRttiStringType;
    tkSet: C := TRttiSetType;
    tkClass: C := TRttiInstanceType;
    tkRecord, tkObject: C := TRttiRecordType;
    tkInterface: C := TRttiInterfaceType;
    tkClassRef: C := TRttiClassRefType;
    tkPointer: C := TRttiPointerType;
    tkArray: C := TRttiArrayType;
    tkDynArray: C := TRttiDynamicArrayType;
    tkMethod: C := TRttiMethodType;
    tkProcVar: C := TRttiProcedureType;
  else
    C := TRttiType;
  end;
  Result := C.Create(TI);
end;

function PoolGet(TI: PTypeInfo): TRttiType;
var
  H, Mask, I: NativeInt;
  Old: TArray<TRttiType>;
begin
  Result := nil;
  if TI = nil then
    Exit;
  if Length(GTypes) = 0 then
    SetLength(GTypes, 256);
  Mask := Length(GTypes) - 1;
  H := HashPtr(TI, Mask);
  while GTypes[H] <> nil do
  begin
    if GTypes[H].FTypeInfo = TI then
      Exit(GTypes[H]);
    H := (H + 1) and Mask;
  end;
  Result := NewTypeObject(TI);
  GTypes[H] := Result;
  Inc(GTypeCount);
  SetLength(GAll, Length(GAll) + 1);
  GAll[High(GAll)] := Result;
  if GTypeCount * 2 > Length(GTypes) then
  begin
    { grown: the same objects, placed again }
    Old := NPCopyOf<TRttiType>(GTypes);
    SetLength(GTypes, 0);
    SetLength(GTypes, Length(Old) * 2);
    Mask := Length(GTypes) - 1;
    for I := 0 to High(Old) do
      if Old[I] <> nil then
      begin
        H := HashPtr(Old[I].FTypeInfo, Mask);
        while GTypes[H] <> nil do
          H := (H + 1) and Mask;
        GTypes[H] := Old[I];
      end;
  end;
end;

function TypeObj(TI: PTypeInfo): TRttiType;
begin
  Result := PoolGet(TI);
end;

procedure FreePool;
var
  I: Integer;
begin
  for I := 0 to High(GAll) do
    GAll[I].Free;
  GAll := nil;
  GTypes := nil;
end;

{ ------------------------------------------------------------------------------------------- }
{ TRttiContext }

class function TRttiContext.Create: TRttiContext;
begin
  Result.FContextToken := nil;
end;

procedure TRttiContext.Free;
begin
  FContextToken := nil;
end;

function TRttiContext.GetType(ATypeInfo: Pointer): TRttiType;
begin
  Result := TypeObj(ATypeInfo);
end;

function TRttiContext.GetType(AClass: TClass): TRttiType;
begin
  if AClass = nil then
    Result := nil
  else
    Result := TypeObj(AClass.ClassInfo);
end;

function TRttiContext.GetTypes: TArray<TRttiType>;
var
  L: PNPXList;
  N: Integer;
begin
  L := np_rttix;
  N := 0;
  Result := nil;
  while L^[N] <> nil do
  begin
    SetLength(Result, N + 1);
    Result[N] := TypeObj(L^[N]^.TypeInfo);
    Inc(N);
  end;
end;

function TRttiContext.FindType(const AQualifiedName: string): TRttiType;
var
  L: PNPXList;
  N: Integer;
  T: TRttiType;
begin
  L := np_rttix;
  N := 0;
  while L^[N] <> nil do
  begin
    T := TypeObj(L^[N]^.TypeInfo);
    if SameText(T.QualifiedName, AQualifiedName) then
      Exit(T);
    Inc(N);
  end;
  Result := nil;
end;

{ ------------------------------------------------------------------------------------------- }
{ TRttiObject: its attributes, made when asked for (their own objects, freed with it) }

function TRttiObject.GetHandle: Pointer;
begin
  Result := nil;
end;

destructor TRttiObject.Destroy;
var
  I: Integer;
begin
  for I := 0 to High(FAttrs) do
    FAttrs[I].Free;
  inherited Destroy;
end;

function TRttiObject.GetAttributes: TArray<TCustomAttribute>;
var
  I: Integer;
  A: PNPXAttrs;
begin
  if not FAttrsMade then
  begin
    FAttrsMade := True;
    A := FAttrList;
    SetLength(FAttrs, FAttrCount);
    for I := 0 to FAttrCount - 1 do
      FAttrs[I] := TCustomAttribute(TNPMake(A^[I].Make)());
  end;
  Result := NPCopyOf<TCustomAttribute>(FAttrs);
end;

function TRttiObject.GetAttribute(AAttrClass: TClass): TCustomAttribute;
var
  A: TCustomAttribute;
begin
  for A in GetAttributes do
    if A.InheritsFrom(AAttrClass) then
      Exit(A);
  Result := nil;
end;

function TRttiObject.GetAttribute<T>: T;
begin
  Result := T(GetAttribute(T));
end;

function TRttiObject.HasAttribute(AAttrClass: TClass): Boolean;
begin
  Result := GetAttribute(AAttrClass) <> nil;
end;

function TRttiObject.HasAttribute<T>: Boolean;
begin
  Result := GetAttribute(T) <> nil;
end;

function TRttiNamedObject.GetName: string;
begin
  Result := FName;
end;

{ ------------------------------------------------------------------------------------------- }
{ TRttiType }

constructor TRttiType.Create(ATypeInfo: PTypeInfo);
var
  X: PNPXType;
begin
  inherited Create;
  FTypeInfo := ATypeInfo;
  FName := string(ATypeInfo^.Name);
  X := ExtOf(ATypeInfo);
  FExt := X;
  if X <> nil then
  begin
    FAttrCount := X^.AttrCount;
    FAttrList := X^.Attrs;
  end;
end;

destructor TRttiType.Destroy;
var
  I: Integer;
begin
  for I := 0 to High(FFields) do
    FFields[I].Free;
  for I := 0 to High(FMethods) do
    FMethods[I].Free;
  for I := 0 to High(FProps) do
    FProps[I].Free;
  for I := 0 to High(FIndexed) do
    FIndexed[I].Free;
  inherited Destroy;
end;

function TRttiType.GetName: string;
begin
  Result := FName;
end;

function TRttiType.GetHandle: Pointer;
begin
  Result := FTypeInfo;
end;

function TRttiType.ToString: string;
begin
  Result := Name;
end;

function TRttiType.GetTypeDataP: PTypeData;
begin
  Result := TypInfo.GetTypeData(FTypeInfo);
end;

function TRttiType.GetQualifiedName: string;
var
  U: string;
begin
  case FTypeInfo^.Kind of
    tkClass: U := string(TypeData^.UnitName);
    tkInterface: U := string(TypeData^.IntfUnit);
    tkDynArray: U := string(TypeData^.DynUnitName);
  else
    U := '';
  end;
  if U = '' then
    Result := Name
  else
    Result := U + '.' + Name;
end;

function TRttiType.GetTypeKind: TTypeKind;
begin
  Result := FTypeInfo^.Kind;
end;

function TRttiType.GetTypeSize: Integer;
begin
  Result := ValueSize(FTypeInfo);
end;

function TRttiType.GetIsInstance: Boolean;
begin
  Result := False;
end;

function TRttiType.GetIsManaged: Boolean;
begin
  Result := Rtti.IsManaged(FTypeInfo);
end;

function TRttiType.GetIsOrdinal: Boolean;
begin
  Result := IsOrdKind(FTypeInfo^.Kind);
end;

function TRttiType.GetIsRecord: Boolean;
begin
  Result := FTypeInfo^.Kind in [tkRecord, tkObject];
end;

function TRttiType.GetIsSet: Boolean;
begin
  Result := FTypeInfo^.Kind = tkSet;
end;

function TRttiType.GetIsPublicType: Boolean;
begin
  Result := FExt <> nil;
end;

function TRttiType.GetBaseType: TRttiType;
begin
  Result := nil;
end;

function TRttiType.GetAsInstance: TRttiInstanceType;
begin
  Result := Self as TRttiInstanceType;
end;

function TRttiType.GetAsOrdinal: TRttiOrdinalType;
begin
  Result := Self as TRttiOrdinalType;
end;

function TRttiType.GetAsRecord: TRttiRecordType;
begin
  Result := Self as TRttiRecordType;
end;

function TRttiType.GetAsSet: TRttiSetType;
begin
  Result := Self as TRttiSetType;
end;

function MakeParams(Count: NativeInt; P: PNPXParams): TArray<TRttiParameter>;
var
  I: Integer;
  R: TRttiParameter;
  F: NativeInt;
begin
  SetLength(Result, Count);
  for I := 0 to Count - 1 do
  begin
    R := TRttiParameter.Create;
    R.FName := string(P^[I].Name);
    R.FParamType := P^[I].ParamType;
    F := P^[I].Flags;
    R.FFlags := [];
    if F and 1 <> 0 then
      Include(R.FFlags, pfVar);
    if F and 2 <> 0 then
      Include(R.FFlags, pfConst);
    if F and 4 <> 0 then
      Include(R.FFlags, pfArray);
    if F and 32 <> 0 then
      Include(R.FFlags, pfOut);
    R.FAttrCount := P^[I].AttrCount;
    R.FAttrList := P^[I].Attrs;
    Result[I] := R;
  end;
end;

{ The members the compiler's tables have, or (a class without them) its published properties }
procedure TRttiType.MakeMembers;
var
  X: PNPXType;
  I, NP, NI: Integer;
  F: TRttiField;
  M: TRttiMethod;
  P: TRttiProperty;
  IP: TRttiIndexedProperty;
  PL: PPropList;
  N: Integer;
  Parent: PTypeInfo;
  OwnName: Boolean;
begin
  if FMembersMade then
    Exit;
  FMembersMade := True;
  X := FExt;
  if X <> nil then
  begin
    SetLength(FFields, X^.FieldCount);
    for I := 0 to X^.FieldCount - 1 do
    begin
      F := TRttiField.Create;
      F.FParent := Self;
      F.FName := string(X^.Fields^[I].Name);
      F.FFieldType := X^.Fields^[I].FieldType;
      F.FOffset := X^.Fields^[I].Offset;
      F.FVisibility := TMemberVisibility(X^.Fields^[I].Visibility);
      F.FAttrCount := X^.Fields^[I].AttrCount;
      F.FAttrList := X^.Fields^[I].Attrs;
      FFields[I] := F;
    end;
    SetLength(FMethods, X^.MethodCount);
    for I := 0 to X^.MethodCount - 1 do
    begin
      M := TRttiMethod.Create;
      M.FParent := Self;
      M.FX := @X^.Methods^[I];
      M.FName := string(X^.Methods^[I].Name);
      M.FVisibility := TMemberVisibility(X^.Methods^[I].Visibility);
      M.FAttrCount := X^.Methods^[I].AttrCount;
      M.FAttrList := X^.Methods^[I].Attrs;
      FMethods[I] := M;
    end;
    NP := 0;
    NI := 0;
    for I := 0 to X^.PropCount - 1 do
      if X^.Props^[I].ParamCount = 0 then
        Inc(NP)
      else
        Inc(NI);
    SetLength(FProps, NP);
    SetLength(FIndexed, NI);
    NP := 0;
    NI := 0;
    for I := 0 to X^.PropCount - 1 do
      if X^.Props^[I].ParamCount = 0 then
      begin
        if (X^.Props^[I].Visibility = Ord(mvPublished)) and (FTypeInfo^.Kind = tkClass) then
        begin
          P := TRttiInstanceProperty.Create;
          P.FPropInfo := GetPropInfo(FTypeInfo, string(X^.Props^[I].Name));
        end
        else
          P := TRttiProperty.Create;
        P.FParent := Self;
        P.FName := string(X^.Props^[I].Name);
        P.FPropType := X^.Props^[I].PropType;
        P.FGetter := X^.Props^[I].Getter;
        P.FSetter := X^.Props^[I].Setter;
        P.FVisibility := TMemberVisibility(X^.Props^[I].Visibility);
        P.FAttrCount := X^.Props^[I].AttrCount;
        P.FAttrList := X^.Props^[I].Attrs;
        FProps[NP] := P;
        Inc(NP);
      end
      else
      begin
        IP := TRttiIndexedProperty.Create;
        IP.FParent := Self;
        IP.FName := string(X^.Props^[I].Name);
        IP.FPropType := X^.Props^[I].PropType;
        IP.FGetter := X^.Props^[I].Getter;
        IP.FSetter := X^.Props^[I].Setter;
        IP.FVisibility := TMemberVisibility(X^.Props^[I].Visibility);
        IP.FIsDefault := X^.Props^[I].Flags and pfDefault <> 0;
        IP.FParams := MakeParams(X^.Props^[I].ParamCount, X^.Props^[I].Params);
        IP.FAttrCount := X^.Props^[I].AttrCount;
        IP.FAttrList := X^.Props^[I].Attrs;
        FIndexed[NI] := IP;
        Inc(NI);
      end;
  end
  else if FTypeInfo^.Kind = tkClass then
  begin
    { the published properties TypInfo has: this class's own (its ancestors' come from them) }
    N := GetPropList(FTypeInfo, PL);
    try
      Parent := TypeData^.ParentInfo;
      for I := 0 to N - 1 do
      begin
        OwnName := (Parent = nil) or (GetPropInfo(Parent, string(PL^[I]^.Name)) = nil);
        if not OwnName then
          Continue;
        P := TRttiInstanceProperty.Create;
        P.FParent := Self;
        P.FPropInfo := PL^[I];
        P.FName := string(PL^[I]^.Name);
        P.FPropType := PL^[I]^.PropType;
        P.FVisibility := mvPublished;
        SetLength(FProps, Length(FProps) + 1);
        FProps[High(FProps)] := P;
      end;
    finally
      if PL <> nil then
        FreeMem(PL);
    end;
  end;
end;

function TRttiType.GetDeclaredFields: TArray<TRttiField>;
begin
  MakeMembers;
  Result := NPCopyOf<TRttiField>(FFields);
end;

function TRttiType.GetFields: TArray<TRttiField>;
var
  B: TRttiType;
  I, N: Integer;
  More: TArray<TRttiField>;
begin
  Result := GetDeclaredFields;
  B := BaseType;
  if B <> nil then
  begin
    More := B.GetFields;
    N := Length(Result);
    SetLength(Result, N + Length(More));
    for I := 0 to High(More) do
      Result[N + I] := More[I];
  end;
end;

function TRttiType.GetField(const AName: string): TRttiField;
var
  F: TRttiField;
begin
  for F in GetFields do
    if SameText(F.Name, AName) then
      Exit(F);
  Result := nil;
end;

function TRttiType.GetDeclaredMethods: TArray<TRttiMethod>;
begin
  MakeMembers;
  Result := NPCopyOf<TRttiMethod>(FMethods);
end;

function TRttiType.GetMethods: TArray<TRttiMethod>;
var
  B: TRttiType;
  I, N: Integer;
  More: TArray<TRttiMethod>;
begin
  Result := GetDeclaredMethods;
  B := BaseType;
  if B <> nil then
  begin
    More := B.GetMethods;
    N := Length(Result);
    SetLength(Result, N + Length(More));
    for I := 0 to High(More) do
      Result[N + I] := More[I];
  end;
end;

function TRttiType.GetMethods(const AName: string): TArray<TRttiMethod>;
var
  M: TRttiMethod;
begin
  Result := nil;
  for M in GetMethods do
    if SameText(M.Name, AName) then
    begin
      SetLength(Result, Length(Result) + 1);
      Result[High(Result)] := M;
    end;
end;

function TRttiType.GetMethod(const AName: string): TRttiMethod;
var
  M: TRttiMethod;
begin
  for M in GetMethods do
    if SameText(M.Name, AName) then
      Exit(M);
  Result := nil;
end;

function TRttiType.GetDeclaredProperties: TArray<TRttiProperty>;
begin
  MakeMembers;
  Result := NPCopyOf<TRttiProperty>(FProps);
end;

function TRttiType.GetProperties: TArray<TRttiProperty>;
var
  B: TRttiType;
  I, J, N: Integer;
  More: TArray<TRttiProperty>;
  Seen: Boolean;
begin
  Result := GetDeclaredProperties;
  B := BaseType;
  if B <> nil then
  begin
    More := B.GetProperties;
    for I := 0 to High(More) do
    begin
      { one a class declares again hides its ancestor's }
      Seen := False;
      for J := 0 to High(Result) do
        if SameText(Result[J].Name, More[I].Name) then
          Seen := True;
      if Seen then
        Continue;
      N := Length(Result);
      SetLength(Result, N + 1);
      Result[N] := More[I];
    end;
  end;
end;

function TRttiType.GetProperty(const AName: string): TRttiProperty;
var
  P: TRttiProperty;
begin
  for P in GetProperties do
    if SameText(P.Name, AName) then
      Exit(P);
  Result := nil;
end;

function TRttiType.GetDeclaredIndexedProperties: TArray<TRttiIndexedProperty>;
begin
  MakeMembers;
  Result := NPCopyOf<TRttiIndexedProperty>(FIndexed);
end;

function TRttiType.GetIndexedProperties: TArray<TRttiIndexedProperty>;
var
  B: TRttiType;
  I, N: Integer;
  More: TArray<TRttiIndexedProperty>;
begin
  Result := GetDeclaredIndexedProperties;
  B := BaseType;
  if B <> nil then
  begin
    More := B.GetIndexedProperties;
    N := Length(Result);
    SetLength(Result, N + Length(More));
    for I := 0 to High(More) do
      Result[N + I] := More[I];
  end;
end;

function TRttiType.GetIndexedProperty(const AName: string): TRttiIndexedProperty;
var
  P: TRttiIndexedProperty;
begin
  for P in GetIndexedProperties do
    if SameText(P.Name, AName) then
      Exit(P);
  Result := nil;
end;

{ ------------------------------------------------------------------------------------------- }
{ The kinds of types }

function TRttiOrdinalType.GetOrdType: TOrdType;
begin
  Result := TypeData^.OrdType;
end;

function TRttiOrdinalType.GetMinValue: Int64;
begin
  Result := TypeData^.MinValue;
end;

function TRttiOrdinalType.GetMaxValue: Int64;
begin
  Result := TypeData^.MaxValue;
end;

function TRttiOrdinalType.GetTypeSize: Integer;
begin
  Result := ValueSize(FTypeInfo);
end;

function TRttiEnumerationType.GetUnderlyingType: TRttiType;
begin
  Result := TypeObj(TypeData^.BaseType);
end;

function TRttiEnumerationType.GetNames: TArray<string>;
var
  I: Integer;
begin
  SetLength(Result, MaxValue - MinValue + 1);
  for I := MinValue to MaxValue do
    Result[I - MinValue] := GetEnumName(FTypeInfo, I);
end;

class function TRttiEnumerationType.GetName<T>(AValue: T): string;
var
  V: TValue;
begin
  V := TValue.From<T>(AValue);
  Result := GetEnumName(V.TypeInfo, Integer(V.AsOrdinal));
end;

class function TRttiEnumerationType.GetValue<T>(const AName: string): T;
var
  V: TValue;
begin
  V := TValue.FromOrdinal(NPTypeInfoOf<T>, GetEnumValue(NPTypeInfoOf<T>, AName));
  Result := V.AsType<T>;
end;

function TRttiInt64Type.GetMinValue: Int64;
begin
  Result := TypeData^.MinInt64Value;
end;

function TRttiInt64Type.GetMaxValue: Int64;
begin
  Result := TypeData^.MaxInt64Value;
end;

function TRttiInt64Type.GetUnsigned: Boolean;
begin
  Result := FTypeInfo^.Kind = tkQWord;
end;

function TRttiInt64Type.GetTypeSize: Integer;
begin
  Result := 8;
end;

function TRttiFloatType.GetFloatType: TFloatType;
begin
  Result := TypeData^.FloatType;
end;

function TRttiFloatType.GetTypeSize: Integer;
begin
  Result := ValueSize(FTypeInfo);
end;

function TRttiStringType.GetStringKind: TRttiStringKind;
begin
  case FTypeInfo^.Kind of
    tkSString: Result := skShortString;
    tkWString: Result := skWideString;
    tkUString: Result := skUnicodeString;
  else
    Result := skAnsiString;
  end;
end;

function TRttiAnsiStringType.GetCodePage: Word;
begin
  Result := TypeData^.CodePage;
end;

function TRttiSetType.GetElementType: TRttiType;
begin
  Result := TypeObj(TypeData^.CompType);
end;

function TRttiSetType.GetTypeSize: Integer;
begin
  Result := TypeData^.SetSize;
end;

function TRttiPointerType.GetReferredType: TRttiType;
begin
  Result := TypeObj(TypeData^.RefType);
end;

function TRttiArrayType.GetElementType: TRttiType;
begin
  Result := TypeObj(TypeData^.ArrayData.ElType);
end;

function TRttiArrayType.GetTotalElementCount: Integer;
begin
  Result := TypeData^.ArrayData.ElCount;
end;

function TRttiArrayType.GetDimensionCount: Integer;
begin
  Result := TypeData^.ArrayData.DimCount;
end;

function TRttiArrayType.GetDimension(AIndex: Integer): TRttiType;
begin
  Result := TypeObj(TypeData^.ArrayData.Dims[AIndex]);
end;

function TRttiDynamicArrayType.GetElementType: TRttiType;
begin
  Result := TypeObj(TypeData^.ElType2);
end;

function TRttiDynamicArrayType.GetElementSize: Integer;
begin
  Result := TypeData^.elSize;
end;

function TRttiDynamicArrayType.GetDeclaringUnitName: string;
begin
  Result := string(TypeData^.DynUnitName);
end;

function TRttiClassRefType.GetInstanceType: TRttiInstanceType;
begin
  Result := TRttiInstanceType(TypeObj(TypeData^.InstanceType));
end;

function TRttiClassRefType.GetMetaclassType: TClass;
begin
  if TypeData^.InstanceType = nil then
    Result := nil
  else
    Result := GetTypeData(TypeData^.InstanceType)^.ClassType;
end;

function TRttiRecordType.GetManagedFields: TArray<TRttiField>;
var
  F: TRttiField;
begin
  Result := nil;
  for F in GetFields do
    if Rtti.IsManaged(F.FFieldType) then
    begin
      SetLength(Result, Length(Result) + 1);
      Result[High(Result)] := F;
    end;
end;

function TRttiRecordType.GetTypeSize: Integer;
begin
  Result := ValueSize(FTypeInfo);
end;

function TRttiInstanceType.GetMetaclassType: TClass;
begin
  Result := TypeData^.ClassType;
end;

function TRttiInstanceType.GetDeclaringUnitName: string;
begin
  Result := string(TypeData^.UnitName);
end;

function TRttiInstanceType.GetIsInstance: Boolean;
begin
  Result := True;
end;

function TRttiInstanceType.GetTypeSize: Integer;
begin
  Result := SizeOf(Pointer);
end;

function TRttiInstanceType.GetBaseType: TRttiType;
begin
  Result := TypeObj(TypeData^.ParentInfo);
end;

function TRttiInstanceType.GetBaseTyped: TRttiInstanceType;
begin
  Result := TRttiInstanceType(GetBaseType);
end;

function TRttiInterfaceType.GetGUID: TGUID;
begin
  Result := TypeData^.GUID;
end;

function TRttiInterfaceType.GetIntfFlags: TIntfFlags;
begin
  Result := TIntfFlags(TypeData^.IntfFlags);
end;

function TRttiInterfaceType.GetDeclaringUnitName: string;
begin
  Result := string(TypeData^.IntfUnit);
end;

function TRttiInterfaceType.GetBaseType: TRttiType;
begin
  Result := TypeObj(TypeData^.IntfParent);
end;

function TRttiInterfaceType.GetBaseTyped: TRttiInterfaceType;
begin
  Result := TRttiInterfaceType(GetBaseType);
end;

function TRttiInterfaceType.GetIntfType: TInterfaceType;
begin
  Result := itRefCounted;
end;

destructor TRttiInvokableType.Destroy;
var
  I: Integer;
begin
  for I := 0 to High(FParams) do
    FParams[I].Free;
  inherited Destroy;
end;

function TRttiInvokableType.GetReturnType: TRttiType;
begin
  Result := nil;
end;

function TRttiInvokableType.GetCallingConvention: TCallConv;
begin
  Result := ccReg;
end;

function TRttiInvokableType.GetParameters: TArray<TRttiParameter>;
begin
  Result := NPCopyOf<TRttiParameter>(FParams);
end;

function TRttiInvokableType.Invoke(const ACallable: TValue; const AArgs: array of TValue): TValue;
begin
  raise EInvocationError.CreateFmt(SErrNotCallable, [Name]);
end;

function TRttiMethodType.GetMethodKind: TMethodKind;
begin
  Result := TypeData^.MethodKind;
end;

{ ------------------------------------------------------------------------------------------- }
{ Members }

function TRttiMember.GetVisibility: TMemberVisibility;
begin
  Result := FVisibility;
end;

function TRttiField.GetFieldType: TRttiType;
begin
  Result := TypeObj(FFieldType);
end;

function TRttiField.GetValue(Instance: Pointer): TValue;
begin
  TValue.Make(PByte(Instance) + FOffset, FFieldType, Result);
end;

procedure TRttiField.SetValue(Instance: Pointer; const AValue: TValue);
var
  V: TValue;
begin
  V := AValue.Cast(FFieldType);
  ValueAssign(FFieldType, PByte(Instance) + FOffset, V.GetReferenceToRawData);
end;

function TRttiField.ToString: string;
begin
  if FFieldType = nil then
    Result := Name
  else
    Result := Name + ': ' + string(FFieldType^.Name);
end;

function TRttiProperty.GetPropertyType: TRttiType;
begin
  Result := TypeObj(FPropType);
end;

function TRttiProperty.GetIsReadable: Boolean;
begin
  if FPropInfo <> nil then
    Result := FPropInfo^.GetProc <> nil
  else
    Result := FGetter <> nil;
end;

function TRttiProperty.GetIsWritable: Boolean;
begin
  if FPropInfo <> nil then
    Result := FPropInfo^.SetProc <> nil
  else
    Result := FSetter <> nil;
end;

function TRttiProperty.GetValue(Instance: Pointer): TValue;
var
  D: TNPValueData;
begin
  if FGetter <> nil then
  begin
    D := TNPValueData.Create(FPropType, nil);
    Result.FTypeInfo := FPropType;
    Result.FValueData := D;
    TNPCall(FGetter)(Instance, nil, D.FData);
    Exit;
  end;
  if (FPropInfo = nil) or (FPropInfo^.GetProc = nil) then
    raise ERtti.CreateFmt(SErrWriteOnly, [Name]);
  case FPropType^.Kind of
    tkInteger, tkChar, tkWChar, tkEnumeration, tkBool, tkInt64, tkQWord, tkSet:
      Result := TValue.FromOrdinal(FPropType, GetOrdProp(TObject(Instance), FPropInfo));
    tkFloat:
      Result := TValue.From<Double>(GetFloatProp(TObject(Instance), FPropInfo)).Cast(FPropType);
    tkSString, tkAString, tkLString, tkWString, tkUString:
      Result := TValue.From<string>(GetStrProp(TObject(Instance), FPropInfo)).Cast(FPropType);
    tkClass:
      Result := TValue.From<TObject>(GetObjectProp(TObject(Instance), FPropInfo)).Cast(FPropType);
    tkInterface:
      Result := TValue.From<IInterface>(GetInterfaceProp(TObject(Instance), FPropInfo));
  else
    raise ERtti.CreateFmt(SErrNoRtti, [Name]);
  end;
end;

procedure TRttiProperty.SetValue(Instance: Pointer; const AValue: TValue);
var
  V: TValue;
begin
  if FSetter <> nil then
  begin
    V := AValue.Cast(FPropType);
    TNPCall(FSetter)(Instance, nil, V.GetReferenceToRawData);
    Exit;
  end;
  if (FPropInfo = nil) or (FPropInfo^.SetProc = nil) then
    raise ERtti.CreateFmt(SErrReadOnly, [Name]);
  case FPropType^.Kind of
    tkInteger, tkChar, tkWChar, tkEnumeration, tkBool, tkInt64, tkQWord, tkSet:
      SetOrdProp(TObject(Instance), FPropInfo, AValue.Cast(FPropType).AsOrdinal);
    tkFloat:
      SetFloatProp(TObject(Instance), FPropInfo, AValue.AsExtended);
    tkSString, tkAString, tkLString, tkWString, tkUString:
      SetStrProp(TObject(Instance), FPropInfo, AValue.AsString);
    tkClass:
      SetObjectProp(TObject(Instance), FPropInfo, AValue.AsObject);
  else
    raise ERtti.CreateFmt(SErrNoRtti, [Name]);
  end;
end;

function TRttiProperty.ToString: string;
begin
  Result := 'property ' + Name + ': ' + string(FPropType^.Name);
end;

function TRttiInstanceProperty.GetIndex: Integer;
begin
  Result := FPropInfo^.Index;
end;

function TRttiInstanceProperty.GetDefault: Integer;
begin
  Result := FPropInfo^.Default;
end;

function TRttiInstanceProperty.GetNameIndex: SmallInt;
begin
  Result := FPropInfo^.NameIndex;
end;

{ The arguments' addresses (each cast to its parameter's type, kept in Vals) }
procedure PrepareArgs(const Params: TArray<TRttiParameter>; const Args: array of TValue; var Vals: TArray<TValue>; var Ptrs: NPRttiArgs);
var
  I: Integer;
begin
  if Length(Args) <> Length(Params) then
    raise EInvocationError.Create(SErrArgCount);
  SetLength(Vals, Length(Args));
  for I := 0 to High(Args) do
  begin
    if (Params[I].FParamType = nil) or ([pfVar, pfOut] * Params[I].FFlags <> []) and (Args[I].TypeInfo = Params[I].FParamType) then
      Vals[I] := Args[I]
    else
      Vals[I] := Args[I].Cast(Params[I].FParamType);
    Ptrs[I] := Vals[I].GetReferenceToRawData;
  end;
end;

destructor TRttiIndexedProperty.Destroy;
var
  I: Integer;
begin
  for I := 0 to High(FParams) do
    FParams[I].Free;
  inherited Destroy;
end;

function TRttiIndexedProperty.GetPropertyType: TRttiType;
begin
  Result := TypeObj(FPropType);
end;

function TRttiIndexedProperty.GetIsReadable: Boolean;
begin
  Result := FGetter <> nil;
end;

function TRttiIndexedProperty.GetIsWritable: Boolean;
begin
  Result := FSetter <> nil;
end;

function TRttiIndexedProperty.GetParameters: TArray<TRttiParameter>;
begin
  Result := NPCopyOf<TRttiParameter>(FParams);
end;

function TRttiIndexedProperty.GetValue(Instance: Pointer; const AArgs: array of TValue): TValue;
var
  Vals: TArray<TValue>;
  Ptrs: NPRttiArgs;
  D: TNPValueData;
begin
  if FGetter = nil then
    raise ERtti.CreateFmt(SErrWriteOnly, [Name]);
  PrepareArgs(FParams, AArgs, Vals, Ptrs);
  D := TNPValueData.Create(FPropType, nil);
  Result.FTypeInfo := FPropType;
  Result.FValueData := D;
  TNPCall(FGetter)(Instance, @Ptrs, D.FData);
end;

procedure TRttiIndexedProperty.SetValue(Instance: Pointer; const AArgs: array of TValue; const AValue: TValue);
var
  Vals: TArray<TValue>;
  Ptrs: NPRttiArgs;
  V: TValue;
begin
  if FSetter = nil then
    raise ERtti.CreateFmt(SErrReadOnly, [Name]);
  PrepareArgs(FParams, AArgs, Vals, Ptrs);
  V := AValue.Cast(FPropType);
  TNPCall(FSetter)(Instance, @Ptrs, V.GetReferenceToRawData);
end;

function TRttiIndexedProperty.ToString: string;
var
  I: Integer;
  S: string;
begin
  S := '';
  for I := 0 to High(FParams) do
  begin
    if I > 0 then
      S := S + '; ';
    S := S + FParams[I].ToString;
  end;
  Result := 'property ' + Name + '[' + S + ']: ' + string(FPropType^.Name);
end;

function TRttiParameter.GetParamType: TRttiType;
begin
  Result := TypeObj(FParamType);
end;

function TRttiParameter.ToString: string;
begin
  Result := '';
  if pfVar in FFlags then
    Result := 'var '
  else if pfConst in FFlags then
    Result := 'const '
  else if pfOut in FFlags then
    Result := 'out ';
  Result := Result + Name;
  if FParamType <> nil then
  begin
    Result := Result + ': ';
    if pfArray in FFlags then
      Result := Result + 'array of ';
    Result := Result + string(FParamType^.Name);
  end;
end;

{ ------------------------------------------------------------------------------------------- }
{ TRttiMethod }

destructor TRttiMethod.Destroy;
var
  I: Integer;
begin
  for I := 0 to High(FParams) do
    FParams[I].Free;
  inherited Destroy;
end;

function TRttiMethod.GetParameters: TArray<TRttiParameter>;
begin
  if (FParams = nil) and (PNPXMethod(FX)^.ParamCount > 0) then
    FParams := MakeParams(PNPXMethod(FX)^.ParamCount, PNPXMethod(FX)^.Params);
  Result := NPCopyOf<TRttiParameter>(FParams);
end;

function TRttiMethod.GetMethodKind: TMethodKind;
begin
  Result := TMethodKind(PNPXMethod(FX)^.Kind);
end;

function TRttiMethod.GetReturnType: TRttiType;
begin
  Result := TypeObj(PNPXMethod(FX)^.ResultType);
end;

function TRttiMethod.GetCodeAddress: Pointer;
begin
  Result := PNPXMethod(FX)^.Code;
end;

function TRttiMethod.GetIsConstructor: Boolean;
begin
  Result := MethodKind in [mkConstructor, mkClassConstructor];
end;

function TRttiMethod.GetIsDestructor: Boolean;
begin
  Result := MethodKind in [mkDestructor, mkClassDestructor];
end;

function TRttiMethod.GetIsClassMethod: Boolean;
begin
  Result := PNPXMethod(FX)^.Flags and mfClass <> 0;
end;

function TRttiMethod.GetIsStatic: Boolean;
begin
  Result := PNPXMethod(FX)^.Flags and mfStatic <> 0;
end;

function TRttiMethod.GetDispatchKind: TDispatchKind;
begin
  if PNPXMethod(FX)^.Flags and mfVirtual <> 0 then
    Result := dkVtable
  else
    Result := dkStatic;
end;

function TRttiMethod.GetVirtualIndex: SmallInt;
begin
  Result := PNPXMethod(FX)^.VirtualIndex;
end;

function TRttiMethod.GetCallingConvention: TCallConv;
begin
  Result := ccReg;
end;

function TRttiMethod.GetHasExtendedInfo: Boolean;
begin
  Result := True;
end;

function TRttiMethod.Invoke(Instance: TObject; const Args: array of TValue): TValue;
var
  V: TValue;
begin
  TValue.Make(@Instance, TypeInfo(TObject), V);
  Result := Invoke(V, Args);
end;

function TRttiMethod.Invoke(Instance: TClass; const Args: array of TValue): TValue;
var
  V: TValue;
begin
  TValue.Make(@Instance, TypeInfo(TClass), V);
  Result := Invoke(V, Args);
end;

function TRttiMethod.Invoke(Instance: TValue; const Args: array of TValue): TValue;
var
  X: PNPXMethod;
  Vals: TArray<TValue>;
  Ptrs: NPRttiArgs;
  Self_: Pointer;
  D: TNPValueData;
  RT: PTypeInfo;
  O: TObject;
begin
  X := FX;
  if X^.Call = nil then
    raise EInvocationError.CreateFmt(SErrNotCallable, [Name]);
  PrepareArgs(GetParameters, Args, Vals, Ptrs);
  { Self: an object's, a class's (a class method's, a constructor's), a record's address }
  Self_ := nil;
  if Parent.TypeKind = tkClass then
  begin
    case Instance.Kind of
      tkClass:
        begin
          O := Instance.AsObject;
          if (X^.Flags and mfClass <> 0) or IsConstructor then
          begin
            if O <> nil then
              Self_ := Pointer(O.ClassType);
          end
          else
            Self_ := Pointer(O);
        end;
      tkClassRef:
        begin
          if (X^.Flags and mfClass = 0) and not IsConstructor then
            raise EInvocationError.CreateFmt(SErrNoInstance, [Name]);
          Self_ := Pointer(Instance.AsClass);
        end;
    end;
    if (Self_ = nil) and (X^.Flags and mfStatic = 0) then
    begin
      if IsConstructor then
        Self_ := Pointer(TRttiInstanceType(Parent).MetaclassType)
      else
        raise EInvocationError.CreateFmt(SErrNoInstance, [Name]);
    end;
  end
  else if X^.Flags and mfStatic = 0 then
  begin
    { a record's method: Instance the record's address (a pointer), or the record itself }
    if Instance.Kind = tkPointer then
      Self_ := Instance.AsPointer
    else
      Self_ := Instance.GetReferenceToRawData;
  end;
  if IsConstructor and (Parent.TypeKind = tkClass) then
    RT := Parent.Handle
  else if IsConstructor then
    RT := Parent.Handle
  else
    RT := X^.ResultType;
  if RT <> nil then
  begin
    D := TNPValueData.Create(RT, nil);
    Result.FTypeInfo := RT;
    Result.FValueData := D;
    TNPCall(X^.Call)(Self_, @Ptrs, D.FData);
    if (RT^.Kind = tkClass) and IsConstructor then
    begin
      { the object made: its own class's type }
      O := TObject(PPointer(D.FData)^);
      if O <> nil then
        Result.FTypeInfo := O.ClassInfo;
    end;
  end
  else
  begin
    TNPCall(X^.Call)(Self_, @Ptrs, nil);
    Result := TValue.Empty;
  end;
end;

function TRttiMethod.ToString: string;
var
  P: TArray<TRttiParameter>;
  I: Integer;
  S: string;
begin
  case MethodKind of
    mkProcedure: S := 'procedure ';
    mkFunction: S := 'function ';
    mkConstructor: S := 'constructor ';
    mkDestructor: S := 'destructor ';
    mkClassProcedure: S := 'class procedure ';
    mkClassFunction: S := 'class function ';
  else
    S := 'procedure ';
  end;
  S := S + Name;
  P := GetParameters;
  if Length(P) > 0 then
  begin
    S := S + '(';
    for I := 0 to High(P) do
    begin
      if I > 0 then
        S := S + '; ';
      S := S + P[I].ToString;
    end;
    S := S + ')';
  end;
  if (PNPXMethod(FX)^.ResultType <> nil) and not IsConstructor then
    S := S + ': ' + string(PNPXMethod(FX)^.ResultType^.Name);
  Result := S;
end;

{ ------------------------------------------------------------------------------------------- }

function Invoke(ACodeAddress: Pointer; const AArgs: TValueArray; ACallConv: TCallConv;
  AResultType: PTypeInfo; AIsStatic: Boolean; AIsConstructor: Boolean): TValue;
begin
  raise EInvocationError.Create('Invoke by a routine''s address is not available; use TRttiMethod.Invoke');
end;

initialization

finalization
  FreePool;

end.
