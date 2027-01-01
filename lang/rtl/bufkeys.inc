{ BufDataset: several datasets on the same records, keys and ranges, what was undone. Free Pascal's has
  none of it; Delphi's TClientDataSet does }

{ --- the records, which datasets may share --- }

constructor TBufStore.Create(ADataSet: TCustomBufDataset);
begin
  inherited Create;
  Views := TFPList.Create;
  Views.Add(ADataSet);
  Indexes := TBufDatasetIndexDefs.Create(ADataSet);
  Indexes.FStore := Self;
  Updates := TFPList.Create;
  Blobs := TFPList.Create;
  Undo := TFPList.Create;
  AutoIncValue := -1;
  LogChanges := True;
end;

destructor TBufStore.Destroy;
begin
  Views.Clear;
  Indexes.Free;
  Updates.Free;
  Blobs.Free;
  Undo.Free;
  Views.Free;
  inherited Destroy;
end;

{ Self goes, others stay with the records: it gets a store of its own, with the same indexes }
procedure TCustomBufDataset.LeaveStore;
var
  Old: TBufStore;
  I: Integer;
  Index, Mine: TBufDatasetIndex;
begin
  Old := FStore;
  for I := Old.Indexes.Count - 1 downto 0 do
  begin
    Index := Old.Indexes.BufIndexDefs[I];
    if (Index.FKind <> itDefault) and (Index.FView = Self) then
      Index.Free;
  end;
  Old.Views.Remove(Self);
  if Old.Indexes.DataSet = Self then
    Old.Indexes.SetDataSet(TCustomBufDataset(Old.Views[0]));
  FCurrentIndex := nil;
  FStore := TBufStore.Create(Self);
  FStore.AutoIncValue := Old.AutoIncValue;
  FStore.LogChanges := Old.LogChanges;
  if FCloned then
    Exit;
  for I := 0 to Old.Indexes.Count - 1 do
  begin
    Index := Old.Indexes.BufIndexDefs[I];
    if (Index.FKind <> itNormal) or Index.FDiscardOnClose then
      Continue;
    Mine := FStore.Indexes.AddIndexDef as TBufDatasetIndex;
    Mine.Name := Index.Name;
    Mine.Fields := Index.Fields;
    Mine.Options := Index.Options;
    Mine.DescFields := Index.DescFields;
    Mine.CaseInsFields := Index.CaseInsFields;
  end;
end;

{ Source's records, seen on their own: another current record, index, filter and range }
procedure TCustomBufDataset.CloneCursor(Source: TCustomBufDataset; Reset: Boolean; KeepSettings: Boolean);
var
  Rec: PBufRecord;
begin
  if Source = Self then
    Exit;
  Source.CheckBrowseMode;
  Source.CheckBiDirectional;
  Source.FetchAll;
  Source.UpdateCursorPos;
  Rec := nil;
  if Source.FPlace = bpRecord then
    Rec := Source.FCursor;
  Close;
  if FMadeFields then
    Fields.Clear;
  FMadeFields := Fields.Count = 0;
  FieldDefs.Assign(Source.FieldDefs);
  if FMadeFields then
    CreateFields
  else
    BindFields(True);
  if not KeepSettings then
  begin
    Filtered := False;
    Filter := '';
    OnFilterRecord := nil;
    FIndexName := '';
    FIndexFieldNames := '';
    if not Reset then
    begin
      Filter := Source.Filter;
      FilterOptions := Source.FilterOptions;
      OnFilterRecord := Source.OnFilterRecord;
      Filtered := Source.Filtered;
      if Source.FCurrentIndex.FKind = itNormal then
        FIndexName := Source.FCurrentIndex.Name
      else if Source.FCurrentIndex.FKind = itCustom then
        FIndexFieldNames := Source.FIndexFieldNames;
    end;
  end;
  FStore.Free;
  FStore := Source.FStore;
  FStore.Views.Add(Self);
  FCloned := True;
  FCurrentIndex := nil;
  try
    Open;
  except
    if FStore.Views.Count > 1 then
      LeaveStore;
    FCloned := False;
    raise;
  end;
  if not Reset and (Rec <> nil) and IsSeen(Rec) then
    GotoRecord(Rec, True);
end;

{ Rec is going to change, or to go: the others' current records are put where they can be followed }
procedure TCustomBufDataset.BeforeChange(Rec: PBufRecord; Going: Boolean);
var
  I: Integer;
  V: TCustomBufDataset;
begin
  if FStore.Views.Count > 1 then
    for I := 0 to FStore.Views.Count - 1 do
    begin
      V := TCustomBufDataset(FStore.Views[I]);
      if (V = Self) or not V.FOpen then
        Continue;
      if Going and (V.State = dsEdit) and ((Rec = nil) or (V.BookmarkOf(V.ActiveBuffer)^.BookmarkData = Rec)) then
        V.Cancel;
      if V.State = dsBrowse then
        V.UpdateCursorPos;
    end;
  for I := 0 to FStore.Indexes.Count - 1 do
    if FStore.Indexes.BufIndexDefs[I].FKind = itStatus then
      FStore.Indexes.BufIndexDefs[I].FReady := False;
end;

procedure TCustomBufDataset.AfterChange;
var
  I: Integer;
  V: TCustomBufDataset;
begin
  Inc(FStore.Stamp);
  if FStatusFilter <> [] then
    BuildStatusIndex;
  if FStore.Views.Count > 1 then
    for I := 0 to FStore.Views.Count - 1 do
    begin
      V := TCustomBufDataset(FStore.Views[I]);
      if (V = Self) or not V.FOpen then
        Continue;
      if V.FStatusFilter <> [] then
        V.BuildStatusIndex;
      if V.State = dsBrowse then
      begin
        V.CursorPosChanged;
        V.Resync([]);
      end;
    end;
end;

{ --- links --- }

{ A link that no index uses }
function TCustomBufDataset.UnusedSlot: Integer;
var
  I, J: Integer;
  Used: Boolean;
begin
  for I := 0 to FStore.Slots + FStore.MoreSlots - 1 do
  begin
    Used := False;
    for J := 0 to FStore.Indexes.Count - 1 do
      if FStore.Indexes.BufIndexDefs[J].FSlot = I then
        Used := True;
    if not Used then
      Exit(I);
  end;
  Result := -1;
  if not FClientRules then
    Exit;
  Result := FStore.Slots + FStore.MoreSlots;
  AddSlots(4);
end;

procedure TCustomBufDataset.AddSlots(Count: Integer);
var
  Rec: PBufRecord;
  I: Integer;
begin
  Inc(FStore.MoreSlots, Count);
  Rec := FStore.DefaultIndex.FFirst;
  while Rec <> nil do
  begin
    ReAllocMem(Rec^.More, FStore.MoreSlots * SizeOf(TBufLink));
    Rec := LinkOf(Rec, FStore.DefaultIndex)^.Next;
  end;
  for I := 0 to FStore.Updates.Count - 1 do
    if TBufUpdate(FStore.Updates[I]).Kind = ukDelete then
      ReAllocMem(TBufUpdate(FStore.Updates[I]).Rec^.More, FStore.MoreSlots * SizeOf(TBufLink));
end;

procedure TCustomBufDataset.DeleteIndex(const AName: string);
var
  Index: TBufDatasetIndex;
  I: Integer;
  V: TCustomBufDataset;
begin
  Index := FStore.Indexes.FindIndex(AName);
  if (Index = nil) or (Index.FKind <> itNormal) then
    DatabaseErrorFmt(SIndexNotFound, [AName], Self);
  for I := 0 to FStore.Views.Count - 1 do
  begin
    V := TCustomBufDataset(FStore.Views[I]);
    if V.FCurrentIndex = Index then
    begin
      V.FIndexName := '';
      V.UseIndex(FStore.DefaultIndex);
    end;
  end;
  Index.Free;
end;

{ --- the records in order, as an array: what is looked for by halves --- }

procedure TCustomBufDataset.ListRecords(Index: TBufDatasetIndex);
var
  Rec: PBufRecord;
  N: Integer;
begin
  if Index.FListed then
    Exit;
  N := 0;
  if Length(Index.FList) < FStore.Count then
    SetLength(Index.FList, FStore.Count + FStore.Count div 4 + 8);
  Rec := Index.FFirst;
  while Rec <> nil do
  begin
    if N > High(Index.FList) then
      SetLength(Index.FList, N + N div 4 + 8);
    Index.FList[N] := Rec;
    Inc(N);
    Rec := LinkOf(Rec, Index)^.Next;
  end;
  Index.FListCount := N;
  Index.FListed := True;
end;

{ How many records of the current index are before Key by its first N fields; with AndEqual those equal to
  it count too }
function TCustomBufDataset.CountBefore(Key: TRecordBuffer; N: Integer; AndEqual: Boolean): Integer;
var
  Low, High, Middle, C: Integer;
begin
  ListRecords(FCurrentIndex);
  Low := 0;
  High := FCurrentIndex.FListCount;
  while Low < High do
  begin
    Middle := (Low + High) div 2;
    C := CompareData(FCurrentIndex.FCompares, DataOf(FCurrentIndex.FList[Middle]), Key, N);
    if (C < 0) or AndEqual and (C = 0) then
      Low := Middle + 1
    else
      High := Middle;
  end;
  Result := Low;
end;

{ --- ranges --- }

{ < 0: before the range, 0: in it, > 0: after it }
function TCustomBufDataset.RangePlace(Rec: PBufRecord): Integer;
var
  C: Integer;
begin
  Result := 0;
  if not FRangeOn then
    Exit;
  with FKeys[kiCurRangeStart] do
    if FieldCount > 0 then
    begin
      C := CompareData(FCurrentIndex.FCompares, DataOf(Rec), Data, FieldCount);
      if (C < 0) or Exclusive and (C = 0) then
        Exit(-1);
    end;
  with FKeys[kiCurRangeEnd] do
    if FieldCount > 0 then
    begin
      C := CompareData(FCurrentIndex.FCompares, DataOf(Rec), Data, FieldCount);
      if (C > 0) or Exclusive and (C = 0) then
        Exit(1);
    end;
end;

{ The range's first record, nil if it has none }
function TCustomBufDataset.RangeFirst: PBufRecord;
var
  N: Integer;
begin
  Result := FCurrentIndex.FFirst;
  if not FRangeOn then
    Exit;
  if FKeys[kiCurRangeStart].FieldCount > 0 then
  begin
    N := CountBefore(FKeys[kiCurRangeStart].Data, FKeys[kiCurRangeStart].FieldCount, FKeys[kiCurRangeStart].Exclusive);
    Result := nil;
    if N < FCurrentIndex.FListCount then
      Result := FCurrentIndex.FList[N];
  end;
  if (Result <> nil) and (RangePlace(Result) <> 0) then
    Result := nil;
end;

function TCustomBufDataset.RangeLast: PBufRecord;
var
  N: Integer;
begin
  Result := FCurrentIndex.FLast;
  if not FRangeOn then
    Exit;
  if FKeys[kiCurRangeEnd].FieldCount > 0 then
  begin
    N := CountBefore(FKeys[kiCurRangeEnd].Data, FKeys[kiCurRangeEnd].FieldCount, not FKeys[kiCurRangeEnd].Exclusive);
    Result := nil;
    if N > 0 then
      Result := FCurrentIndex.FList[N - 1];
  end;
  if (Result <> nil) and (RangePlace(Result) <> 0) then
    Result := nil;
end;

{ Whether the record is one of those that Self shows }
function TCustomBufDataset.IsSeen(Rec: PBufRecord): Boolean;
var
  Saved: TDataSetState;
  Buffer: TRecordBuffer;
begin
  Result := RangePlace(Rec) = 0;
  if not Result or not Filtered then
    Exit;
  Buffer := AllocRecordBuffer;
  Saved := SetTempState(dsFilter);
  try
    RecordToBuffer(Rec, Buffer);
    FFilterBuffer := Buffer;
    DoFilterRecord(Result);
  finally
    RestoreState(Saved);
    FreeRecordBuffer(Buffer);
  end;
end;

{ Numbers for the records that are seen, 0 for the others }
procedure TCustomBufDataset.NumberSeen;
var
  Rec: PBufRecord;
  Saved: TDataSetState;
  Buffer: TRecordBuffer;
  N: Integer;
  Seen: Boolean;
begin
  if (FSeenStamp = FStore.Stamp) and (FSeenIndex = FCurrentIndex) and not FCurrentIndex.FNumbered then
    Exit;
  N := 0;
  Buffer := AllocRecordBuffer;
  Saved := SetTempState(dsFilter);
  try
    Rec := FCurrentIndex.FFirst;
    while Rec <> nil do
    begin
      Seen := RangePlace(Rec) = 0;
      if Seen and Filtered then
      begin
        RecordToBuffer(Rec, Buffer);
        FFilterBuffer := Buffer;
        DoFilterRecord(Seen);
      end;
      Inc(N, Ord(Seen));
      LinkOf(Rec, FCurrentIndex)^.Number := N * Ord(Seen);
      Rec := LinkOf(Rec, FCurrentIndex)^.Next;
    end;
  finally
    RestoreState(Saved);
    FreeRecordBuffer(Buffer);
  end;
  FSeenCount := N;
  FSeenStamp := FStore.Stamp;
  FSeenIndex := FCurrentIndex;
  FCurrentIndex.FNumbered := False;
end;

{ Another filter, range or index }
procedure TCustomBufDataset.ForgetSeen;
begin
  FSeenIndex := nil;
  Inc(FSeenChanges);
end;

function TCustomBufDataset.SeenVersion: Int64;
begin
  Result := Int64(FSeenChanges) shl 32 + FStore.Stamp;
end;

{ Rec has the values of the current record in the index's first Level fields }
function SameGroup(D: TCustomBufDataset; Rec, Current: PBufRecord; Level: Integer): Boolean;
begin
  Result := (Level = 0) or
    (D.CompareData(D.FCurrentIndex.FCompares, D.DataOf(Rec), D.DataOf(Current), Level) = 0);
end;

procedure TCustomBufDataset.EachRecord(Level: Integer; Proc: TBufEachProc);
var
  Rec, Current: PBufRecord;
  Saved: TDataSetState;
  Buffer, SavedBuffer: TRecordBuffer;
  Seen: Boolean;
begin
  FetchAll;
  Current := nil;
  if Level > 0 then
  begin
    if State = dsBrowse then
      UpdateCursorPos;
    Current := BookmarkOf(ActiveBuffer)^.BookmarkData;
    if (Current = nil) or (FCurrentIndex.FCompares = nil) then
      Exit;
  end;
  Buffer := AllocRecordBuffer;
  SavedBuffer := FFilterBuffer;
  Saved := SetTempState(dsFilter);
  try
    Rec := RangeFirst;
    if Current <> nil then
    begin
      Rec := Current;
      while (LinkOf(Rec, FCurrentIndex)^.Prior <> nil) and
        SameGroup(Self, LinkOf(Rec, FCurrentIndex)^.Prior, Current, Level) do
        Rec := LinkOf(Rec, FCurrentIndex)^.Prior;
    end;
    while Rec <> nil do
    begin
      if (Current <> nil) and not SameGroup(Self, Rec, Current, Level) then
        Break;
      Seen := RangePlace(Rec) = 0;
      if not Seen and (RangePlace(Rec) > 0) then
        Break;
      if Seen then
      begin
        RecordToBuffer(Rec, Buffer);
        FFilterBuffer := Buffer;
        if Filtered then
          DoFilterRecord(Seen);
        if Seen then
          Proc;
      end;
      Rec := LinkOf(Rec, FCurrentIndex)^.Next;
    end;
  finally
    RestoreState(Saved);
    FFilterBuffer := SavedBuffer;
    FreeRecordBuffer(Buffer);
  end;
end;

function TCustomBufDataset.GetGroupState(Level: Integer): TGroupPosInds;
var
  Rec, Other: PBufRecord;
begin
  Result := [];
  CheckActive;
  if State = dsBrowse then
    UpdateCursorPos;
  Rec := BookmarkOf(ActiveBuffer)^.BookmarkData;
  if Rec = nil then
    Exit;
  Other := LinkOf(Rec, FCurrentIndex)^.Prior;
  while (Other <> nil) and not IsSeen(Other) do
    Other := LinkOf(Other, FCurrentIndex)^.Prior;
  if (Other = nil) or not SameGroup(Self, Other, Rec, Level) then
    Include(Result, gbFirst);
  Other := LinkOf(Rec, FCurrentIndex)^.Next;
  while (Other <> nil) and not IsSeen(Other) do
    Other := LinkOf(Other, FCurrentIndex)^.Next;
  if (Other = nil) or not SameGroup(Self, Other, Rec, Level) then
    Include(Result, gbLast);
  if Result = [] then
    Result := [gbMiddle];
end;

{ --- keys --- }

procedure TCustomBufDataset.NeedKeys;
var
  K: TBufKeyIndex;
begin
  for K := Low(K) to High(K) do
    if FKeys[K].Data = nil then
    begin
      FKeys[K].Data := AllocRecordBuffer;
      InternalInitRecord(FKeys[K].Data);
    end;
end;

procedure TCustomBufDataset.FreeKeys;
var
  K: TBufKeyIndex;
begin
  for K := Low(K) to High(K) do
  begin
    FreeRecordBuffer(FKeys[K].Data);
    FKeys[K].FieldCount := 0;
    FKeys[K].Exclusive := False;
    FKeys[K].Filled := False;
  end;
  FRangeOn := False;
end;

procedure TCustomBufDataset.CheckIndexed;
begin
  if not FOpen then
    CheckActive;
  CheckBiDirectional;
  if not FCurrentIndex.FReady then
  begin
    FetchAll;
    if not FCurrentIndex.FReady then
      BuildIndex(FCurrentIndex);
  end;
  if FCurrentIndex.FCompares = nil then
    DatabaseError(SNoFieldIndexes, Self);
  NeedKeys;
end;

procedure TCustomBufDataset.CopyKey(Source, Dest: TBufKeyIndex);
begin
  Move(FKeys[Source].Data^, FKeys[Dest].Data^, FStore.RecordSize);
  FKeys[Dest].FieldCount := FKeys[Source].FieldCount;
  FKeys[Dest].Exclusive := FKeys[Source].Exclusive;
  FKeys[Dest].Filled := FKeys[Source].Filled;
end;

{ The fields are the key's from now on, until PostKey }
procedure TCustomBufDataset.EditKeyBuffer(K: TBufKeyIndex; Clear: Boolean);
begin
  CheckBrowseMode;
  CheckIndexed;
  CopyKey(K, kiSave);
  if Clear or not FKeys[K].Filled then
  begin
    InternalInitRecord(FKeys[K].Data);
    FKeys[K].FieldCount := 0;
    FKeys[K].Exclusive := False;
  end;
  FKeys[K].Filled := True;
  FKeyIndex := K;
  SetState(dsSetKey);
  SetModified(False);
  DataEvent(deDataSetChange, 0);
end;

procedure TCustomBufDataset.PostKey(Keep: Boolean);
begin
  if State <> dsSetKey then
    Exit;
  DataEvent(deCheckBrowseMode, 0);
  if Keep then
  begin
    if FKeys[FKeyIndex].FieldCount = 0 then
      FKeys[FKeyIndex].FieldCount := Length(FCurrentIndex.FCompares);
  end
  else
    CopyKey(kiSave, FKeyIndex);
  SetState(dsBrowse);
  DataEvent(deDataSetChange, 0);
end;

procedure TCustomBufDataset.FillKey(K: TBufKeyIndex; const Values: array of const);
var
  I: Integer;
  F: TField;
  Saved: TDataSetState;
begin
  CheckIndexed;
  if Length(Values) > Length(FCurrentIndex.FCompares) then
    DatabaseError(STooManyFields, Self);
  InternalInitRecord(FKeys[K].Data);
  FKeys[K].Exclusive := False;
  FKeys[K].FieldCount := Length(Values);
  FKeys[K].Filled := True;
  FKeyIndex := K;
  Saved := SetTempState(dsSetKey);
  try
    for I := 0 to High(Values) do
    begin
      F := FieldByNumber(FCurrentIndex.FCompares[I].Index + 1);
      F.AssignValue(Values[I]);
    end;
  finally
    RestoreState(Saved);
  end;
end;

procedure TCustomBufDataset.SetKey;
begin
  EditKeyBuffer(kiLookup, True);
end;

procedure TCustomBufDataset.EditKey;
begin
  EditKeyBuffer(kiLookup, False);
end;

{ The record with the key; the nearest one, the next after it or the last, when that will do }
function TCustomBufDataset.SeekKey(Nearest: Boolean): Boolean;
var
  N, Count: Integer;
  Rec: PBufRecord;
begin
  Count := FKeys[kiLookup].FieldCount;
  if Count = 0 then
    Count := Length(FCurrentIndex.FCompares);
  N := CountBefore(FKeys[kiLookup].Data, Count, FKeys[kiLookup].Exclusive);
  Result := False;
  while N < FCurrentIndex.FListCount do
  begin
    Rec := FCurrentIndex.FList[N];
    if not Nearest and not FKeys[kiLookup].Exclusive and
      (CompareData(FCurrentIndex.FCompares, DataOf(Rec), FKeys[kiLookup].Data, Count) <> 0) then
      Exit;
    if IsSeen(Rec) then
    begin
      GotoRecord(Rec, True);
      Exit(True);
    end;
    Inc(N);
  end;
end;

function TCustomBufDataset.GotoKey: Boolean;
begin
  if State = dsSetKey then
    PostKey(True);
  CheckBrowseMode;
  CheckIndexed;
  Result := SeekKey(False);
end;

procedure TCustomBufDataset.GotoNearest;
begin
  if State = dsSetKey then
    PostKey(True);
  CheckBrowseMode;
  CheckIndexed;
  if not SeekKey(True) then
    Last;
end;

function TCustomBufDataset.FindKey(const KeyValues: array of const): Boolean;
begin
  CheckBrowseMode;
  FillKey(kiLookup, KeyValues);
  Result := GotoKey;
end;

procedure TCustomBufDataset.FindNearest(const KeyValues: array of const);
begin
  CheckBrowseMode;
  FillKey(kiLookup, KeyValues);
  GotoNearest;
end;

procedure TCustomBufDataset.SetRangeStart;
begin
  EditKeyBuffer(kiRangeStart, True);
end;

procedure TCustomBufDataset.SetRangeEnd;
begin
  EditKeyBuffer(kiRangeEnd, True);
end;

procedure TCustomBufDataset.EditRangeStart;
begin
  EditKeyBuffer(kiRangeStart, False);
end;

procedure TCustomBufDataset.EditRangeEnd;
begin
  EditKeyBuffer(kiRangeEnd, False);
end;

procedure TCustomBufDataset.ApplyRange;
begin
  if State = dsSetKey then
    PostKey(True);
  CheckBrowseMode;
  CheckIndexed;
  CopyKey(kiRangeStart, kiCurRangeStart);
  CopyKey(kiRangeEnd, kiCurRangeEnd);
  FRangeOn := (FKeys[kiRangeStart].FieldCount > 0) or (FKeys[kiRangeEnd].FieldCount > 0);
  ForgetSeen;
  First;
end;

procedure TCustomBufDataset.SetRange(const StartValues, EndValues: array of const);
begin
  CheckBrowseMode;
  FillKey(kiRangeStart, StartValues);
  FillKey(kiRangeEnd, EndValues);
  ApplyRange;
end;

procedure TCustomBufDataset.CancelRange;
begin
  if State = dsSetKey then
    PostKey(True);
  CheckBrowseMode;
  if not FRangeOn then
    Exit;
  UpdateCursorPos;
  FRangeOn := False;
  ForgetSeen;
  Resync([]);
end;

{ Those records whose first fields of the index are Values of the master's; nothing with a null there }
procedure TCustomBufDataset.SetLinkRange(MasterFields: TList);
var
  I: Integer;
  F: TField;
  Saved: TDataSetState;
begin
  CheckIndexed;
  InternalInitRecord(FKeys[kiRangeStart].Data);
  FKeyIndex := kiRangeStart;
  Saved := SetTempState(dsSetKey);
  try
    for I := 0 to MasterFields.Count - 1 do
    begin
      if I > High(FCurrentIndex.FCompares) then
        DatabaseError(STooManyLinks, Self);
      F := FieldByNumber(FCurrentIndex.FCompares[I].Index + 1);
      F.Assign(TField(MasterFields[I]));
    end;
  finally
    RestoreState(Saved);
  end;
  FKeys[kiRangeStart].FieldCount := MasterFields.Count;
  FKeys[kiRangeStart].Exclusive := False;
  FKeys[kiRangeStart].Filled := True;
  CopyKey(kiRangeStart, kiRangeEnd);
  CopyKey(kiRangeStart, kiCurRangeStart);
  CopyKey(kiRangeStart, kiCurRangeEnd);
  FRangeOn := True;
  ForgetSeen;
end;

procedure TCustomBufDataset.EndLinkRange;
begin
  FRangeOn := False;
  ForgetSeen;
end;

procedure TCustomBufDataset.Post;
begin
  if State = dsSetKey then
  begin
    UpdateRecord;
    PostKey(True);
  end
  else
    inherited Post;
end;

procedure TCustomBufDataset.Cancel;
begin
  if State = dsSetKey then
    PostKey(False)
  else
    inherited Cancel;
end;

function TCustomBufDataset.GetKeyExclusive: Boolean;
begin
  Result := FKeys[FKeyIndex].Exclusive;
end;

procedure TCustomBufDataset.SetKeyExclusive(Value: Boolean);
begin
  if State <> dsSetKey then
    DatabaseError(SNotEditing, Self);
  FKeys[FKeyIndex].Exclusive := Value;
end;

function TCustomBufDataset.GetKeyFieldCount: Integer;
begin
  Result := FKeys[FKeyIndex].FieldCount;
end;

procedure TCustomBufDataset.SetKeyFieldCount(Value: Integer);
begin
  if State <> dsSetKey then
    DatabaseError(SNotEditing, Self);
  FKeys[FKeyIndex].FieldCount := Value;
end;

function TCustomBufDataset.GetIndexFieldCount: Integer;
begin
  Result := 0;
  if FCurrentIndex <> nil then
    Result := Length(FCurrentIndex.FCompares);
end;

function TCustomBufDataset.GetIndexField(I: Integer): TField;
begin
  if (I < 0) or (I >= IndexFieldCount) then
    DatabaseError(SFieldIndexError, Self);
  Result := FieldByNumber(FCurrentIndex.FCompares[I].Index + 1);
end;

{ --- unique indexes --- }

{ Another record with the same values in an index that is to have each only once }
procedure TCustomBufDataset.CheckUnique(Data: TRecordBuffer; Rec: PBufRecord);
var
  I, N, C: Integer;
  Index, Saved: TBufDatasetIndex;
begin
  for I := 0 to FStore.Indexes.Count - 1 do
  begin
    Index := FStore.Indexes.BufIndexDefs[I];
    if not Index.FReady or (Index.Options * [ixPrimary, ixUnique] = []) then
      Continue;
    Saved := FCurrentIndex;
    FCurrentIndex := Index;
    try
      C := Length(Index.FCompares);
      N := CountBefore(Data, C, False);
      while (N < Index.FListCount) and (CompareData(Index.FCompares, DataOf(Index.FList[N]), Data, C) = 0) do
      begin
        if Index.FList[N] <> Rec then
          DatabaseError(SKeyViolation, Self);
        Inc(N);
      end;
    finally
      FCurrentIndex := Saved;
    end;
  end;
end;

{ --- records by what happened to them --- }

{ The records, those deleted too, that have one of the states in the filter }
procedure TCustomBufDataset.BuildStatusIndex;
var
  Index, Order: TBufDatasetIndex;
  Rec: PBufRecord;
  I: Integer;
  U: TBufUpdate;
begin
  Index := FStatusIndex;
  Order := FStatusOrder;
  if Order = nil then
    Order := FStore.DefaultIndex;
  Index.FFirst := nil;
  Index.FLast := nil;
  Index.FNumbered := False;
  Index.FListed := False;
  Rec := Order.FFirst;
  while Rec <> nil do
  begin
    if StatusOf(Rec) in FStatusFilter then
      LinkBefore(Index, Rec, nil);
    Rec := LinkOf(Rec, Order)^.Next;
  end;
  if usDeleted in FStatusFilter then
    for I := 0 to FStore.Updates.Count - 1 do
    begin
      U := TBufUpdate(FStore.Updates[I]);
      if (U.Kind = ukDelete) and (U.OldValues <> nil) and not U.Applied then
        LinkBefore(Index, U.Rec, nil);
    end;
  ForgetSeen;
  if FPlace <> bpRecord then
    Exit;
  Rec := Index.FFirst;
  while (Rec <> nil) and (Rec <> FCursor) do
    Rec := LinkOf(Rec, Index)^.Next;
  if Rec = nil then
  begin
    FCursor := nil;
    FPlace := bpBefore;
  end;
end;

function TCustomBufDataset.StatusOf(Rec: PBufRecord): TUpdateStatus;
var
  U: TBufUpdate;
begin
  Result := Rec^.Status;
  U := Pending(Rec);
  if U <> nil then
    case U.Kind of
      ukModify: Result := usModified;
      ukInsert: Result := usInserted;
    else
      Result := usDeleted;
    end;
end;

procedure TCustomBufDataset.SetStatusFilter(Value: TUpdateStatusSet);
begin
  if Value = FStatusFilter then
    Exit;
  if not FOpen then
  begin
    FStatusFilter := Value;
    Exit;
  end;
  CheckBrowseMode;
  CheckBiDirectional;
  UpdateCursorPos;
  FetchAll;
  if FStatusFilter = [] then
  begin
    FStatusOrder := FCurrentIndex;
    FStatusIndex := FStore.Indexes.AddIndexDef as TBufDatasetIndex;
    FStatusIndex.FKind := itStatus;
    FStatusIndex.FView := Self;
    FStatusIndex.FSlot := -1;
    FStatusIndex.Name := OwnName('STATUS_ORDER');
    FStatusIndex.FSlot := UnusedSlot;
    if FStatusIndex.FSlot < 0 then
    begin
      FreeAndNil(FStatusIndex);
      DatabaseError(SMaxIndexes, Self);
    end;
    FRangeOn := False;
  end;
  FStatusFilter := Value;
  if Value = [] then
  begin
    if (FPlace = bpRecord) and (StatusOf(FCursor) = usDeleted) then
    begin
      FCursor := nil;
      FPlace := bpBefore;
    end;
    FCurrentIndex := FStatusOrder;
    FStatusOrder := nil;
    FStatusIndex.FView := nil;
    FreeAndNil(FStatusIndex);
  end
  else
  begin
    FCurrentIndex := FStatusIndex;
    BuildStatusIndex;
  end;
  ForgetSeen;
  CursorPosChanged;
  Resync([]);
end;

{ --- undoing --- }

{ What the record was before this step; Data is nil for a new one }
procedure TCustomBufDataset.AddUndo(Kind: TUpdateKind; Rec: PBufRecord; Data: TRecordBuffer);
var
  S: TBufUndo;
  U: TBufUpdate;
begin
  S := TBufUndo.Create;
  S.Kind := Kind;
  S.Rec := Rec;
  S.Data := Data;
  U := Pending(Rec);
  S.HadUpdate := U <> nil;
  if U <> nil then
    S.HadKind := U.Kind;
  FStore.Undo.Add(S);
end;

{ The steps, or only those of Rec }
procedure TCustomBufDataset.ClearUndo(Rec: PBufRecord);
var
  I: Integer;
  S: TBufUndo;
begin
  for I := FStore.Undo.Count - 1 downto 0 do
  begin
    S := TBufUndo(FStore.Undo[I]);
    if (Rec <> nil) and (S.Rec <> Rec) then
      Continue;
    FreeRecordBuffer(S.Data);
    S.Free;
    FStore.Undo.Delete(I);
  end;
end;

{ Rec goes for good: what comes after it is what comes after those deleted before it }
procedure TCustomBufDataset.ForgetNext(Rec, Next: PBufRecord);
var
  I: Integer;
  U: TBufUpdate;
begin
  for I := 0 to FStore.Updates.Count - 1 do
  begin
    U := TBufUpdate(FStore.Updates[I]);
    if (U.Kind = ukDelete) and (U.NextRec = Rec) then
      U.NextRec := Next;
  end;
end;

procedure TCustomBufDataset.DropUpdate(U: TBufUpdate);
begin
  U.Rec^.Update := nil;
  FStore.Updates.Remove(U);
  FreeRecordBuffer(U.OldValues);
  U.Free;
end;

{ The last step back; the record, nil when that made it }
function TCustomBufDataset.UndoStep: PBufRecord;
var
  S: TBufUndo;
  U: TBufUpdate;
begin
  S := TBufUndo(FStore.Undo[FStore.Undo.Count - 1]);
  FStore.Undo.Delete(FStore.Undo.Count - 1);
  Result := S.Rec;
  U := Result^.Update;
  case S.Kind of
    ukInsert:
      begin
        ForgetNext(Result, LinkOf(Result, FStore.DefaultIndex)^.Next);
        RemoveFromIndexes(Result);
        FreeBlobs(DataOf(Result), nil, nil);
        DropUpdate(U);
        FreeRecord(Result);
        Result := nil;
      end;
    ukModify:
      begin
        Move(S.Data^, DataOf(Result)^, FStore.RecordSize);
        ReorderInIndexes(Result);
        if not S.HadUpdate then
          DropUpdate(U);
      end;
  else
    InsertIntoIndexes(Result, StillThere(U.NextRec));
    ReorderInIndexes(Result);
    U.NextRec := nil;
    if S.HadUpdate then
      U.Kind := S.HadKind
    else
      DropUpdate(U);
  end;
  FreeRecordBuffer(S.Data);
  S.Free;
end;

{ Back to the change before the last one. FollowChange: to the record that it was in }
function TCustomBufDataset.UndoLastChange(FollowChange: Boolean): Boolean;
var
  Rec: PBufRecord;
begin
  CheckBrowseMode;
  Result := FStore.Updates.Count > 0;
  if not Result then
    Exit;
  UpdateCursorPos;
  BeforeChange(nil, True);
  Rec := nil;
  if FStore.Undo.Count > 0 then
    Rec := UndoStep
  else
    Rec := TakeBack(TBufUpdate(FStore.Updates[FStore.Updates.Count - 1]));
  AfterChange;
  CursorPosChanged;
  if FollowChange and (Rec <> nil) and IsSeen(Rec) then
    GotoRecord(Rec, True)
  else
    Resync([]);
end;

function TCustomBufDataset.GetSavePoint: Integer;
begin
  Result := FStore.Undo.Count;
end;

procedure TCustomBufDataset.SetSavePoint(Value: Integer);
begin
  CheckBrowseMode;
  if (Value < 0) or (Value >= FStore.Undo.Count) then
    Exit;
  UpdateCursorPos;
  BeforeChange(nil, True);
  while FStore.Undo.Count > Value do
    UndoStep;
  AfterChange;
  CursorPosChanged;
  Resync([]);
end;

procedure TCustomBufDataset.SetLogChanges(Value: Boolean);
begin
  if not Value and FOpen then
    MergeChangeLog;
  FStore.LogChanges := Value;
end;

function TCustomBufDataset.GetLogChanges: Boolean;
begin
  Result := FStore.LogChanges;
end;

{ One change is what the record is from now on }
procedure TCustomBufDataset.MergeUpdate(U: TBufUpdate);
var
  Rec: PBufRecord;
begin
  Rec := U.Rec;
  ClearUndo(Rec);
  if U.Kind <> ukDelete then
  begin
    FreeBlobs(U.OldValues, DataOf(Rec), nil);
    DropUpdate(U);
    Exit;
  end;
  ForgetNext(Rec, U.NextRec);
  FreeBlobs(U.OldValues, DataOf(Rec), nil);
  FreeBlobs(DataOf(Rec), nil, nil);
  DropUpdate(U);
  FreeRecord(Rec);
end;

{ No records, and nothing of it in the change log }
procedure TCustomBufDataset.EmptyDataSet;
var
  Rec, Next: PBufRecord;
  I: Integer;
  V: TCustomBufDataset;
  U: TBufUpdate;
  Index: TBufDatasetIndex;
begin
  CheckBrowseMode;
  FetchAll;
  StatusFilter := [];
  BeforeChange(nil, True);
  ClearUndo(nil);
  Rec := FStore.DefaultIndex.FFirst;
  while Rec <> nil do
  begin
    Next := LinkOf(Rec, FStore.DefaultIndex)^.Next;
    FreeRecord(Rec);
    Rec := Next;
  end;
  for I := 0 to FStore.Updates.Count - 1 do
  begin
    U := TBufUpdate(FStore.Updates[I]);
    if U.Kind = ukDelete then
      FreeRecord(U.Rec);
    FreeRecordBuffer(U.OldValues);
    U.Free;
  end;
  FStore.Updates.Clear;
  FreeAllBlobs;
  for I := 0 to FStore.Indexes.Count - 1 do
  begin
    Index := FStore.Indexes.BufIndexDefs[I];
    Index.FFirst := nil;
    Index.FLast := nil;
    Index.FListed := False;
    Index.FNumbered := False;
  end;
  FStore.Count := 0;
  for I := 0 to FStore.Views.Count - 1 do
  begin
    V := TCustomBufDataset(FStore.Views[I]);
    V.FCursor := nil;
    V.FPlace := bpBefore;
    V.CursorPosChanged;
  end;
  AfterChange;
  Resync([]);
end;

{ --- applying, all or nothing --- }

{ Each change to ApplyRecUpdate. When more than MaxErrors of them (-1: any number) couldn't be done, none
  is; else those that could are merged. The result: how many couldn't }
function TCustomBufDataset.ApplyChanges(MaxErrors: Integer): Integer;
var
  I: Integer;
  U: TBufUpdate;
  Failed: TFPList;
  Stop: Boolean;
  Done: TFPList;
begin
  Result := 0;
  CheckBrowseMode;
  StatusFilter := [];
  if FStore.Updates.Count = 0 then
    Exit;
  UpdateCursorPos;
  FKeep := nil;
  if FPlace = bpRecord then
    FKeep := FCursor;
  BeforeChange(nil, True);
  Failed := TFPList.Create;
  Done := TFPList.Create;
  DisableControls;
  Stop := False;
  try
    ApplyStart;
    try
      for I := 0 to FStore.Updates.Count - 1 do
      begin
        U := TBufUpdate(FStore.Updates[I]);
        if (U.Kind = ukDelete) and (U.OldValues = nil) then
        begin
          Done.Add(U);
          Continue;
        end;
        ShowRecord(U.Rec);
        try
          ApplyRecUpdate(U.Kind);
          Done.Add(U);
        except
          on E: Exception do
          begin
            Inc(Result);
            U.Error := E.Message;
            Failed.Add(U);
            Stop := (MaxErrors >= 0) and (Result > MaxErrors) or (E is EUpdateAbort);
          end;
        end;
        if Stop then
          Break;
      end;
    except
      ApplyFinish(False);
      raise;
    end;
    ApplyFinish(not Stop);
    { those with errors first: they may still need to see the others' places }
    for I := 0 to Failed.Count - 1 do
    begin
      U := TBufUpdate(Failed[I]);
      ShowRecord(U.Rec);
      if not Reconcile(U) then
        Break;
    end;
    if not Stop then
      for I := 0 to Done.Count - 1 do
        MergeUpdate(TBufUpdate(Done[I]));
  finally
    Done.Free;
    Failed.Free;
    FCursor := FKeep;
    FPlace := bpRecord;
    if FKeep = nil then
      FPlace := bpBefore;
    AfterChange;
    CursorPosChanged;
    Resync([]);
    EnableControls;
  end;
end;

{ The record as the active one }
procedure TCustomBufDataset.ShowRecord(Rec: PBufRecord);
begin
  FCursor := Rec;
  FPlace := bpRecord;
  RecordToBuffer(Rec, ActiveBuffer);
end;

procedure TCustomBufDataset.KeepShownRecord;
begin
  Move(ActiveBuffer^, DataOf(FCursor)^, FStore.RecordSize);
  ReorderInIndexes(FCursor);
end;

{ What is to be done with a change that couldn't be applied. False: leave the others as they are }
function TCustomBufDataset.Reconcile(U: TBufUpdate): Boolean;
var
  E: EUpdateError;
  A: TBufReconcile;
begin
  Result := True;
  E := EUpdateError.Create(U.Error, '', 1, 0, nil);
  try
    A := OnReconcileUpdate(E, U.Kind);
  finally
    E.Free;
  end;
  case A of
    rcAbort: Result := False;
    rcCorrect:
      if U.Kind <> ukDelete then
      begin
        FCursor := U.Rec;
        KeepShownRecord;
      end;
    rcCancel, rcRefresh:
      begin
        if (U.Kind = ukInsert) and (FKeep = U.Rec) then
          FKeep := LinkOf(FKeep, FCurrentIndex)^.Next;
        TakeBack(U);
      end;
  end;
end;

function TCustomBufDataset.OnReconcileUpdate(E: EUpdateError; Kind: TUpdateKind): TBufReconcile;
begin
  Result := rcSkip;
end;

procedure TCustomBufDataset.ApplyStart;
begin
end;

procedure TCustomBufDataset.ApplyFinish(Commit: Boolean);
begin
end;
