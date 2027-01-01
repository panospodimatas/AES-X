unit TypInfo;
{ gxPascal's TypInfo: run-time type information, with Free Pascal's names and its packed
  layout -- what TypeInfo(T) gives (a kind and a name), the type data after the name (an
  ordinal's range, an enumeration's names, a set's element type, a class's parent and published
  properties ...) and the published properties' values by name: GetOrdProp, SetStrProp,
  GetEnumProp ... The compiler writes the tables (nprtti.c) and each published property's
  reader and writer. Written from Free Pascal's and Delphi's documentation. }

{$MODE DELPHI}

interface

uses
  SysUtils, Variants;

type
  TTypeKind = (tkUnknown, tkInteger, tkChar, tkEnumeration, tkFloat, tkSet, tkMethod, tkSString,
    tkLString, tkAString, tkWString, tkVariant, tkArray, tkRecord, tkInterface, tkClass, tkObject,
    tkWChar, tkBool, tkInt64, tkQWord, tkDynArray, tkInterfaceRaw, tkProcVar, tkUString, tkUChar,
    tkHelper, tkFile, tkClassRef, tkPointer);
  TTypeKinds = set of TTypeKind;

const
  { Delphi's names }
  tkAnsiChar = tkChar;
  tkWideChar = tkWChar;
  tkShortString = tkSString;
  tkAnsiString = tkAString;
  tkWideString = tkWString;
  tkUnicodeString = tkUString;
  tkString = tkSString;

  tkAny = [Low(TTypeKind)..High(TTypeKind)];
  tkMethods = [tkMethod];
  tkProperties = tkAny - tkMethods - [tkUnknown];

type
  TOrdType = (otSByte, otUByte, otSWord, otUWord, otSLong, otULong, otSQWord, otUQWord);
  TFloatType = (ftSingle, ftDouble, ftExtended, ftComp, ftCurr);
  TMethodKind = (mkProcedure, mkFunction, mkConstructor, mkDestructor, mkClassProcedure,
    mkClassFunction, mkClassConstructor, mkClassDestructor, mkOperatorOverload);
  TParamFlag = (pfVar, pfConst, pfArray, pfAddress, pfReference, pfOut, pfConstRef, pfHidden, pfHigh,
    pfSelf, pfVmt, pfResult);
  TParamFlags = set of TParamFlag;
  TIntfFlag = (ifHasGuid, ifDispInterface, ifDispatch, ifHasStrGUID);
  TIntfFlags = set of TIntfFlag;
  TIntfFlagsBase = set of TIntfFlag;

const
  { how a property's reader, writer and stored are reached (TPropInfo.PropProcs) }
  ptField = 0;
  ptStatic = 1;
  ptVirtual = 2;
  ptConst = 3;

type
  PTypeInfo = ^TTypeInfo;
  PPTypeInfo = ^PTypeInfo;
  TypeInfoPtr = PPTypeInfo;

  { a type's kind and name; its type data follows the name (GetTypeData) }
  TTypeInfo = packed record
    Kind: TTypeKind;
    Name: ShortString;
  end;

  TArrayTypeData = packed record
  private
    function GetElType: PTypeInfo;
    function GetDims(I: Byte): PTypeInfo;
  public
    property ElType: PTypeInfo read GetElType;
    property Dims[I: Byte]: PTypeInfo read GetDims;
  public
    Size: SizeInt;
    ElCount: SizeInt;
    ElTypeRef: PPTypeInfo;
    DimCount: Byte;
    DimsRef: array[0..255] of PPTypeInfo;
  end;

  PTypeData = ^TTypeData;
  TTypeData = packed record
  private
    function GetBaseType: PTypeInfo;
    function GetCompType: PTypeInfo;
    function GetParentInfo: PTypeInfo;
    function GetIntfParent: PTypeInfo;
    function GetElType: PTypeInfo;
    function GetElType2: PTypeInfo;
    function GetInstanceType: PTypeInfo;
    function GetRefType: PTypeInfo;
    function GetHelperParent: PTypeInfo;
    function GetExtendedInfo: PTypeInfo;
  public
    property HelperParent: PTypeInfo read GetHelperParent;
    property ExtendedInfo: PTypeInfo read GetExtendedInfo;
    property BaseType: PTypeInfo read GetBaseType;
    property CompType: PTypeInfo read GetCompType;
    property ParentInfo: PTypeInfo read GetParentInfo;
    property IntfParent: PTypeInfo read GetIntfParent;
    property ElType: PTypeInfo read GetElType;
    property ElType2: PTypeInfo read GetElType2;
    property InstanceType: PTypeInfo read GetInstanceType;
    property RefType: PTypeInfo read GetRefType;
  public
    case TTypeKind of
      tkUnknown, tkLString, tkWString, tkVariant, tkUString: ();
      tkAString: (CodePage: Word);
      tkInt64, tkQWord, tkInteger, tkChar, tkEnumeration, tkBool, tkWChar, tkSet:
        (OrdType: TOrdType;
         case TTypeKind of
           tkInteger, tkChar, tkEnumeration, tkBool, tkWChar:
             (MinValue, MaxValue: LongInt;
              case TTypeKind of
                tkEnumeration: (BaseTypeRef: PPTypeInfo; NameList: ShortString));
           tkInt64: (MinInt64Value, MaxInt64Value: Int64);
           tkQWord: (MinQWordValue, MaxQWordValue: QWord);
           tkSet: (SetSize: SizeInt; CompTypeRef: PPTypeInfo));
      tkFloat: (FloatType: TFloatType);
      tkSString: (MaxLength: Byte);
      tkClass: (ClassType: TClass; ParentInfoRef: PPTypeInfo; PropCount: SmallInt; UnitName: ShortString);
      tkRecord: (RecInitInfo: Pointer; RecSize: LongInt; TotalFieldCount: LongInt);
      tkMethod: (MethodKind: TMethodKind; ParamCount: Byte; ParamList: array[0..1023] of Char);
      tkInterface: (IntfParentRef: PPTypeInfo; IntfFlags: TIntfFlagsBase; GUID: TGUID; IntfUnit: ShortString);
      tkDynArray: (elSize: SizeUInt; elType2Ref: PPTypeInfo; varType: LongInt; elTypeRef: PPTypeInfo; DynUnitName: ShortString);
      tkArray: (ArrayData: TArrayTypeData);
      tkClassRef: (InstanceTypeRef: PPTypeInfo);
      tkPointer: (RefTypeRef: PPTypeInfo);
      tkHelper: (HelperParentRef: PPTypeInfo; ExtendedInfoRef: PPTypeInfo; HelperProps: SmallInt; HelperUnit: ShortString);
  end;

  { a published property: its type, reader, writer, stored, index, default, its number among
    the class's (ancestors' first) and its name }
  PPropInfo = ^TPropInfo;
  TPropInfo = packed record
  private
    function GetPropType: PTypeInfo;
  public
    property PropType: PTypeInfo read GetPropType;
  public
    PropTypeRef: PPTypeInfo;
    GetProc: CodePointer;
    SetProc: CodePointer;
    StoredProc: CodePointer;
    Index: LongInt;
    Default: LongInt;
    NameIndex: SmallInt;
    PropProcs: Byte;
    Name: ShortString;
  end;

  TPropList = array[0..65535] of PPropInfo;
  PPropList = ^TPropList;

  EPropertyError = class(Exception);
  EPropertyConvertError = class(Exception);

const
  BooleanIdents: array[Boolean] of string = ('False', 'True');

{ Types }
function GetTypeData(TypeInfo: PTypeInfo): PTypeData;
function GetEnumName(TypeInfo: PTypeInfo; Value: Integer): string;
function GetEnumValue(TypeInfo: PTypeInfo; const Name: string): Integer;
function GetEnumNameCount(Enum1: PTypeInfo): SizeInt;
function SetToString(TypeInfo: PTypeInfo; Value: LongInt; Brackets: Boolean = False): string; overload;
function SetToString(PropInfo: PPropInfo; Value: LongInt; Brackets: Boolean = False): string; overload;
function SetToString(TypeInfo: PTypeInfo; Value: Pointer; Brackets: Boolean = False): string; overload;
function SetToString(PropInfo: PPropInfo; Value: Pointer; Brackets: Boolean = False): string; overload;
function StringToSet(TypeInfo: PTypeInfo; const Value: string): LongInt; overload;
function StringToSet(PropInfo: PPropInfo; const Value: string): LongInt; overload;
procedure StringToSet(TypeInfo: PTypeInfo; const Value: string; Result: Pointer); overload;
procedure StringToSet(PropInfo: PPropInfo; const Value: string; Result: Pointer); overload;

{ Properties }
function GetPropInfo(TypeInfo: PTypeInfo; const PropName: string): PPropInfo; overload;
function GetPropInfo(TypeInfo: PTypeInfo; const PropName: string; AKinds: TTypeKinds): PPropInfo; overload;
function GetPropInfo(Instance: TObject; const PropName: string): PPropInfo; overload;
function GetPropInfo(Instance: TObject; const PropName: string; AKinds: TTypeKinds): PPropInfo; overload;
function GetPropInfo(AClass: TClass; const PropName: string): PPropInfo; overload;
function GetPropInfo(AClass: TClass; const PropName: string; AKinds: TTypeKinds): PPropInfo; overload;
function FindPropInfo(Instance: TObject; const PropName: string): PPropInfo; overload;
function FindPropInfo(AClass: TClass; const PropName: string): PPropInfo; overload;
procedure GetPropInfos(TypeInfo: PTypeInfo; PropList: PPropList);
function GetPropList(TypeInfo: PTypeInfo; TypeKinds: TTypeKinds; PropList: PPropList; Sorted: Boolean = True): LongInt; overload;
function GetPropList(TypeInfo: PTypeInfo; out PropList: PPropList): SizeInt; overload;
function GetPropList(AClass: TClass; out PropList: PPropList): Integer; overload;
function GetPropList(Instance: TObject; out PropList: PPropList): Integer; overload;
function IsPublishedProp(Instance: TObject; const PropName: string): Boolean; overload;
function IsPublishedProp(AClass: TClass; const PropName: string): Boolean; overload;
function IsStoredProp(Instance: TObject; PropInfo: PPropInfo): Boolean; overload;
function IsStoredProp(Instance: TObject; const PropName: string): Boolean; overload;
function PropIsType(Instance: TObject; const PropName: string; TypeKind: TTypeKind): Boolean; overload;
function PropIsType(AClass: TClass; const PropName: string; TypeKind: TTypeKind): Boolean; overload;
function PropType(Instance: TObject; const PropName: string): TTypeKind; overload;
function PropType(AClass: TClass; const PropName: string): TTypeKind; overload;

{ Property values }
function GetOrdProp(Instance: TObject; PropInfo: PPropInfo): Int64; overload;
function GetOrdProp(Instance: TObject; const PropName: string): Int64; overload;
procedure SetOrdProp(Instance: TObject; PropInfo: PPropInfo; Value: Int64); overload;
procedure SetOrdProp(Instance: TObject; const PropName: string; Value: Int64); overload;
function GetEnumProp(Instance: TObject; PropInfo: PPropInfo): string; overload;
function GetEnumProp(Instance: TObject; const PropName: string): string; overload;
procedure SetEnumProp(Instance: TObject; PropInfo: PPropInfo; const Value: string); overload;
procedure SetEnumProp(Instance: TObject; const PropName: string; const Value: string); overload;
function GetSetProp(Instance: TObject; PropInfo: PPropInfo; Brackets: Boolean = False): string; overload;
function GetSetProp(Instance: TObject; const PropName: string; Brackets: Boolean = False): string; overload;
procedure SetSetProp(Instance: TObject; PropInfo: PPropInfo; const Value: string); overload;
procedure SetSetProp(Instance: TObject; const PropName: string; const Value: string); overload;
function GetStrProp(Instance: TObject; PropInfo: PPropInfo): string; overload;
function GetStrProp(Instance: TObject; const PropName: string): string; overload;
procedure SetStrProp(Instance: TObject; PropInfo: PPropInfo; const Value: string); overload;
procedure SetStrProp(Instance: TObject; const PropName: string; const Value: string); overload;
function GetWideStrProp(Instance: TObject; PropInfo: PPropInfo): WideString; overload;
function GetWideStrProp(Instance: TObject; const PropName: string): WideString; overload;
procedure SetWideStrProp(Instance: TObject; PropInfo: PPropInfo; const Value: WideString); overload;
procedure SetWideStrProp(Instance: TObject; const PropName: string; const Value: WideString); overload;
function GetUnicodeStrProp(Instance: TObject; PropInfo: PPropInfo): UnicodeString; overload;
function GetUnicodeStrProp(Instance: TObject; const PropName: string): UnicodeString; overload;
procedure SetUnicodeStrProp(Instance: TObject; PropInfo: PPropInfo; const Value: UnicodeString); overload;
procedure SetUnicodeStrProp(Instance: TObject; const PropName: string; const Value: UnicodeString); overload;
function GetFloatProp(Instance: TObject; PropInfo: PPropInfo): Extended; overload;
function GetFloatProp(Instance: TObject; const PropName: string): Extended; overload;
procedure SetFloatProp(Instance: TObject; PropInfo: PPropInfo; Value: Extended); overload;
procedure SetFloatProp(Instance: TObject; const PropName: string; Value: Extended); overload;
function GetInt64Prop(Instance: TObject; PropInfo: PPropInfo): Int64; overload;
function GetInt64Prop(Instance: TObject; const PropName: string): Int64; overload;
procedure SetInt64Prop(Instance: TObject; PropInfo: PPropInfo; const Value: Int64); overload;
procedure SetInt64Prop(Instance: TObject; const PropName: string; const Value: Int64); overload;
function GetObjectProp(Instance: TObject; PropInfo: PPropInfo; MinClass: TClass = nil): TObject; overload;
function GetObjectProp(Instance: TObject; const PropName: string; MinClass: TClass = nil): TObject; overload;
procedure SetObjectProp(Instance: TObject; PropInfo: PPropInfo; Value: TObject); overload;
procedure SetObjectProp(Instance: TObject; const PropName: string; Value: TObject); overload;
function GetObjectPropClass(Instance: TObject; const PropName: string): TClass; overload;
function GetObjectPropClass(AClass: TClass; const PropName: string): TClass; overload;
function GetPointerProp(Instance: TObject; PropInfo: PPropInfo): Pointer; overload;
function GetPointerProp(Instance: TObject; const PropName: string): Pointer; overload;
procedure SetPointerProp(Instance: TObject; PropInfo: PPropInfo; Value: Pointer); overload;
procedure SetPointerProp(Instance: TObject; const PropName: string; Value: Pointer); overload;
function GetMethodProp(Instance: TObject; PropInfo: PPropInfo): TMethod; overload;
function GetMethodProp(Instance: TObject; const PropName: string): TMethod; overload;
procedure SetMethodProp(Instance: TObject; PropInfo: PPropInfo; const Value: TMethod); overload;
procedure SetMethodProp(Instance: TObject; const PropName: string; const Value: TMethod); overload;
function GetInterfaceProp(Instance: TObject; PropInfo: PPropInfo): IInterface; overload;
function GetInterfaceProp(Instance: TObject; const PropName: string): IInterface; overload;
function GetVariantProp(Instance: TObject; PropInfo: PPropInfo): Variant; overload;
function GetVariantProp(Instance: TObject; const PropName: string): Variant; overload;
procedure SetVariantProp(Instance: TObject; PropInfo: PPropInfo; const Value: Variant); overload;
procedure SetVariantProp(Instance: TObject; const PropName: string; const Value: Variant); overload;
{ Any published property's value as a Variant (an enumeration's or a set's as text when
  PreferStrings), and set from one }
function GetPropValue(Instance: TObject; PropInfo: PPropInfo; PreferStrings: Boolean = True): Variant; overload;
function GetPropValue(Instance: TObject; const PropName: string; PreferStrings: Boolean = True): Variant; overload;
procedure SetPropValue(Instance: TObject; PropInfo: PPropInfo; const Value: Variant); overload;
procedure SetPropValue(Instance: TObject; const PropName: string; const Value: Variant); overload;

implementation

type
  { the readers and writers the compiler writes for each published property (parse.c,
    p_rtti_thunks), by the kind of its type }
  { a property table's count: after a name, so at an odd address too, where a 68000 reads no word }
  TCountAt = packed record
    N: Word;
  end;
  PCountAt = ^TCountAt;
  TOrdGetter = function(O: Pointer): Int64;
  TOrdSetter = procedure(O: Pointer; V: Int64);
  TFloatGetter = function(O: Pointer): Double;
  TFloatSetter = procedure(O: Pointer; V: Double);
  TStrGetter = function(O: Pointer): AnsiString;
  TStrSetter = procedure(O: Pointer; const V: AnsiString);
  TPtrGetter = function(O: Pointer): Pointer;
  TPtrSetter = procedure(O: Pointer; V: Pointer);
  TMethodGetter = function(O: Pointer): TMethod;
  TMethodSetter = procedure(O: Pointer; const V: TMethod);
  TIntfGetter = function(O: Pointer): IInterface;
  TVariantGetter = function(O: Pointer): Variant;
  TVariantSetter = procedure(O: Pointer; const V: Variant);

{ TTypeData's and TPropInfo's references }

function Deref(P: PPTypeInfo): PTypeInfo;
begin
  if P = nil then
    Result := nil
  else
    Result := P^;
end;

function TTypeData.GetBaseType: PTypeInfo;
begin
  Result := Deref(BaseTypeRef);
end;

function TTypeData.GetCompType: PTypeInfo;
begin
  Result := Deref(CompTypeRef);
end;

function TTypeData.GetParentInfo: PTypeInfo;
begin
  Result := Deref(ParentInfoRef);
end;

function TTypeData.GetIntfParent: PTypeInfo;
begin
  Result := Deref(IntfParentRef);
end;

function TTypeData.GetElType: PTypeInfo;
begin
  Result := Deref(elTypeRef);
end;

function TTypeData.GetElType2: PTypeInfo;
begin
  Result := Deref(elType2Ref);
end;

function TTypeData.GetInstanceType: PTypeInfo;
begin
  Result := Deref(InstanceTypeRef);
end;

function TTypeData.GetRefType: PTypeInfo;
begin
  Result := Deref(RefTypeRef);
end;

function TTypeData.GetHelperParent: PTypeInfo;
begin
  Result := Deref(HelperParentRef);
end;

function TTypeData.GetExtendedInfo: PTypeInfo;
begin
  Result := Deref(ExtendedInfoRef);
end;

function TArrayTypeData.GetElType: PTypeInfo;
begin
  Result := Deref(ElTypeRef);
end;

function TArrayTypeData.GetDims(I: Byte): PTypeInfo;
begin
  Result := Deref(DimsRef[I]);
end;

function TPropInfo.GetPropType: PTypeInfo;
begin
  Result := Deref(PropTypeRef);
end;

{ Types }

function GetTypeData(TypeInfo: PTypeInfo): PTypeData;
var
  P: PByte;
begin
  { the kind, the name's length and characters, then the data }
  P := PByte(TypeInfo);
  Result := PTypeData(P + 2 + P[1]);
end;

{ The ShortString after S }
function NextName(S: PByte): PByte;
begin
  Result := S + 1 + S^;
end;

function NameOf(S: PByte): string;
var
  T: ShortString;
begin
  Move(S^, T, S^ + 1);
  Result := T;
end;

{ An enumeration's host's type data: the one with the names }
function EnumData(TypeInfo: PTypeInfo): PTypeData;
var
  B: PTypeInfo;
begin
  Result := GetTypeData(TypeInfo);
  B := Result^.BaseType;
  if (B <> nil) and (B <> TypeInfo) then
    Result := GetTypeData(B);
end;

function GetEnumName(TypeInfo: PTypeInfo; Value: Integer): string;
var
  TD: PTypeData;
  P: PByte;
  I: Integer;
begin
  if TypeInfo^.Kind = tkBool then
  begin
    if Value = 0 then
      Result := BooleanIdents[False]
    else if Value = 1 then
      Result := BooleanIdents[True]
    else
      Result := '';
    Exit;
  end;
  if TypeInfo^.Kind <> tkEnumeration then
  begin
    Result := IntToStr(Value);
    Exit;
  end;
  TD := EnumData(TypeInfo);
  if (Value < TD^.MinValue) or (Value > TD^.MaxValue) then
  begin
    Result := '';
    Exit;
  end;
  P := @TD^.NameList;
  for I := TD^.MinValue to Value - 1 do
    P := NextName(P);
  Result := NameOf(P);
end;

function GetEnumValue(TypeInfo: PTypeInfo; const Name: string): Integer;
var
  TD: PTypeData;
  P: PByte;
  I: Integer;
begin
  Result := -1;
  if Name = '' then
    Exit;
  if TypeInfo^.Kind = tkBool then
  begin
    if CompareText(Name, BooleanIdents[False]) = 0 then
      Result := 0
    else if CompareText(Name, BooleanIdents[True]) = 0 then
      Result := 1;
    Exit;
  end;
  if TypeInfo^.Kind <> tkEnumeration then
    Exit;
  TD := EnumData(TypeInfo);
  P := @TD^.NameList;
  for I := TD^.MinValue to TD^.MaxValue do
  begin
    if CompareText(NameOf(P), Name) = 0 then
    begin
      Result := I;
      Exit;
    end;
    P := NextName(P);
  end;
end;

function GetEnumNameCount(Enum1: PTypeInfo): SizeInt;
var
  TD: PTypeData;
begin
  if Enum1^.Kind = tkBool then
    Result := 2
  else
  begin
    TD := EnumData(Enum1);
    Result := TD^.MaxValue - TD^.MinValue + 1;
  end;
end;

function SetToString(TypeInfo: PTypeInfo; Value: LongInt; Brackets: Boolean): string;
var
  Elem: PTypeInfo;
  I: Integer;
begin
  Result := '';
  Elem := GetTypeData(TypeInfo)^.CompType;
  for I := 0 to 31 do
    if (Value and (LongInt(1) shl I)) <> 0 then
    begin
      if Result <> '' then
        Result := Result + ',';
      if Elem <> nil then
        Result := Result + GetEnumName(Elem, I)
      else
        Result := Result + IntToStr(I);
    end;
  if Brackets then
    Result := '[' + Result + ']';
end;

function SetToString(PropInfo: PPropInfo; Value: LongInt; Brackets: Boolean): string;
begin
  Result := SetToString(PropInfo^.PropType, Value, Brackets);
end;

{ A set of any size, its bytes at Value (its element type's values from 0) }
function SetToString(TypeInfo: PTypeInfo; Value: Pointer; Brackets: Boolean): string;
var
  TD: PTypeData;
  Elem: PTypeInfo;
  Bytes: PByte;
  I, N: Integer;
begin
  Result := '';
  TD := GetTypeData(TypeInfo);
  Elem := TD^.CompType;
  Bytes := Value;
  N := TD^.SetSize * 8;
  for I := 0 to N - 1 do
    if (Bytes[I shr 3] and (1 shl (I and 7))) <> 0 then
    begin
      if Result <> '' then
        Result := Result + ',';
      if Elem <> nil then
        Result := Result + GetEnumName(Elem, I)
      else
        Result := Result + IntToStr(I);
    end;
  if Brackets then
    Result := '[' + Result + ']';
end;

function SetToString(PropInfo: PPropInfo; Value: Pointer; Brackets: Boolean): string;
begin
  Result := SetToString(PropInfo^.PropType, Value, Brackets);
end;

function StringToSet(TypeInfo: PTypeInfo; const Value: string): LongInt;
var
  Elem: PTypeInfo;
  S, W: string;
  I, V: Integer;
begin
  Result := 0;
  Elem := GetTypeData(TypeInfo)^.CompType;
  S := Value;
  for I := 1 to Length(S) do
    if (S[I] = '[') or (S[I] = ']') then
      S[I] := ' ';
  S := Trim(S);
  while S <> '' do
  begin
    I := Pos(',', S);
    if I = 0 then
    begin
      W := Trim(S);
      S := '';
    end
    else
    begin
      W := Trim(Copy(S, 1, I - 1));
      S := Trim(Copy(S, I + 1, Length(S)));
    end;
    if W = '' then
      Continue;
    if Elem <> nil then
      V := GetEnumValue(Elem, W)
    else
      V := StrToIntDef(W, -1);
    if (V < 0) or (V > 31) then
      raise EPropertyError.CreateFmt('Unknown set element "%s"', [W]);
    Result := Result or (LongInt(1) shl V);
  end;
end;

function StringToSet(PropInfo: PPropInfo; const Value: string): LongInt;
begin
  Result := StringToSet(PropInfo^.PropType, Value);
end;

procedure StringToSet(TypeInfo: PTypeInfo; const Value: string; Result: Pointer);
var
  TD: PTypeData;
  Elem: PTypeInfo;
  Bytes: PByte;
  S, W: string;
  I, V: Integer;
begin
  TD := GetTypeData(TypeInfo);
  Elem := TD^.CompType;
  Bytes := Result;
  FillChar(Bytes^, TD^.SetSize, 0);
  S := Value;
  for I := 1 to Length(S) do
    if (S[I] = '[') or (S[I] = ']') then
      S[I] := ' ';
  S := Trim(S);
  while S <> '' do
  begin
    I := Pos(',', S);
    if I = 0 then
    begin
      W := Trim(S);
      S := '';
    end
    else
    begin
      W := Trim(Copy(S, 1, I - 1));
      S := Trim(Copy(S, I + 1, Length(S)));
    end;
    if W = '' then
      Continue;
    if Elem <> nil then
      V := GetEnumValue(Elem, W)
    else
      V := StrToIntDef(W, -1);
    if (V < 0) or (V >= TD^.SetSize * 8) then
      raise EPropertyError.CreateFmt('Unknown set element "%s"', [W]);
    Bytes[V shr 3] := Bytes[V shr 3] or (1 shl (V and 7));
  end;
end;

procedure StringToSet(PropInfo: PPropInfo; const Value: string; Result: Pointer);
begin
  StringToSet(PropInfo^.PropType, Value, Result);
end;

{ Properties }

{ The class's own property table: its count, then the properties }
function PropTable(TD: PTypeData): PByte;
begin
  Result := PByte(@TD^.UnitName);
  Result := NextName(Result);
end;

function NextProp(P: PPropInfo): PPropInfo;
begin
  Result := PPropInfo(NextName(PByte(@P^.Name)));
end;

function GetPropInfo(TypeInfo: PTypeInfo; const PropName: string): PPropInfo;
var
  TD: PTypeData;
  T: PByte;
  P: PPropInfo;
  I, N: Integer;
begin
  Result := nil;
  while (TypeInfo <> nil) and (TypeInfo^.Kind = tkClass) do
  begin
    TD := GetTypeData(TypeInfo);
    T := PropTable(TD);
    N := PCountAt(T)^.N;
    P := PPropInfo(T + 2);
    for I := 1 to N do
    begin
      if CompareText(NameOf(PByte(@P^.Name)), PropName) = 0 then
      begin
        Result := P;
        Exit;
      end;
      P := NextProp(P);
    end;
    TypeInfo := TD^.ParentInfo;
  end;
end;

function GetPropInfo(TypeInfo: PTypeInfo; const PropName: string; AKinds: TTypeKinds): PPropInfo;
begin
  Result := GetPropInfo(TypeInfo, PropName);
  if (Result <> nil) and (AKinds <> []) and not (Result^.PropType^.Kind in AKinds) then
    Result := nil;
end;

function GetPropInfo(Instance: TObject; const PropName: string): PPropInfo;
begin
  Result := GetPropInfo(PTypeInfo(Instance.ClassInfo), PropName);
end;

function GetPropInfo(Instance: TObject; const PropName: string; AKinds: TTypeKinds): PPropInfo;
begin
  Result := GetPropInfo(PTypeInfo(Instance.ClassInfo), PropName, AKinds);
end;

function GetPropInfo(AClass: TClass; const PropName: string): PPropInfo;
begin
  Result := GetPropInfo(PTypeInfo(AClass.ClassInfo), PropName);
end;

function GetPropInfo(AClass: TClass; const PropName: string; AKinds: TTypeKinds): PPropInfo;
begin
  Result := GetPropInfo(PTypeInfo(AClass.ClassInfo), PropName, AKinds);
end;

function FindPropInfo(Instance: TObject; const PropName: string): PPropInfo;
begin
  Result := GetPropInfo(Instance, PropName);
  if Result = nil then
    raise EPropertyError.CreateFmt('Unknown property: "%s"', [PropName]);
end;

function FindPropInfo(AClass: TClass; const PropName: string): PPropInfo;
begin
  Result := GetPropInfo(AClass, PropName);
  if Result = nil then
    raise EPropertyError.CreateFmt('Unknown property: "%s"', [PropName]);
end;

procedure GetPropInfos(TypeInfo: PTypeInfo; PropList: PPropList);
var
  TD: PTypeData;
  T: PByte;
  P: PPropInfo;
  I, N: Integer;
begin
  { each property at its NameIndex: the ancestors' first; one a descendant publishes again, the
    descendant's }
  if (TypeInfo = nil) or (TypeInfo^.Kind <> tkClass) then
    Exit;
  FillChar(PropList^, GetTypeData(TypeInfo)^.PropCount * SizeOf(Pointer), 0);
  while (TypeInfo <> nil) and (TypeInfo^.Kind = tkClass) do
  begin
    TD := GetTypeData(TypeInfo);
    T := PropTable(TD);
    N := PCountAt(T)^.N;
    P := PPropInfo(T + 2);
    for I := 1 to N do
    begin
      if PropList^[P^.NameIndex] = nil then
        PropList^[P^.NameIndex] := P;
      P := NextProp(P);
    end;
    TypeInfo := TD^.ParentInfo;
  end;
end;

function GetPropList(TypeInfo: PTypeInfo; TypeKinds: TTypeKinds; PropList: PPropList; Sorted: Boolean): LongInt;
var
  All: PPropList;
  N, I, J: Integer;
  T: PPropInfo;
begin
  Result := 0;
  if (TypeInfo = nil) or (TypeInfo^.Kind <> tkClass) then
    Exit;
  N := GetTypeData(TypeInfo)^.PropCount;
  if N = 0 then
    Exit;
  GetMem(All, N * SizeOf(Pointer));
  GetPropInfos(TypeInfo, All);
  for I := 0 to N - 1 do
    if All^[I]^.PropType^.Kind in TypeKinds then
    begin
      if PropList <> nil then
        PropList^[Result] := All^[I];
      Inc(Result);
    end;
  FreeMem(All);
  if Sorted and (PropList <> nil) then
    for I := 1 to Result - 1 do
    begin
      J := I;
      while (J > 0) and (CompareText(NameOf(PByte(@PropList^[J - 1]^.Name)), NameOf(PByte(@PropList^[J]^.Name))) > 0) do
      begin
        T := PropList^[J - 1];
        PropList^[J - 1] := PropList^[J];
        PropList^[J] := T;
        Dec(J);
      end;
    end;
end;

function GetPropList(TypeInfo: PTypeInfo; out PropList: PPropList): SizeInt;
begin
  PropList := nil;
  Result := 0;
  if (TypeInfo = nil) or (TypeInfo^.Kind <> tkClass) then
    Exit;
  Result := GetTypeData(TypeInfo)^.PropCount;
  if Result > 0 then
  begin
    GetMem(PropList, Result * SizeOf(Pointer));
    GetPropInfos(TypeInfo, PropList);
  end;
end;

function GetPropList(AClass: TClass; out PropList: PPropList): Integer;
begin
  Result := GetPropList(PTypeInfo(AClass.ClassInfo), PropList);
end;

function GetPropList(Instance: TObject; out PropList: PPropList): Integer;
begin
  Result := GetPropList(PTypeInfo(Instance.ClassInfo), PropList);
end;

function IsPublishedProp(Instance: TObject; const PropName: string): Boolean;
begin
  Result := GetPropInfo(Instance, PropName) <> nil;
end;

function IsPublishedProp(AClass: TClass; const PropName: string): Boolean;
begin
  Result := GetPropInfo(AClass, PropName) <> nil;
end;

function IsStoredProp(Instance: TObject; PropInfo: PPropInfo): Boolean;
begin
  Result := PropInfo^.StoredProc <> nil;
  { not only yes or no, but a method that says so }
  if Result and (PropInfo^.PropProcs and $30 = $10) then
    Result := TOrdGetter(PropInfo^.StoredProc)(Instance) <> 0;
end;

function IsStoredProp(Instance: TObject; const PropName: string): Boolean;
begin
  Result := IsStoredProp(Instance, FindPropInfo(Instance, PropName));
end;

function PropIsType(Instance: TObject; const PropName: string; TypeKind: TTypeKind): Boolean;
begin
  Result := PropType(Instance, PropName) = TypeKind;
end;

function PropIsType(AClass: TClass; const PropName: string; TypeKind: TTypeKind): Boolean;
begin
  Result := PropType(AClass, PropName) = TypeKind;
end;

function PropType(Instance: TObject; const PropName: string): TTypeKind;
begin
  Result := FindPropInfo(Instance, PropName)^.PropType^.Kind;
end;

function PropType(AClass: TClass; const PropName: string): TTypeKind;
begin
  Result := FindPropInfo(AClass, PropName)^.PropType^.Kind;
end;

{ Property values: through the property's reader and writer }

procedure NoReader(PropInfo: PPropInfo);
begin
  raise EPropertyError.CreateFmt('Property "%s" cannot be read', [NameOf(PByte(@PropInfo^.Name))]);
end;

procedure NoWriter(PropInfo: PPropInfo);
begin
  raise EPropertyError.CreateFmt('Property "%s" cannot be written', [NameOf(PByte(@PropInfo^.Name))]);
end;

function GetOrdProp(Instance: TObject; PropInfo: PPropInfo): Int64;
begin
  if PropInfo^.GetProc = nil then
    NoReader(PropInfo);
  case PropInfo^.PropType^.Kind of
    tkClass, tkClassRef, tkPointer:
      Result := Int64(PtrInt(TPtrGetter(PropInfo^.GetProc)(Instance)));
  else
    Result := TOrdGetter(PropInfo^.GetProc)(Instance);
  end;
end;

function GetOrdProp(Instance: TObject; const PropName: string): Int64;
begin
  Result := GetOrdProp(Instance, FindPropInfo(Instance, PropName));
end;

procedure SetOrdProp(Instance: TObject; PropInfo: PPropInfo; Value: Int64);
begin
  if PropInfo^.SetProc = nil then
    NoWriter(PropInfo);
  case PropInfo^.PropType^.Kind of
    tkClass, tkClassRef, tkPointer:
      TPtrSetter(PropInfo^.SetProc)(Instance, Pointer(PtrInt(Value)));
  else
    TOrdSetter(PropInfo^.SetProc)(Instance, Value);
  end;
end;

procedure SetOrdProp(Instance: TObject; const PropName: string; Value: Int64);
begin
  SetOrdProp(Instance, FindPropInfo(Instance, PropName), Value);
end;

function GetEnumProp(Instance: TObject; PropInfo: PPropInfo): string;
begin
  Result := GetEnumName(PropInfo^.PropType, Integer(GetOrdProp(Instance, PropInfo)));
end;

function GetEnumProp(Instance: TObject; const PropName: string): string;
begin
  Result := GetEnumProp(Instance, FindPropInfo(Instance, PropName));
end;

procedure SetEnumProp(Instance: TObject; PropInfo: PPropInfo; const Value: string);
var
  V: Integer;
begin
  V := GetEnumValue(PropInfo^.PropType, Value);
  if V < 0 then
    raise EPropertyError.CreateFmt('Invalid enumeration value: "%s"', [Value]);
  SetOrdProp(Instance, PropInfo, V);
end;

procedure SetEnumProp(Instance: TObject; const PropName: string; const Value: string);
begin
  SetEnumProp(Instance, FindPropInfo(Instance, PropName), Value);
end;

function GetSetProp(Instance: TObject; PropInfo: PPropInfo; Brackets: Boolean): string;
begin
  Result := SetToString(PropInfo^.PropType, LongInt(GetOrdProp(Instance, PropInfo)), Brackets);
end;

function GetSetProp(Instance: TObject; const PropName: string; Brackets: Boolean): string;
begin
  Result := GetSetProp(Instance, FindPropInfo(Instance, PropName), Brackets);
end;

procedure SetSetProp(Instance: TObject; PropInfo: PPropInfo; const Value: string);
begin
  SetOrdProp(Instance, PropInfo, StringToSet(PropInfo^.PropType, Value));
end;

procedure SetSetProp(Instance: TObject; const PropName: string; const Value: string);
begin
  SetSetProp(Instance, FindPropInfo(Instance, PropName), Value);
end;

function GetStrProp(Instance: TObject; PropInfo: PPropInfo): string;
begin
  if PropInfo^.GetProc = nil then
    NoReader(PropInfo);
  Result := TStrGetter(PropInfo^.GetProc)(Instance);
end;

function GetStrProp(Instance: TObject; const PropName: string): string;
begin
  Result := GetStrProp(Instance, FindPropInfo(Instance, PropName));
end;

procedure SetStrProp(Instance: TObject; PropInfo: PPropInfo; const Value: string);
begin
  if PropInfo^.SetProc = nil then
    NoWriter(PropInfo);
  TStrSetter(PropInfo^.SetProc)(Instance, Value);
end;

procedure SetStrProp(Instance: TObject; const PropName: string; const Value: string);
begin
  SetStrProp(Instance, FindPropInfo(Instance, PropName), Value);
end;

function GetWideStrProp(Instance: TObject; PropInfo: PPropInfo): WideString;
begin
  Result := GetStrProp(Instance, PropInfo);
end;

function GetWideStrProp(Instance: TObject; const PropName: string): WideString;
begin
  Result := GetStrProp(Instance, PropName);
end;

procedure SetWideStrProp(Instance: TObject; PropInfo: PPropInfo; const Value: WideString);
begin
  SetStrProp(Instance, PropInfo, Value);
end;

procedure SetWideStrProp(Instance: TObject; const PropName: string; const Value: WideString);
begin
  SetStrProp(Instance, PropName, Value);
end;

function GetUnicodeStrProp(Instance: TObject; PropInfo: PPropInfo): UnicodeString;
begin
  Result := GetStrProp(Instance, PropInfo);
end;

function GetUnicodeStrProp(Instance: TObject; const PropName: string): UnicodeString;
begin
  Result := GetStrProp(Instance, PropName);
end;

procedure SetUnicodeStrProp(Instance: TObject; PropInfo: PPropInfo; const Value: UnicodeString);
begin
  SetStrProp(Instance, PropInfo, Value);
end;

procedure SetUnicodeStrProp(Instance: TObject; const PropName: string; const Value: UnicodeString);
begin
  SetStrProp(Instance, PropName, Value);
end;

function GetFloatProp(Instance: TObject; PropInfo: PPropInfo): Extended;
begin
  if PropInfo^.GetProc = nil then
    NoReader(PropInfo);
  Result := TFloatGetter(PropInfo^.GetProc)(Instance);
end;

function GetFloatProp(Instance: TObject; const PropName: string): Extended;
begin
  Result := GetFloatProp(Instance, FindPropInfo(Instance, PropName));
end;

procedure SetFloatProp(Instance: TObject; PropInfo: PPropInfo; Value: Extended);
begin
  if PropInfo^.SetProc = nil then
    NoWriter(PropInfo);
  TFloatSetter(PropInfo^.SetProc)(Instance, Value);
end;

procedure SetFloatProp(Instance: TObject; const PropName: string; Value: Extended);
begin
  SetFloatProp(Instance, FindPropInfo(Instance, PropName), Value);
end;

function GetInt64Prop(Instance: TObject; PropInfo: PPropInfo): Int64;
begin
  Result := GetOrdProp(Instance, PropInfo);
end;

function GetInt64Prop(Instance: TObject; const PropName: string): Int64;
begin
  Result := GetOrdProp(Instance, PropName);
end;

procedure SetInt64Prop(Instance: TObject; PropInfo: PPropInfo; const Value: Int64);
begin
  SetOrdProp(Instance, PropInfo, Value);
end;

procedure SetInt64Prop(Instance: TObject; const PropName: string; const Value: Int64);
begin
  SetOrdProp(Instance, PropName, Value);
end;

function GetObjectProp(Instance: TObject; PropInfo: PPropInfo; MinClass: TClass): TObject;
begin
  if PropInfo^.GetProc = nil then
    NoReader(PropInfo);
  Result := TObject(TPtrGetter(PropInfo^.GetProc)(Instance));
  if (MinClass <> nil) and (Result <> nil) and not Result.InheritsFrom(MinClass) then
    Result := nil;
end;

function GetObjectProp(Instance: TObject; const PropName: string; MinClass: TClass): TObject;
begin
  Result := GetObjectProp(Instance, FindPropInfo(Instance, PropName), MinClass);
end;

procedure SetObjectProp(Instance: TObject; PropInfo: PPropInfo; Value: TObject);
begin
  if PropInfo^.SetProc = nil then
    NoWriter(PropInfo);
  TPtrSetter(PropInfo^.SetProc)(Instance, Pointer(Value));
end;

procedure SetObjectProp(Instance: TObject; const PropName: string; Value: TObject);
begin
  SetObjectProp(Instance, FindPropInfo(Instance, PropName), Value);
end;

function GetObjectPropClass(Instance: TObject; const PropName: string): TClass;
begin
  Result := GetObjectPropClass(Instance.ClassType, PropName);
end;

function GetObjectPropClass(AClass: TClass; const PropName: string): TClass;
var
  P: PPropInfo;
begin
  P := FindPropInfo(AClass, PropName);
  if P^.PropType^.Kind <> tkClass then
    raise EPropertyError.CreateFmt('Property "%s" is not a class', [PropName]);
  Result := GetTypeData(P^.PropType)^.ClassType;
end;

function GetPointerProp(Instance: TObject; PropInfo: PPropInfo): Pointer;
begin
  if PropInfo^.GetProc = nil then
    NoReader(PropInfo);
  Result := TPtrGetter(PropInfo^.GetProc)(Instance);
end;

function GetPointerProp(Instance: TObject; const PropName: string): Pointer;
begin
  Result := GetPointerProp(Instance, FindPropInfo(Instance, PropName));
end;

procedure SetPointerProp(Instance: TObject; PropInfo: PPropInfo; Value: Pointer);
begin
  if PropInfo^.SetProc = nil then
    NoWriter(PropInfo);
  TPtrSetter(PropInfo^.SetProc)(Instance, Value);
end;

procedure SetPointerProp(Instance: TObject; const PropName: string; Value: Pointer);
begin
  SetPointerProp(Instance, FindPropInfo(Instance, PropName), Value);
end;

function GetMethodProp(Instance: TObject; PropInfo: PPropInfo): TMethod;
begin
  if PropInfo^.GetProc = nil then
    NoReader(PropInfo);
  Result := TMethodGetter(PropInfo^.GetProc)(Instance);
end;

function GetMethodProp(Instance: TObject; const PropName: string): TMethod;
begin
  Result := GetMethodProp(Instance, FindPropInfo(Instance, PropName));
end;

procedure SetMethodProp(Instance: TObject; PropInfo: PPropInfo; const Value: TMethod);
begin
  if PropInfo^.SetProc = nil then
    NoWriter(PropInfo);
  TMethodSetter(PropInfo^.SetProc)(Instance, Value);
end;

procedure SetMethodProp(Instance: TObject; const PropName: string; const Value: TMethod);
begin
  SetMethodProp(Instance, FindPropInfo(Instance, PropName), Value);
end;

function GetInterfaceProp(Instance: TObject; PropInfo: PPropInfo): IInterface;
begin
  if PropInfo^.GetProc = nil then
    NoReader(PropInfo);
  Result := TIntfGetter(PropInfo^.GetProc)(Instance);
end;

function GetInterfaceProp(Instance: TObject; const PropName: string): IInterface;
begin
  Result := GetInterfaceProp(Instance, FindPropInfo(Instance, PropName));
end;

function GetVariantProp(Instance: TObject; PropInfo: PPropInfo): Variant;
begin
  if PropInfo^.GetProc = nil then
    NoReader(PropInfo);
  Result := TVariantGetter(PropInfo^.GetProc)(Instance);
end;

function GetVariantProp(Instance: TObject; const PropName: string): Variant;
begin
  Result := GetVariantProp(Instance, FindPropInfo(Instance, PropName));
end;

procedure SetVariantProp(Instance: TObject; PropInfo: PPropInfo; const Value: Variant);
begin
  if PropInfo^.SetProc = nil then
    NoWriter(PropInfo);
  TVariantSetter(PropInfo^.SetProc)(Instance, Value);
end;

procedure SetVariantProp(Instance: TObject; const PropName: string; const Value: Variant);
begin
  SetVariantProp(Instance, FindPropInfo(Instance, PropName), Value);
end;

function GetPropValue(Instance: TObject; PropInfo: PPropInfo; PreferStrings: Boolean): Variant;
begin
  case PropInfo^.PropType^.Kind of
    tkInteger, tkChar, tkWChar:
      Result := LongInt(GetOrdProp(Instance, PropInfo));
    tkInt64:
      Result := GetInt64Prop(Instance, PropInfo);
    tkQWord:
      Result := QWord(GetInt64Prop(Instance, PropInfo));
    tkBool:
      Result := GetOrdProp(Instance, PropInfo) <> 0;
    tkEnumeration:
      if PreferStrings then
        Result := GetEnumProp(Instance, PropInfo)
      else
        Result := LongInt(GetOrdProp(Instance, PropInfo));
    tkSet:
      if PreferStrings then
        Result := GetSetProp(Instance, PropInfo)
      else
        Result := LongInt(GetOrdProp(Instance, PropInfo));
    tkFloat:
      Result := Double(GetFloatProp(Instance, PropInfo));
    tkSString, tkLString, tkAString, tkWString, tkUString:
      Result := GetStrProp(Instance, PropInfo);
    tkVariant:
      Result := GetVariantProp(Instance, PropInfo);
    tkClass, tkPointer, tkClassRef:
      Result := Int64(PtrInt(GetPointerProp(Instance, PropInfo)));
    tkInterface:
      Result := GetInterfaceProp(Instance, PropInfo);
  else
    raise EPropertyError.CreateFmt('Property "%s" has no Variant value', [NameOf(PByte(@PropInfo^.Name))]);
  end;
end;

function GetPropValue(Instance: TObject; const PropName: string; PreferStrings: Boolean): Variant;
begin
  Result := GetPropValue(Instance, FindPropInfo(Instance, PropName), PreferStrings);
end;

procedure SetPropValue(Instance: TObject; PropInfo: PPropInfo; const Value: Variant);
begin
  case PropInfo^.PropType^.Kind of
    tkInteger, tkChar, tkWChar, tkInt64, tkQWord:
      SetOrdProp(Instance, PropInfo, Int64(Value));
    tkBool:
      SetOrdProp(Instance, PropInfo, Ord(Boolean(Value)));
    tkEnumeration:
      if VarIsStr(Value) then
        SetEnumProp(Instance, PropInfo, string(Value))
      else
        SetOrdProp(Instance, PropInfo, Int64(Value));
    tkSet:
      if VarIsStr(Value) then
        SetSetProp(Instance, PropInfo, string(Value))
      else
        SetOrdProp(Instance, PropInfo, Int64(Value));
    tkFloat:
      SetFloatProp(Instance, PropInfo, Double(Value));
    tkSString, tkLString, tkAString, tkWString, tkUString:
      SetStrProp(Instance, PropInfo, string(Value));
    tkVariant:
      SetVariantProp(Instance, PropInfo, Value);
  else
    raise EPropertyError.CreateFmt('Property "%s" takes no Variant value', [NameOf(PByte(@PropInfo^.Name))]);
  end;
end;

procedure SetPropValue(Instance: TObject; const PropName: string; const Value: Variant);
begin
  SetPropValue(Instance, FindPropInfo(Instance, PropName), Value);
end;

end.
