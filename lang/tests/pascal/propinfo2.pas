program propinfo2;
{ What the db unit asks of the language: components' properties by name, references to classes, Variants }
{$APPTYPE CONSOLE}
{$MODE OBJFPC}
{$H+}
uses SysUtils, Classes, Variants, TypInfo;
type
  TKind = (kA, kB, kC);
  TCls = class of TBase;
  TBase = class(TComponent)
  private
    FN: Integer;
    FV: Variant;
  protected
    class procedure CheckSize(A: Longint); virtual;
    function GetV: Variant; virtual;
    procedure SetV(const A: Variant); virtual;
  public
    class function IsB: Boolean; virtual;
    property Value: Variant read GetV write SetV;
  published
    property N: Integer read FN write FN default 3;
  end;
  TDer = class(TBase)
  protected
    class procedure CheckSize(A: Longint); override;
  public
    class function IsB: Boolean; override;
  end;
  TFieldBag = class
    FItems: TFPList;
    function GetF(const S: string): Variant;
    procedure SetF(const S: string; V: Variant);
    property FieldValues[const S: string]: Variant read GetF write SetF; default;
  end;
  TBagEnum = class
    I: Integer; B: TFieldBag;
    function MoveNext: Boolean;
    function GetCurrent: Integer;
    property Current: Integer read GetCurrent;
  end;
  TRec = record
    case TKind of
      kA: (D: Longint);
      kB: (E: Double);
  end;
const
  Map: array[TKind] of TCls = (nil, TBase, TDer);
  Nm: array[TKind] of string[15] = ('A', 'Bee', 'C');

operator Enumerator(B: TFieldBag): TBagEnum;
begin
  Result := TBagEnum.Create; Result.B := B; Result.I := -1;
end;
function TBagEnum.MoveNext: Boolean; begin Inc(I); Result := I < 3; end;
function TBagEnum.GetCurrent: Integer; begin Result := I * I; end;
class procedure TBase.CheckSize(A: Longint); begin WriteLn('base ', A, ' ', ClassName); end;
class procedure TDer.CheckSize(A: Longint); begin inherited CheckSize(A); WriteLn('der'); end;
class function TBase.IsB: Boolean; begin Result := False; end;
class function TDer.IsB: Boolean; begin Result := True; end;
function TBase.GetV: Variant; begin Result := FV; end;
procedure TBase.SetV(const A: Variant); begin FV := A; end;
var LastSet: Variant;
function TFieldBag.GetF(const S: string): Variant;
begin if S = 'null' then Result := Null else if S = 'x;y' then Result := VarArrayOf([1, 'two', 3.5, Null]) else Result := S; end;
procedure TFieldBag.SetF(const S: string; V: Variant); begin LastSet := V; end;

procedure Recs(const V: array of const);
var I: Integer;
begin
  for I := 0 to High(V) do
    case V[I].VType of
      vtInteger: Write('int ', V[I].VInteger);
      vtInt64: Write('i64 ', V[I].VInt64^);
      vtAnsiString: Write('str ', AnsiString(V[I].VAnsiString));
      vtExtended: Write('ext ', V[I].VExtended^:0:2);
      vtBoolean: Write('bool ', V[I].VBoolean);
      vtVariant: Write('var ', VarIsNull(V[I].VVariant^));
      vtChar: Write('char ', V[I].VChar);
      vtPointer: Write('ptr ', V[I].VPointer = nil);
      vtObject: Write('obj ', V[I].VObject = nil);
      vtCurrency: Write('cur ', CurrToStr(V[I].VCurrency^));
    else Write('? ', V[I].VType);
    end;
  WriteLn;
end;
var
  B: TBase; F: TFieldBag; V: Variant; I: Integer; K: TKind; R: TRec; P: Pointer; By: TBytes; C: Currency; L: TThreadList; Bk: set of TKind; D: TDateTime; Fs: TFormatSettings;
begin
  DefaultFormatSettings.DecimalSeparator := '.';
  for K := kB to kC do begin Map[K].CheckSize(4); B := Map[K].Create(nil); WriteLn(B.IsB, ' ', Map[K].IsB, ' ', Nm[K]); B.Value := 5; WriteLn(B.Value + 1); B.Free; end;
  F := TFieldBag.Create; for I in F do Write(I, ' '); WriteLn;
  V := F['x;y']; WriteLn(VarIsArray(V), VarArrayHighBound(V, 1), ' ', VarToStr(V[1]), ' ', V[2], ' ', VarIsNull(V[3]));
  F['q'] := 'zz'; WriteLn(VarToStr(LastSet)); F['q'] := 12; WriteLn(LastSet = 12, ' ', VarType(LastSet) = varInteger); V := F['null']; WriteLn(VarIsNull(V), VarIsEmpty(V), VarIsClear(V));
  C := 12.3456; V := C; WriteLn(VarType(V) = varCurrency, ' ', VarToStr(V)); D := EncodeDate(2026, 12, 26) + EncodeTime(12, 30, 0, 0); V := D; WriteLn(VarType(V) = varDate, ' ', Double(V):0:4);
  V := Int64(1) shl 40; WriteLn(VarType(V) = varInt64, ' ', V);
  Recs([1, Int64(1) shl 40, 'abc', 2.5, True, 'c', Pointer(nil), Null, C]);
  R.E := 1; GetMem(P, 20); FillChar(P^, 20, 0); PDouble(P)^ := 2.5; WriteLn(PDouble(P)^:0:1, ' ', PLongint(PByte(P) + 8)^); FreeMem(P);
  SetLength(By, 3); By[0] := 65; V := By; WriteLn(VarIsArray(V), ' ', VarType(V) and varTypeMask = varByte); By := nil; By := V; WriteLn(Length(By), By[0]);
  L := TThreadList.Create; L.Add(F); WriteLn(L.LockList.Count); L.UnlockList; L.Free; Include(Bk, kB); WriteLn(kB in Bk);
  Fs := DefaultFormatSettings; Fs.DecimalSeparator := '.'; WriteLn(FloatToStr(2.5, Fs), ' ', FormatDateTime('yyyy-mm-dd hh:nn:ss.zzz', D, Fs), ' ', FloatToStrF(1234.567, ffFixed, 15, 2, Fs));
  WriteLn(VarSameValue(1, 1.0), VarCompareValue(1, 2) = vrLessThan, VarIsStr('x'), VarIsNumeric(3)); WriteLn(GetPropInfo(TDer, 'N') <> nil);
  F.Free;
end.
