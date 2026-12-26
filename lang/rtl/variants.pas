unit Variants;
{ gxPascal's Variants: the Variant type -- a value of any of the simple types, a string, an
  interface or an array of Variants, its type kept with it (VarType) -- with Delphi's and Free
  Pascal's conversions and operators, Null and Unassigned, VarToStr, VarAsType and the variant
  arrays. Variant is a record here: its string and interface are the compiler's to copy and
  release, its conversions and operators are its class operators. A unit naming Variant without
  using this one gets it all the same (the compiler adds it). Written from Delphi's and Free
  Pascal's documentation. }

{$MODE DELPHI}

interface

uses
  SysUtils;

const
  varEmpty = $0000;
  varNull = $0001;
  varSmallint = $0002;
  varInteger = $0003;
  varSingle = $0004;
  varDouble = $0005;
  varCurrency = $0006;
  varDate = $0007;
  varOleStr = $0008;
  varDispatch = $0009;
  varError = $000A;
  varBoolean = $000B;
  varVariant = $000C;
  varUnknown = $000D;
  varDecimal = $000E;
  varShortInt = $0010;
  varByte = $0011;
  varWord = $0012;
  varLongWord = $0013;
  varUInt32 = $0013;
  varInt64 = $0014;
  varQWord = $0015;
  varUInt64 = $0015;
  varRecord = $0024;
  varStrArg = $0048;
  varString = $0100;
  varAny = $0101;
  varUString = $0102;
  varTypeMask = $0FFF;
  varArray = $2000;
  varByRef = $4000;

type
  TVarType = Word;

  EVariantError = class(Exception);
  EVariantTypeCastError = class(EVariantError);
  EVariantInvalidOpError = class(EVariantError);
  EVariantOverflowError = class(EVariantError);
  EVariantArrayCreateError = class(EVariantError);
  EVariantBadIndexError = class(EVariantError);
  EVariantArrayBoundsError = class(EVariantError);

  { A value of any kind and its kind. Its layout is TVarData's: the type, then the integers, the
    reals, the string and the interface each in a place of its own }
  PVariant = ^Variant;
  Variant = record
  private
    FType: TVarType;
    FInt: Int64;
    FFloat: Double;
    FStr: string;
    FIntf: IInterface;
    function GetItem(Index: Integer): Variant;
    procedure SetItem(Index: Integer; const Value: Variant);
  public
    property Items[Index: Integer]: Variant read GetItem write SetItem; default;
    class operator Implicit(V: ShortInt): Variant;
    class operator Implicit(V: SmallInt): Variant;
    class operator Implicit(V: LongInt): Variant;
    class operator Implicit(V: Int64): Variant;
    class operator Implicit(V: Byte): Variant;
    class operator Implicit(V: Word): Variant;
    class operator Implicit(V: LongWord): Variant;
    class operator Implicit(V: QWord): Variant;
    class operator Implicit(V: Single): Variant;
    class operator Implicit(V: Double): Variant;
    class operator Implicit(V: Boolean): Variant;
    class operator Implicit(const V: string): Variant;
    class operator Implicit(V: Char): Variant;
    class operator Implicit(const V: IInterface): Variant;
    class operator Implicit(const V: TBytes): Variant;
    class operator Implicit(const V: Variant): ShortInt;
    class operator Implicit(const V: Variant): SmallInt;
    class operator Implicit(const V: Variant): LongInt;
    class operator Implicit(const V: Variant): Int64;
    class operator Implicit(const V: Variant): Byte;
    class operator Implicit(const V: Variant): Word;
    class operator Implicit(const V: Variant): LongWord;
    class operator Implicit(const V: Variant): QWord;
    class operator Implicit(const V: Variant): Single;
    class operator Implicit(const V: Variant): Double;
    class operator Implicit(const V: Variant): Boolean;
    class operator Implicit(const V: Variant): string;
    class operator Implicit(const V: Variant): ShortString;
    class operator Implicit(const V: Variant): Char;
    class operator Implicit(const V: Variant): IInterface;
    class operator Implicit(const V: Variant): TBytes;
    class operator Add(const A, B: Variant): Variant;
    class operator Subtract(const A, B: Variant): Variant;
    class operator Multiply(const A, B: Variant): Variant;
    class operator Divide(const A, B: Variant): Variant;
    class operator IntDivide(const A, B: Variant): Variant;
    class operator Modulus(const A, B: Variant): Variant;
    class operator LeftShift(const A, B: Variant): Variant;
    class operator RightShift(const A, B: Variant): Variant;
    class operator LogicalAnd(const A, B: Variant): Variant;
    class operator LogicalOr(const A, B: Variant): Variant;
    class operator LogicalXor(const A, B: Variant): Variant;
    class operator LogicalNot(const A: Variant): Variant;
    class operator Negative(const A: Variant): Variant;
    class operator Positive(const A: Variant): Variant;
    class operator Equal(const A, B: Variant): Boolean;
    class operator NotEqual(const A, B: Variant): Boolean;
    class operator LessThan(const A, B: Variant): Boolean;
    class operator LessThanOrEqual(const A, B: Variant): Boolean;
    class operator GreaterThan(const A, B: Variant): Boolean;
    class operator GreaterThanOrEqual(const A, B: Variant): Boolean;
  end;
  OleVariant = Variant;

  { TVarData: a Variant's fields by Delphi's and Free Pascal's names, in its layout }
  PVarData = ^TVarData;
  TVarData = record
    VType: TVarType;
    case Integer of
{$IFDEF ENDIAN_BIG}
      { (A12: big-endian -- m68k's: the smaller ones at the Int64's low end, as the value has them) }
      0: (VPad0: array[0..5] of Byte; VSmallInt: SmallInt);
      1: (VPad1: LongInt; VInteger: LongInt);
      2: (VPad2: array[0..6] of Byte; VShortInt: ShortInt);
      3: (VPad3: array[0..6] of Byte; VByte: Byte);
      4: (VPad4: array[0..5] of Byte; VWord: Word);
      5: (VPad5: LongInt; VLongWord: LongWord);
      6: (VInt64: Int64);
      7: (VQWord: QWord);
      8: (VPad8: array[0..5] of Byte; VBoolean: WordBool);
      9: (VPad9: LongInt; VError: LongWord);
{$ELSE}
      0: (VSmallInt: SmallInt);
      1: (VInteger: LongInt);
      2: (VShortInt: ShortInt);
      3: (VByte: Byte);
      4: (VWord: Word);
      5: (VLongWord: LongWord);
      6: (VInt64: Int64);
      7: (VQWord: QWord);
      8: (VBoolean: WordBool);
      9: (VError: LongWord);
{$ENDIF}
      10: (VReals: Int64; VDouble: Double);
      11: (VReals2: Int64; VDate: Double);
      12: (VReals3: Int64; VCurrency: Double);
      13: (VStrings: Int64; VStrings2: Double; VString: Pointer);
      14: (VStrings3: Int64; VStrings4: Double; VOleStr: Pointer);
      15: (VStrings5: Int64; VStrings6: Double; VUString: Pointer);
      16: (VAnys: Int64; VAnys2: Double; VAnys3: Pointer; VUnknown: Pointer);
      17: (VAnys4: Int64; VAnys5: Double; VAnys6: Pointer; VDispatch: Pointer);
      18: (VAnys7: Int64; VAnys8: Double; VAnys9: Pointer; VArray: Pointer);
  end;

  TVariantRelationship = (vrEqual, vrLessThan, vrGreaterThan, vrNotEqual);

  TVarArrayBound = record
    ElementCount: LongInt;
    LowBound: LongInt;
  end;

{ Values }
function Null: Variant;
function Unassigned: Variant;
function VarType(const V: Variant): TVarType;
function VarTypeAsText(const VType: TVarType): string;
function VarIsType(const V: Variant; AVarType: TVarType): Boolean; overload;
function VarIsType(const V: Variant; const AVarTypes: array of TVarType): Boolean; overload;
function VarIsNull(const V: Variant): Boolean;
function VarIsEmpty(const V: Variant): Boolean;
function VarIsClear(const V: Variant): Boolean;
function VarIsNumeric(const V: Variant): Boolean;
function VarIsOrdinal(const V: Variant): Boolean;
function VarIsFloat(const V: Variant): Boolean;
function VarIsStr(const V: Variant): Boolean;
function VarIsBool(const V: Variant): Boolean;
function VarIsArray(const V: Variant): Boolean;
function VarToStr(const V: Variant): string;
function VarToStrDef(const V: Variant; const ADefault: string): string;
function VarToWideStr(const V: Variant): WideString;
function VarToDateTime(const V: Variant): TDateTime;
function VarFromDateTime(const DateTime: TDateTime): Variant;
function VarAsType(const V: Variant; AVarType: TVarType): Variant;
function VarSameValue(const A, B: Variant): Boolean;
procedure VarClear(var V: Variant);
procedure VarCopy(var Dest: Variant; const Source: Variant);
function VarCompareValue(const A, B: Variant): TVariantRelationship;

{ Variant arrays (one dimension or more, their elements one after another) }
function VarArrayCreate(const Bounds: array of Integer; AVarType: TVarType): Variant;
function VarArrayOf(const Values: array of Variant): Variant;
function VarArrayDimCount(const A: Variant): Integer;
function VarArrayLowBound(const A: Variant; Dim: Integer): Integer;
function VarArrayHighBound(const A: Variant; Dim: Integer): Integer;
function VarArrayGet(const A: Variant; const Indices: array of Integer): Variant;
procedure VarArrayPut(var A: Variant; const Value: Variant; const Indices: array of Integer);

{ dynamic arrays: their elements in a variant array (TBytes: varByte's) and back }
procedure DynArrayToVariant(var V: Variant; const DynArray: TBytes); overload;
procedure DynArrayFromVariant(var DynArray: TBytes; const V: Variant); overload;

{ Values of another unit's (FmtBCD's): VarCustom's type is AVarType, its text and its number the
  value's (Variants computes with them as with a Double); VarCustomData gives the value back }
type
  INPVarCustom = interface
    function ToText: string;
    function ToFloat: Double;
    function Data: Pointer;
  end;

const
  varCustomFirst = $010F;

function VarCustom(const Value: INPVarCustom; AVarType: TVarType): Variant;
function VarIsCustom(const V: Variant): Boolean;
function VarCustomData(const V: Variant): Pointer;

implementation

type
  { A variant array: its bounds and elements, shared by the Variants holding it }
  INPVarArray = interface
    function Data: Pointer;
  end;

  TNPVarArray = class(TInterfacedObject, INPVarArray)
  public
    ElemType: TVarType;
    Dims: array of TVarArrayBound;
    Items: array of Variant;
    function Data: Pointer;
  end;

function TNPVarArray.Data: Pointer;
begin
  Result := Self;
end;

const
  CVariantDate = 7;

function TypeName(T: TVarType): string;
begin
  Result := VarTypeAsText(T);
end;

procedure CastError(const V: Variant; const ToType: string);
begin
  raise EVariantTypeCastError.CreateFmt('Could not convert variant of type (%s) into type (%s)', [TypeName(V.FType), ToType]);
end;

procedure TextError(const V: Variant; const ToType: string);
begin
  raise EVariantError.CreateFmt('Could not convert variant of type (%s) into type (%s)', [TypeName(V.FType), ToType]);
end;

procedure OpError(const A, B: Variant);
begin
  raise EVariantInvalidOpError.CreateFmt('Invalid variant operation (%s, %s)', [TypeName(A.FType), TypeName(B.FType)]);
end;

function MakeInt(T: TVarType; V: Int64): Variant;
begin
  Result.FType := T;
  Result.FInt := V;
end;

function MakeFloat(T: TVarType; V: Double): Variant;
begin
  Result.FType := T;
  Result.FFloat := V;
end;

function MakeStr(const S: string): Variant;
begin
  Result.FType := varString;
  Result.FStr := S;
end;

function MakeBool(B: Boolean): Variant;
begin
  Result.FType := varBoolean;
  if B then
    Result.FInt := -1
  else
    Result.FInt := 0;
end;

function IsIntType(T: TVarType): Boolean;
begin
  case T of
    varSmallint, varInteger, varShortInt, varByte, varWord, varLongWord, varInt64, varQWord, varError:
      Result := True;
  else
    Result := False;
  end;
end;

function IsFloatType(T: TVarType): Boolean;
begin
  Result := (T = varSingle) or (T = varDouble) or (T = varCurrency) or (T = varDate);
end;

function IsStrType(T: TVarType): Boolean;
begin
  Result := (T = varString) or (T = varUString) or (T = varOleStr);
end;

{ The value as an integer, a real, a string, a Boolean (strings read as numbers) }
function AsInt64(const V: Variant; const ToType: string): Int64;
var
  D: Double;
begin
  case V.FType of
    varEmpty:
      Result := 0;
    varBoolean:
      Result := V.FInt;
    varSingle, varDouble, varCurrency, varDate:
      Result := Round(V.FFloat);
    varString, varUString, varOleStr:
      if not TryStrToInt64(V.FStr, Result) then
      begin
        if TryStrToFloat(V.FStr, D) then
          Result := Round(D)
        else
          TextError(V, ToType);
      end;
  else
    if IsIntType(V.FType) then
      Result := V.FInt
    else if VarIsCustom(V) then
      Result := Round((V.FIntf as INPVarCustom).ToFloat)
    else
    begin
      CastError(V, ToType);
      Result := 0;
    end;
  end;
end;

function AsDouble(const V: Variant; const ToType: string): Double;
begin
  case V.FType of
    varEmpty:
      Result := 0;
    varBoolean:
      Result := V.FInt;
    varSingle, varDouble, varCurrency, varDate:
      Result := V.FFloat;
    varString, varUString, varOleStr:
      if not TryStrToFloat(V.FStr, Result) then
        TextError(V, ToType);
  else
    if V.FType = varQWord then
      Result := QWord(V.FInt)
    else if IsIntType(V.FType) then
      Result := V.FInt
    else if VarIsCustom(V) then
      Result := (V.FIntf as INPVarCustom).ToFloat
    else
    begin
      CastError(V, ToType);
      Result := 0;
    end;
  end;
end;

function AsBool(const V: Variant): Boolean;
var
  I: Int64;
begin
  case V.FType of
    varEmpty:
      Result := False;
    varBoolean:
      Result := V.FInt <> 0;
    varSingle, varDouble, varCurrency, varDate:
      Result := V.FFloat <> 0;
    varString, varUString, varOleStr:
      if SameText(V.FStr, 'True') then
        Result := True
      else if SameText(V.FStr, 'False') then
        Result := False
      else if TryStrToInt64(V.FStr, I) then
        Result := I <> 0
      else
      begin
        CastError(V, 'Boolean');
        Result := False;
      end;
  else
    if IsIntType(V.FType) then
      Result := V.FInt <> 0
    else
    begin
      CastError(V, 'Boolean');
      Result := False;
    end;
  end;
end;

function AsString(const V: Variant): string;
begin
  case V.FType of
    varEmpty:
      Result := '';
    varNull:
      CastError(V, 'String');
    varBoolean:
      if V.FInt <> 0 then
        Result := 'True'
      else
        Result := 'False';
    varSingle, varDouble, varCurrency:
      Result := FloatToStr(V.FFloat);
    varDate:
      Result := DateTimeToStr(V.FFloat);
    varString, varUString, varOleStr:
      Result := V.FStr;
    varQWord:
      Result := UIntToStr(QWord(V.FInt));
  else
    if IsIntType(V.FType) then
      Result := IntToStr(V.FInt)
    else if VarIsCustom(V) then
      Result := (V.FIntf as INPVarCustom).ToText
    else
      CastError(V, 'String');
  end;
end;

{ %s of a Variant, for Format }
procedure FormatText(V: Pointer; R: Pointer); cdecl;
type
  PVar = ^Variant;
  PStr = ^string;
begin
  PStr(R)^ := VarToStr(PVar(V)^);
end;

{ Variant's own }

function Variant.GetItem(Index: Integer): Variant;
begin
  Result := VarArrayGet(Self, [Index]);
end;

procedure Variant.SetItem(Index: Integer; const Value: Variant);
begin
  VarArrayPut(Self, Value, [Index]);
end;

class operator Variant.Implicit(V: ShortInt): Variant;
begin
  Result := MakeInt(varShortInt, V);
end;

class operator Variant.Implicit(V: SmallInt): Variant;
begin
  Result := MakeInt(varSmallint, V);
end;

class operator Variant.Implicit(V: LongInt): Variant;
begin
  Result := MakeInt(varInteger, V);
end;

class operator Variant.Implicit(V: Int64): Variant;
begin
  Result := MakeInt(varInt64, V);
end;

class operator Variant.Implicit(V: Byte): Variant;
begin
  Result := MakeInt(varByte, V);
end;

class operator Variant.Implicit(V: Word): Variant;
begin
  Result := MakeInt(varWord, V);
end;

class operator Variant.Implicit(V: LongWord): Variant;
begin
  Result := MakeInt(varLongWord, V);
end;

class operator Variant.Implicit(V: QWord): Variant;
begin
  Result := MakeInt(varQWord, Int64(V));
end;

class operator Variant.Implicit(V: Single): Variant;
begin
  Result := MakeFloat(varSingle, V);
end;

class operator Variant.Implicit(V: Double): Variant;
begin
  Result := MakeFloat(varDouble, V);
end;

class operator Variant.Implicit(V: Boolean): Variant;
begin
  Result := MakeBool(V);
end;

class operator Variant.Implicit(const V: string): Variant;
begin
  Result := MakeStr(V);
end;

class operator Variant.Implicit(V: Char): Variant;
begin
  Result := MakeStr(V);
end;

class operator Variant.Implicit(const V: IInterface): Variant;
begin
  Result.FType := varUnknown;
  Result.FIntf := V;
end;

class operator Variant.Implicit(const V: Variant): ShortInt;
begin
  Result := ShortInt(AsInt64(V, 'ShortInt'));
end;

class operator Variant.Implicit(const V: Variant): SmallInt;
begin
  Result := SmallInt(AsInt64(V, 'SmallInt'));
end;

class operator Variant.Implicit(const V: Variant): LongInt;
begin
  Result := LongInt(AsInt64(V, 'Integer'));
end;

class operator Variant.Implicit(const V: Variant): Int64;
begin
  Result := AsInt64(V, 'Int64');
end;

class operator Variant.Implicit(const V: Variant): Byte;
begin
  Result := Byte(AsInt64(V, 'Byte'));
end;

class operator Variant.Implicit(const V: Variant): Word;
begin
  Result := Word(AsInt64(V, 'Word'));
end;

class operator Variant.Implicit(const V: Variant): LongWord;
begin
  Result := LongWord(AsInt64(V, 'LongWord'));
end;

class operator Variant.Implicit(const V: Variant): QWord;
begin
  Result := QWord(AsInt64(V, 'QWord'));
end;

class operator Variant.Implicit(const V: Variant): Single;
begin
  Result := AsDouble(V, 'Single');
end;

class operator Variant.Implicit(const V: Variant): Double;
begin
  Result := AsDouble(V, 'Double');
end;

class operator Variant.Implicit(const V: Variant): Boolean;
begin
  Result := AsBool(V);
end;

class operator Variant.Implicit(const V: Variant): string;
begin
  Result := AsString(V);
end;

class operator Variant.Implicit(const V: Variant): ShortString;
begin
  Result := AsString(V);
end;

class operator Variant.Implicit(const V: Variant): Char;
var
  S: string;
begin
  S := AsString(V);
  if S = '' then
    Result := #0
  else
    Result := S[1];
end;

class operator Variant.Implicit(const V: Variant): IInterface;
begin
  if (V.FType = varUnknown) or (V.FType = varDispatch) or (V.FType = varEmpty) then
    Result := V.FIntf
  else
    CastError(V, 'Unknown');
end;

{ Operators: Null in, Null out; both strings: text; else numbers, integers while both are }

function Rank(T: TVarType): Integer;
begin
  case T of
    varEmpty: Result := 0;
    varBoolean, varShortInt, varByte, varSmallint, varWord, varInteger: Result := 1;
    varLongWord, varInt64: Result := 2;
    varQWord: Result := 3;
  else
    Result := 9;
  end;
end;

function IntResultType(const A, B: Variant): TVarType;
begin
  if (Rank(A.FType) >= 2) or (Rank(B.FType) >= 2) then
    Result := varInt64
  else
    Result := varInteger;
end;

function IsNumberLike(const V: Variant): Boolean;
begin
  Result := (V.FType = varEmpty) or (V.FType = varBoolean) or IsIntType(V.FType) or IsFloatType(V.FType) or IsStrType(V.FType);
end;

function BothInts(const A, B: Variant): Boolean;
begin
  Result := (IsIntType(A.FType) or (A.FType = varBoolean) or (A.FType = varEmpty)) and
    (IsIntType(B.FType) or (B.FType = varBoolean) or (B.FType = varEmpty));
end;

function Arith(const A, B: Variant; Op: Char): Variant;
var
  X, Y: Int64;
begin
  if (A.FType = varNull) or (B.FType = varNull) then
  begin
    Result := Null;
    Exit;
  end;
  if not IsNumberLike(A) or not IsNumberLike(B) then
    OpError(A, B);
  if (Op = '+') and IsStrType(A.FType) and IsStrType(B.FType) then
  begin
    Result := MakeStr(A.FStr + B.FStr);
    Exit;
  end;
  if BothInts(A, B) and (Op <> '/') then
  begin
    X := AsInt64(A, 'Int64');
    Y := AsInt64(B, 'Int64');
    case Op of
      '+': Result := MakeInt(IntResultType(A, B), X + Y);
      '-': Result := MakeInt(IntResultType(A, B), X - Y);
      '*': Result := MakeInt(IntResultType(A, B), X * Y);
      'd': Result := MakeInt(IntResultType(A, B), X div Y);
      'm': Result := MakeInt(IntResultType(A, B), X mod Y);
      'l': Result := MakeInt(IntResultType(A, B), X shl Y);
      'r': Result := MakeInt(IntResultType(A, B), X shr Y);
    end;
    { an Integer's sum past its range: an Int64's }
    if (Result.FType = varInteger) and ((Result.FInt < Low(LongInt)) or (Result.FInt > High(LongInt))) then
      Result.FType := varInt64;
    Exit;
  end;
  case Op of
    '+': Result := MakeFloat(varDouble, AsDouble(A, 'Double') + AsDouble(B, 'Double'));
    '-': Result := MakeFloat(varDouble, AsDouble(A, 'Double') - AsDouble(B, 'Double'));
    '*': Result := MakeFloat(varDouble, AsDouble(A, 'Double') * AsDouble(B, 'Double'));
    '/': Result := MakeFloat(varDouble, AsDouble(A, 'Double') / AsDouble(B, 'Double'));
    'd': Result := MakeInt(varInt64, AsInt64(A, 'Int64') div AsInt64(B, 'Int64'));
    'm': Result := MakeInt(varInt64, AsInt64(A, 'Int64') mod AsInt64(B, 'Int64'));
    'l': Result := MakeInt(varInt64, AsInt64(A, 'Int64') shl AsInt64(B, 'Int64'));
    'r': Result := MakeInt(varInt64, AsInt64(A, 'Int64') shr AsInt64(B, 'Int64'));
  end;
end;

class operator Variant.Add(const A, B: Variant): Variant;
begin
  Result := Arith(A, B, '+');
end;

class operator Variant.Subtract(const A, B: Variant): Variant;
begin
  Result := Arith(A, B, '-');
end;

class operator Variant.Multiply(const A, B: Variant): Variant;
begin
  Result := Arith(A, B, '*');
end;

class operator Variant.Divide(const A, B: Variant): Variant;
begin
  Result := Arith(A, B, '/');
end;

class operator Variant.IntDivide(const A, B: Variant): Variant;
begin
  Result := Arith(A, B, 'd');
end;

class operator Variant.Modulus(const A, B: Variant): Variant;
begin
  Result := Arith(A, B, 'm');
end;

class operator Variant.LeftShift(const A, B: Variant): Variant;
begin
  Result := Arith(A, B, 'l');
end;

class operator Variant.RightShift(const A, B: Variant): Variant;
begin
  Result := Arith(A, B, 'r');
end;

{ and, or, xor of two integers: Delphi's type for them -- a UInt64 or an Int64 wins, then a
  LongWord; else the smallest that holds both (ShortInt and Byte: SmallInt) }
function SignedSize(T: TVarType): Integer;
begin
  case T of
    varShortInt: Result := 1;
    varSmallint: Result := 2;
    varByte: Result := 2;
    varWord: Result := 4;
  else
    Result := 4;
  end;
end;

function LogicResultType(const A, B: Variant): TVarType;
var
  X, Y: TVarType;
  N: Integer;
begin
  X := A.FType;
  Y := B.FType;
  if (X = varQWord) or (Y = varQWord) then
    Result := varQWord
  else if (X = varInt64) or (Y = varInt64) then
    Result := varInt64
  else if (X = varLongWord) or (Y = varLongWord) then
    Result := varLongWord
  else if ((X = varByte) or (X = varWord)) and ((Y = varByte) or (Y = varWord)) then
  begin
    if (X = varWord) or (Y = varWord) then
      Result := varWord
    else
      Result := varByte;
  end
  else
  begin
    N := SignedSize(X);
    if SignedSize(Y) > N then
      N := SignedSize(Y);
    case N of
      1: Result := varShortInt;
      2: Result := varSmallint;
    else
      Result := varInteger;
    end;
  end;
end;

function Logic(const A, B: Variant; Op: Char): Variant;
var
  X, Y: Int64;
begin
  if (A.FType = varNull) or (B.FType = varNull) then
  begin
    Result := Null;
    Exit;
  end;
  if (A.FType = varBoolean) and (B.FType = varBoolean) then
  begin
    case Op of
      '&': Result := MakeBool((A.FInt <> 0) and (B.FInt <> 0));
      '|': Result := MakeBool((A.FInt <> 0) or (B.FInt <> 0));
      '^': Result := MakeBool((A.FInt <> 0) xor (B.FInt <> 0));
    end;
    Exit;
  end;
  X := AsInt64(A, 'Int64');
  Y := AsInt64(B, 'Int64');
  case Op of
    '&': Result := MakeInt(LogicResultType(A, B), X and Y);
    '|': Result := MakeInt(LogicResultType(A, B), X or Y);
    '^': Result := MakeInt(LogicResultType(A, B), X xor Y);
  end;
end;

class operator Variant.LogicalAnd(const A, B: Variant): Variant;
begin
  Result := Logic(A, B, '&');
end;

class operator Variant.LogicalOr(const A, B: Variant): Variant;
begin
  Result := Logic(A, B, '|');
end;

class operator Variant.LogicalXor(const A, B: Variant): Variant;
begin
  Result := Logic(A, B, '^');
end;

class operator Variant.LogicalNot(const A: Variant): Variant;
begin
  case A.FType of
    varNull:
      Result := Null;
    varBoolean:
      Result := MakeBool(A.FInt = 0);
    varString, varUString, varOleStr:
      Result := MakeBool(not AsBool(A));
  else
    Result := MakeInt(IntResultType(A, A), not AsInt64(A, 'Int64'));
  end;
end;

class operator Variant.Negative(const A: Variant): Variant;
begin
  if A.FType = varNull then
    Result := Null
  else if IsFloatType(A.FType) or IsStrType(A.FType) then
    Result := MakeFloat(varDouble, -AsDouble(A, 'Double'))
  else
    Result := MakeInt(IntResultType(A, A), -AsInt64(A, 'Int64'));
end;

class operator Variant.Positive(const A: Variant): Variant;
begin
  Result := A;
end;

{ -1, 0, 1; 2 when one is Null (not equal, nor less, nor more) }
function Compare(const A, B: Variant): Integer;
var
  X, Y: Double;
  I, J: Int64;
begin
  if (A.FType = varNull) or (B.FType = varNull) then
  begin
    if (A.FType = varNull) and (B.FType = varNull) then
      Result := 0
    else
      Result := 2;
    Exit;
  end;
  if IsStrType(A.FType) and IsStrType(B.FType) then
  begin
    Result := CompareStr(A.FStr, B.FStr);
    if Result < 0 then
      Result := -1
    else if Result > 0 then
      Result := 1;
    Exit;
  end;
  if BothInts(A, B) then
  begin
    I := AsInt64(A, 'Int64');
    J := AsInt64(B, 'Int64');
    if I < J then
      Result := -1
    else if I > J then
      Result := 1
    else
      Result := 0;
    Exit;
  end;
  X := AsDouble(A, 'Double');
  Y := AsDouble(B, 'Double');
  if X < Y then
    Result := -1
  else if X > Y then
    Result := 1
  else
    Result := 0;
end;

class operator Variant.Equal(const A, B: Variant): Boolean;
begin
  Result := Compare(A, B) = 0;
end;

class operator Variant.NotEqual(const A, B: Variant): Boolean;
begin
  Result := Compare(A, B) <> 0;
end;

class operator Variant.LessThan(const A, B: Variant): Boolean;
begin
  Result := Compare(A, B) = -1;
end;

class operator Variant.LessThanOrEqual(const A, B: Variant): Boolean;
var
  C: Integer;
begin
  C := Compare(A, B);
  Result := (C = -1) or (C = 0);
end;

class operator Variant.GreaterThan(const A, B: Variant): Boolean;
begin
  Result := Compare(A, B) = 1;
end;

class operator Variant.GreaterThanOrEqual(const A, B: Variant): Boolean;
var
  C: Integer;
begin
  C := Compare(A, B);
  Result := (C = 1) or (C = 0);
end;

{ Values }

function Null: Variant;
begin
  Result.FType := varNull;
end;

function Unassigned: Variant;
begin
  Result.FType := varEmpty;
end;

function VarType(const V: Variant): TVarType;
begin
  Result := V.FType;
end;

function VarTypeAsText(const VType: TVarType): string;
begin
  case VType and varTypeMask of
    varEmpty: Result := 'Empty';
    varNull: Result := 'Null';
    varSmallint: Result := 'Smallint';
    varInteger: Result := 'Integer';
    varSingle: Result := 'Single';
    varDouble: Result := 'Double';
    varCurrency: Result := 'Currency';
    varDate: Result := 'Date';
    varOleStr: Result := 'OleStr';
    varDispatch: Result := 'Dispatch';
    varError: Result := 'Error';
    varBoolean: Result := 'Boolean';
    varVariant: Result := 'Variant';
    varUnknown: Result := 'Unknown';
    varShortInt: Result := 'ShortInt';
    varByte: Result := 'Byte';
    varWord: Result := 'Word';
    varLongWord: Result := 'LongWord';
    varInt64: Result := 'Int64';
    varQWord: Result := 'QWord';
    varString: Result := 'String';
    varUString: Result := 'UnicodeString';
  else
    Result := 'Unknown ' + IntToStr(VType and varTypeMask);
  end;
  if VType and varArray <> 0 then
    Result := 'Array of ' + Result;
  if VType and varByRef <> 0 then
    Result := 'Ref to ' + Result;
end;

function VarIsType(const V: Variant; AVarType: TVarType): Boolean;
begin
  Result := V.FType = AVarType;
end;

function VarIsType(const V: Variant; const AVarTypes: array of TVarType): Boolean;
var
  I: Integer;
begin
  Result := False;
  for I := Low(AVarTypes) to High(AVarTypes) do
    if V.FType = AVarTypes[I] then
      Result := True;
end;

function VarIsNull(const V: Variant): Boolean;
begin
  Result := V.FType = varNull;
end;

function VarIsEmpty(const V: Variant): Boolean;
begin
  Result := V.FType = varEmpty;
end;

function VarIsClear(const V: Variant): Boolean;
begin
  Result := (V.FType = varEmpty) or (((V.FType = varUnknown) or (V.FType = varDispatch)) and (V.FIntf = nil));
end;

function VarIsNumeric(const V: Variant): Boolean;
begin
  Result := IsIntType(V.FType) or IsFloatType(V.FType) or (V.FType = varBoolean);
end;

function VarIsOrdinal(const V: Variant): Boolean;
begin
  Result := IsIntType(V.FType) or (V.FType = varBoolean);
end;

function VarIsFloat(const V: Variant): Boolean;
begin
  Result := IsFloatType(V.FType);
end;

function VarIsStr(const V: Variant): Boolean;
begin
  Result := IsStrType(V.FType);
end;

function VarIsBool(const V: Variant): Boolean;
begin
  Result := V.FType = varBoolean;
end;

function VarIsArray(const V: Variant): Boolean;
begin
  Result := V.FType and varArray <> 0;
end;

function VarToStr(const V: Variant): string;
begin
  if V.FType = varNull then
    Result := ''
  else
    Result := AsString(V);
end;

function VarToStrDef(const V: Variant; const ADefault: string): string;
begin
  if (V.FType = varNull) or (V.FType = varEmpty) then
    Result := ADefault
  else
    Result := AsString(V);
end;

function VarToWideStr(const V: Variant): WideString;
begin
  Result := VarToStr(V);
end;

function VarToDateTime(const V: Variant): TDateTime;
begin
  { (a string: as a number; SysUtils reads no dates from text yet) }
  Result := AsDouble(V, 'Date');
end;

function VarFromDateTime(const DateTime: TDateTime): Variant;
begin
  Result := MakeFloat(varDate, DateTime);
end;

function VarAsType(const V: Variant; AVarType: TVarType): Variant;
begin
  case AVarType of
    varEmpty: Result := Unassigned;
    varNull: Result := Null;
    varSmallint, varInteger, varShortInt, varByte, varWord, varLongWord, varInt64, varQWord:
      Result := MakeInt(AVarType, AsInt64(V, VarTypeAsText(AVarType)));
    varSingle, varDouble, varCurrency, varDate:
      Result := MakeFloat(AVarType, AsDouble(V, VarTypeAsText(AVarType)));
    varBoolean: Result := MakeBool(AsBool(V));
    varString, varUString, varOleStr:
    begin
      Result := MakeStr(AsString(V));
      Result.FType := AVarType;
    end;
  else
    CastError(V, VarTypeAsText(AVarType));
  end;
end;

function VarSameValue(const A, B: Variant): Boolean;
begin
  Result := (A.FType = B.FType) and (Compare(A, B) = 0) or
    (A.FType <> varNull) and (B.FType <> varNull) and (Compare(A, B) = 0);
end;

{ Values of another unit's }

function VarCustom(const Value: INPVarCustom; AVarType: TVarType): Variant;
begin
  Result.FType := AVarType;
  Result.FIntf := Value;
end;

function VarIsCustom(const V: Variant): Boolean;
begin
  Result := (V.FType >= varCustomFirst) and (V.FType and varArray = 0) and (V.FType <= $0FFF) and (V.FIntf <> nil);
end;

function VarCustomData(const V: Variant): Pointer;
begin
  if VarIsCustom(V) then
    Result := (V.FIntf as INPVarCustom).Data
  else
    Result := nil;
end;

procedure VarClear(var V: Variant);
begin
  V := Unassigned;
end;

procedure VarCopy(var Dest: Variant; const Source: Variant);
begin
  Dest := Source;
end;

function VarCompareValue(const A, B: Variant): TVariantRelationship;
begin
  case Compare(A, B) of
    -1: Result := vrLessThan;
    0: Result := vrEqual;
    1: Result := vrGreaterThan;
  else
    Result := vrNotEqual;
  end;
end;

{ Variant arrays }

function ArrayOf(const A: Variant): TNPVarArray;
begin
  if (A.FType and varArray = 0) or (A.FIntf = nil) then
    raise EVariantInvalidOpError.Create('Variant is not an array');
  Result := TNPVarArray((A.FIntf as INPVarArray).Data);
end;

function VarArrayCreate(const Bounds: array of Integer; AVarType: TVarType): Variant;
var
  A: TNPVarArray;
  I, N, Count: Integer;
begin
  if (Length(Bounds) = 0) or Odd(Length(Bounds)) then
    raise EVariantArrayCreateError.Create('Could not create variant array');
  A := TNPVarArray.Create;
  A.ElemType := AVarType;
  N := Length(Bounds) div 2;
  SetLength(A.Dims, N);
  Count := 1;
  for I := 0 to N - 1 do
  begin
    A.Dims[I].LowBound := Bounds[I * 2];
    A.Dims[I].ElementCount := Bounds[I * 2 + 1] - Bounds[I * 2] + 1;
    if A.Dims[I].ElementCount < 0 then
      A.Dims[I].ElementCount := 0;
    Count := Count * A.Dims[I].ElementCount;
  end;
  SetLength(A.Items, Count);
  if AVarType <> varVariant then
    for I := 0 to Count - 1 do
      A.Items[I] := VarAsType(Unassigned, AVarType);
  Result.FType := varArray or AVarType;
  Result.FIntf := A;
end;

function VarArrayOf(const Values: array of Variant): Variant;
var
  I: Integer;
begin
  Result := VarArrayCreate([0, High(Values)], varVariant);
  for I := 0 to High(Values) do
    ArrayOf(Result).Items[I] := Values[I];
end;

function VarArrayDimCount(const A: Variant): Integer;
begin
  if A.FType and varArray = 0 then
    Result := 0
  else
    Result := Length(ArrayOf(A).Dims);
end;

function VarArrayLowBound(const A: Variant; Dim: Integer): Integer;
var
  R: TNPVarArray;
begin
  R := ArrayOf(A);
  if (Dim < 1) or (Dim > Length(R.Dims)) then
    raise EVariantBadIndexError.Create('Variant array index out of bounds');
  Result := R.Dims[Dim - 1].LowBound;
end;

function VarArrayHighBound(const A: Variant; Dim: Integer): Integer;
var
  R: TNPVarArray;
begin
  R := ArrayOf(A);
  if (Dim < 1) or (Dim > Length(R.Dims)) then
    raise EVariantBadIndexError.Create('Variant array index out of bounds');
  Result := R.Dims[Dim - 1].LowBound + R.Dims[Dim - 1].ElementCount - 1;
end;

{ The element's place: the last index running fastest }
function Place(R: TNPVarArray; const Indices: array of Integer): Integer;
var
  I, K: Integer;
begin
  if Length(Indices) <> Length(R.Dims) then
    raise EVariantBadIndexError.Create('Variant array index out of bounds');
  Result := 0;
  for I := 0 to High(Indices) do
  begin
    K := Indices[I] - R.Dims[I].LowBound;
    if (K < 0) or (K >= R.Dims[I].ElementCount) then
      raise EVariantArrayBoundsError.Create('Variant array index out of bounds');
    Result := Result * R.Dims[I].ElementCount + K;
  end;
end;

function VarArrayGet(const A: Variant; const Indices: array of Integer): Variant;
var
  R: TNPVarArray;
begin
  R := ArrayOf(A);
  Result := R.Items[Place(R, Indices)];
end;

procedure VarArrayPut(var A: Variant; const Value: Variant; const Indices: array of Integer);
var
  R: TNPVarArray;
begin
  R := ArrayOf(A);
  if R.ElemType = varVariant then
    R.Items[Place(R, Indices)] := Value
  else
    R.Items[Place(R, Indices)] := VarAsType(Value, R.ElemType);
end;

{ Bytes }

procedure DynArrayToVariant(var V: Variant; const DynArray: TBytes);
var
  I: Integer;
  R: TNPVarArray;
begin
  V := VarArrayCreate([0, High(DynArray)], varByte);
  R := ArrayOf(V);
  for I := 0 to High(DynArray) do
    R.Items[I].FInt := DynArray[I];
end;

procedure DynArrayFromVariant(var DynArray: TBytes; const V: Variant);
var
  I: Integer;
  R: TNPVarArray;
begin
  if V.FType and varArray = 0 then
    DynArray := nil
  else
  begin
    R := ArrayOf(V);
    SetLength(DynArray, Length(R.Items));
    for I := 0 to High(R.Items) do
      DynArray[I] := R.Items[I];
  end;
end;

class operator Variant.Implicit(const V: TBytes): Variant;
begin
  DynArrayToVariant(Result, V);
end;

class operator Variant.Implicit(const V: Variant): TBytes;
begin
  if V.FType and varArray = 0 then
    CastError(V, 'array of Byte');
  Result := nil;
  DynArrayFromVariant(Result, V);
end;

procedure np_setvarstr(F: Pointer); external;

initialization
  np_setvarstr(@FormatText);
end.
