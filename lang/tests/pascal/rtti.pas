program RttiTest;
{ P15: run-time type information -- TypeInfo, TypInfo's type data (kinds, ranges, an
  enumeration's names, a set's element type, a class's parent and published properties) and
  the published properties' values by name. Its .out is what Free Pascal 3.2.2 prints. }

{$mode objfpc}{$H+}

uses
  SysUtils, TypInfo;

type
  TColor = (clRed, clGreen, clBlue, clYellow);
  TColors = set of TColor;
  TSmall = 1..9;
  TPoint3 = record
    X, Y, Z: LongInt;
  end;
  TIntArray = array of LongInt;
  TChangeEvent = procedure(Sender: TObject) of object;

  TShape = class
  private
    FName: string;
    FSides: LongInt;
    FColor: TColor;
    FColors: TColors;
    FArea: Double;
    FVisible: Boolean;
    FOwner: TObject;
    FOnChange: TChangeEvent;
    FBig: Int64;
    function GetDouble: LongInt;
  published
    property Name: string read FName write FName;
    property Sides: LongInt read FSides write FSides default 4;
    property Color: TColor read FColor write FColor;
    property Colors: TColors read FColors write FColors;
    property Area: Double read FArea write FArea;
    property Visible: Boolean read FVisible write FVisible;
    property Owner: TObject read FOwner write FOwner;
    property OnChange: TChangeEvent read FOnChange write FOnChange;
    property Twice: LongInt read GetDouble;
    property Big: Int64 read FBig write FBig;
  end;

  TSquare = class(TShape)
  private
    FSide: Double;
  published
    property Side: Double read FSide write FSide;
  end;

  TWatcher = class
    Count: LongInt;
    procedure Changed(Sender: TObject);
  end;

{$M+}
  TPub = class
  published
    Next: TPub;
    procedure Hello;
  end;
{$M-}

  TPubToo = class(TPub)
  end;

  TArr2 = array[0..2, 1..4] of Word;

function TShape.GetDouble: LongInt;
begin
  Result := FSides * 2;
end;

procedure TWatcher.Changed(Sender: TObject);
begin
  Inc(Count);
end;

procedure TPub.Hello;
begin
end;

procedure ShowKind(const What: string; P: PTypeInfo);
begin
  WriteLn(What, ': ', P^.Name, ' ', GetEnumName(TypeInfo(TTypeKind), Ord(P^.Kind)));
end;

var
  TD: PTypeData;
  Sq: TSquare;
  W: TWatcher;
  M: TMethod;
  List: PPropList;
  I, N: Integer;
  P: PPropInfo;
  Ev: TChangeEvent;
  Pu: TPub;
begin
  { kinds and names }
  ShowKind('integer', TypeInfo(LongInt));
  ShowKind('int64', TypeInfo(Int64));
  ShowKind('qword', TypeInfo(QWord));
  ShowKind('byte', TypeInfo(Byte));
  ShowKind('char', TypeInfo(Char));
  ShowKind('boolean', TypeInfo(Boolean));
  ShowKind('double', TypeInfo(Double));
  ShowKind('single', TypeInfo(Single));
  ShowKind('string', TypeInfo(AnsiString));
  ShowKind('shortstring', TypeInfo(ShortString));
  ShowKind('enum', TypeInfo(TColor));
  ShowKind('set', TypeInfo(TColors));
  ShowKind('subrange', TypeInfo(TSmall));
  ShowKind('record', TypeInfo(TPoint3));
  ShowKind('dynarray', TypeInfo(TIntArray));
  ShowKind('class', TypeInfo(TShape));
  ShowKind('method', TypeInfo(TChangeEvent));
  { type data }
  TD := GetTypeData(TypeInfo(TColor));
  WriteLn('enum range: ', TD^.MinValue, '..', TD^.MaxValue);
  for I := TD^.MinValue to TD^.MaxValue do
    Write(GetEnumName(TypeInfo(TColor), I), ' ');
  WriteLn;
  WriteLn('enum values: ', GetEnumValue(TypeInfo(TColor), 'clBlue'), ' ', GetEnumValue(TypeInfo(TColor), 'CLYELLOW'), ' ',
    GetEnumValue(TypeInfo(TColor), 'clPink'), ' ', GetEnumNameCount(TypeInfo(TColor)));
  WriteLn('boolean names: ', GetEnumName(TypeInfo(Boolean), 0), ' ', GetEnumName(TypeInfo(Boolean), 1), ' ',
    GetEnumValue(TypeInfo(Boolean), 'true'));
  TD := GetTypeData(TypeInfo(TSmall));
  WriteLn('subrange: ', TD^.MinValue, '..', TD^.MaxValue, ' ', Ord(TD^.OrdType));
  TD := GetTypeData(TypeInfo(LongInt));
  WriteLn('longint: ', TD^.MinValue, '..', TD^.MaxValue, ' ', Ord(TD^.OrdType));
  TD := GetTypeData(TypeInfo(Byte));
  WriteLn('byte: ', TD^.MinValue, '..', TD^.MaxValue, ' ', Ord(TD^.OrdType));
  TD := GetTypeData(TypeInfo(Int64));
  WriteLn('int64: ', TD^.MinInt64Value, '..', TD^.MaxInt64Value);
  TD := GetTypeData(TypeInfo(QWord));
  WriteLn('qword: ', TD^.MinQWordValue, '..', TD^.MaxQWordValue);
  WriteLn('set of: ', GetTypeData(TypeInfo(TColors))^.CompType^.Name);
  WriteLn('float: ', Ord(GetTypeData(TypeInfo(Double))^.FloatType), Ord(GetTypeData(TypeInfo(Single))^.FloatType));
  WriteLn('shortstring: ', GetTypeData(TypeInfo(ShortString))^.MaxLength);
  WriteLn('record size: ', GetTypeData(TypeInfo(TPoint3))^.RecSize);
  WriteLn('dynarray of: ', GetTypeData(TypeInfo(TIntArray))^.ElType2^.Name, ' ', GetTypeData(TypeInfo(TIntArray))^.elSize);
  WriteLn('set to string: ', SetToString(PTypeInfo(TypeInfo(TColors)), 5, False), ' ', SetToString(PTypeInfo(TypeInfo(TColors)), 10, True), ' ',
    StringToSet(PTypeInfo(TypeInfo(TColors)), '[clGreen,clYellow]'));
  { classes }
  TD := GetTypeData(TypeInfo(TSquare));
  WriteLn('class: ', TD^.ClassType.ClassName, ' ', TD^.ParentInfo^.Name, ' ', TD^.PropCount, ' ', TD^.UnitName);
  WriteLn('class info: ', PTypeInfo(TSquare.ClassInfo)^.Name, ' ', TSquare.ClassInfo = TypeInfo(TSquare));
  Sq := TSquare.Create;
  W := TWatcher.Create;
  WriteLn('published: ', IsPublishedProp(TObject(Sq), 'Side'), ' ', IsPublishedProp(TObject(Sq), 'Name'), ' ', IsPublishedProp(TSquare, 'Nothing'));
  N := GetPropList(Sq, List);
  for I := 0 to N - 1 do
    Write(List^[I]^.Name, ':', List^[I]^.PropType^.Name, ' ');
  WriteLn;
  FreeMem(List);
  P := GetPropInfo(Sq, 'Sides');
  WriteLn('sides: ', P^.Name, ' default ', P^.Default, ' index ', P^.NameIndex, ' kind ', GetEnumName(TypeInfo(TTypeKind), Ord(PropType(Sq, 'Sides'))));
  { values }
  SetStrProp(Sq, 'Name', 'square');
  SetOrdProp(Sq, 'Sides', 4);
  SetEnumProp(Sq, 'Color', 'clBlue');
  SetSetProp(Sq, 'Colors', '[clRed,clYellow]');
  SetFloatProp(Sq, 'Area', 2.25);
  SetFloatProp(Sq, 'Side', 1.5);
  SetOrdProp(Sq, 'Visible', 1);
  SetObjectProp(Sq, 'Owner', W);
  SetInt64Prop(Sq, 'Big', 12345678901234);
  M.Code := @TWatcher.Changed;
  M.Data := W;
  SetMethodProp(Sq, 'OnChange', M);
  WriteLn('fields: ', Sq.Name, ' ', Sq.Sides, ' ', Ord(Sq.Color), ' ', clYellow in Sq.Colors, ' ', Sq.Area:0:2, ' ', Sq.Side:0:1, ' ',
    Sq.Visible, ' ', Sq.Owner = W, ' ', Sq.Big);
  WriteLn('read back: ', GetStrProp(Sq, 'Name'), ' ', GetOrdProp(Sq, 'Sides'), ' ', GetEnumProp(Sq, 'Color'), ' ',
    GetSetProp(Sq, 'Colors', True), ' ', GetFloatProp(Sq, 'Area'):0:2, ' ', GetOrdProp(Sq, 'Twice'), ' ',
    GetObjectProp(Sq, 'Owner').ClassName, ' ', GetInt64Prop(Sq, 'Big'), ' ', GetObjectPropClass(Sq, 'Owner').ClassName);
  Ev := Sq.OnChange;
  Ev(Sq);
  Ev(Sq);
  M := GetMethodProp(Sq, 'OnChange');
  WriteLn('method: ', W.Count, ' ', M.Data = Pointer(W));
  try
    SetOrdProp(Sq, 'Twice', 3);
  except
    on E: EPropertyError do
      WriteLn('read-only: ', E.ClassName);
  end;
  try
    GetOrdProp(Sq, 'Nothing');
  except
    on E: EPropertyError do
      WriteLn('unknown: ', E.ClassName);
  end;
  W.Free;
  Sq.Free;
  { published methods and fields; arrays; Windows' Booleans }
  Pu := TPubToo.Create;
  WriteLn('method address: ', TPubToo.MethodAddress('HELLO') = Pointer(@TPub.Hello), ' ', TPubToo.MethodName(Pointer(@TPub.Hello)), ' ',
    TPub.MethodAddress('Nothing') = nil);
  WriteLn('field address: ', Pu.FieldAddress('next') = Pointer(@Pu.Next), ' ', Pu.FieldAddress('Nothing') = nil);
  Pu.Free;
  TD := GetTypeData(TypeInfo(TArr2));
  WriteLn('array: ', TD^.ArrayData.ElCount, ' ', TD^.ArrayData.DimCount, ' ', TD^.ArrayData.ElType^.Name, ' ', TD^.ArrayData.Size);
  TD := GetTypeData(TypeInfo(LongBool));
  WriteLn('longbool: ', SizeOf(LongBool), ' ', Ord(TD^.OrdType), ' ', TD^.MinValue);
end.
