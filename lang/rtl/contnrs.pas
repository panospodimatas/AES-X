unit Contnrs;

{ gxPascal's RTL: Delphi's and Free Pascal's container classes. TObjectList (it frees the objects it
  owns), TComponentList (a component freed leaves it), TClassList, TFPObjectList, the ordered lists
  TStack, TQueue, TObjectStack and TObjectQueue, and the bucket lists TBucketList and
  TObjectBucketList. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes;

type
  TObjectListCallback = procedure(Data: TObject; Arg: Pointer) of object;
  TObjectListStaticCallback = procedure(Data: TObject; Arg: Pointer);

  { a list of objects without TList's notices: it frees the ones it owns as it deletes them }
  TFPObjectList = class(TObject)
  private
    FFreeObjects: Boolean;
    FList: TFPList;
    function GetCount: Integer;
    procedure SetCount(const AValue: Integer);
  protected
    function GetItem(Index: Integer): TObject;
    procedure SetItem(Index: Integer; AObject: TObject);
    procedure SetCapacity(NewCapacity: Integer);
    function GetCapacity: Integer;
  public
    constructor Create; overload;
    constructor Create(FreeObjects: Boolean); overload;
    destructor Destroy; override;
    procedure Clear;
    function Add(AObject: TObject): Integer;
    procedure Delete(Index: Integer);
    procedure Exchange(Index1, Index2: Integer);
    function Expand: TFPObjectList;
    function Extract(Item: TObject): TObject;
    function Remove(AObject: TObject): Integer;
    function IndexOf(AObject: TObject): Integer;
    function FindInstanceOf(AClass: TClass; AExact: Boolean; AStartAt: Integer): Integer;
    procedure Insert(Index: Integer; AObject: TObject);
    function First: TObject;
    function Last: TObject;
    procedure Move(CurIndex, NewIndex: Integer);
    procedure Assign(Obj: TFPObjectList);
    procedure Pack;
    procedure Sort(Compare: TListSortCompare);
    procedure ForEachCall(Proc2Call: TObjectListCallback; Arg: Pointer); overload;
    procedure ForEachCall(Proc2Call: TObjectListStaticCallback; Arg: Pointer); overload;
    property Capacity: Integer read GetCapacity write SetCapacity;
    property Count: Integer read GetCount write SetCount;
    property OwnsObjects: Boolean read FFreeObjects write FFreeObjects;
    property Items[Index: Integer]: TObject read GetItem write SetItem; default;
    property List: TFPList read FList;
  end;

  { a TList of objects: the ones it owns freed as they are deleted (Delete, Remove, Clear, an item
    replaced), not as they are extracted }
  TObjectList = class(TList)
  private
    FFreeObjects: Boolean;
  protected
    procedure Notify(Ptr: Pointer; Action: TListNotification); override;
    function GetItem(Index: Integer): TObject;
    procedure SetItem(Index: Integer; AObject: TObject);
  public
    constructor Create; overload;
    constructor Create(FreeObjects: Boolean); overload;
    function Add(AObject: TObject): Integer;
    function Extract(Item: TObject): TObject;
    function Remove(AObject: TObject): Integer;
    function IndexOf(AObject: TObject): Integer;
    function FindInstanceOf(AClass: TClass; AExact: Boolean = True; AStartAt: Integer = 0): Integer;
    procedure Insert(Index: Integer; AObject: TObject);
    function First: TObject;
    function Last: TObject;
    property OwnsObjects: Boolean read FFreeObjects write FFreeObjects;
    property Items[Index: Integer]: TObject read GetItem write SetItem; default;
  end;

  { an object list of components: a component freed elsewhere is taken out of it }
  TComponentList = class(TObjectList)
  private
    FNotifier: TComponent;
  protected
    procedure Notify(Ptr: Pointer; Action: TListNotification); override;
    function GetItems(Index: Integer): TComponent;
    procedure SetItems(Index: Integer; AComponent: TComponent);
    procedure HandleFreeNotify(Sender: TObject; AComponent: TComponent);
  public
    destructor Destroy; override;
    function Add(AComponent: TComponent): Integer;
    function Extract(Item: TComponent): TComponent;
    function Remove(AComponent: TComponent): Integer;
    function IndexOf(AComponent: TComponent): Integer;
    function First: TComponent;
    function Last: TComponent;
    procedure Insert(Index: Integer; AComponent: TComponent);
    property Items[Index: Integer]: TComponent read GetItems write SetItems; default;
  end;

  TClassList = class(TList)
  protected
    function GetItems(Index: Integer): TClass;
    procedure SetItems(Index: Integer; AClass: TClass);
  public
    function Add(AClass: TClass): Integer;
    function Extract(Item: TClass): TClass;
    function Remove(AClass: TClass): Integer;
    function IndexOf(AClass: TClass): Integer;
    function First: TClass;
    function Last: TClass;
    procedure Insert(Index: Integer; AClass: TClass);
    property Items[Index: Integer]: TClass read GetItems write SetItems; default;
  end;

  { a list taken from its end: Pop and Peek give nil when it is empty }
  TOrderedList = class(TObject)
  private
    FList: TList;
  protected
    procedure PushItem(AItem: Pointer); virtual; abstract;
    function PopItem: Pointer; virtual;
    function PeekItem: Pointer; virtual;
    property List: TList read FList;
  public
    constructor Create;
    destructor Destroy; override;
    function Count: Integer;
    function AtLeast(ACount: Integer): Boolean;
    function Push(AItem: Pointer): Pointer;
    function Pop: Pointer;
    function Peek: Pointer;
  end;

  TStack = class(TOrderedList)
  protected
    procedure PushItem(AItem: Pointer); override;
  end;

  TObjectStack = class(TStack)
  public
    function Push(AObject: TObject): TObject;
    function Pop: TObject;
    function Peek: TObject;
  end;

  TQueue = class(TOrderedList)
  protected
    procedure PushItem(AItem: Pointer); override;
  end;

  TObjectQueue = class(TQueue)
  public
    function Push(AObject: TObject): TObject;
    function Pop: TObject;
    function Peek: TObject;
  end;

  { pointers and their data in buckets by the pointer }
  TBucketItem = record
    Item, Data: Pointer;
  end;
  TBucketItemArray = array of TBucketItem;

  TBucket = record
    Count: Integer;
    Items: TBucketItemArray;
  end;
  PBucket = ^TBucket;
  TBucketArray = array of TBucket;

  TBucketProc = procedure(AInfo, AItem, AData: Pointer; out AContinue: Boolean);
  TBucketProcObject = procedure(AItem, AData: Pointer; out AContinue: Boolean) of object;

  TCustomBucketList = class(TObject)
  private
    FBuckets: TBucketArray;
    function GetBucketCount: Integer;
    function GetData(AItem: Pointer): Pointer;
    procedure SetData(AItem: Pointer; const AData: Pointer);
    procedure SetBucketCount(const Value: Integer);
  protected
    procedure GetBucketItem(AItem: Pointer; out ABucket, AIndex: Integer);
    function AddItem(ABucket: Integer; AItem, AData: Pointer): Pointer; virtual;
    function BucketFor(AItem: Pointer): Integer; virtual; abstract;
    function DeleteItem(ABucket: Integer; AIndex: Integer): Pointer; virtual;
    procedure Error(Msg: string; Args: array of const);
    function FindItem(AItem: Pointer; out ABucket, AIndex: Integer): Boolean; virtual;
    property Buckets: TBucketArray read FBuckets;
    property BucketCount: Integer read GetBucketCount write SetBucketCount;
  public
    destructor Destroy; override;
    procedure Clear;
    function Add(AItem, AData: Pointer): Pointer;
    procedure Assign(AList: TCustomBucketList);
    function Exists(AItem: Pointer): Boolean;
    function Find(AItem: Pointer; out AData: Pointer): Boolean;
    function ForEach(AProc: TBucketProc; AInfo: Pointer = nil): Boolean; overload;
    function ForEach(AProc: TBucketProcObject): Boolean; overload;
    function Remove(AItem: Pointer): Pointer;
    property Data[AItem: Pointer]: Pointer read GetData write SetData; default;
  end;

  TBucketListSizes = (bl2, bl4, bl8, bl16, bl32, bl64, bl128, bl256);

  TBucketList = class(TCustomBucketList)
  private
    FBucketMask: Byte;
  protected
    function BucketFor(AItem: Pointer): Integer; override;
  public
    constructor Create(ABuckets: TBucketListSizes = bl16);
  end;

  TObjectBucketList = class(TBucketList)
  protected
    function GetData(AItem: TObject): TObject;
    procedure SetData(AItem: TObject; const AData: TObject);
  public
    function Add(AItem, AData: TObject): TObject;
    function Remove(AItem: TObject): TObject;
    property Data[AItem: TObject]: TObject read GetData write SetData; default;
  end;

implementation

{ TFPObjectList }

constructor TFPObjectList.Create;
begin
  inherited Create;
  FList := TFPList.Create;
  FFreeObjects := True;
end;

constructor TFPObjectList.Create(FreeObjects: Boolean);
begin
  Create;
  FFreeObjects := FreeObjects;
end;

destructor TFPObjectList.Destroy;
begin
  if FList <> nil then
  begin
    Clear;
    FList.Free;
  end;
  inherited Destroy;
end;

procedure TFPObjectList.Clear;
var
  I: Integer;
begin
  if FFreeObjects then
    for I := FList.Count - 1 downto 0 do
      TObject(FList[I]).Free;
  FList.Clear;
end;

function TFPObjectList.GetCount: Integer;
begin
  Result := FList.Count;
end;

procedure TFPObjectList.SetCount(const AValue: Integer);
begin
  if FList.Count <> AValue then
    FList.Count := AValue;
end;

function TFPObjectList.GetItem(Index: Integer): TObject;
begin
  Result := TObject(FList[Index]);
end;

procedure TFPObjectList.SetItem(Index: Integer; AObject: TObject);
begin
  if OwnsObjects then
    TObject(FList[Index]).Free;
  FList[Index] := AObject;
end;

procedure TFPObjectList.SetCapacity(NewCapacity: Integer);
begin
  FList.Capacity := NewCapacity;
end;

function TFPObjectList.GetCapacity: Integer;
begin
  Result := FList.Capacity;
end;

function TFPObjectList.Add(AObject: TObject): Integer;
begin
  Result := FList.Add(AObject);
end;

procedure TFPObjectList.Delete(Index: Integer);
begin
  if OwnsObjects then
    TObject(FList[Index]).Free;
  FList.Delete(Index);
end;

procedure TFPObjectList.Exchange(Index1, Index2: Integer);
begin
  FList.Exchange(Index1, Index2);
end;

function TFPObjectList.Expand: TFPObjectList;
begin
  if FList.Count = FList.Capacity then
    FList.Capacity := FList.Capacity * 2 + 4;
  Result := Self;
end;

function TFPObjectList.Extract(Item: TObject): TObject;
begin
  Result := TObject(FList.Extract(Item));
end;

function TFPObjectList.Remove(AObject: TObject): Integer;
begin
  Result := IndexOf(AObject);
  if Result <> -1 then
  begin
    if OwnsObjects then
      TObject(FList[Result]).Free;
    FList.Delete(Result);
  end;
end;

function TFPObjectList.IndexOf(AObject: TObject): Integer;
begin
  Result := FList.IndexOf(Pointer(AObject));
end;

function TFPObjectList.FindInstanceOf(AClass: TClass; AExact: Boolean; AStartAt: Integer): Integer;
var
  I: Integer;
begin
  Result := -1;
  for I := AStartAt to Count - 1 do
    if (AExact and (Items[I].ClassType = AClass)) or (not AExact and Items[I].InheritsFrom(AClass)) then
    begin
      Result := I;
      Exit;
    end;
end;

procedure TFPObjectList.Insert(Index: Integer; AObject: TObject);
begin
  FList.Insert(Index, Pointer(AObject));
end;

function TFPObjectList.First: TObject;
begin
  Result := TObject(FList.First);
end;

function TFPObjectList.Last: TObject;
begin
  Result := TObject(FList.Last);
end;

procedure TFPObjectList.Move(CurIndex, NewIndex: Integer);
begin
  FList.Move(CurIndex, NewIndex);
end;

procedure TFPObjectList.Assign(Obj: TFPObjectList);
var
  I: Integer;
begin
  Clear;
  for I := 0 to Obj.Count - 1 do
    Add(Obj[I]);
end;

procedure TFPObjectList.Pack;
begin
  FList.Pack;
end;

procedure TFPObjectList.Sort(Compare: TListSortCompare);
begin
  FList.Sort(Compare);
end;

procedure TFPObjectList.ForEachCall(Proc2Call: TObjectListCallback; Arg: Pointer);
var
  I: Integer;
begin
  for I := 0 to FList.Count - 1 do
    Proc2Call(TObject(FList[I]), Arg);
end;

procedure TFPObjectList.ForEachCall(Proc2Call: TObjectListStaticCallback; Arg: Pointer);
var
  I: Integer;
begin
  for I := 0 to FList.Count - 1 do
    Proc2Call(TObject(FList[I]), Arg);
end;

{ TObjectList }

constructor TObjectList.Create;
begin
  inherited Create;
  FFreeObjects := True;
end;

constructor TObjectList.Create(FreeObjects: Boolean);
begin
  inherited Create;
  FFreeObjects := FreeObjects;
end;

procedure TObjectList.Notify(Ptr: Pointer; Action: TListNotification);
begin
  if FFreeObjects and (Action = lnDeleted) then
    TObject(Ptr).Free;
  inherited Notify(Ptr, Action);
end;

function TObjectList.GetItem(Index: Integer): TObject;
begin
  Result := TObject(inherited Get(Index));
end;

procedure TObjectList.SetItem(Index: Integer; AObject: TObject);
begin
  Put(Index, Pointer(AObject));
end;

function TObjectList.Add(AObject: TObject): Integer;
begin
  Result := inherited Add(Pointer(AObject));
end;

function TObjectList.Extract(Item: TObject): TObject;
begin
  Result := TObject(inherited Extract(Pointer(Item)));
end;

function TObjectList.Remove(AObject: TObject): Integer;
begin
  Result := inherited Remove(Pointer(AObject));
end;

function TObjectList.IndexOf(AObject: TObject): Integer;
begin
  Result := inherited IndexOf(Pointer(AObject));
end;

function TObjectList.FindInstanceOf(AClass: TClass; AExact: Boolean = True; AStartAt: Integer = 0): Integer;
var
  I: Integer;
begin
  Result := -1;
  for I := AStartAt to Count - 1 do
    if (AExact and (Items[I].ClassType = AClass)) or (not AExact and Items[I].InheritsFrom(AClass)) then
    begin
      Result := I;
      Exit;
    end;
end;

procedure TObjectList.Insert(Index: Integer; AObject: TObject);
begin
  inherited Insert(Index, Pointer(AObject));
end;

function TObjectList.First: TObject;
begin
  Result := TObject(inherited First);
end;

function TObjectList.Last: TObject;
begin
  Result := TObject(inherited Last);
end;

{ TComponentList: a component of its own hears of the list's components being freed }

type
  TListComponent = class(TComponent)
  private
    FList: TComponentList;
  public
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
  end;

procedure TListComponent.Notification(AComponent: TComponent; Operation: TOperation);
begin
  if Operation = opRemove then
    FList.HandleFreeNotify(Self, AComponent);
  inherited Notification(AComponent, Operation);
end;

destructor TComponentList.Destroy;
begin
  inherited Destroy;
  FreeAndNil(FNotifier);
end;

procedure TComponentList.Notify(Ptr: Pointer; Action: TListNotification);
begin
  if FNotifier = nil then
  begin
    FNotifier := TListComponent.Create(nil);
    TListComponent(FNotifier).FList := Self;
  end;
  if Ptr <> nil then
    case Action of
      lnAdded: TComponent(Ptr).FreeNotification(FNotifier);
      lnExtracted, lnDeleted: TComponent(Ptr).RemoveFreeNotification(FNotifier);
    end;
  inherited Notify(Ptr, Action);
end;

function TComponentList.GetItems(Index: Integer): TComponent;
begin
  Result := TComponent(inherited Items[Index]);
end;

procedure TComponentList.SetItems(Index: Integer; AComponent: TComponent);
begin
  Put(Index, AComponent);
end;

procedure TComponentList.HandleFreeNotify(Sender: TObject; AComponent: TComponent);
begin
  Extract(AComponent);
end;

function TComponentList.Add(AComponent: TComponent): Integer;
begin
  Result := inherited Add(AComponent);
end;

function TComponentList.Extract(Item: TComponent): TComponent;
begin
  Result := TComponent(inherited Extract(Item));
end;

function TComponentList.Remove(AComponent: TComponent): Integer;
begin
  Result := inherited Remove(AComponent);
end;

function TComponentList.IndexOf(AComponent: TComponent): Integer;
begin
  Result := inherited IndexOf(AComponent);
end;

function TComponentList.First: TComponent;
begin
  Result := TComponent(inherited First);
end;

function TComponentList.Last: TComponent;
begin
  Result := TComponent(inherited Last);
end;

procedure TComponentList.Insert(Index: Integer; AComponent: TComponent);
begin
  inherited Insert(Index, AComponent);
end;

{ TClassList }

function TClassList.GetItems(Index: Integer): TClass;
begin
  Result := TClass(inherited Items[Index]);
end;

procedure TClassList.SetItems(Index: Integer; AClass: TClass);
begin
  Put(Index, Pointer(AClass));
end;

function TClassList.Add(AClass: TClass): Integer;
begin
  Result := inherited Add(Pointer(AClass));
end;

function TClassList.Extract(Item: TClass): TClass;
begin
  Result := TClass(inherited Extract(Pointer(Item)));
end;

function TClassList.Remove(AClass: TClass): Integer;
begin
  Result := inherited Remove(Pointer(AClass));
end;

function TClassList.IndexOf(AClass: TClass): Integer;
begin
  Result := inherited IndexOf(Pointer(AClass));
end;

function TClassList.First: TClass;
begin
  Result := TClass(inherited First);
end;

function TClassList.Last: TClass;
begin
  Result := TClass(inherited Last);
end;

procedure TClassList.Insert(Index: Integer; AClass: TClass);
begin
  inherited Insert(Index, Pointer(AClass));
end;

{ TOrderedList: its next item at the list's end }

constructor TOrderedList.Create;
begin
  inherited Create;
  FList := TList.Create;
end;

destructor TOrderedList.Destroy;
begin
  FList.Free;
  inherited Destroy;
end;

function TOrderedList.Count: Integer;
begin
  Result := FList.Count;
end;

function TOrderedList.AtLeast(ACount: Integer): Boolean;
begin
  Result := FList.Count >= ACount;
end;

function TOrderedList.PeekItem: Pointer;
begin
  Result := FList[FList.Count - 1];
end;

function TOrderedList.PopItem: Pointer;
begin
  if FList.Count > 0 then
  begin
    Result := FList[FList.Count - 1];
    FList.Delete(FList.Count - 1);
  end
  else
    Result := nil;
end;

function TOrderedList.Push(AItem: Pointer): Pointer;
begin
  PushItem(AItem);
  Result := AItem;
end;

function TOrderedList.Pop: Pointer;
begin
  if AtLeast(1) then
    Result := PopItem
  else
    Result := nil;
end;

function TOrderedList.Peek: Pointer;
begin
  if AtLeast(1) then
    Result := PeekItem
  else
    Result := nil;
end;

procedure TStack.PushItem(AItem: Pointer);
begin
  FList.Add(AItem);
end;

function TObjectStack.Push(AObject: TObject): TObject;
begin
  Result := TObject(inherited Push(Pointer(AObject)));
end;

function TObjectStack.Pop: TObject;
begin
  Result := TObject(inherited Pop);
end;

function TObjectStack.Peek: TObject;
begin
  Result := TObject(inherited Peek);
end;

procedure TQueue.PushItem(AItem: Pointer);
begin
  FList.Insert(0, AItem);
end;

function TObjectQueue.Push(AObject: TObject): TObject;
begin
  Result := TObject(inherited Push(Pointer(AObject)));
end;

function TObjectQueue.Pop: TObject;
begin
  Result := TObject(inherited Pop);
end;

function TObjectQueue.Peek: TObject;
begin
  Result := TObject(inherited Peek);
end;

{ TCustomBucketList }

destructor TCustomBucketList.Destroy;
begin
  Clear;
  inherited Destroy;
end;

function TCustomBucketList.GetBucketCount: Integer;
begin
  Result := Length(FBuckets);
end;

procedure TCustomBucketList.SetBucketCount(const Value: Integer);
begin
  if Value <> GetBucketCount then
    SetLength(FBuckets, Value);
end;

procedure TCustomBucketList.Error(Msg: string; Args: array of const);
begin
  raise EListError.CreateFmt(Msg, Args);
end;

function TCustomBucketList.FindItem(AItem: Pointer; out ABucket, AIndex: Integer): Boolean;
var
  I: Integer;
begin
  ABucket := BucketFor(AItem);
  I := FBuckets[ABucket].Count - 1;
  while (I >= 0) and (FBuckets[ABucket].Items[I].Item <> AItem) do
    Dec(I);
  Result := I >= 0;
  AIndex := I;
end;

procedure TCustomBucketList.GetBucketItem(AItem: Pointer; out ABucket, AIndex: Integer);
begin
  if not FindItem(AItem, ABucket, AIndex) then
    Error('No item in list for %p', [AItem]);
end;

function TCustomBucketList.GetData(AItem: Pointer): Pointer;
var
  B, I: Integer;
begin
  GetBucketItem(AItem, B, I);
  Result := FBuckets[B].Items[I].Data;
end;

procedure TCustomBucketList.SetData(AItem: Pointer; const AData: Pointer);
var
  B, I: Integer;
begin
  GetBucketItem(AItem, B, I);
  FBuckets[B].Items[I].Data := AData;
end;

function TCustomBucketList.AddItem(ABucket: Integer; AItem, AData: Pointer): Pointer;
var
  L, N: Integer;
begin
  L := Length(FBuckets[ABucket].Items);
  N := FBuckets[ABucket].Count;
  if N = L then
  begin
    if L < 8 then
      L := 8
    else
      L := L + L div 2;
    SetLength(FBuckets[ABucket].Items, L);
  end;
  FBuckets[ABucket].Items[N].Item := AItem;
  FBuckets[ABucket].Items[N].Data := AData;
  FBuckets[ABucket].Count := N + 1;
  Result := AData;
end;

function TCustomBucketList.DeleteItem(ABucket: Integer; AIndex: Integer): Pointer;
var
  I, N: Integer;
begin
  Result := FBuckets[ABucket].Items[AIndex].Data;
  N := FBuckets[ABucket].Count;
  if N = 1 then
    SetLength(FBuckets[ABucket].Items, 0)
  else
    for I := AIndex to N - 2 do
      FBuckets[ABucket].Items[I] := FBuckets[ABucket].Items[I + 1];
  FBuckets[ABucket].Count := N - 1;
end;

{ (its buckets kept, as Delphi's: it can be used again) }
procedure TCustomBucketList.Clear;
var
  I: Integer;
begin
  for I := 0 to Length(FBuckets) - 1 do
    while FBuckets[I].Count > 0 do
      DeleteItem(I, FBuckets[I].Count - 1);
end;

function TCustomBucketList.Add(AItem, AData: Pointer): Pointer;
var
  B, I: Integer;
begin
  if FindItem(AItem, B, I) then
    Error('Item already exists in list: %p', [AItem]);
  Result := AddItem(B, AItem, AData);
end;

procedure TCustomBucketList.Assign(AList: TCustomBucketList);
var
  I, J: Integer;
begin
  Clear;
  SetLength(FBuckets, Length(AList.FBuckets));
  for I := 0 to BucketCount - 1 do
    for J := 0 to AList.FBuckets[I].Count - 1 do
      AddItem(I, AList.FBuckets[I].Items[J].Item, AList.FBuckets[I].Items[J].Data);
end;

function TCustomBucketList.Exists(AItem: Pointer): Boolean;
var
  B, I: Integer;
begin
  Result := FindItem(AItem, B, I);
end;

function TCustomBucketList.Find(AItem: Pointer; out AData: Pointer): Boolean;
var
  B, I: Integer;
begin
  Result := FindItem(AItem, B, I);
  if Result then
    AData := FBuckets[B].Items[I].Data;
end;

function TCustomBucketList.ForEach(AProc: TBucketProc; AInfo: Pointer = nil): Boolean;
var
  I, J: Integer;
begin
  Result := True;
  I := 0;
  while Result and (I < Length(FBuckets)) do
  begin
    J := 0;
    while Result and (J < FBuckets[I].Count) do
    begin
      AProc(AInfo, FBuckets[I].Items[J].Item, FBuckets[I].Items[J].Data, Result);
      Inc(J);
    end;
    Inc(I);
  end;
end;

function TCustomBucketList.ForEach(AProc: TBucketProcObject): Boolean;
var
  I, J: Integer;
begin
  Result := True;
  I := 0;
  while Result and (I < Length(FBuckets)) do
  begin
    J := 0;
    while Result and (J < FBuckets[I].Count) do
    begin
      AProc(FBuckets[I].Items[J].Item, FBuckets[I].Items[J].Data, Result);
      Inc(J);
    end;
    Inc(I);
  end;
end;

function TCustomBucketList.Remove(AItem: Pointer): Pointer;
var
  B, I: Integer;
begin
  if FindItem(AItem, B, I) then
  begin
    Result := FBuckets[B].Items[I].Data;
    DeleteItem(B, I);
  end
  else
    Result := nil;
end;

{ TBucketList: a pointer's bucket by its bits above the lowest two }

constructor TBucketList.Create(ABuckets: TBucketListSizes = bl16);
var
  L: Integer;
begin
  inherited Create;
  L := 1 shl (Ord(ABuckets) + 1);
  SetBucketCount(L);
  FBucketMask := L - 1;
end;

function TBucketList.BucketFor(AItem: Pointer): Integer;
begin
  Result := (NativeInt(AItem) shr 2) and FBucketMask;
end;

{ TObjectBucketList }

function TObjectBucketList.GetData(AItem: TObject): TObject;
begin
  Result := TObject(inherited GetData(Pointer(AItem)));
end;

procedure TObjectBucketList.SetData(AItem: TObject; const AData: TObject);
begin
  inherited SetData(Pointer(AItem), Pointer(AData));
end;

function TObjectBucketList.Add(AItem, AData: TObject): TObject;
begin
  Result := TObject(inherited Add(Pointer(AItem), Pointer(AData)));
end;

function TObjectBucketList.Remove(AItem: TObject): TObject;
begin
  Result := TObject(inherited Remove(Pointer(AItem)));
end;

end.
