unit Generics.Collections;

{ gxPascal's RTL: the generic collections. TList<T>, TObjectList<T>,
  TStack<T>, TQueue<T>, TObjectStack<T>, TObjectQueue<T>, TDictionary<TKey, TValue>
  (its pairs in the order they were added), TObjectDictionary<TKey, TValue>,
  THashSet<T>, TPair<TKey, TValue> and TArray's Sort and BinarySearch.
  Comparisons and hashes are Generics.Defaults'. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Generics.Defaults;

type
  TCollectionNotification = (cnAdded, cnRemoved, cnExtracted);

  TDictionaryOwnerships = set of (doOwnsKeys, doOwnsValues);

  TPair<TKey, TValue> = record
    Key: TKey;
    Value: TValue;
    constructor Create(const AKey: TKey; const AValue: TValue);
  end;

  { for X in a collection: its items when the loop began }
  TArrayEnumerator<T> = class
  private
    FItems: TArray<T>;
    FCount: Integer;
    FIndex: Integer;
    function GetCurrent: T;
  public
    constructor Create(const AItems: TArray<T>; ACount: Integer);
    function MoveNext: Boolean;
    property Current: T read GetCurrent;
  end;

  TList<T> = class
  private
    FItems: TArray<T>;
    FCount: Integer;
    FComparer: IComparer<T>;
    function GetItem(Index: Integer): T;
    procedure SetItem(Index: Integer; const Value: T);
    function GetCapacity: Integer;
    procedure SetCapacity(Value: Integer);
    procedure SetCount(Value: Integer);
    procedure Grow(Needed: Integer);
    procedure CheckIndex(Index: Integer);
    function Cmp(const A, B: T): Integer;
    procedure QuickSort(L, R: Integer);
  protected
    procedure Notify(const Item: T; Action: TCollectionNotification); virtual;
  public
    constructor Create; overload;
    constructor Create(const AComparer: IComparer<T>); overload;
    destructor Destroy; override;
    function Add(const Value: T): Integer;
    procedure AddRange(const Values: array of T);
    procedure Insert(Index: Integer; const Value: T);
    procedure Delete(Index: Integer);
    procedure DeleteRange(Index, ACount: Integer);
    function Remove(const Value: T): Integer;
    function Extract(const Value: T): T;
    procedure Clear;
    function IndexOf(const Value: T): Integer;
    function LastIndexOf(const Value: T): Integer;
    function Contains(const Value: T): Boolean;
    function First: T;
    function Last: T;
    procedure Exchange(Index1, Index2: Integer);
    procedure Move(CurIndex, NewIndex: Integer);
    procedure Reverse;
    procedure Sort; overload;
    procedure Sort(const AComparer: IComparer<T>); overload;
    function BinarySearch(const Item: T; out Index: Integer): Boolean;
    function ToArray: TArray<T>;
    procedure TrimExcess;
    function GetEnumerator: TArrayEnumerator<T>;
    property Count: Integer read FCount write SetCount;
    property Capacity: Integer read GetCapacity write SetCapacity;
    property Items[Index: Integer]: T read GetItem write SetItem; default;
  end;

  { a list that frees the objects it removes (and holds when freed), if it owns them }
  TObjectList<T: class> = class(TList<T>)
  private
    FOwnsObjects: Boolean;
  protected
    procedure Notify(const Item: T; Action: TCollectionNotification); override;
  public
    constructor Create(AOwnsObjects: Boolean = True);
    property OwnsObjects: Boolean read FOwnsObjects write FOwnsObjects;
  end;

  TStack<T> = class
  private
    FItems: TArray<T>;
    FCount: Integer;
    function Take: T;
  protected
    procedure Notify(const Item: T; Action: TCollectionNotification); virtual;
  public
    destructor Destroy; override;
    procedure Push(const Value: T);
    function Pop: T;
    function Peek: T;
    function Extract: T;
    procedure Clear;
    function ToArray: TArray<T>;
    function GetEnumerator: TArrayEnumerator<T>;
    property Count: Integer read FCount;
  end;

  TQueue<T> = class
  private
    FItems: TArray<T>;
    FHead, FCount: Integer;
    procedure Grow;
    function Take: T;
  protected
    procedure Notify(const Item: T; Action: TCollectionNotification); virtual;
  public
    destructor Destroy; override;
    procedure Enqueue(const Value: T);
    function Dequeue: T;
    function Peek: T;
    function Extract: T;
    procedure Clear;
    function ToArray: TArray<T>;
    function GetEnumerator: TArrayEnumerator<T>;
    property Count: Integer read FCount;
  end;

  TDictionary<TKey, TValue> = class
  private
    FKeys: TArray<TKey>;
    FValues: TArray<TValue>;
    FHashes: TArray<Integer>;
    FSlots: TArray<Integer>;
    FCount: Integer;
    FComparer: IEqualityComparer<TKey>;
    function Hash(const Key: TKey): Integer;
    function Same(const A, B: TKey): Boolean;
    function Find(const Key: TKey; H: Integer; out Slot: Integer): Integer;
    procedure Rehash(Size: Integer);
    function GetItem(const Key: TKey): TValue;
    procedure SetItem(const Key: TKey; const Value: TValue);
    function GetKeys: TArray<TKey>;
    function GetValues: TArray<TValue>;
    procedure Put(const Key: TKey; const Value: TValue);
  protected
    procedure KeyNotify(const Key: TKey; Action: TCollectionNotification); virtual;
    procedure ValueNotify(const Value: TValue; Action: TCollectionNotification); virtual;
  public
    constructor Create; overload;
    constructor Create(const AComparer: IEqualityComparer<TKey>); overload;
    destructor Destroy; override;
    procedure Add(const Key: TKey; const Value: TValue);
    procedure AddOrSetValue(const Key: TKey; const Value: TValue);
    procedure Remove(const Key: TKey);
    function ExtractPair(const Key: TKey): TPair<TKey, TValue>;
    procedure Clear;
    function TryGetValue(const Key: TKey; out Value: TValue): Boolean;
    function TryAdd(const Key: TKey; const Value: TValue): Boolean;
    function ContainsKey(const Key: TKey): Boolean;
    function ContainsValue(const Value: TValue): Boolean;
    function ToArray: TArray<TPair<TKey, TValue>>;
    function GetEnumerator: TArrayEnumerator<TPair<TKey, TValue>>;
    property Count: Integer read FCount;
    property Items[const Key: TKey]: TValue read GetItem write SetItem; default;
    property Keys: TArray<TKey> read GetKeys;
    property Values: TArray<TValue> read GetValues;
  end;

  { a dictionary that frees the keys or values (objects) it removes, as it owns them }
  TObjectDictionary<TKey, TValue> = class(TDictionary<TKey, TValue>)
  private
    FOwnerships: TDictionaryOwnerships;
  protected
    procedure KeyNotify(const Key: TKey; Action: TCollectionNotification); override;
    procedure ValueNotify(const Value: TValue; Action: TCollectionNotification); override;
  public
    constructor Create(AOwnerships: TDictionaryOwnerships);
  end;

  { a stack and a queue that free the objects they remove (Pop, Dequeue, Clear), as they own them;
    Extract hands one over }
  TObjectStack<T: class> = class(TStack<T>)
  private
    FOwnsObjects: Boolean;
  protected
    procedure Notify(const Item: T; Action: TCollectionNotification); override;
  public
    constructor Create(AOwnsObjects: Boolean = True);
    property OwnsObjects: Boolean read FOwnsObjects write FOwnsObjects;
  end;

  TObjectQueue<T: class> = class(TQueue<T>)
  private
    FOwnsObjects: Boolean;
  protected
    procedure Notify(const Item: T; Action: TCollectionNotification); override;
  public
    constructor Create(AOwnsObjects: Boolean = True);
    property OwnsObjects: Boolean read FOwnsObjects write FOwnsObjects;
  end;

  { A set of values (each once), by their hashes: in the order added here }
  THashSet<T> = class
  private
    FItems: TDictionary<T, Boolean>;
    function GetCount: Integer;
  public
    constructor Create; overload;
    constructor Create(const AComparer: IEqualityComparer<T>); overload;
    destructor Destroy; override;
    function Add(const AValue: T): Boolean;
    function AddRange(const AValues: array of T): Boolean;
    function Remove(const AValue: T): Boolean;
    function Extract(const AValue: T): T;
    procedure Clear;
    function Contains(const AValue: T): Boolean;
    procedure UnionWith(AHashSet: THashSet<T>);
    procedure IntersectWith(AHashSet: THashSet<T>);
    procedure ExceptWith(AHashSet: THashSet<T>);
    procedure SymmetricExceptWith(AHashSet: THashSet<T>);
    procedure TrimExcess;
    function ToArray: TArray<T>;
    function GetEnumerator: TArrayEnumerator<T>;
    property Count: Integer read GetCount;
  end;

  { TArray.Sort<Integer>(A), TArray.BinarySearch<string>(A, 'x', I) }
  TArray = class
  private
    class procedure QuickSort<T>(var Values: array of T; L, R: Integer; const Comparer: IComparer<T>); static;
  public
    class procedure Sort<T>(var Values: array of T); static;
    class procedure SortBy<T>(var Values: array of T; const Comparer: IComparer<T>); static;
    class function BinarySearch<T>(const Values: array of T; const Item: T; out FoundIndex: Integer): Boolean; static;
    class function IndexOf<T>(const Values: array of T; const Item: T): Integer; static;
  end;

implementation

{ TPair }

constructor TPair<TKey, TValue>.Create(const AKey: TKey; const AValue: TValue);
begin
  Key := AKey;
  Value := AValue;
end;

{ TArrayEnumerator }

constructor TArrayEnumerator<T>.Create(const AItems: TArray<T>; ACount: Integer);
begin
  inherited Create;
  FItems := AItems;
  FCount := ACount;
  FIndex := -1;
end;

function TArrayEnumerator<T>.GetCurrent: T;
begin
  Result := FItems[FIndex];
end;

function TArrayEnumerator<T>.MoveNext: Boolean;
begin
  Inc(FIndex);
  Result := FIndex < FCount;
end;

{ TList }

constructor TList<T>.Create;
begin
  inherited Create;
end;

constructor TList<T>.Create(const AComparer: IComparer<T>);
begin
  inherited Create;
  FComparer := AComparer;
end;

destructor TList<T>.Destroy;
begin
  Clear;
  inherited Destroy;
end;

procedure TList<T>.Notify(const Item: T; Action: TCollectionNotification);
begin
end;

procedure TList<T>.CheckIndex(Index: Integer);
begin
  if (Index < 0) or (Index >= FCount) then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
end;

function TList<T>.GetItem(Index: Integer): T;
begin
  CheckIndex(Index);
  Result := FItems[Index];
end;

procedure TList<T>.SetItem(Index: Integer; const Value: T);
var
  Old: T;
begin
  CheckIndex(Index);
  Old := FItems[Index];
  FItems[Index] := Value;
  Notify(Old, cnRemoved);
  Notify(Value, cnAdded);
end;

function TList<T>.GetCapacity: Integer;
begin
  Result := Length(FItems);
end;

procedure TList<T>.SetCapacity(Value: Integer);
begin
  if Value < FCount then
    Value := FCount;
  SetLength(FItems, Value);
end;

procedure TList<T>.SetCount(Value: Integer);
begin
  if Value < 0 then
    raise EListError.CreateFmt('List count out of bounds (%d)', [Value]);
  if Value < FCount then
    DeleteRange(Value, FCount - Value)
  else
  begin
    Grow(Value);
    FCount := Value;
  end;
end;

procedure TList<T>.Grow(Needed: Integer);
var
  N: Integer;
begin
  if Needed <= Length(FItems) then
    Exit;
  N := Length(FItems) * 2;
  if N < 4 then
    N := 4;
  if N < Needed then
    N := Needed;
  SetLength(FItems, N);
end;

function TList<T>.Add(const Value: T): Integer;
begin
  Grow(FCount + 1);
  FItems[FCount] := Value;
  Result := FCount;
  Inc(FCount);
  Notify(Value, cnAdded);
end;

procedure TList<T>.AddRange(const Values: array of T);
var
  I: Integer;
begin
  for I := 0 to High(Values) do
    Add(Values[I]);
end;

procedure TList<T>.Insert(Index: Integer; const Value: T);
var
  I: Integer;
begin
  if (Index < 0) or (Index > FCount) then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
  Grow(FCount + 1);
  for I := FCount downto Index + 1 do
    FItems[I] := FItems[I - 1];
  FItems[Index] := Value;
  Inc(FCount);
  Notify(Value, cnAdded);
end;

procedure TList<T>.Delete(Index: Integer);
var
  I: Integer;
  Old: T;
begin
  CheckIndex(Index);
  Old := FItems[Index];
  for I := Index to FCount - 2 do
    FItems[I] := FItems[I + 1];
  Dec(FCount);
  FItems[FCount] := Default(T);
  Notify(Old, cnRemoved);
end;

procedure TList<T>.DeleteRange(Index, ACount: Integer);
var
  I: Integer;
begin
  for I := 1 to ACount do
    Delete(Index);
end;

function TList<T>.Remove(const Value: T): Integer;
begin
  Result := IndexOf(Value);
  if Result >= 0 then
    Delete(Result);
end;

function TList<T>.Extract(const Value: T): T;
var
  I, J: Integer;
begin
  I := IndexOf(Value);
  if I < 0 then
    Result := Default(T)
  else
  begin
    Result := FItems[I];
    for J := I to FCount - 2 do
      FItems[J] := FItems[J + 1];
    Dec(FCount);
    FItems[FCount] := Default(T);
    Notify(Result, cnExtracted);
  end;
end;

procedure TList<T>.Clear;
begin
  while FCount > 0 do
    Delete(FCount - 1);
  SetLength(FItems, 0);
end;

function TList<T>.Cmp(const A, B: T): Integer;
begin
  if FComparer <> nil then
    Result := FComparer.Compare(A, B)
  else
    Result := DefaultCompare(A, B);
end;

function TList<T>.IndexOf(const Value: T): Integer;
var
  I: Integer;
begin
  for I := 0 to FCount - 1 do
    if Cmp(FItems[I], Value) = 0 then
      Exit(I);
  Result := -1;
end;

function TList<T>.LastIndexOf(const Value: T): Integer;
var
  I: Integer;
begin
  for I := FCount - 1 downto 0 do
    if Cmp(FItems[I], Value) = 0 then
      Exit(I);
  Result := -1;
end;

function TList<T>.Contains(const Value: T): Boolean;
begin
  Result := IndexOf(Value) >= 0;
end;

function TList<T>.First: T;
begin
  Result := GetItem(0);
end;

function TList<T>.Last: T;
begin
  Result := GetItem(FCount - 1);
end;

procedure TList<T>.Exchange(Index1, Index2: Integer);
var
  Tmp: T;
begin
  CheckIndex(Index1);
  CheckIndex(Index2);
  Tmp := FItems[Index1];
  FItems[Index1] := FItems[Index2];
  FItems[Index2] := Tmp;
end;

procedure TList<T>.Move(CurIndex, NewIndex: Integer);
var
  Tmp: T;
  I: Integer;
begin
  CheckIndex(CurIndex);
  CheckIndex(NewIndex);
  Tmp := FItems[CurIndex];
  if CurIndex < NewIndex then
    for I := CurIndex to NewIndex - 1 do
      FItems[I] := FItems[I + 1]
  else
    for I := CurIndex downto NewIndex + 1 do
      FItems[I] := FItems[I - 1];
  FItems[NewIndex] := Tmp;
end;

procedure TList<T>.Reverse;
var
  I, J: Integer;
  Tmp: T;
begin
  I := 0;
  J := FCount - 1;
  while I < J do
  begin
    Tmp := FItems[I];
    FItems[I] := FItems[J];
    FItems[J] := Tmp;
    Inc(I);
    Dec(J);
  end;
end;

procedure TList<T>.QuickSort(L, R: Integer);
var
  I, J: Integer;
  Pivot, Tmp: T;
begin
  while L < R do
  begin
    I := L;
    J := R;
    Pivot := FItems[(L + R) div 2];
    repeat
      while Cmp(FItems[I], Pivot) < 0 do
        Inc(I);
      while Cmp(FItems[J], Pivot) > 0 do
        Dec(J);
      if I <= J then
      begin
        Tmp := FItems[I];
        FItems[I] := FItems[J];
        FItems[J] := Tmp;
        Inc(I);
        Dec(J);
      end;
    until I > J;
    if J - L < R - I then
    begin
      QuickSort(L, J);
      L := I;
    end
    else
    begin
      QuickSort(I, R);
      R := J;
    end;
  end;
end;

procedure TList<T>.Sort;
begin
  if FCount > 1 then
    QuickSort(0, FCount - 1);
end;

procedure TList<T>.Sort(const AComparer: IComparer<T>);
var
  Saved: IComparer<T>;
begin
  Saved := FComparer;
  FComparer := AComparer;
  try
    Sort;
  finally
    FComparer := Saved;
  end;
end;

function TList<T>.BinarySearch(const Item: T; out Index: Integer): Boolean;
var
  L, R, M, C: Integer;
begin
  L := 0;
  R := FCount - 1;
  while L <= R do
  begin
    M := (L + R) div 2;
    C := Cmp(FItems[M], Item);
    if C = 0 then
    begin
      Index := M;
      Exit(True);
    end;
    if C < 0 then
      L := M + 1
    else
      R := M - 1;
  end;
  Index := L;
  Result := False;
end;

function TList<T>.ToArray: TArray<T>;
var
  I: Integer;
begin
  SetLength(Result, FCount);
  for I := 0 to FCount - 1 do
    Result[I] := FItems[I];
end;

procedure TList<T>.TrimExcess;
begin
  SetLength(FItems, FCount);
end;

function TList<T>.GetEnumerator: TArrayEnumerator<T>;
begin
  Result := TArrayEnumerator<T>.Create(FItems, FCount);
end;

{ TObjectList }

constructor TObjectList<T>.Create(AOwnsObjects: Boolean);
begin
  inherited Create;
  FOwnsObjects := AOwnsObjects;
end;

procedure TObjectList<T>.Notify(const Item: T; Action: TCollectionNotification);
begin
  inherited Notify(Item, Action);
  if FOwnsObjects and (Action = cnRemoved) then
    Item.Free;
end;

{ TStack }

destructor TStack<T>.Destroy;
begin
  Clear;
  inherited Destroy;
end;

procedure TStack<T>.Push(const Value: T);
begin
  if FCount = Length(FItems) then
    SetLength(FItems, FCount * 2 + 4);
  FItems[FCount] := Value;
  Inc(FCount);
  Notify(Value, cnAdded);
end;

procedure TStack<T>.Notify(const Item: T; Action: TCollectionNotification);
begin
end;

function TStack<T>.Take: T;
begin
  if FCount = 0 then
    raise EListError.Create('Stack empty');
  Dec(FCount);
  Result := FItems[FCount];
  FItems[FCount] := Default(T);
end;

function TStack<T>.Pop: T;
begin
  Result := Take;
  Notify(Result, cnRemoved);
end;

function TStack<T>.Peek: T;
begin
  if FCount = 0 then
    raise EListError.Create('Stack empty');
  Result := FItems[FCount - 1];
end;

function TStack<T>.Extract: T;
begin
  Result := Take;
  Notify(Result, cnExtracted);
end;

procedure TStack<T>.Clear;
begin
  while FCount > 0 do
    Pop;
  SetLength(FItems, 0);
end;

function TStack<T>.ToArray: TArray<T>;
var
  I: Integer;
begin
  SetLength(Result, FCount);
  for I := 0 to FCount - 1 do
    Result[I] := FItems[I];
end;

function TStack<T>.GetEnumerator: TArrayEnumerator<T>;
begin
  Result := TArrayEnumerator<T>.Create(FItems, FCount);
end;

{ TQueue }

destructor TQueue<T>.Destroy;
begin
  Clear;
  inherited Destroy;
end;

procedure TQueue<T>.Grow;
var
  N: TArray<T>;
  I: Integer;
begin
  SetLength(N, Length(FItems) * 2 + 4);
  for I := 0 to FCount - 1 do
    N[I] := FItems[(FHead + I) mod Length(FItems)];
  FItems := N;
  FHead := 0;
end;

procedure TQueue<T>.Enqueue(const Value: T);
begin
  if FCount = Length(FItems) then
    Grow;
  FItems[(FHead + FCount) mod Length(FItems)] := Value;
  Inc(FCount);
  Notify(Value, cnAdded);
end;

procedure TQueue<T>.Notify(const Item: T; Action: TCollectionNotification);
begin
end;

function TQueue<T>.Take: T;
begin
  if FCount = 0 then
    raise EListError.Create('Queue empty');
  Result := FItems[FHead];
  FItems[FHead] := Default(T);
  FHead := (FHead + 1) mod Length(FItems);
  Dec(FCount);
end;

function TQueue<T>.Dequeue: T;
begin
  Result := Take;
  Notify(Result, cnRemoved);
end;

function TQueue<T>.Peek: T;
begin
  if FCount = 0 then
    raise EListError.Create('Queue empty');
  Result := FItems[FHead];
end;

function TQueue<T>.Extract: T;
begin
  Result := Take;
  Notify(Result, cnExtracted);
end;

procedure TQueue<T>.Clear;
begin
  while FCount > 0 do
    Dequeue;
  SetLength(FItems, 0);
  FHead := 0;
  FCount := 0;
end;

function TQueue<T>.ToArray: TArray<T>;
var
  I: Integer;
begin
  SetLength(Result, FCount);
  for I := 0 to FCount - 1 do
    Result[I] := FItems[(FHead + I) mod Length(FItems)];
end;

function TQueue<T>.GetEnumerator: TArrayEnumerator<T>;
begin
  Result := TArrayEnumerator<T>.Create(ToArray, FCount);
end;

{ TObjectStack, TObjectQueue }

constructor TObjectStack<T>.Create(AOwnsObjects: Boolean = True);
begin
  inherited Create;
  FOwnsObjects := AOwnsObjects;
end;

procedure TObjectStack<T>.Notify(const Item: T; Action: TCollectionNotification);
begin
  inherited Notify(Item, Action);
  if FOwnsObjects and (Action = cnRemoved) then
    TObject(Item).Free;
end;

constructor TObjectQueue<T>.Create(AOwnsObjects: Boolean = True);
begin
  inherited Create;
  FOwnsObjects := AOwnsObjects;
end;

procedure TObjectQueue<T>.Notify(const Item: T; Action: TCollectionNotification);
begin
  inherited Notify(Item, Action);
  if FOwnsObjects and (Action = cnRemoved) then
    TObject(Item).Free;
end;

{ THashSet: a dictionary's keys }

constructor THashSet<T>.Create;
begin
  inherited Create;
  FItems := TDictionary<T, Boolean>.Create;
end;

constructor THashSet<T>.Create(const AComparer: IEqualityComparer<T>);
begin
  inherited Create;
  FItems := TDictionary<T, Boolean>.Create(AComparer);
end;

destructor THashSet<T>.Destroy;
begin
  FItems.Free;
  inherited Destroy;
end;

function THashSet<T>.GetCount: Integer;
begin
  Result := FItems.Count;
end;

function THashSet<T>.Add(const AValue: T): Boolean;
begin
  Result := FItems.TryAdd(AValue, True);
end;

function THashSet<T>.AddRange(const AValues: array of T): Boolean;
var
  I: Integer;
begin
  Result := True;
  for I := 0 to High(AValues) do
    if not Add(AValues[I]) then
      Result := False;
end;

function THashSet<T>.Remove(const AValue: T): Boolean;
begin
  Result := FItems.ContainsKey(AValue);
  if Result then
    FItems.Remove(AValue);
end;

function THashSet<T>.Extract(const AValue: T): T;
begin
  if FItems.ContainsKey(AValue) then
  begin
    Result := FItems.ExtractPair(AValue).Key;
  end
  else
    Result := Default(T);
end;

procedure THashSet<T>.Clear;
begin
  FItems.Clear;
end;

function THashSet<T>.Contains(const AValue: T): Boolean;
begin
  Result := FItems.ContainsKey(AValue);
end;

procedure THashSet<T>.UnionWith(AHashSet: THashSet<T>);
var
  A: TArray<T>;
  I: Integer;
begin
  A := AHashSet.ToArray;
  for I := 0 to High(A) do
    Add(A[I]);
end;

procedure THashSet<T>.IntersectWith(AHashSet: THashSet<T>);
var
  A: TArray<T>;
  I: Integer;
begin
  A := ToArray;
  for I := 0 to High(A) do
    if not AHashSet.Contains(A[I]) then
      Remove(A[I]);
end;

procedure THashSet<T>.ExceptWith(AHashSet: THashSet<T>);
var
  A: TArray<T>;
  I: Integer;
begin
  A := AHashSet.ToArray;
  for I := 0 to High(A) do
    Remove(A[I]);
end;

procedure THashSet<T>.SymmetricExceptWith(AHashSet: THashSet<T>);
var
  A: TArray<T>;
  I: Integer;
begin
  A := AHashSet.ToArray;
  for I := 0 to High(A) do
    if Contains(A[I]) then
      Remove(A[I])
    else
      Add(A[I]);
end;

procedure THashSet<T>.TrimExcess;
begin
end;

function THashSet<T>.ToArray: TArray<T>;
begin
  Result := FItems.Keys;
end;

function THashSet<T>.GetEnumerator: TArrayEnumerator<T>;
var
  A: TArray<T>;
begin
  A := FItems.Keys;
  Result := TArrayEnumerator<T>.Create(A, Length(A));
end;

{ TDictionary: its pairs in arrays, in the order added; FSlots (a power of two)
  hold an entry's index + 1, 0 an empty slot; a removal shifts the entries and
  fills the slots again }

constructor TDictionary<TKey, TValue>.Create;
begin
  inherited Create;
end;

constructor TDictionary<TKey, TValue>.Create(const AComparer: IEqualityComparer<TKey>);
begin
  inherited Create;
  FComparer := AComparer;
end;

destructor TDictionary<TKey, TValue>.Destroy;
begin
  Clear;
  inherited Destroy;
end;

procedure TDictionary<TKey, TValue>.KeyNotify(const Key: TKey; Action: TCollectionNotification);
begin
end;

procedure TDictionary<TKey, TValue>.ValueNotify(const Value: TValue; Action: TCollectionNotification);
begin
end;

function TDictionary<TKey, TValue>.Hash(const Key: TKey): Integer;
begin
  if FComparer <> nil then
    Result := FComparer.GetHashCode(Key) and $7FFFFFFF
  else
    Result := DefaultHash(Key);
end;

function TDictionary<TKey, TValue>.Same(const A, B: TKey): Boolean;
begin
  if FComparer <> nil then
    Result := FComparer.Equals(A, B)
  else
    Result := DefaultEquals(A, B);
end;

{ the entry of Key (or -1), and its slot (or where it would go) }
function TDictionary<TKey, TValue>.Find(const Key: TKey; H: Integer; out Slot: Integer): Integer;
var
  Mask, E: Integer;
begin
  Result := -1;
  Slot := -1;
  if Length(FSlots) = 0 then
    Exit;
  Mask := Length(FSlots) - 1;
  Slot := H and Mask;
  while FSlots[Slot] <> 0 do
  begin
    E := FSlots[Slot] - 1;
    if (FHashes[E] = H) and Same(FKeys[E], Key) then
      Exit(E);
    Slot := (Slot + 1) and Mask;
  end;
end;

procedure TDictionary<TKey, TValue>.Rehash(Size: Integer);
var
  I, Slot, Mask: Integer;
begin
  SetLength(FSlots, 0);
  SetLength(FSlots, Size);
  Mask := Size - 1;
  for I := 0 to FCount - 1 do
  begin
    Slot := FHashes[I] and Mask;
    while FSlots[Slot] <> 0 do
      Slot := (Slot + 1) and Mask;
    FSlots[Slot] := I + 1;
  end;
end;

procedure TDictionary<TKey, TValue>.Put(const Key: TKey; const Value: TValue);
var
  H, Slot, N: Integer;
begin
  H := Hash(Key);
  if (FCount + 1) * 2 > Length(FSlots) then
  begin
    N := Length(FSlots) * 2;
    if N < 16 then
      N := 16;
    Rehash(N);
  end;
  if FCount = Length(FKeys) then
  begin
    SetLength(FKeys, FCount * 2 + 4);
    SetLength(FValues, FCount * 2 + 4);
    SetLength(FHashes, FCount * 2 + 4);
  end;
  FKeys[FCount] := Key;
  FValues[FCount] := Value;
  FHashes[FCount] := H;
  Inc(FCount);
  Slot := H and (Length(FSlots) - 1);
  while FSlots[Slot] <> 0 do
    Slot := (Slot + 1) and (Length(FSlots) - 1);
  FSlots[Slot] := FCount;
  KeyNotify(Key, cnAdded);
  ValueNotify(Value, cnAdded);
end;

procedure TDictionary<TKey, TValue>.Add(const Key: TKey; const Value: TValue);
var
  Slot: Integer;
begin
  if Find(Key, Hash(Key), Slot) >= 0 then
    raise EListError.Create('Duplicates not allowed');
  Put(Key, Value);
end;

function TDictionary<TKey, TValue>.TryAdd(const Key: TKey; const Value: TValue): Boolean;
var
  Slot: Integer;
begin
  Result := Find(Key, Hash(Key), Slot) < 0;
  if Result then
    Put(Key, Value);
end;

procedure TDictionary<TKey, TValue>.AddOrSetValue(const Key: TKey; const Value: TValue);
var
  Slot, E: Integer;
  Old: TValue;
begin
  E := Find(Key, Hash(Key), Slot);
  if E < 0 then
    Put(Key, Value)
  else
  begin
    Old := FValues[E];
    FValues[E] := Value;
    ValueNotify(Old, cnRemoved);
    ValueNotify(Value, cnAdded);
  end;
end;

function TDictionary<TKey, TValue>.ExtractPair(const Key: TKey): TPair<TKey, TValue>;
var
  Slot, E, I: Integer;
begin
  E := Find(Key, Hash(Key), Slot);
  if E < 0 then
  begin
    Result.Key := Key;
    Result.Value := Default(TValue);
    Exit;
  end;
  Result.Key := FKeys[E];
  Result.Value := FValues[E];
  for I := E to FCount - 2 do
  begin
    FKeys[I] := FKeys[I + 1];
    FValues[I] := FValues[I + 1];
    FHashes[I] := FHashes[I + 1];
  end;
  Dec(FCount);
  FKeys[FCount] := Default(TKey);
  FValues[FCount] := Default(TValue);
  Rehash(Length(FSlots));
end;

procedure TDictionary<TKey, TValue>.Remove(const Key: TKey);
var
  Slot: Integer;
  P: TPair<TKey, TValue>;
begin
  if Find(Key, Hash(Key), Slot) < 0 then
    Exit;
  P := ExtractPair(Key);
  KeyNotify(P.Key, cnRemoved);
  ValueNotify(P.Value, cnRemoved);
end;

procedure TDictionary<TKey, TValue>.Clear;
var
  I: Integer;
  K: TArray<TKey>;
  V: TArray<TValue>;
  N: Integer;
begin
  K := FKeys;
  V := FValues;
  N := FCount;
  FKeys := nil;
  FValues := nil;
  FHashes := nil;
  FSlots := nil;
  FCount := 0;
  for I := 0 to N - 1 do
  begin
    KeyNotify(K[I], cnRemoved);
    ValueNotify(V[I], cnRemoved);
  end;
end;

function TDictionary<TKey, TValue>.TryGetValue(const Key: TKey; out Value: TValue): Boolean;
var
  Slot, E: Integer;
begin
  E := Find(Key, Hash(Key), Slot);
  Result := E >= 0;
  if Result then
    Value := FValues[E]
  else
    Value := Default(TValue);
end;

function TDictionary<TKey, TValue>.ContainsKey(const Key: TKey): Boolean;
var
  Slot: Integer;
begin
  Result := Find(Key, Hash(Key), Slot) >= 0;
end;

function TDictionary<TKey, TValue>.ContainsValue(const Value: TValue): Boolean;
var
  I: Integer;
begin
  for I := 0 to FCount - 1 do
    if DefaultEquals(FValues[I], Value) then
      Exit(True);
  Result := False;
end;

function TDictionary<TKey, TValue>.GetItem(const Key: TKey): TValue;
var
  Slot, E: Integer;
begin
  E := Find(Key, Hash(Key), Slot);
  if E < 0 then
    raise EListError.Create('Item not found');
  Result := FValues[E];
end;

procedure TDictionary<TKey, TValue>.SetItem(const Key: TKey; const Value: TValue);
var
  Slot, E: Integer;
  Old: TValue;
begin
  E := Find(Key, Hash(Key), Slot);
  if E < 0 then
    raise EListError.Create('Item not found');
  Old := FValues[E];
  FValues[E] := Value;
  ValueNotify(Old, cnRemoved);
  ValueNotify(Value, cnAdded);
end;

function TDictionary<TKey, TValue>.GetKeys: TArray<TKey>;
var
  I: Integer;
begin
  SetLength(Result, FCount);
  for I := 0 to FCount - 1 do
    Result[I] := FKeys[I];
end;

function TDictionary<TKey, TValue>.GetValues: TArray<TValue>;
var
  I: Integer;
begin
  SetLength(Result, FCount);
  for I := 0 to FCount - 1 do
    Result[I] := FValues[I];
end;

function TDictionary<TKey, TValue>.ToArray: TArray<TPair<TKey, TValue>>;
var
  I: Integer;
begin
  SetLength(Result, FCount);
  for I := 0 to FCount - 1 do
  begin
    Result[I].Key := FKeys[I];
    Result[I].Value := FValues[I];
  end;
end;

function TDictionary<TKey, TValue>.GetEnumerator: TArrayEnumerator<TPair<TKey, TValue>>;
begin
  Result := TArrayEnumerator<TPair<TKey, TValue>>.Create(ToArray, FCount);
end;

{ TObjectDictionary }

constructor TObjectDictionary<TKey, TValue>.Create(AOwnerships: TDictionaryOwnerships);
begin
  inherited Create;
  FOwnerships := AOwnerships;
end;

procedure TObjectDictionary<TKey, TValue>.KeyNotify(const Key: TKey; Action: TCollectionNotification);
begin
  if (doOwnsKeys in FOwnerships) and (Action = cnRemoved) then
    TObject(Key).Free;
end;

procedure TObjectDictionary<TKey, TValue>.ValueNotify(const Value: TValue; Action: TCollectionNotification);
begin
  if (doOwnsValues in FOwnerships) and (Action = cnRemoved) then
    TObject(Value).Free;
end;

{ TArray }

class procedure TArray.QuickSort<T>(var Values: array of T; L, R: Integer; const Comparer: IComparer<T>);
var
  I, J: Integer;
  Pivot, Tmp: T;
begin
  while L < R do
  begin
    I := L;
    J := R;
    Pivot := Values[(L + R) div 2];
    repeat
      if Comparer <> nil then
      begin
        while Comparer.Compare(Values[I], Pivot) < 0 do
          Inc(I);
        while Comparer.Compare(Values[J], Pivot) > 0 do
          Dec(J);
      end
      else
      begin
        while DefaultCompare(Values[I], Pivot) < 0 do
          Inc(I);
        while DefaultCompare(Values[J], Pivot) > 0 do
          Dec(J);
      end;
      if I <= J then
      begin
        Tmp := Values[I];
        Values[I] := Values[J];
        Values[J] := Tmp;
        Inc(I);
        Dec(J);
      end;
    until I > J;
    if J - L < R - I then
    begin
      QuickSort<T>(Values, L, J, Comparer);
      L := I;
    end
    else
    begin
      QuickSort<T>(Values, I, R, Comparer);
      R := J;
    end;
  end;
end;

class procedure TArray.Sort<T>(var Values: array of T);
begin
  if Length(Values) > 1 then
    QuickSort<T>(Values, 0, High(Values), nil);
end;

class procedure TArray.SortBy<T>(var Values: array of T; const Comparer: IComparer<T>);
begin
  if Length(Values) > 1 then
    QuickSort<T>(Values, 0, High(Values), Comparer);
end;

class function TArray.BinarySearch<T>(const Values: array of T; const Item: T; out FoundIndex: Integer): Boolean;
var
  L, R, M, C: Integer;
begin
  L := 0;
  R := High(Values);
  while L <= R do
  begin
    M := (L + R) div 2;
    C := DefaultCompare(Values[M], Item);
    if C = 0 then
    begin
      FoundIndex := M;
      Exit(True);
    end;
    if C < 0 then
      L := M + 1
    else
      R := M - 1;
  end;
  FoundIndex := L;
  Result := False;
end;

class function TArray.IndexOf<T>(const Values: array of T; const Item: T): Integer;
var
  I: Integer;
begin
  for I := 0 to High(Values) do
    if DefaultEquals(Values[I], Item) then
      Exit(I);
  Result := -1;
end;

end.
