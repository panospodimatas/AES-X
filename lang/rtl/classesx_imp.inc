{ Classes' second part (the implementation): see classesx.inc }

{ ---- TPersistent's and TComponent's streaming members ---- }

procedure TPersistent.DefineProperties(Filer: TFiler);
begin
end;

function TPersistent.GetOwner: TPersistent;
begin
  Result := nil;
end;

function TPersistent.GetNamePath: string;
var
  S: string;
begin
  Result := ClassName;
  if GetOwner <> nil then
  begin
    S := GetOwner.GetNamePath;
    if S <> '' then
      Result := S + '.' + Result;
  end;
end;

procedure TComponent.GetChildren(Proc: TGetChildProc; Root: TComponent);
begin
end;

function TComponent.GetChildOwner: TComponent;
begin
  Result := nil;
end;

function TComponent.GetChildParent: TComponent;
begin
  Result := Self;
end;

function TComponent.GetOwner: TPersistent;
begin
  Result := FOwner;
end;

procedure NPLoading(C: TComponent);
begin
  Include(C.FComponentState, csLoading);
end;

procedure NPLoaded(C: TComponent);
begin
  C.Loaded;
end;

procedure NPInto(C, AParent: TComponent);
begin
  Exclude(C.FComponentState, csLoading);
  C.SetParentComponent(AParent);
  Include(C.FComponentState, csLoading);
end;

procedure TComponent.Loaded;
begin
  Exclude(FComponentState, csLoading);
end;

procedure TComponent.ReadState(Reader: TReader);
begin
  Reader.ReadData(Self);
end;

procedure TComponent.WriteState(Writer: TWriter);
begin
  Writer.WriteComponentData(Self);
end;

procedure TComponent.SetChildOrder(Child: TComponent; Order: Integer);
begin
end;

procedure TComponent.SetParentComponent(Value: TComponent);
begin
end;

procedure TComponent.BeforeDestruction;
begin
  Include(FComponentState, csDestroying);
  inherited BeforeDestruction;
end;

function TComponent.GetNamePath: string;
begin
  Result := FName;
end;

function TComponent.GetParentComponent: TComponent;
begin
  Result := nil;
end;

function TComponent.HasParent: Boolean;
begin
  Result := False;
end;

procedure TComponent.SetSubComponent(IsSubComponent: Boolean);
begin
  if IsSubComponent then
    Include(FComponentStyle, csSubComponent)
  else
    Exclude(FComponentStyle, csSubComponent);
end;

{ ---- TBasicAction ---- }

function TBasicAction.HandlesTarget(Target: TObject): Boolean;
begin
  Result := False;
end;

procedure TBasicAction.UpdateTarget(Target: TObject);
begin
end;

procedure TBasicAction.ExecuteTarget(Target: TObject);
begin
end;

function TBasicAction.Execute: Boolean;
begin
  Result := Assigned(FOnExecute);
  if Result then
    FOnExecute(Self);
end;

function TBasicAction.Update: Boolean;
begin
  Result := Assigned(FOnUpdate);
  if Result then
    FOnUpdate(Self);
end;

function TBasicAction.NPHandle: Pointer;
begin
  Result := nil;
end;

{ ---- TDataModule ---- }

constructor TDataModule.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  if Assigned(NPModuleMade) then
    NPModuleMade(Self);
end;

constructor TDataModule.CreateNew(AOwner: TComponent; Dummy: Integer = 0);
begin
  inherited Create(AOwner);
end;

destructor TDataModule.Destroy;
begin
  DestroyComponents;
  if Assigned(NPModuleGone) then
    NPModuleGone(Self);
  inherited Destroy;
end;

procedure TDataModule.AfterConstruction;
begin
  inherited AfterConstruction;
  DoCreate;
end;

procedure TDataModule.BeforeDestruction;
begin
  inherited BeforeDestruction;
  DoDestroy;
end;

procedure TDataModule.DoCreate;
begin
  if Assigned(FOnCreate) then
    FOnCreate(Self);
end;

procedure TDataModule.DoDestroy;
begin
  if Assigned(FOnDestroy) then
    FOnDestroy(Self);
end;

{ ---- TStream's components ---- }

procedure TStream.WriteComponent(Instance: TComponent);
begin
  WriteDescendent(Instance, nil);
end;

procedure TStream.WriteDescendent(Instance, Ancestor: TComponent);
var
  W: TWriter;
begin
  W := TWriter.Create(Self, 4096);
  try
    W.WriteDescendent(Instance, Ancestor);
  finally
    W.Free;
  end;
end;

function TStream.ReadComponent(Instance: TComponent): TComponent;
var
  R: TReader;
begin
  R := TReader.Create(Self, 4096);
  try
    Result := R.ReadRootComponent(Instance);
  finally
    R.Free;
  end;
end;

{ ---- TThread.CreateAnonymousThread ---- }

type
  TAnonymousThread = class(TThread)
  private
    FProc: TProc;
  protected
    procedure Execute; override;
  public
    constructor Create(const AProc: TProc);
  end;

procedure TAnonymousThread.Execute;
begin
  FProc();
end;

constructor TAnonymousThread.Create(const AProc: TProc);
begin
  inherited Create(True);
  FreeOnTerminate := True;
  FProc := AProc;
end;

class function TThread.CreateAnonymousThread(const AProc: TProc): TThread;
begin
  Result := TAnonymousThread.Create(AProc);
end;

{ ---- TCollectionItem ---- }

function TCollectionItem.GetIndex: Integer;
begin
  if FCollection <> nil then
    Result := FCollection.FItems.IndexOf(Self)
  else
    Result := -1;
end;

procedure TCollectionItem.SetCollection(Value: TCollection);
begin
  if Value <> FCollection then
  begin
    if FCollection <> nil then
      FCollection.RemoveItem(Self);
    if Value <> nil then
      Value.InsertItem(Self);
  end;
end;

procedure TCollectionItem.Changed(AllItems: Boolean);
begin
  if (FCollection <> nil) and (FCollection.UpdateCount = 0) then
  begin
    if AllItems then
      FCollection.Update(nil)
    else
      FCollection.Update(Self);
  end;
end;

function TCollectionItem.GetNamePath: string;
begin
  if FCollection <> nil then
    Result := FCollection.GetNamePath + '[' + IntToStr(Index) + ']'
  else
    Result := ClassName;
end;

function TCollectionItem.GetOwner: TPersistent;
begin
  Result := FCollection;
end;

function TCollectionItem.GetDisplayName: string;
begin
  Result := ClassName;
end;

procedure TCollectionItem.SetIndex(Value: Integer);
var
  Cur: Integer;
begin
  Cur := GetIndex;
  if (Cur > -1) and (Cur <> Value) then
  begin
    FCollection.FItems.Move(Cur, Value);
    Changed(True);
  end;
end;

procedure TCollectionItem.SetDisplayName(const Value: string);
begin
  Changed(False);
end;

constructor TCollectionItem.Create(ACollection: TCollection);
begin
  inherited Create;
  SetCollection(ACollection);
end;

destructor TCollectionItem.Destroy;
begin
  SetCollection(nil);
  inherited Destroy;
end;

{ ---- TCollectionEnumerator ---- }

constructor TCollectionEnumerator.Create(ACollection: TCollection);
begin
  inherited Create;
  FCollection := ACollection;
  FPosition := -1;
end;

function TCollectionEnumerator.GetCurrent: TCollectionItem;
begin
  Result := FCollection.Items[FPosition];
end;

function TCollectionEnumerator.MoveNext: Boolean;
begin
  Inc(FPosition);
  Result := FPosition < FCollection.Count;
end;

{ ---- TCollection ---- }

function TCollection.Owner: TPersistent;
begin
  Result := GetOwner;
end;

function TCollection.GetCount: Integer;
begin
  Result := FItems.Count;
end;

{ the owner's published property that holds this collection }
procedure TCollection.SetPropName;
var
  O: TPersistent;
  PL: PPropList;
  I, N: Integer;
begin
  FPropName := '';
  O := GetOwner;
  if O = nil then
    Exit;
  N := GetPropList(O, PL);
  try
    for I := 0 to N - 1 do
      if (PL^[I]^.PropType^.Kind = tkClass) and (GetObjectProp(O, PL^[I]) = Self) then
      begin
        FPropName := PL^[I]^.Name;
        Exit;
      end;
  finally
    if N > 0 then
      FreeMem(PL);
  end;
end;

function TCollection.GetPropName: string;
begin
  Result := FPropName;
  if (Result <> '') or (GetOwner = nil) then
    Exit;
  SetPropName;
  Result := FPropName;
end;

procedure TCollection.InsertItem(Item: TCollectionItem);
begin
  if not (Item is FItemClass) then
    Exit;
  FItems.Add(Item);
  Item.FCollection := Self;
  Item.FID := FNextID;
  Inc(FNextID);
  SetItemName(Item);
  Notify(Item, cnAdded);
  Changed;
end;

procedure TCollection.RemoveItem(Item: TCollectionItem);
var
  I: Integer;
begin
  Notify(Item, cnExtracting);
  I := FItems.Count - 1;
  while (I >= 0) and (FItems[I] <> Pointer(Item)) do
    Dec(I);
  if I <> -1 then
    FItems.Delete(I);
  Item.FCollection := nil;
  Changed;
end;

function TCollection.GetEnumerator: TCollectionEnumerator;
begin
  Result := TCollectionEnumerator.Create(Self);
end;

function TCollection.GetNamePath: string;
var
  O: TPersistent;
begin
  O := GetOwner;
  if (O <> nil) and (PropName <> '') then
    Result := O.GetNamePath + '.' + PropName
  else
    Result := ClassName;
end;

procedure TCollection.Changed;
begin
  if FUpdateCount = 0 then
    Update(nil);
end;

function TCollection.GetItem(Index: Integer): TCollectionItem;
begin
  Result := TCollectionItem(FItems[Index]);
end;

procedure TCollection.SetItem(Index: Integer; Value: TCollectionItem);
begin
  TCollectionItem(FItems[Index]).Assign(Value);
end;

procedure TCollection.SetItemName(Item: TCollectionItem);
begin
end;

procedure TCollection.Update(Item: TCollectionItem);
begin
end;

procedure TCollection.Notify(Item: TCollectionItem; Action: TCollectionNotification);
begin
end;

constructor TCollection.Create(AItemClass: TCollectionItemClass);
begin
  inherited Create;
  FItemClass := AItemClass;
  FItems := TList.Create;
end;

destructor TCollection.Destroy;
begin
  FUpdateCount := 1;
  try
    if FItems <> nil then
      DoClear;
  finally
    FUpdateCount := 0;
  end;
  FItems.Free;
  inherited Destroy;
end;

function TCollection.Add: TCollectionItem;
begin
  Result := FItemClass.Create(Self);
end;

procedure TCollection.Assign(Source: TPersistent);
var
  I: Integer;
begin
  if Source is TCollection then
  begin
    BeginUpdate;
    try
      Clear;
      for I := 0 to TCollection(Source).Count - 1 do
        Add.Assign(TCollection(Source).Items[I]);
    finally
      EndUpdate;
    end;
  end
  else
    inherited Assign(Source);
end;

procedure TCollection.BeginUpdate;
begin
  Inc(FUpdateCount);
end;

procedure TCollection.Clear;
begin
  if FItems.Count = 0 then
    Exit;
  BeginUpdate;
  try
    DoClear;
  finally
    EndUpdate;
  end;
end;

procedure TCollection.DoClear;
begin
  while FItems.Count > 0 do
    TCollectionItem(FItems.Last).Free;
end;

procedure TCollection.EndUpdate;
begin
  if FUpdateCount > 0 then
    Dec(FUpdateCount);
  if FUpdateCount = 0 then
    Changed;
end;

function TCollection.FindItemID(ID: Integer): TCollectionItem;
var
  I: Integer;
begin
  for I := 0 to FItems.Count - 1 do
  begin
    Result := TCollectionItem(FItems[I]);
    if Result.ID = ID then
      Exit;
  end;
  Result := nil;
end;

procedure TCollection.Delete(Index: Integer);
var
  Item: TCollectionItem;
begin
  Item := TCollectionItem(FItems[Index]);
  Notify(Item, cnDeleting);
  Item.Free;
end;

function TCollection.Insert(Index: Integer): TCollectionItem;
begin
  Result := Add;
  Result.Index := Index;
end;

procedure TCollection.Exchange(const Index1, Index2: Integer);
begin
  FItems.Exchange(Index1, Index2);
end;

procedure TCollection.Move(const Index1, Index2: Integer);
begin
  Items[Index1].Index := Index2;
end;

var
  CollectionCompare: TCollectionSortCompare;

function CollectionItemCompare(Item1, Item2: Pointer): Integer;
begin
  Result := CollectionCompare(TCollectionItem(Item1), TCollectionItem(Item2));
end;

procedure TCollection.Sort(const Compare: TCollectionSortCompare);
var
  Old: TCollectionSortCompare;
begin
  BeginUpdate;
  Old := CollectionCompare;
  try
    CollectionCompare := Compare;
    FItems.Sort(CollectionItemCompare);
  finally
    CollectionCompare := Old;
    EndUpdate;
  end;
end;

constructor TOwnedCollection.Create(AOwner: TPersistent; AItemClass: TCollectionItemClass);
begin
  FOwner := AOwner;
  inherited Create(AItemClass);
end;

function TOwnedCollection.GetOwner: TPersistent;
begin
  Result := FOwner;
end;

{ ---- TBytesStream ---- }

constructor TOwnerStream.Create(ASource: TStream);
begin
  inherited Create;
  FSource := ASource;
end;

destructor TOwnerStream.Destroy;
begin
  if FOwner then
    FreeAndNil(FSource);
  inherited Destroy;
end;

{ ---- THandleStream ---- }

constructor THandleStream.Create(AHandle: THandle);
begin
  inherited Create;
  FHandle := AHandle;
end;

function THandleStream.Read(var Buffer; Count: Longint): Longint;
begin
  Result := FileRead(FHandle, Buffer, Count);
  if Result < 0 then
    Result := 0;
end;

function THandleStream.Write(const Buffer; Count: Longint): Longint;
begin
  Result := FileWrite(FHandle, Buffer, Count);
  if Result < 0 then
    Result := 0;
end;

function THandleStream.Seek(const Offset: Int64; Origin: TSeekOrigin): Int64;
begin
  Result := FileSeek(FHandle, Offset, Ord(Origin));
end;

procedure THandleStream.SetSize(const NewSize: Int64);
begin
  { (the size first: it may grow the file past the position) }
  if not FileTruncate(FHandle, NewSize) then
    raise EInOutError.Create('Error setting stream size');
  Seek(NewSize, soBeginning);
end;

constructor TBytesStream.Create;
begin
  inherited Create;
end;

constructor TBytesStream.Create(const ABytes: TBytes);
begin
  inherited Create;
  FData := ABytes;
  if Length(ABytes) > 0 then
    FMemory := @FData[0];
  FSize := Length(ABytes);
  FPosition := 0;
end;

function TBytesStream.GetBytes: TBytes;
begin
  Result := FData;
end;

{ ---- TInterfaceList ---- }

constructor TInterfaceListEnumerator.Create(AList: TInterfaceList);
begin
  inherited Create;
  FList := AList;
  FPosition := -1;
end;

function TInterfaceListEnumerator.GetCurrent: IUnknown;
begin
  Result := FList[FPosition];
end;

function TInterfaceListEnumerator.MoveNext: Boolean;
begin
  Inc(FPosition);
  Result := FPosition < FList.Count;
end;

constructor TInterfaceList.Create;
begin
  inherited Create;
  InitCriticalSection(FLock);
end;

destructor TInterfaceList.Destroy;
begin
  Clear;
  DoneCriticalSection(FLock);
  inherited Destroy;
end;

procedure TInterfaceList.Lock;
begin
  EnterCriticalSection(FLock);
end;

procedure TInterfaceList.Unlock;
begin
  LeaveCriticalSection(FLock);
end;

procedure TInterfaceList.CheckIndex(I, Limit: Integer);
begin
  if (I < 0) or (I >= Limit) then
    raise EListError.CreateFmt('List index out of bounds (%d)', [I]);
end;

procedure TInterfaceList.Grow;
begin
  if FCount = Length(FItems) then
    SetLength(FItems, FCount + FCount div 2 + 4);
end;

function TInterfaceList.Get(I: Integer): IUnknown;
begin
  Lock;
  try
    CheckIndex(I, FCount);
    Result := FItems[I];
  finally
    Unlock;
  end;
end;

procedure TInterfaceList.Put(I: Integer; Item: IUnknown);
begin
  Lock;
  try
    CheckIndex(I, FCount);
    FItems[I] := Item;
  finally
    Unlock;
  end;
end;

function TInterfaceList.GetCapacity: Integer;
begin
  Result := Length(FItems);
end;

function TInterfaceList.GetCount: Integer;
begin
  Result := FCount;
end;

procedure TInterfaceList.SetCapacity(NewCapacity: Integer);
begin
  Lock;
  try
    if NewCapacity < FCount then
      raise EListError.CreateFmt('List capacity (%d) exceeded.', [NewCapacity]);
    SetLength(FItems, NewCapacity);
  finally
    Unlock;
  end;
end;

procedure TInterfaceList.SetCount(NewCount: Integer);
var
  I: Integer;
begin
  Lock;
  try
    if NewCount < 0 then
      raise EListError.CreateFmt('List count out of bounds (%d)', [NewCount]);
    if NewCount > Length(FItems) then
      SetLength(FItems, NewCount);
    for I := NewCount to FCount - 1 do
      FItems[I] := nil;
    FCount := NewCount;
  finally
    Unlock;
  end;
end;

procedure TInterfaceList.Clear;
begin
  Lock;
  try
    FCount := 0;
    FItems := nil;
  finally
    Unlock;
  end;
end;

procedure TInterfaceList.Delete(Index: Integer);
var
  I: Integer;
begin
  Lock;
  try
    CheckIndex(Index, FCount);
    for I := Index to FCount - 2 do
      FItems[I] := FItems[I + 1];
    Dec(FCount);
    FItems[FCount] := nil;
  finally
    Unlock;
  end;
end;

procedure TInterfaceList.Exchange(Index1, Index2: Integer);
var
  T: IUnknown;
begin
  Lock;
  try
    CheckIndex(Index1, FCount);
    CheckIndex(Index2, FCount);
    T := FItems[Index1];
    FItems[Index1] := FItems[Index2];
    FItems[Index2] := T;
  finally
    Unlock;
  end;
end;

function TInterfaceList.First: IUnknown;
begin
  Result := Get(0);
end;

function TInterfaceList.Last: IUnknown;
begin
  Result := Get(FCount - 1);
end;

function TInterfaceList.GetEnumerator: TInterfaceListEnumerator;
begin
  Result := TInterfaceListEnumerator.Create(Self);
end;

function TInterfaceList.IndexOf(const Item: IUnknown): Integer;
begin
  Lock;
  try
    Result := 0;
    while (Result < FCount) and (FItems[Result] <> Item) do
      Inc(Result);
    if Result = FCount then
      Result := -1;
  finally
    Unlock;
  end;
end;

function TInterfaceList.Add(Item: IUnknown): Integer;
begin
  Lock;
  try
    Grow;
    Result := FCount;
    FItems[Result] := Item;
    Inc(FCount);
  finally
    Unlock;
  end;
end;

procedure TInterfaceList.Insert(I: Integer; Item: IUnknown);
var
  K: Integer;
begin
  Lock;
  try
    CheckIndex(I, FCount + 1);
    Grow;
    for K := FCount downto I + 1 do
      FItems[K] := FItems[K - 1];
    FItems[I] := Item;
    Inc(FCount);
  finally
    Unlock;
  end;
end;

function TInterfaceList.Remove(Item: IUnknown): Integer;
begin
  Lock;
  try
    Result := IndexOf(Item);
    if Result >= 0 then
      Delete(Result);
  finally
    Unlock;
  end;
end;

function TInterfaceList.Expand: TInterfaceList;
begin
  Lock;
  try
    Grow;
  finally
    Unlock;
  end;
  Result := Self;
end;

{ ---- TThreadList ---- }

constructor TThreadList.Create;
begin
  inherited Create;
  FDuplicates := dupIgnore;
  InitCriticalSection(FLock);
  FList := TList.Create;
end;

destructor TThreadList.Destroy;
begin
  LockList;
  try
    FList.Free;
    inherited Destroy;
  finally
    UnlockList;
    DoneCriticalSection(FLock);
  end;
end;

procedure TThreadList.Add(Item: Pointer);
begin
  LockList;
  try
    if (FDuplicates = dupAccept) or (FList.IndexOf(Item) = -1) then
      FList.Add(Item)
    else if FDuplicates = dupError then
      raise EListError.CreateFmt('Duplicate values are not allowed (%p)', [Item]);
  finally
    UnlockList;
  end;
end;

procedure TThreadList.Clear;
begin
  LockList;
  try
    FList.Clear;
  finally
    UnlockList;
  end;
end;

function TThreadList.LockList: TList;
begin
  EnterCriticalSection(FLock);
  Result := FList;
end;

procedure TThreadList.Remove(Item: Pointer);
begin
  LockList;
  try
    FList.Remove(Item);
  finally
    UnlockList;
  end;
end;

procedure TThreadList.UnlockList;
begin
  LeaveCriticalSection(FLock);
end;

{ ---- TInterfacedPersistent ---- }

function TInterfacedPersistent._AddRef: Integer;
begin
  if FOwnerInterface <> nil then
    Result := FOwnerInterface._AddRef
  else
    Result := -1;
end;

function TInterfacedPersistent._Release: Integer;
begin
  if FOwnerInterface <> nil then
    Result := FOwnerInterface._Release
  else
    Result := -1;
end;

function TInterfacedPersistent.QueryInterface(const IID: TGUID; out Obj): HResult;
begin
  if GetInterface(IID, Obj) then
    Result := 0
  else
    Result := HResult($80004002);
end;

procedure TInterfacedPersistent.AfterConstruction;
var
  O: TPersistent;
begin
  inherited AfterConstruction;
  O := GetOwner;
  if (O <> nil) and (O is TInterfacedPersistent) then
    FOwnerInterface := TInterfacedPersistent(O) as IInterface;
end;

{ ---- registered classes ---- }

var
  ClassList: TList;

procedure RegisterClass(AClass: TPersistentClass);
begin
  if ClassList = nil then
    ClassList := TList.Create;
  if (AClass <> nil) and (GetClass(AClass.ClassName) = nil) then
    ClassList.Add(Pointer(AClass));
end;

procedure RegisterClasses(const AClasses: array of TPersistentClass);
var
  I: Integer;
begin
  for I := 0 to High(AClasses) do
    RegisterClass(AClasses[I]);
end;

procedure UnRegisterClass(AClass: TPersistentClass);
begin
  if ClassList <> nil then
    ClassList.Remove(Pointer(AClass));
end;

procedure UnRegisterClasses(const AClasses: array of TPersistentClass);
var
  I: Integer;
begin
  for I := 0 to High(AClasses) do
    UnRegisterClass(AClasses[I]);
end;

function GetClass(const AClassName: string): TPersistentClass;
var
  I: Integer;
begin
  Result := nil;
  if ClassList <> nil then
    for I := ClassList.Count - 1 downto 0 do
      if SameText(TPersistentClass(ClassList[I]).ClassName, AClassName) then
      begin
        Result := TPersistentClass(ClassList[I]);
        Exit;
      end;
end;

function FindClass(const ClassName: string): TPersistentClass;
begin
  Result := GetClass(ClassName);
  if Result = nil then
    raise EClassNotFound.CreateFmt('Class "%s" not found', [ClassName]);
end;

{ ---- TFiler ---- }

constructor TFiler.Create(Stream: TStream; BufSize: Integer);
begin
  inherited Create;
  if Stream = nil then
    raise EStreamError.Create('Cannot use a filer without a stream');
  FStream := Stream;
end;

procedure TFiler.SetRoot(ARoot: TComponent);
begin
  FRoot := ARoot;
end;

procedure TFiler.FlushBuffer;
begin
end;

{ Double's bits as the 80-bit extended the format has, and back }
procedure DoubleToExt(D: Double; var E: array of Byte);
var
  Bits, Mant: QWord;
  Ex: Integer;
  I: Integer;
  Neg: Boolean;
begin
  System.Move(D, Bits, 8);
  Neg := (Bits shr 63) <> 0;
  Ex := Integer((Bits shr 52) and $7FF);
  Mant := Bits and $000FFFFFFFFFFFFF;
  for I := 0 to 9 do
    E[I] := 0;
  if (Ex = 0) and (Mant = 0) then
    Ex := 0
  else if Ex = $7FF then
  begin
    Ex := $7FFF;
    Mant := (QWord(1) shl 63) or (Mant shl 11);
  end
  else if Ex = 0 then
  begin
    { a denormal: normalised }
    Ex := 1 - 1023 + 16383;
    while (Mant and (QWord(1) shl 52)) = 0 do
    begin
      Mant := Mant shl 1;
      Dec(Ex);
    end;
    Mant := Mant shl 11;
  end
  else
  begin
    Ex := Ex - 1023 + 16383;
    Mant := (QWord(1) shl 63) or (Mant shl 11);
  end;
  for I := 0 to 7 do
    E[I] := Byte(Mant shr (I * 8));
  E[8] := Byte(Ex and $FF);
  E[9] := Byte((Ex shr 8) and $7F);
  if Neg then
    E[9] := E[9] or $80;
end;

function ExtToDouble(const E: array of Byte): Double;
var
  Mant, Bits: QWord;
  Ex, I: Integer;
  Neg: Boolean;
begin
  Mant := 0;
  for I := 7 downto 0 do
    Mant := (Mant shl 8) or E[I];
  Ex := (Integer(E[9] and $7F) shl 8) or E[8];
  Neg := (E[9] and $80) <> 0;
  if (Ex = 0) and (Mant = 0) then
    Bits := 0
  else if Ex = $7FFF then
    Bits := (QWord($7FF) shl 52) or ((Mant shr 11) and $000FFFFFFFFFFFFF)
  else
  begin
    Ex := Ex - 16383 + 1023;
    if Ex >= $7FF then
      Bits := QWord($7FF) shl 52
    else if Ex <= 0 then
      Bits := 0
    else
      Bits := (QWord(Ex) shl 52) or ((Mant shr 11) and $000FFFFFFFFFFFFF);
  end;
  if Neg then
    Bits := Bits or (QWord(1) shl 63);
  System.Move(Bits, Result, 8);
end;

{ ---- TWriter ---- }

procedure TWriter.WriteBytes(const Buffer; Count: Longint);
begin
  FStream.WriteBuffer(Buffer, Count);
end;

{ a number in the stream as little-endian, whatever the machine's (the 68000's is big-endian) }
procedure TWriter.WriteLE(const Buffer; Count: Longint);
{$IFDEF ENDIAN_BIG}
var
  T: array[0..15] of Byte;
  I: Integer;
{$ENDIF}
begin
{$IFDEF ENDIAN_BIG}
  for I := 0 to Count - 1 do
    T[I] := PByte(PtrUInt(@Buffer) + PtrUInt(Count - 1 - I))^;
  WriteBytes(T[0], Count);
{$ELSE}
  WriteBytes(Buffer, Count);
{$ENDIF}
end;

procedure TWriter.Write(const Buffer; Count: Longint);
begin
  WriteBytes(Buffer, Count);
end;

procedure TWriter.WriteValue(Value: TValueType);
var
  B: Byte;
begin
  B := Ord(Value);
  WriteBytes(B, 1);
end;

procedure TWriter.WriteStr(const Value: string);
var
  N: Integer;
  B: Byte;
begin
  N := Length(Value);
  if N > 255 then
    N := 255;
  B := N;
  WriteBytes(B, 1);
  if N > 0 then
    WriteBytes(Value[1], N);
end;

procedure TWriter.DefineProperty(const Name: string; ReadData: TReaderProc; WriteData: TWriterProc; HasData: Boolean);
begin
  if HasData and Assigned(WriteData) then
  begin
    WriteStr(FPropPath + Name);
    WriteData(Self);
  end;
end;

procedure TWriter.DefineBinaryProperty(const Name: string; ReadData, WriteData: TStreamProc; HasData: Boolean);
var
  M: TMemoryStream;
  N: LongWord;
begin
  if HasData and Assigned(WriteData) then
  begin
    WriteStr(FPropPath + Name);
    M := TMemoryStream.Create;
    try
      WriteData(M);
      WriteValue(vaBinary);
      N := M.Size;
      WriteLE(N, 4);
      if N > 0 then
        WriteBytes(M.Memory^, N);
    finally
      M.Free;
    end;
  end;
end;

procedure TWriter.WriteBoolean(Value: Boolean);
begin
  if Value then
    WriteValue(vaTrue)
  else
    WriteValue(vaFalse);
end;

procedure TWriter.WriteChar(Value: Char);
begin
  WriteString(Value);
end;

procedure TWriter.WriteCollection(Value: TCollection);
var
  I: Integer;
begin
  WriteValue(vaCollection);
  if Value <> nil then
    for I := 0 to Value.Count - 1 do
    begin
      WriteListBegin;
      WriteProperties(Value.Items[I]);
      WriteListEnd;
    end;
  WriteListEnd;
end;

procedure TWriter.WriteComponent(Component: TComponent);
var
  SA: TPersistent;
  SR: TComponent;
begin
  SR := FRoot;
  SA := FAncestor;
  try
    Include(Component.FComponentState, csWriting);
    try
      Component.WriteState(Self);
      WriteListEnd;
    finally
      Exclude(Component.FComponentState, csWriting);
    end;
  finally
    FAncestor := SA;
    FRoot := SR;
  end;
end;

procedure TWriter.WriteChildren(Component: TComponent);
var
  SPos: Integer;
begin
  SPos := FCurrentPos;
  try
    FCurrentPos := 0;
    Component.GetChildren(WriteComponent, FRoot);
  finally
    FCurrentPos := SPos;
  end;
end;

{ the component's flags (none here, without ancestors), its class's name and its own, its properties,
  its children }
procedure TWriter.WriteComponentData(Instance: TComponent);
begin
  WriteStr(Instance.ClassName);
  WriteStr(Instance.Name);
  WriteProperties(Instance);
  WriteListEnd;
  if not IgnoreChildren then
    WriteChildren(Instance);
end;

procedure TWriter.WriteDescendent(ARoot: TComponent; AAncestor: TComponent);
begin
  FRoot := ARoot;
  FAncestor := AAncestor;
  FLookupRoot := ARoot;
  WriteSignature;
  WriteComponent(ARoot);
end;

procedure TWriter.WriteFloat(const Value: Extended);
var
  E: array[0..9] of Byte;
begin
  WriteValue(vaExtended);
  DoubleToExt(Value, E);
  WriteBytes(E[0], 10);
end;

procedure TWriter.WriteSingle(const Value: Single);
var
  S: Single;
begin
  WriteValue(vaSingle);
  S := Value;
  WriteLE(S, 4);
end;

{ (Currency's scaled 64-bit integer, as Delphi's) }
procedure TWriter.WriteCurrency(const Value: Currency);
var
  Q: Int64;
begin
  WriteValue(vaCurrency);
  Q := Round(Value * 10000);
  WriteLE(Q, 8);
end;

procedure TWriter.WriteDate(const Value: TDateTime);
var
  D: Double;
begin
  WriteValue(vaDate);
  D := Value;
  WriteLE(D, 8);
end;

procedure TWriter.WriteIdent(const Ident: string);
var
  U: string;
begin
  U := UpperCase(Ident);
  if U = 'NIL' then
    WriteValue(vaNil)
  else if U = 'FALSE' then
    WriteValue(vaFalse)
  else if U = 'TRUE' then
    WriteValue(vaTrue)
  else if U = 'NULL' then
    WriteValue(vaNull)
  else
  begin
    WriteValue(vaIdent);
    WriteStr(Ident);
  end;
end;

procedure TWriter.WriteInteger(Value: LongInt);
begin
  WriteInteger(Int64(Value));
end;

{ the smallest that holds it }
procedure TWriter.WriteInteger(Value: Int64);
var
  S: ShortInt;
  I: SmallInt;
  L: LongInt;
begin
  if (Value >= -128) and (Value <= 127) then
  begin
    WriteValue(vaInt8);
    S := Value;
    WriteBytes(S, 1);
  end
  else if (Value >= -32768) and (Value <= 32767) then
  begin
    WriteValue(vaInt16);
    I := Value;
    WriteLE(I, 2);
  end
  else if (Value >= -2147483648) and (Value <= 2147483647) then
  begin
    WriteValue(vaInt32);
    L := Value;
    WriteLE(L, 4);
  end
  else
  begin
    WriteValue(vaInt64);
    WriteLE(Value, 8);
  end;
end;

procedure TWriter.WriteSet(Value: LongInt; SetType: Pointer);
var
  I: Integer;
begin
  WriteValue(vaSet);
  for I := 0 to 31 do
    if (LongWord(Value) and (LongWord(1) shl I)) <> 0 then
      WriteStr(GetEnumName(PTypeInfo(SetType), I));
  WriteStr('');
end;

procedure TWriter.WriteListBegin;
begin
  WriteValue(vaList);
end;

procedure TWriter.WriteListEnd;
begin
  WriteValue(vaNull);
end;

procedure TWriter.WriteSignature;
begin
  WriteBytes(FilerSignature, SizeOf(FilerSignature));
end;

procedure TWriter.WriteRootComponent(ARoot: TComponent);
begin
  WriteDescendent(ARoot, nil);
end;

procedure TWriter.WriteProperties(Instance: TPersistent);
var
  N, I: Integer;
  PL: PPropList;
begin
  N := GetPropList(Instance, PL);
  if N > 0 then
    try
      for I := 0 to N - 1 do
        if IsStoredProp(Instance, PL^[I]) then
          WriteProperty(Instance, PL^[I]);
    finally
      FreeMem(PL);
    end;
  Instance.DefineProperties(Self);
end;

{ a published property: when it is not its default (always when it has none) }
procedure TWriter.WriteProperty(Instance: TPersistent; PropInfo: Pointer);
const
  NoDefault = LongInt($80000000);
var
  P: PPropInfo;
  PT: PTypeInfo;
  Value, Def: LongInt;
  I64: Int64;
  F: Extended;
  S: string;
  Obj: TObject;
  Saved: string;
  C: TComponent;
  Name: string;
  M: TMethod;
begin
  P := PPropInfo(PropInfo);
  if P^.GetProc = nil then
    Exit;
  PT := P^.PropType;
  if P^.SetProc = nil then
  begin
    if PT^.Kind <> tkClass then
      Exit;
    Obj := GetObjectProp(Instance, P);
    if not (Obj is TComponent) or not (csSubComponent in TComponent(Obj).ComponentStyle) then
      Exit;
  end;
  Def := P^.Default;
  case PT^.Kind of
    tkInteger, tkChar, tkEnumeration, tkSet, tkWChar:
      begin
        Value := GetOrdProp(Instance, P);
        if (Value <> Def) or (Def = NoDefault) then
        begin
          WriteStr(FPropPath + P^.Name);
          case PT^.Kind of
            tkInteger: WriteInteger(Value);
            tkChar: WriteChar(Chr(Value));
            tkWChar: WriteWideString(WideChar(Value));
            tkSet: WriteSet(Value, GetTypeData(PT)^.CompType);
            tkEnumeration: WriteIdent(GetEnumName(PT, Value));
          end;
        end;
      end;
    tkBool:
      begin
        Value := GetOrdProp(Instance, P);
        if ((Value <> 0) <> (Def <> 0)) or (Def = NoDefault) then
        begin
          WriteStr(FPropPath + P^.Name);
          WriteBoolean(Value <> 0);
        end;
      end;
    tkFloat:
      begin
        { (a float's and a string's default, none declared, are 0 and '', as Free Pascal's and Delphi's) }
        F := GetFloatProp(Instance, P);
        if F <> 0 then
        begin
          WriteStr(FPropPath + P^.Name);
          WriteFloat(F);
        end;
      end;
    tkInt64, tkQWord:
      begin
        I64 := GetInt64Prop(Instance, P);
        if (I64 <> Def) or (Def = NoDefault) then
        begin
          WriteStr(FPropPath + P^.Name);
          WriteInteger(I64);
        end;
      end;
    tkSString, tkLString, tkAString, tkWString, tkUString:
      begin
        S := GetStrProp(Instance, P);
        if S <> '' then
        begin
          WriteStr(FPropPath + P^.Name);
          WriteString(S);
        end;
      end;
    tkMethod:
      begin
        M := GetMethodProp(Instance, P);
        if (M.Code <> nil) and (FLookupRoot <> nil) and (FLookupRoot.MethodName(M.Code) <> '') then
        begin
          WriteStr(FPropPath + P^.Name);
          WriteValue(vaIdent);
          WriteStr(FLookupRoot.MethodName(M.Code));
        end;
      end;
    tkClass:
      begin
        Obj := GetObjectProp(Instance, P);
        if Obj = nil then
          { (nil is its default without an ancestor: nothing written) }
        else if Obj is TPersistent then
        begin
          if (Obj is TComponent) and (not (csSubComponent in TComponent(Obj).ComponentStyle) or
            ((TComponent(Obj).Owner <> Instance) and (TComponent(Obj).Owner <> nil))) then
          begin
            { another component: its name, by the lookup root }
            C := TComponent(Obj);
            Name := '';
            while (C <> nil) and (C.Name <> '') do
            begin
              if Name <> '' then
                Name := '.' + Name;
              if C.Owner = FLookupRoot then
              begin
                Name := C.Name + Name;
                Break;
              end
              else if C = FLookupRoot then
              begin
                Name := 'Owner' + Name;
                Break;
              end;
              Name := C.Name + Name;
              C := C.Owner;
            end;
            if (C = nil) and (TComponent(Obj).Owner = nil) and (Name <> '') then
              Name := Name + '.Owner';
            if Name <> '' then
            begin
              WriteStr(FPropPath + P^.Name);
              WriteIdent(Name);
            end;
          end
          else
          begin
            { a persistent object's own properties, as Name.Property }
            Saved := FPropPath;
            try
              FPropPath := FPropPath + P^.Name + '.';
              WriteProperties(TPersistent(Obj));
            finally
              FPropPath := Saved;
            end;
            if Obj is TCollection then
            begin
              WriteStr(FPropPath + P^.Name);
              Saved := FPropPath;
              try
                FPropPath := '';
                WriteCollection(TCollection(Obj));
              finally
                FPropPath := Saved;
              end;
            end;
          end;
        end;
      end;
  end;
end;

procedure TWriter.WriteString(const Value: string);
var
  N: LongInt;
  B: Byte;
begin
  N := Length(Value);
  if N <= 255 then
  begin
    WriteValue(vaString);
    B := N;
    WriteBytes(B, 1);
  end
  else
  begin
    WriteValue(vaLString);
    WriteLE(N, 4);
  end;
  if N > 0 then
    WriteBytes(Value[1], N);
end;

{ (UTF-16's, as Free Pascal's) }
procedure TWriter.WriteWideString(const Value: WideString);
var
  B: TBytes;
  N: LongInt;
begin
  B := TEncoding.Unicode.GetBytes(Value);
  WriteValue(vaWString);
  N := Length(B) div 2;
  WriteLE(N, 4);
  if Length(B) > 0 then
    WriteBytes(B[0], Length(B));
end;

procedure TWriter.WriteUnicodeString(const Value: UnicodeString);
var
  B: TBytes;
  N: LongInt;
begin
  B := TEncoding.Unicode.GetBytes(Value);
  WriteValue(vaUString);
  N := Length(B) div 2;
  WriteLE(N, 4);
  if Length(B) > 0 then
    WriteBytes(B[0], Length(B));
end;

{ ---- TReader ---- }

type
  { a component reference read before the component: set at the end }
  TReaderFixup = class
    Instance: TPersistent;
    PropInfo: PPropInfo;
    Name: string;
  end;

destructor TReader.Destroy;
var
  I: Integer;
begin
  if FFixups <> nil then
  begin
    for I := 0 to FFixups.Count - 1 do
      TObject(FFixups[I]).Free;
    FFixups.Free;
  end;
  inherited Destroy;
end;

procedure TReader.Read(var Buf; Count: LongInt);
begin
  FStream.ReadBuffer(Buf, Count);
end;

procedure TReader.ReadLE(var Buf; Count: LongInt);
{$IFDEF ENDIAN_BIG}
var
  T: array[0..15] of Byte;
  I: Integer;
{$ENDIF}
begin
{$IFDEF ENDIAN_BIG}
  Read(T[0], Count);
  for I := 0 to Count - 1 do
    PByte(PtrUInt(@Buf) + PtrUInt(I))^ := T[Count - 1 - I];
{$ELSE}
  Read(Buf, Count);
{$ENDIF}
end;

function TReader.ReadByte: Byte;
begin
  Read(Result, 1);
end;

function TReader.ReadWord: Word;
begin
  ReadLE(Result, 2);
end;

function TReader.ReadDWord: LongWord;
begin
  ReadLE(Result, 4);
end;

function TReader.ReadQWord: QWord;
begin
  ReadLE(Result, 8);
end;

function TReader.ReadStr: string;
var
  N: Byte;
begin
  N := ReadByte;
  SetLength(Result, N);
  if N > 0 then
    Read(Result[1], N);
end;

procedure TReader.SkipBytes(Count: Int64);
begin
  FStream.Seek(Count, soCurrent);
end;

function TReader.ReadValue: TValueType;
var
  B: Byte;
begin
  B := ReadByte;
  if B > Ord(High(TValueType)) then
    raise EReadError.Create('Invalid value for property');
  Result := TValueType(B);
end;

function TReader.NextValue: TValueType;
begin
  Result := ReadValue;
  FStream.Seek(-1, soCurrent);
end;

procedure TReader.CheckValue(Value: TValueType);
begin
  if ReadValue <> Value then
  begin
    FStream.Seek(-1, soCurrent);
    SkipValue;
    raise EReadError.Create('Invalid value for property');
  end;
end;

function TReader.EndOfList: Boolean;
begin
  Result := NextValue = vaNull;
end;

procedure TReader.DefineProperty(const Name: string; AReadData: TReaderProc; WriteData: TWriterProc; HasData: Boolean);
begin
  if Assigned(AReadData) and SameText(Name, FPropName) then
  begin
    AReadData(Self);
    FPropName := '';
  end;
end;

procedure TReader.DefineBinaryProperty(const Name: string; AReadData, WriteData: TStreamProc; HasData: Boolean);
var
  M: TMemoryStream;
  N: LongWord;
begin
  if Assigned(AReadData) and SameText(Name, FPropName) then
  begin
    if ReadValue <> vaBinary then
    begin
      FStream.Seek(-1, soCurrent);
      SkipValue;
      raise EReadError.Create('Invalid value for property');
    end;
    N := ReadDWord;
    M := TMemoryStream.Create;
    try
      M.Size := N;
      if N > 0 then
        Read(M.Memory^, N);
      M.Position := 0;
      AReadData(M);
    finally
      M.Free;
    end;
    FPropName := '';
  end;
end;

function TReader.ReadBoolean: Boolean;
var
  V: TValueType;
begin
  V := ReadValue;
  if V = vaTrue then
    Result := True
  else if V = vaFalse then
    Result := False
  else
    raise EReadError.Create('Invalid value for property');
end;

function TReader.ReadChar: Char;
var
  S: string;
begin
  S := ReadString;
  if Length(S) = 1 then
    Result := S[1]
  else
    raise EReadError.Create('Invalid value for property');
end;

procedure TReader.ReadCollection(Collection: TCollection);
var
  Item: TCollectionItem;
begin
  Collection.BeginUpdate;
  try
    if not EndOfList then
      Collection.Clear;
    while not EndOfList do
    begin
      ReadListBegin;
      Item := Collection.Add;
      while NextValue <> vaNull do
        ReadProperty(Item);
      ReadListEnd;
    end;
  finally
    Collection.EndUpdate;
  end;
  ReadListEnd;
end;

{ a component: a new one of its registered class owned by Owner (or the root's of its name), its
  properties and children read }
function TReader.ReadComponent(Component: TComponent): TComponent;
var
  Flags: Byte;
  ChildPos: Integer;
  CompClassName, CompName: string;
  CC: TPersistentClass;
  SavedParent: TComponent;
  New: Boolean;
begin
  Flags := 0;
  ChildPos := 0;
  if (Ord(NextValue) and $F0) = $F0 then
  begin
    Flags := ReadByte and $0F;
    if (Flags and 2) <> 0 then
      ChildPos := ReadInteger;
  end;
  CompClassName := ReadStr;
  CompName := ReadStr;
  SavedParent := FParent;
  Result := Component;
  New := False;
  try
    if Result = nil then
    begin
      if ((Flags and 1) <> 0) and (FLookupRoot <> nil) then
      begin
        Result := FLookupRoot.FindComponent(CompName);
        if Result = nil then
          raise EReadError.CreateFmt('Ancestor class for "%s" not found.', [CompName]);
      end
      else
      begin
        CC := FindClass(CompClassName);
        if not CC.InheritsFrom(TComponent) then
          raise EReadError.CreateFmt('Class "%s" not found', [CompClassName]);
        Result := TComponentClass(CC).Create(FOwner);
        New := True;
      end;
    end;
    Include(Result.FComponentState, csLoading);
    if (Flags and 1) = 0 then
    begin
      Result.SetParentComponent(FParent);
      Result.Name := CompName;
    end;
    Include(Result.FComponentState, csReading);
    Result.ReadState(Self);
    Exclude(Result.FComponentState, csReading);
    if ((Flags and 2) <> 0) and (FParent <> nil) then
      FParent.SetChildOrder(Result, ChildPos);
    if (FLoaded <> nil) and (FLoaded.IndexOf(Result) < 0) then
      FLoaded.Add(Result);
  except
    if New then
      Result.Free;
    FParent := SavedParent;
    raise;
  end;
  FParent := SavedParent;
end;

procedure TReader.ReadData(Instance: TComponent);
var
  SavedOwner, SavedParent: TComponent;
begin
  while not EndOfList do
    ReadProperty(Instance);
  ReadListEnd;
  SavedOwner := FOwner;
  SavedParent := FParent;
  try
    FOwner := Instance.GetChildOwner;
    if FOwner = nil then
      FOwner := Root;
    FParent := Instance.GetChildParent;
    while not EndOfList do
      ReadComponent(nil);
    ReadListEnd;
  finally
    FOwner := SavedOwner;
    FParent := SavedParent;
  end;
  if Instance = Root then
    ResolveFixups;
end;

{ the references to components read: by their names, from the root }
procedure TReader.ResolveFixups;
var
  I, P: Integer;
  F: TReaderFixup;
  C: TComponent;
  N, Part: string;
begin
  if FFixups = nil then
    Exit;
  for I := 0 to FFixups.Count - 1 do
  begin
    F := TReaderFixup(FFixups[I]);
    C := Root;
    N := F.Name;
    repeat
      P := Pos('.', N);
      if P > 0 then
      begin
        Part := Copy(N, 1, P - 1);
        N := Copy(N, P + 1, MaxInt);
      end
      else
      begin
        Part := N;
        N := '';
      end;
      if SameText(Part, 'Owner') then
        C := C.Owner
      else if C <> nil then
        C := C.FindComponent(Part);
    until (N = '') or (C = nil);
    if C <> nil then
      SetObjectProp(F.Instance, F.PropInfo, C);
    F.Free;
  end;
  FFixups.Clear;
end;

function TReader.ReadFloat: Extended;
var
  E: array[0..9] of Byte;
begin
  if NextValue = vaExtended then
  begin
    ReadValue;
    Read(E[0], 10);
    Result := ExtToDouble(E);
  end
  else
    Result := ReadInt64;
end;

function TReader.ReadSingle: Single;
begin
  if NextValue = vaSingle then
  begin
    ReadValue;
    ReadLE(Result, 4);
  end
  else
    Result := ReadInteger;
end;

function TReader.ReadDate: TDateTime;
var
  D: Double;
begin
  if NextValue = vaDate then
  begin
    ReadValue;
    ReadLE(D, 8);
    Result := D;
  end
  else
    Result := ReadInteger;
end;

function TReader.ReadCurrency: Currency;
var
  Q: Int64;
begin
  if NextValue = vaCurrency then
  begin
    ReadValue;
    ReadLE(Q, 8);
    Result := Q / 10000;
  end
  else
    Result := ReadInteger;
end;

function TReader.ReadIdent: string;
begin
  case ReadValue of
    vaIdent: Result := ReadStr;
    vaNil: Result := 'nil';
    vaFalse: Result := 'False';
    vaTrue: Result := 'True';
    vaNull: Result := 'Null';
  else
    raise EReadError.Create('Invalid value for property');
  end;
end;

function TReader.ReadInteger: LongInt;
var
  S: ShortInt;
  I: SmallInt;
begin
  case ReadValue of
    vaInt8:
      begin
        Read(S, 1);
        Result := S;
      end;
    vaInt16:
      begin
        ReadLE(I, 2);
        Result := I;
      end;
    vaInt32:
      ReadLE(Result, 4);
  else
    raise EReadError.Create('Invalid value for property');
  end;
end;

function TReader.ReadInt64: Int64;
begin
  if NextValue = vaInt64 then
  begin
    ReadValue;
    ReadLE(Result, 8);
  end
  else
    Result := ReadInteger;
end;

function TReader.ReadSet(EnumType: Pointer): Integer;
var
  S: string;
  V: Integer;
begin
  if NextValue = vaSet then
  begin
    ReadValue;
    Result := 0;
    repeat
      S := ReadStr;
      if S <> '' then
      begin
        V := GetEnumValue(PTypeInfo(EnumType), S);
        if V < 0 then
          raise EReadError.Create('Invalid value for property');
        Result := Result or (1 shl V);
      end;
    until S = '';
  end
  else
    Result := ReadInteger;
end;

procedure TReader.ReadListBegin;
begin
  CheckValue(vaList);
end;

procedure TReader.ReadListEnd;
begin
  CheckValue(vaNull);
end;

function TReader.ReadRootComponent(ARoot: TComponent): TComponent;
var
  Flags: Byte;
  CompClassName, CompName: string;
  I: Integer;
  OwnLoaded: TList;
begin
  ReadSignature;
  Result := nil;
  OwnLoaded := TList.Create;
  try
    try
      if (Ord(NextValue) and $F0) = $F0 then
      begin
        Flags := ReadByte and $0F;
        if (Flags and 2) <> 0 then
          ReadInteger;
      end;
      CompClassName := ReadStr;
      CompName := ReadStr;
      if ARoot = nil then
      begin
        Result := TComponentClass(FindClass(CompClassName)).Create(nil);
        Result.Name := CompName;
      end
      else
      begin
        Result := ARoot;
        Result.FComponentState := Result.FComponentState + [csLoading, csReading];
        Result.Name := CompName;
      end;
      FRoot := Result;
      FLookupRoot := Result;
      FOwner := Result;
      FLoaded := OwnLoaded;
      FLoaded.Add(Result);
      Result.FComponentState := Result.FComponentState + [csLoading, csReading];
      Result.ReadState(Self);
      Exclude(Result.FComponentState, csReading);
      for I := 0 to FLoaded.Count - 1 do
        TComponent(FLoaded[I]).Loaded;
    except
      if ARoot = nil then
        Result.Free;
      raise;
    end;
  finally
    FLoaded := nil;
    OwnLoaded.Free;
  end;
end;

procedure TReader.ReadSignature;
var
  Sig: array[1..4] of Char;
begin
  Read(Sig, 4);
  if (Sig[1] <> 'T') or (Sig[2] <> 'P') or (Sig[3] <> 'F') or (Sig[4] <> '0') then
    raise EReadError.Create('Invalid stream format');
end;

function TReader.ReadString: string;
var
  N: LongWord;
  B: TBytes;
begin
  case ReadValue of
    vaString:
      begin
        Result := ReadStr;
        Exit;
      end;
    vaLString, vaUTF8String:
      begin
        N := ReadDWord;
        SetLength(Result, N);
        if N > 0 then
          Read(Result[1], N);
      end;
    vaWString, vaUString:
      begin
        N := ReadDWord;
        SetLength(B, N * 2);
        if N > 0 then
          Read(B[0], N * 2);
        Result := TEncoding.Unicode.GetString(B);
      end;
  else
    raise EReadError.Create('Invalid value for property');
  end;
end;

function TReader.ReadWideString: WideString;
begin
  Result := ReadString;
end;

function TReader.ReadUnicodeString: UnicodeString;
begin
  Result := ReadString;
end;

procedure TReader.SkipValue;
var
  N: LongWord;
begin
  case ReadValue of
    vaNull, vaFalse, vaTrue, vaNil: ;
    vaList:
      begin
        while not EndOfList do
          SkipValue;
        ReadValue;
      end;
    vaInt8: SkipBytes(1);
    vaInt16: SkipBytes(2);
    vaInt32, vaSingle: SkipBytes(4);
    vaInt64, vaQWord, vaCurrency, vaDate: SkipBytes(8);
    vaExtended: SkipBytes(10);
    vaString, vaIdent: ReadStr;
    vaLString, vaUTF8String, vaBinary:
      begin
        N := ReadDWord;
        SkipBytes(N);
      end;
    vaWString, vaUString:
      begin
        N := ReadDWord;
        SkipBytes(Int64(N) * 2);
      end;
    vaSet:
      while ReadStr <> '' do
        ;
    vaCollection:
      begin
        while not EndOfList do
        begin
          if NextValue in [vaInt8, vaInt16, vaInt32] then
            SkipValue;
          ReadListBegin;
          while not EndOfList do
          begin
            ReadStr;
            SkipValue;
          end;
          ReadListEnd;
        end;
        ReadListEnd;
      end;
  end;
end;

{ a property: its name (Name.Sub for a persistent object's), then its value }
procedure TReader.ReadProperty(AInstance: TPersistent);
var
  Path, Rest: string;
  Instance: TPersistent;
  P: Integer;
  PI: PPropInfo;
  Obj: TObject;
  Name: string;
begin
  Path := ReadStr;
  try
    Instance := AInstance;
    Rest := Path;
    P := Pos('.', Rest);
    while P > 0 do
    begin
      FPropName := Copy(Rest, 1, P - 1);
      Rest := Copy(Rest, P + 1, MaxInt);
      PI := GetPropInfo(Instance.ClassInfo, FPropName);
      if PI = nil then
        raise EReadError.Create('Unknown property: "' + FPropName + '"');
      if PI^.PropType^.Kind = tkClass then
        Obj := GetObjectProp(Instance, PI)
      else
        Obj := nil;
      if not (Obj is TPersistent) then
      begin
        SkipValue;
        raise EReadError.Create('Invalid property path');
      end;
      Instance := TPersistent(Obj);
      P := Pos('.', Rest);
    end;
    FPropName := Rest;
    PI := GetPropInfo(Instance.ClassInfo, FPropName);
    if PI <> nil then
      ReadPropValue(Instance, PI)
    else
    begin
      Instance.DefineProperties(Self);
      if FPropName <> '' then
      begin
        SkipValue;
        raise EReadError.Create('Unknown property: "' + FPropName + '"');
      end;
    end;
  except
    on E: Exception do
    begin
      Name := '';
      if AInstance is TComponent then
        Name := TComponent(AInstance).Name;
      if Name = '' then
        Name := AInstance.ClassName;
      raise EReadError.CreateFmt('Error reading %s%s%s: %s', [Name, '.', Path, E.Message]);
    end;
  end;
end;

procedure TReader.ReadPropValue(Instance: TPersistent; PropInfo: Pointer);
var
  P: PPropInfo;
  PT: PTypeInfo;
  V: Integer;
  F: TReaderFixup;
  M: TMethod;
  Ident: string;
begin
  P := PPropInfo(PropInfo);
  if P^.SetProc = nil then
    raise EReadError.Create('Cannot assign to a read-only property');
  PT := P^.PropType;
  case PT^.Kind of
    tkInteger:
      SetOrdProp(Instance, P, ReadInteger);
    tkBool:
      SetOrdProp(Instance, P, Ord(ReadBoolean));
    tkChar:
      SetOrdProp(Instance, P, Ord(ReadChar));
    tkWChar:
      SetOrdProp(Instance, P, Ord(ReadChar));
    tkEnumeration:
      begin
        V := GetEnumValue(PT, ReadIdent);
        if V = -1 then
          raise EReadError.Create('Invalid value for property');
        SetOrdProp(Instance, P, V);
      end;
    tkFloat:
      SetFloatProp(Instance, P, ReadFloat);
    tkSet:
      begin
        CheckValue(vaSet);
        FStream.Seek(-1, soCurrent);
        SetOrdProp(Instance, P, ReadSet(GetTypeData(PT)^.CompType));
      end;
    tkMethod:
      if NextValue = vaNil then
      begin
        ReadValue;
        M.Code := nil;
        M.Data := nil;
        SetMethodProp(Instance, P, M);
      end
      else
      begin
        Ident := ReadIdent;
        M.Code := Root.MethodAddress(Ident);
        M.Data := Root;
        if M.Code <> nil then
          SetMethodProp(Instance, P, M);
      end;
    tkSString, tkLString, tkAString, tkWString, tkUString:
      SetStrProp(Instance, P, ReadString);
    tkInt64, tkQWord:
      SetInt64Prop(Instance, P, ReadInt64);
    tkClass:
      case NextValue of
        vaNil:
          begin
            ReadValue;
            SetObjectProp(Instance, P, nil);
          end;
        vaCollection:
          begin
            ReadValue;
            ReadCollection(TCollection(GetObjectProp(Instance, P)));
          end;
      else
        begin
          if FFixups = nil then
            FFixups := TList.Create;
          F := TReaderFixup.Create;
          F.Instance := Instance;
          F.PropInfo := P;
          F.Name := ReadIdent;
          FFixups.Add(F);
        end;
      end;
  else
    raise EReadError.CreateFmt('Unknown property type %d', [Ord(PT^.Kind)]);
  end;
end;

{ TRawByteStringStream }

constructor TRawByteStringStream.Create(const AData: RawByteString = '');
begin
  inherited Create;
  WriteString(AData);
  Position := 0;
end;

function TRawByteStringStream.DataString: RawByteString;
var
  P: Longint;
begin
  P := Position;
  Position := 0;
  Result := ReadString(Size);
  Position := P;
end;

function TRawByteStringStream.ReadString(Count: Longint): RawByteString;
var
  N: Longint;
begin
  N := Size - Position;
  if N > Count then
    N := Count;
  if N < 0 then
    N := 0;
  SetLength(Result, N);
  if N > 0 then
    ReadBuffer(Result[1], N);
end;

procedure TRawByteStringStream.WriteString(const AString: RawByteString);
begin
  if Length(AString) > 0 then
    WriteBuffer(AString[1], Length(AString));
end;

initialization

finalization
  ClassList.Free;
  ClassList := nil;
