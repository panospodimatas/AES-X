{ The Rtti unit as Free Pascal 3.2.2 has it: TValue, TRttiContext, the types' information, the
  published properties' values. The expected output is Free Pascal's own. }
program rttifpc;

{$mode objfpc}{$H+}
{$modeswitch advancedrecords}

uses
  SysUtils, TypInfo, Rtti;

type
  TFruit = (fApple, fBanana, fCherry);
  TFruits = set of TFruit;
  TInts = array of LongInt;
  TSmall = 1..9;

  {$M+}
  TBasket = class
  private
    FCount: LongInt;
    FName: string;
    FKind: TFruit;
    FFresh: Boolean;
    FWeight: Double;
    FOwner: TObject;
    FSize: TSmall;
    function GetLabel: string;
  published
    property Count: LongInt read FCount write FCount;
    property Name: string read FName write FName;
    property Kind: TFruit read FKind write FKind;
    property Fresh: Boolean read FFresh write FFresh;
    property Weight: Double read FWeight write FWeight;
    property Owner: TObject read FOwner write FOwner;
    property Size: TSmall read FSize write FSize;
    property Caption: string read GetLabel;
  end;
  {$M-}

  TBigBasket = class(TBasket)
  private
    FExtra: LongInt;
  published
    property Extra: LongInt read FExtra write FExtra;
  end;

function TBasket.GetLabel: string;
begin
  Result := FName + ' x' + IntToStr(FCount);
end;

procedure ShowValue(const What: string; const V: TValue);
var
  s: string;
begin
  { (as text: the kinds whose text Free Pascal's and Delphi's agree on) }
  if V.Kind in [tkInteger, tkInt64, tkQWord, tkAString, tkBool, tkEnumeration, tkChar] then
    s := V.ToString
  else
    s := '-';
  WriteLn(What, ': kind ', GetEnumName(TypeInfo(TTypeKind), Ord(V.Kind)), ', ', s, ', empty ', V.IsEmpty,
    ', ordinal ', V.IsOrdinal, ', object ', V.IsObject, ', class ', V.IsClass, ', array ', V.IsArray);
end;

procedure ShowType(c: TRttiContext; ti: PTypeInfo);
var
  t: TRttiType;
begin
  t := c.GetType(ti);
  Write(t.Name, ': ', GetEnumName(TypeInfo(TTypeKind), Ord(t.TypeKind)), ' instance ', t.IsInstance,
    ' managed ', t.IsManaged, ' record ', t.IsRecord);
  if (t is TRttiOrdinalType) and (t.TypeKind <> tkEnumeration) then
    Write(' range ', TRttiOrdinalType(t).MinValue, '..', TRttiOrdinalType(t).MaxValue, ' ', GetEnumName(TypeInfo(TOrdType), Ord(TRttiOrdinalType(t).OrdType)));
  if t is TRttiInt64Type then
    Write(' range ', TRttiInt64Type(t).MinValue, '..', TRttiInt64Type(t).MaxValue, ' unsigned ', TRttiInt64Type(t).Unsigned);
  if t is TRttiFloatType then
    Write(' float ', GetEnumName(TypeInfo(TFloatType), Ord(TRttiFloatType(t).FloatType)));
  if t is TRttiStringType then
    Write(' string ', GetEnumName(TypeInfo(TRttiStringKind), Ord(TRttiStringType(t).StringKind)));
  WriteLn;
end;

procedure SortNames(var a: array of string);
var
  i, j: Integer;
  s: string;
begin
  for i := 1 to High(a) do
    for j := i downto 1 do
      if a[j - 1] > a[j] then
      begin
        s := a[j - 1];
        a[j - 1] := a[j];
        a[j] := s;
      end;
end;

var
  c: TRttiContext;
  v, e: TValue;
  b: TBigBasket;
  t: TRttiType;
  p: TRttiProperty;
  props: specialize TArray<TRttiProperty>;
  names: array of string;
  i: Integer;
  ints: TInts;
  fruits: TFruits;
  o: TObject;
  l: LongInt;
  s: string;
begin
  c := TRttiContext.Create;

  WriteLn('-- values');
  v := 42;
  ShowValue('42', v);
  WriteLn('as integer ', v.AsInteger, ', as int64 ', v.AsInt64, ', as ordinal ', v.AsOrdinal, ', as extended ', v.AsExtended:0:2);
  e := TValue.specialize From<LongInt>(7);
  WriteLn('is LongInt ', v.IsType(TypeInfo(LongInt)), ', as type ', e.AsInteger);
  v := 'pear';
  ShowValue('pear', v);
  WriteLn('as string ', v.AsString, ', type ', v.TypeInfo^.Name);
  v := True;
  ShowValue('True', v);
  WriteLn('as boolean ', v.AsBoolean);
  v := 2.5;
  ShowValue('2.5', v);
  v := TValue.specialize From<TFruit>(fCherry);
  ShowValue('fCherry', v);
  WriteLn('ordinal ', v.AsOrdinal, ', back ', GetEnumName(TypeInfo(TFruit), Ord(TFruit(v.AsOrdinal))));
  v := TValue.FromOrdinal(TypeInfo(TFruit), 1);
  ShowValue('from ordinal 1', v);
  e := TValue.Empty;
  ShowValue('empty', e);
  b := TBigBasket.Create;
  v := b;
  ShowValue('object', v);
  WriteLn('as object ', v.AsObject.ClassName, ', same ', v.AsObject = b);
  v := TBigBasket;
  ShowValue('class', v);
  WriteLn('as class ', v.AsClass.ClassName);
  o := nil;
  v := o;
  WriteLn('nil object: empty ', v.IsEmpty, ', object ', v.IsObject);
  SetLength(ints, 3);
  ints[0] := 10;
  ints[1] := 20;
  ints[2] := 30;
  v := TValue.specialize From<TInts>(ints);
  ShowValue('dynamic array', v);
  WriteLn('length ', v.GetArrayLength, ', [1] ', v.GetArrayElement(1).AsInteger);
  v.SetArrayElement(2, 33);
  WriteLn('set [2]: ', ints[2]);
  TValue.Make(@ints[0], TypeInfo(LongInt), v);
  WriteLn('made from ints[0]: ', v.AsInteger);
  l := 0;
  v := 1234;
  v.ExtractRawData(@l);
  WriteLn('extracted ', l);
  fruits := [fApple, fCherry];
  TValue.Make(@fruits, TypeInfo(TFruits), v);
  WriteLn('set kind ', GetEnumName(TypeInfo(TTypeKind), Ord(v.Kind)));
  v := 'text';
  try
    l := v.AsInteger;
    WriteLn('no exception');
  except
    on x: Exception do
      WriteLn('as integer of a string: ', x.ClassName);
  end;

  WriteLn('-- types');
  ShowType(c, TypeInfo(LongInt));
  ShowType(c, TypeInfo(Byte));
  ShowType(c, TypeInfo(TSmall));
  ShowType(c, TypeInfo(Int64));
  ShowType(c, TypeInfo(QWord));
  ShowType(c, TypeInfo(Char));
  ShowType(c, TypeInfo(Double));
  ShowType(c, TypeInfo(Single));
  ShowType(c, TypeInfo(AnsiString));
  ShowType(c, TypeInfo(ShortString));
  ShowType(c, TypeInfo(TFruit));
  ShowType(c, TypeInfo(TFruits));
  ShowType(c, TypeInfo(TInts));
  ShowType(c, TypeInfo(Pointer));
  WriteLn('same object twice: ', c.GetType(TypeInfo(LongInt)) = c.GetType(TypeInfo(LongInt)));

  WriteLn('-- classes');
  t := c.GetType(TBigBasket);
  WriteLn(t.Name, ' instance ', t.IsInstance, ' kind ', GetEnumName(TypeInfo(TTypeKind), Ord(t.TypeKind)));
  WriteLn('base ', t.BaseType.Name, ', its base ', t.BaseType.BaseType.Name);
  WriteLn('metaclass ', TRttiInstanceType(t).MetaclassType.ClassName);
  WriteLn('same as by type info: ', t = c.GetType(TypeInfo(TBigBasket)));
  props := t.GetProperties;
  SetLength(names, Length(props));
  for i := 0 to High(props) do
    names[i] := props[i].Name;
  SortNames(names);
  Write(Length(props), ' properties:');
  for i := 0 to High(names) do
    Write(' ', names[i]);
  WriteLn;

  WriteLn('-- property values');
  b.Count := 3;
  b.Name := 'mine';
  b.Kind := fBanana;
  b.Fresh := True;
  b.Weight := 1.25;
  b.Owner := b;
  b.Size := 7;
  b.Extra := 99;
  for i := 0 to High(names) do
  begin
    p := t.GetProperty(names[i]);
    Write(p.Name, ': ', p.PropertyType.Name, ' readable ', p.IsReadable, ' writable ', p.IsWritable);
    if p.Name = 'Owner' then
      WriteLn(' = ', p.GetValue(b).AsObject.ClassName)
    else if p.Name = 'Weight' then
      WriteLn(' = ', p.GetValue(b).AsExtended:0:2)
    else
      WriteLn(' = ', p.GetValue(b).ToString);
  end;
  t.GetProperty('Count').SetValue(b, 5);
  t.GetProperty('Name').SetValue(b, 'yours');
  t.GetProperty('Kind').SetValue(b, TValue.specialize From<TFruit>(fApple));
  t.GetProperty('Fresh').SetValue(b, False);
  t.GetProperty('Weight').SetValue(b, 3.5);
  t.GetProperty('Extra').SetValue(b, 1);
  t.GetProperty('Owner').SetValue(b, TValue.specialize From<TObject>(nil));
  WriteLn('set: ', b.Caption, ' ', GetEnumName(TypeInfo(TFruit), Ord(b.Kind)), ' ', b.Fresh, ' ', b.Weight:0:2, ' ', b.Extra, ' ', b.Owner = nil);
  s := t.GetProperty('Caption').GetValue(b).AsString;
  WriteLn('caption by its getter: ', s);
  try
    t.GetProperty('Caption').SetValue(b, 'no');
    WriteLn('no exception');
  except
    on x: Exception do
      WriteLn('read-only property written: an exception');
  end;
  b.Free;
  c.Free;
end.
