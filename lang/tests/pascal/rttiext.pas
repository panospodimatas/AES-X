{ P18: Delphi's Rtti unit -- fields, methods and their calls, properties (array ones too),
  records, attributes, the RTTI directive, finding types by name, managed values in TValue.
  The expected output is Delphi's (written by hand). }
program RttiExt;

{$APPTYPE CONSOLE}

uses
  SysUtils, TypInfo, Rtti;

type
  TableAttribute = class(TCustomAttribute)
  private
    FName: string;
  public
    constructor Create(const AName: string);
    property Name: string read FName;
  end;

  LengthAttribute = class(TCustomAttribute)
  public
    Min, Max: Integer;
    constructor Create(AMax: Integer); overload;
    constructor Create(AMin, AMax: Integer); overload;
  end;

  KeyAttribute = class(TCustomAttribute);

  TShape = (shCircle, shSquare, shTriangle);
  TTags = array of string;

  TSize = record
    Width, Height: Integer;
    Units: string;
    function Area: Integer;
    function Scaled(Factor: Integer): TSize;
    class function Square(N: Integer): TSize; static;
  end;

  [Table('items')]
  TItem = class
  private
    [Key]
    FId: Integer;
    [Length(1, 30)]
    FTitle: string;
    FTags: TTags;
    FShape: TShape;
    function GetTag(Index: Integer): string;
    procedure SetTag(Index: Integer; const Value: string);
    function GetTagCount: Integer;
  protected
    FHidden: Boolean;
  public
    Size: TSize;
    constructor Create(AId: Integer; const ATitle: string);
    destructor Destroy; override;
    function Describe(Verbose: Boolean): string; virtual;
    procedure Swap(var A, B: Integer);
    procedure Retitle([Length(20)] const ATitle: string);
    class function Count: Integer;
    property Id: Integer read FId;
    property Title: string read FTitle write FTitle;
    property Tags[Index: Integer]: string read GetTag write SetTag; default;
    property TagCount: Integer read GetTagCount;
  published
    property Shape: TShape read FShape write FShape;
  end;

  TSpecialItem = class(TItem)
  public
    Note: string;
    function Describe(Verbose: Boolean): string; override;
  end;

{$RTTI EXPLICIT METHODS([vcPublic]) PROPERTIES([]) FIELDS([vcPublic])}
  TQuiet = class
  private
    FSecret: Integer;
    procedure Hidden;
  public
    Visible: Integer;
    procedure Shown;
    property Secret: Integer read FSecret;
  end;
{$RTTI EXPLICIT METHODS([vcPublic, vcPublished]) PROPERTIES([vcPublic, vcPublished]) FIELDS([vcPrivate, vcProtected, vcPublic, vcPublished])}

var
  Made: Integer;

constructor TableAttribute.Create(const AName: string);
begin
  FName := AName;
end;

constructor LengthAttribute.Create(AMax: Integer);
begin
  Min := 0;
  Max := AMax;
end;

constructor LengthAttribute.Create(AMin, AMax: Integer);
begin
  Min := AMin;
  Max := AMax;
end;

function TSize.Area: Integer;
begin
  Result := Width * Height;
end;

function TSize.Scaled(Factor: Integer): TSize;
begin
  Result.Width := Width * Factor;
  Result.Height := Height * Factor;
  Result.Units := Units;
end;

class function TSize.Square(N: Integer): TSize;
begin
  Result.Width := N;
  Result.Height := N;
  Result.Units := 'cm';
end;

constructor TItem.Create(AId: Integer; const ATitle: string);
begin
  FId := AId;
  FTitle := ATitle;
  Inc(Made);
end;

destructor TItem.Destroy;
begin
  Dec(Made);
  inherited Destroy;
end;

function TItem.GetTag(Index: Integer): string;
begin
  Result := FTags[Index];
end;

procedure TItem.SetTag(Index: Integer; const Value: string);
begin
  if Index >= Length(FTags) then
    SetLength(FTags, Index + 1);
  FTags[Index] := Value;
end;

function TItem.GetTagCount: Integer;
begin
  Result := Length(FTags);
end;

function TItem.Describe(Verbose: Boolean): string;
begin
  Result := '#' + IntToStr(FId) + ' ' + FTitle;
  if Verbose then
    Result := Result + ' (' + GetEnumName(TypeInfo(TShape), Ord(FShape)) + ')';
end;

procedure TItem.Swap(var A, B: Integer);
var
  T: Integer;
begin
  T := A;
  A := B;
  B := T;
end;

procedure TItem.Retitle(const ATitle: string);
begin
  FTitle := ATitle;
end;

class function TItem.Count: Integer;
begin
  Result := Made;
end;

function TSpecialItem.Describe(Verbose: Boolean): string;
begin
  Result := 'special ' + inherited Describe(Verbose);
end;

procedure TQuiet.Hidden;
begin
end;

procedure TQuiet.Shown;
begin
end;

const
  VisNames: array[TMemberVisibility] of string = ('private', 'protected', 'public', 'published');

procedure ShowAttrs(const What: string; O: TRttiObject);
var
  A: TCustomAttribute;
begin
  Write(What, ':');
  for A in O.GetAttributes do
  begin
    Write(' ', A.ClassName);
    if A is TableAttribute then
      Write('(', TableAttribute(A).Name, ')');
    if A is LengthAttribute then
      Write('(', LengthAttribute(A).Min, '..', LengthAttribute(A).Max, ')');
  end;
  WriteLn;
end;

var
  C: TRttiContext;
  T: TRttiType;
  F: TRttiField;
  M: TRttiMethod;
  P: TRttiProperty;
  IP: TRttiIndexedProperty;
  Item: TItem;
  V, A, B: TValue;
  S: TSize;
  Names: string;
begin
  C := TRttiContext.Create;
  Item := TSpecialItem.Create(7, 'lamp');
  Item.FShape := shSquare;
  Item.Size := TSize.Square(3);
  TSpecialItem(Item).Note := 'fragile';

  WriteLn('-- fields');
  T := C.GetType(TSpecialItem);
  for F in T.GetFields do
    WriteLn(F.Parent.Name, '.', F.Name, ': ', F.FieldType.Name, ' ', VisNames[F.Visibility]);
  WriteLn('Note = ', T.GetField('Note').GetValue(Item).AsString);
  WriteLn('FTitle = ', T.GetField('FTitle').GetValue(Item).AsString);
  T.GetField('FId').SetValue(Item, 8);
  WriteLn('FId now ', Item.Id);
  S := T.GetField('Size').GetValue(Item).AsType<TSize>;
  WriteLn('Size ', S.Width, 'x', S.Height, ' ', S.Units, ', area ', S.Area);

  WriteLn('-- methods');
  for M in T.GetDeclaredMethods do
    WriteLn(M.ToString);
  for M in C.GetType(TItem).GetDeclaredMethods do
    WriteLn(M.ToString, ' [', VisNames[M.Visibility], ']');
  WriteLn(T.GetMethod('Describe').Invoke(Item, [True]).AsString);
  WriteLn(C.GetType(TItem).GetMethod('Describe').Invoke(Item, [False]).AsString);
  A := 1;
  B := 2;
  T.GetMethod('Swap').Invoke(Item, [A, B]);
  WriteLn('swapped ', A.AsInteger, ' ', B.AsInteger);
  T.GetMethod('Retitle').Invoke(Item, ['desk lamp']);
  WriteLn('retitled ', Item.Title);
  WriteLn('count ', T.GetMethod('Count').Invoke(TItem, []).AsInteger);
  V := C.GetType(TItem).GetMethod('Create').Invoke(TSpecialItem, [9, 'chair']);
  WriteLn('made ', V.AsObject.ClassName, ' ', TItem(V.AsObject).Describe(False), ', count ', TItem.Count);
  C.GetType(TItem).GetMethod('Destroy').Invoke(V, []);
  WriteLn('destroyed, count ', TItem.Count);
  M := T.GetMethod('Describe');
  WriteLn('virtual ', M.DispatchKind = dkVtable, ', class method ', M.IsClassMethod, ', kind ', GetEnumName(TypeInfo(TMethodKind), Ord(M.MethodKind)));
  WriteLn('Count: class method ', T.GetMethod('Count').IsClassMethod, ', returns ', T.GetMethod('Count').ReturnType.Name);

  WriteLn('-- properties');
  for P in T.GetProperties do
    WriteLn(P.Name, ': ', P.PropertyType.Name, ' ', VisNames[P.Visibility], ' read ', P.IsReadable, ' write ', P.IsWritable, ' = ', P.GetValue(Item).ToString);
  T.GetProperty('Title').SetValue(Item, 'table');
  T.GetProperty('Shape').SetValue(Item, TValue.From<TShape>(shTriangle));
  WriteLn(Item.Describe(True));
  for IP in T.GetIndexedProperties do
    WriteLn(IP.ToString, ' default ', IP.IsDefault);
  IP := T.GetIndexedProperty('Tags');
  IP.SetValue(Item, [0], 'wood');
  IP.SetValue(Item, [1], 'oak');
  WriteLn('tags ', Item.TagCount, ': ', IP.GetValue(Item, [0]).AsString, ', ', Item[1]);

  WriteLn('-- records');
  T := C.GetType(TypeInfo(TSize));
  WriteLn(T.Name, ' record ', T.IsRecord, ' size ', T.TypeSize = SizeOf(TSize), ' managed ', T.IsManaged);   { (16 or 12: the CPU's) }
  for F in T.GetFields do
    WriteLn('  ', F.Name, ' @', F.Offset, ': ', F.FieldType.Name);
  S := TSize.Square(4);
  V := TValue.From<TSize>(S);
  WriteLn('area ', T.GetMethod('Area').Invoke(V, []).AsInteger);
  WriteLn('scaled ', T.GetMethod('Scaled').Invoke(V, [2]).AsType<TSize>.Width);
  WriteLn('square ', T.GetMethod('Square').Invoke(TValue.Empty, [5]).AsType<TSize>.Height);
  T.GetField('Units').SetValue(@S, 'mm');
  WriteLn('units ', S.Units, ', the copy ', V.AsType<TSize>.Units);

  WriteLn('-- attributes');
  ShowAttrs('TItem', C.GetType(TItem));
  ShowAttrs('FId', C.GetType(TItem).GetField('FId'));
  ShowAttrs('FTitle', C.GetType(TItem).GetField('FTitle'));
  M := C.GetType(TItem).GetMethod('Retitle');
  ShowAttrs('Retitle', M);
  ShowAttrs('ATitle', M.GetParameters[0]);
  WriteLn('has Table ', C.GetType(TSpecialItem).BaseType.HasAttribute<TableAttribute>,
    ', subclass has ', C.GetType(TSpecialItem).HasAttribute<TableAttribute>);

  WriteLn('-- RTTI directive');
  T := C.GetType(TQuiet);
  Names := '';
  for F in T.GetDeclaredFields do
    Names := Names + ' ' + F.Name;
  for M in T.GetDeclaredMethods do
    Names := Names + ' ' + M.Name;
  WriteLn('TQuiet:', Names, ', properties ', Length(T.GetDeclaredProperties));

  WriteLn('-- types by name');
  WriteLn(C.FindType('RttiExt.TItem').QualifiedName);
  WriteLn(C.FindType('RttiExt.TNothing') = nil);

  WriteLn('-- values');
  V := TValue.From<string>('abc' + IntToStr(Made));
  A := V;
  WriteLn(A.AsString, ' ', V.AsType<string>, ' ', V.IsType<string>, ' ', V.IsType<Integer>);
  V := 3;
  WriteLn(V.Cast(TypeInfo(Int64)).Kind = tkInt64, ' ', V.Cast<Double>.AsExtended:0:1, ' ', V.TryCast(TypeInfo(string), A));
  V := TValue.From<TShape>(shSquare);
  WriteLn(V.ToString, ' ', TRttiEnumerationType.GetName<TShape>(shCircle), ' ', Ord(TRttiEnumerationType.GetValue<TShape>('shTriangle')));
  WriteLn(TValue.Empty.ToString, ' ', TValue.From<Boolean>(True).ToString, ' ', TValue.From<Int64>(-5).ToString);

  Item.Free;
  C.Free;
end.
