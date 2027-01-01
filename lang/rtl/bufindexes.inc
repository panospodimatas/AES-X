{ BufDataset: the indexes, each a list through all the records in its order }

destructor TBufDatasetIndex.Destroy;
var
  S: TBufStore;
  V: TCustomBufDataset;
  I: Integer;
begin
  S := nil;
  if Collection is TBufDatasetIndexDefs then
    S := TBufDatasetIndexDefs(Collection).FStore;
  if S <> nil then
  begin
    if S.DefaultIndex = Self then
      S.DefaultIndex := nil;
    for I := 0 to S.Views.Count - 1 do
    begin
      V := TCustomBufDataset(S.Views[I]);
      if V.FCurrentIndex = Self then
        V.FCurrentIndex := S.DefaultIndex;
      if V.FSeenIndex = Self then
        V.FSeenIndex := nil;
    end;
  end;
  inherited Destroy;
end;

constructor TBufDatasetIndexDefs.Create(ADataSet: TDataSet);
begin
  inherited Create(ADataSet, ADataSet, TBufDatasetIndex);
end;

function TBufDatasetIndexDefs.GetBufIndex(AIndex: Integer): TBufDatasetIndex;
begin
  Result := Items[AIndex] as TBufDatasetIndex;
end;

function TBufDatasetIndexDefs.FindIndex(const IndexName: string): TBufDatasetIndex;
var
  I: Integer;
begin
  I := IndexOf(IndexName);
  Result := nil;
  if I >= 0 then
    Result := GetBufIndex(I);
end;

{ --- comparing --- }

function TCustomBufDataset.MakeCompare(AField: TField): TBufCompare;
begin
  Result.Index := AField.FieldNo - 1;
  Result.Descending := False;
  Result.Options := [];
  case AField.DataType of
    ftString, ftFixedChar, ftGuid: Result.Kind := ckText;
    ftWideString, ftFixedWideChar: Result.Kind := ckWideText;
    ftSmallint: Result.Kind := ckSmallint;
    ftInteger, ftAutoInc: Result.Kind := ckInteger;
    ftLargeint: Result.Kind := ckLargeint;
    ftWord: Result.Kind := ckWord;
    ftBoolean: Result.Kind := ckBoolean;
    ftDate, ftTime, ftDateTime, ftFloat, ftCurrency, ftBCD: Result.Kind := ckDouble;
    ftFMTBcd: Result.Kind := ckBCD;
    ftBytes: Result.Kind := ckBytes;
    ftVarBytes: Result.Kind := ckVarBytes;
  else
    Result.Index := -1;
  end;
  if Result.Index < 0 then
    DatabaseErrorFmt(SErrIndexBasedOnInvField, [AField.FieldName, Fieldtypenames[AField.DataType]]);
  Result.Offset := FStore.Positions[Result.Index];
  Result.Size := FieldSize(FieldDefs[Result.Index]);
end;

function CompareTexts(const A, B: string; Options: TLocateOptions): Integer;
var
  S: string;
begin
  S := B;
  if loPartialKey in Options then
    S := Copy(B, 1, Length(A));
  if loCaseInsensitive in Options then
    Result := AnsiCompareText(A, S)
  else
    Result := AnsiCompareStr(A, S);
end;

function CompareBytes(A, B: PByte; Count: Integer): Integer;
begin
  Result := 0;
  while (Result = 0) and (Count > 0) do
  begin
    Result := A^ - B^;
    Inc(A);
    Inc(B);
    Dec(Count);
  end;
end;

function CompareVarBytes(A, B: PByte): Integer;
var
  L, M: Integer;
begin
  L := PWord(A)^;
  M := PWord(B)^;
  Inc(A, 2);
  Inc(B, 2);
  if L < M then
    Result := CompareBytes(A, B, L)
  else
    Result := CompareBytes(A, B, M);
  if Result = 0 then
    Result := L - M;
end;

function CompareValue(const C: TBufCompare; A, B: Pointer): Integer;
begin
  case C.Kind of
    ckText: Result := CompareTexts(string(PAnsiChar(A)), string(PAnsiChar(B)), C.Options);
    ckWideText: Result := CompareTexts(string(PWideChar(A)), string(PWideChar(B)), C.Options);
    ckSmallint: Result := PSmallInt(A)^ - PSmallInt(B)^;
    ckInteger: Result := Ord(PInteger(A)^ > PInteger(B)^) - Ord(PInteger(A)^ < PInteger(B)^);
    ckLargeint: Result := Ord(PInt64(A)^ > PInt64(B)^) - Ord(PInt64(A)^ < PInt64(B)^);
    ckWord: Result := PWord(A)^ - PWord(B)^;
    ckBoolean: Result := Ord(PWord(A)^ <> 0) - Ord(PWord(B)^ <> 0);
    ckDouble: Result := Ord(PDouble(A)^ > PDouble(B)^) - Ord(PDouble(A)^ < PDouble(B)^);
    ckBCD: Result := BCDCompare(PBCD(A)^, PBCD(B)^);
    ckBytes: Result := CompareBytes(A, B, C.Size);
  else
    Result := CompareVarBytes(A, B);
  end;
end;

{ Two records by C's fields; null comes first }
function TCustomBufDataset.CompareData(const C: TBufCompares; A, B: TRecordBuffer; Count: Integer): Integer;
var
  I, F: Integer;
begin
  Result := 0;
  if (Count < 0) or (Count > Length(C)) then
    Count := Length(C);
  for I := 0 to Count - 1 do
  begin
    F := C[I].Index;
    if IsNull(A, F) or IsNull(B, F) then
      Result := Ord(IsNull(B, F)) - Ord(IsNull(A, F))
    else
      Result := CompareValue(C[I], A + C[I].Offset, B + C[I].Offset);
    if Result <> 0 then
    begin
      if C[I].Descending then
        Result := -Result;
      Exit;
    end;
  end;
end;

{ --- the lists --- }

{ Whether the index is kept up to date: one that isn't in use and can be made again isn't }
function TCustomBufDataset.IsKept(Index: TBufDatasetIndex): Boolean;
begin
  Result := Index.FReady;
end;

{ Rec into the list before Before, or at the end when that is nil }
procedure TCustomBufDataset.LinkBefore(Index: TBufDatasetIndex; Rec, Before: PBufRecord);
var
  L: PBufLink;
begin
  L := LinkOf(Rec, Index);
  L^.Next := Before;
  if Before <> nil then
  begin
    L^.Prior := LinkOf(Before, Index)^.Prior;
    LinkOf(Before, Index)^.Prior := Rec;
    Index.FNumbered := False;
    Index.FListed := False;
  end
  else
  begin
    L^.Prior := Index.FLast;
    Index.FLast := Rec;
    if L^.Prior = nil then
      Index.FNumbered := False
    else
      L^.Number := LinkOf(L^.Prior, Index)^.Number + 1;
    if Index.FListed then
    begin
      if Index.FListCount > High(Index.FList) then
        SetLength(Index.FList, Index.FListCount + Index.FListCount div 4 + 8);
      Index.FList[Index.FListCount] := Rec;
      Inc(Index.FListCount);
    end;
  end;
  if L^.Prior <> nil then
    LinkOf(L^.Prior, Index)^.Next := Rec
  else
    Index.FFirst := Rec;
end;

procedure TCustomBufDataset.Unlink(Index: TBufDatasetIndex; Rec: PBufRecord);
var
  L: PBufLink;
begin
  L := LinkOf(Rec, Index);
  if L^.Prior <> nil then
    LinkOf(L^.Prior, Index)^.Next := L^.Next
  else
    Index.FFirst := L^.Next;
  if L^.Next <> nil then
  begin
    LinkOf(L^.Next, Index)^.Prior := L^.Prior;
    Index.FNumbered := False;
    Index.FListed := False;
  end
  else
  begin
    Index.FLast := L^.Prior;
    Dec(Index.FListCount);
  end;
end;

{ Rec to its place among its neighbours, which are in order }
procedure TCustomBufDataset.Reorder(Index: TBufDatasetIndex; Rec: PBufRecord);
var
  P: PBufRecord;
  L: PBufLink;
begin
  if Index.FCompares = nil then
    Exit;
  L := LinkOf(Rec, Index);
  P := L^.Prior;
  while (P <> nil) and (CompareData(Index.FCompares, DataOf(P), DataOf(Rec)) > 0) do
    P := LinkOf(P, Index)^.Prior;
  if P <> L^.Prior then
  begin
    { back: after P }
    if P <> nil then
      P := LinkOf(P, Index)^.Next
    else
      P := Index.FFirst;
  end
  else
  begin
    P := L^.Next;
    while (P <> nil) and (CompareData(Index.FCompares, DataOf(P), DataOf(Rec)) < 0) do
      P := LinkOf(P, Index)^.Next;
    if P = L^.Next then
      Exit;
  end;
  Unlink(Index, Rec);
  LinkBefore(Index, Rec, P);
end;

procedure TCustomBufDataset.InsertIntoIndexes(Rec, Before: PBufRecord);
var
  I: Integer;
begin
  for I := 0 to FStore.Indexes.Count - 1 do
    if IsKept(FStore.Indexes.BufIndexDefs[I]) then
      LinkBefore(FStore.Indexes.BufIndexDefs[I], Rec, Before);
  Inc(FStore.Count);
end;

procedure TCustomBufDataset.ReorderInIndexes(Rec: PBufRecord);
var
  I: Integer;
begin
  for I := 0 to FStore.Indexes.Count - 1 do
    if IsKept(FStore.Indexes.BufIndexDefs[I]) then
      Reorder(FStore.Indexes.BufIndexDefs[I], Rec);
end;

{ Where it is the current record, the next one becomes that }
procedure TCustomBufDataset.RemoveFromIndexes(Rec: PBufRecord);
var
  I: Integer;
  V: TCustomBufDataset;
begin
  for I := 0 to FStore.Views.Count - 1 do
  begin
    V := TCustomBufDataset(FStore.Views[I]);
    if (V.FPlace <> bpRecord) or (V.FCursor <> Rec) then
      Continue;
    V.FCursor := LinkOf(Rec, V.FCurrentIndex)^.Next;
    if V.FCursor = nil then
      V.FPlace := bpAfter;
  end;
  for I := 0 to FStore.Indexes.Count - 1 do
    if IsKept(FStore.Indexes.BufIndexDefs[I]) then
      Unlink(FStore.Indexes.BufIndexDefs[I], Rec);
  Dec(FStore.Count);
end;

procedure TCustomBufDataset.NumberRecords(Index: TBufDatasetIndex);
var
  Rec: PBufRecord;
  L: PBufLink;
  N: Integer;
begin
  if Index.FNumbered then
    Exit;
  N := 0;
  Rec := Index.FFirst;
  while Rec <> nil do
  begin
    Inc(N);
    L := LinkOf(Rec, Index);
    L^.Number := N;
    Rec := L^.Next;
  end;
  Index.FNumbered := True;
end;

{ --- building --- }

{ How the index compares records }
procedure TCustomBufDataset.SetUpIndex(Index: TBufDatasetIndex);
var
  Sorted, Down, NoCase: TList;
  I: Integer;
begin
  Index.FCompares := nil;
  if Index.FKind = itDefault then
    Exit;
  Sorted := TList.Create;
  Down := TList.Create;
  NoCase := TList.Create;
  try
    GetFieldList(Sorted, Index.Fields);
    GetFieldList(Down, Index.DescFields);
    GetFieldList(NoCase, Index.CaseInsFields);
    if Sorted.Count = 0 then
      DatabaseErrorFmt(SNoIndexFieldNameGiven, [Index.Name], Self);
    SetLength(Index.FCompares, Sorted.Count);
    for I := 0 to Sorted.Count - 1 do
    begin
      Index.FCompares[I] := MakeCompare(TField(Sorted[I]));
      { the fields named so, or all of them when the index is descending and names none (Free Pascal turns
        them all round as soon as one is named) }
      Index.FCompares[I].Descending := (Down.IndexOf(Sorted[I]) >= 0) or ((Down.Count = 0) and (ixDescending in Index.Options));
      if (NoCase.IndexOf(Sorted[I]) >= 0) or ((NoCase.Count = 0) and (ixCaseInsensitive in Index.Options)) then
        Index.FCompares[I].Options := [loCaseInsensitive];
    end;
  finally
    NoCase.Free;
    Down.Free;
    Sorted.Free;
  end;
end;

type
  TBufRecords = array of PBufRecord;

{ The records in the index's order; those that are equal stay as they are in the default order }
procedure TCustomBufDataset.BuildIndex(Index: TBufDatasetIndex);
var
  A, B, T: TBufRecords;
  N, I, J, K, Size, EndI, EndJ: Integer;
  Rec: PBufRecord;
begin
  SetUpIndex(Index);
  SetLength(A, FStore.Count);
  N := 0;
  Rec := FStore.DefaultIndex.FFirst;
  while Rec <> nil do
  begin
    A[N] := Rec;
    Inc(N);
    Rec := LinkOf(Rec, FStore.DefaultIndex)^.Next;
  end;
  SetLength(B, N);
  Size := 1;
  while Size < N do
  begin
    K := 0;
    while K < N do
    begin
      I := K;
      EndI := I + Size;
      if EndI > N then
        EndI := N;
      J := EndI;
      EndJ := J + Size;
      if EndJ > N then
        EndJ := N;
      while K < EndJ do
      begin
        if (J >= EndJ) or (I < EndI) and
          (CompareData(Index.FCompares, DataOf(A[I]), DataOf(A[J])) <= 0) then
        begin
          B[K] := A[I];
          Inc(I);
        end
        else
        begin
          B[K] := A[J];
          Inc(J);
        end;
        Inc(K);
      end;
    end;
    T := A;
    A := B;
    B := T;
    Size := Size * 2;
  end;
  Index.FFirst := nil;
  Index.FLast := nil;
  Index.FListed := False;
  for I := 0 to N - 1 do
    LinkBefore(Index, A[I], nil);
  Index.FList := A;
  Index.FListCount := N;
  Index.FListed := True;
  Index.FNumbered := False;
  Index.FReady := True;
end;

{ All records are there: the indexes that are in use }
procedure TCustomBufDataset.BuildIndexes;
var
  I: Integer;
  Index: TBufDatasetIndex;
begin
  for I := 0 to FStore.Indexes.Count - 1 do
  begin
    Index := FStore.Indexes.BufIndexDefs[I];
    if (Index.FKind = itNormal) or (Index.FKind = itCustom) and (Index = FCurrentIndex) then
      BuildIndex(Index);
  end;
end;

{ --- the dataset's --- }

function TCustomBufDataset.InternalAddIndex(const AName, AFields: string; AOptions: TIndexOptions;
  const ADescFields: string; const ACaseInsFields: string): TBufDatasetIndex;
var
begin
  if FOpen then
    FetchAll;
  Result := FStore.Indexes.AddIndexDef as TBufDatasetIndex;
  Result.Name := AName;
  Result.Fields := AFields;
  Result.Options := AOptions;
  Result.DescFields := ADescFields;
  Result.CaseInsFields := ACaseInsFields;
  if not FOpen then
  begin
    if FStore.Indexes.Count + 2 > FMaxIndexesCount then
      FMaxIndexesCount := FStore.Indexes.Count + 2;
    Exit;
  end;
  Result.FSlot := -1;
  Result.FSlot := UnusedSlot;
  try
    if Result.FSlot < 0 then
      DatabaseError(SMaxIndexes, Self);
    BuildIndex(Result);
  except
    Result.Free;
    raise;
  end;
end;

procedure TCustomBufDataset.AddIndex(const AName, AFields: string; AOptions: TIndexOptions;
  const ADescFields: string; const ACaseInsFields: string);
var
  Index: TBufDatasetIndex;
begin
  CheckBiDirectional;
  if AFields = '' then
    DatabaseError(SNoIndexFieldNameGiven, Self);
  if FOpen and not FClientRules and (FStore.Indexes.Count = FMaxIndexesCount) then
    DatabaseError(SMaxIndexes, Self);
  if not FOpen then
    FPacketRecords := -1;
  Index := InternalAddIndex(AName, AFields, AOptions, ADescFields, ACaseInsFields);
  Index.FDiscardOnClose := FOpen;
end;

procedure TCustomBufDataset.ClearIndexes;
var
  I: Integer;
begin
  CheckInactive;
  for I := 0 to FStore.Indexes.Count - 1 do
    FStore.Indexes.BufIndexDefs[I].FReady := False;
end;

{ A name for an index that only Self has }
function TCustomBufDataset.OwnName(const S: string): string;
begin
  Result := S;
  if not FCloned and (FStore.Indexes.FindIndex(S) = nil) then
    Exit;
  Inc(FStore.Names);
  Result := S + '_' + IntToStr(FStore.Names);
end;

{ The one for IndexFieldNames }
function TCustomBufDataset.CustomIndex: TBufDatasetIndex;
var
  I: Integer;
begin
  for I := 0 to FStore.Indexes.Count - 1 do
  begin
    Result := FStore.Indexes.BufIndexDefs[I];
    if (Result.FKind = itCustom) and (Result.FView = Self) then
      Exit;
  end;
  Result := nil;
end;

{ Before the records come: the default order, the one for IndexFieldNames, and a link for each index }
procedure TCustomBufDataset.InitDefaultIndexes;
var
  Custom: TBufDatasetIndex;
  I: Integer;
begin
  if FCloned then
  begin
    Custom := FStore.Indexes.AddIndexDef as TBufDatasetIndex;
    Custom.FSlot := -1;
    Custom.FKind := itCustom;
    Custom.FView := Self;
    Custom.Name := OwnName(SCustomIndex);
    Custom.FSlot := UnusedSlot;
    if Custom.FSlot < 0 then
      DatabaseError(SMaxIndexes, Self);
    FCurrentIndex := FStore.DefaultIndex;
    Exit;
  end;
  FStore.DefaultIndex := FStore.Indexes.FindIndex(SDefaultIndex);
  if FStore.DefaultIndex = nil then
  begin
    FStore.DefaultIndex := InternalAddIndex(SDefaultIndex, '', [], '', '');
    FStore.DefaultIndex.FKind := itDefault;
  end;
  if not IsUniDirectional and (CustomIndex = nil) then
  begin
    Custom := InternalAddIndex(SCustomIndex, '', [], '', '');
    Custom.FKind := itCustom;
    Custom.FView := Self;
  end;
  if FStore.Indexes.Count > FMaxIndexesCount then
    FMaxIndexesCount := FStore.Indexes.Count;
  for I := 0 to FStore.Indexes.Count - 1 do
    FStore.Indexes.BufIndexDefs[I].FSlot := I;
  FStore.DefaultIndex.FReady := True;
  FCurrentIndex := FStore.DefaultIndex;
end;

{ The records in this index's order from now on; the current one stays that }
procedure TCustomBufDataset.UseIndex(Index: TBufDatasetIndex);
begin
  if FOpen then
  begin
    if FClientRules then
      CheckBrowseMode;
    UpdateCursorPos;
    FetchAll;
    if not Index.FReady then
      BuildIndex(Index);
  end;
  if FStatusFilter <> [] then
  begin
    FStatusOrder := Index;
    BuildStatusIndex;
    CursorPosChanged;
    Resync([]);
    Exit;
  end;
  if (FCurrentIndex <> nil) and (FCurrentIndex <> Index) and (FCurrentIndex.FKind = itCustom) then
    FCurrentIndex.FReady := False;
  if FCurrentIndex <> Index then
    FRangeOn := False;
  ForgetSeen;
  FCurrentIndex := Index;
  if FOpen then
    Resync([rmCenter]);
end;

procedure TCustomBufDataset.SetUpCustomIndex;
var
  Index: TBufDatasetIndex;
  S, Part: string;
  P: Integer;
begin
  Index := CustomIndex;
  Index.Fields := '';
  Index.DescFields := '';
  Index.Options := [];
  S := FIndexFieldNames;
  while S <> '' do
  begin
    P := Pos(';', S);
    if P = 0 then
      P := Length(S) + 1;
    Part := Copy(S, 1, P - 1);
    System.Delete(S, 1, P);
    P := Pos(SDesc, Part);
    if P > 0 then
    begin
      System.Delete(Part, P, Length(SDesc));
      if Index.DescFields <> '' then
        Index.DescFields := Index.DescFields + ';';
      Index.DescFields := Index.DescFields + Part;
    end;
    if Part <> '' then
    begin
      if Index.Fields <> '' then
        Index.Fields := Index.Fields + ';';
      Index.Fields := Index.Fields + Part;
    end;
  end;
  Index.FReady := False;
end;

procedure TCustomBufDataset.BuildCustomIndex;
begin
  SetUpCustomIndex;
  UseIndex(CustomIndex);
  FPacketRecords := -1;
end;

function TCustomBufDataset.GetIndexDefs: TIndexDefs;
begin
  Result := FStore.Indexes;
end;

function TCustomBufDataset.GetIndexName: string;
begin
  if FClientRules then
  begin
    Result := FIndexName;
    if FOpen and (FCurrentIndex.FKind <> itNormal) and (FStatusFilter = []) then
      Result := '';
  end
  else if FCurrentIndex <> nil then
    Result := FCurrentIndex.Name
  else
    Result := FIndexName;
end;

procedure TCustomBufDataset.SetIndexName(AValue: string);
var
  Index: TBufDatasetIndex;
begin
  if AValue = '' then
    Index := FStore.Indexes.FindIndex(SDefaultIndex)
  else
    Index := FStore.Indexes.FindIndex(AValue);
  if (Index = nil) and (AValue <> '') and not (csLoading in ComponentState) then
    DatabaseErrorFmt(SIndexNotFound, [AValue], Self);
  FIndexName := AValue;
  if FClientRules then
  begin
    if AValue <> '' then
      FIndexFieldNames := '';
    if not FOpen then
      Exit;
    if Index = nil then
      Index := FStore.DefaultIndex;
  end;
  if Index <> nil then
    UseIndex(Index)
  else
    FCurrentIndex := nil;
end;

function TCustomBufDataset.GetIndexFieldNames: string;
var
  P: Integer;
  Name: string;
begin
  if (FCurrentIndex = nil) or FClientRules then
    Exit(FIndexFieldNames);
  Result := '';
  P := 1;
  while P <= Length(FCurrentIndex.Fields) do
  begin
    Name := ExtractFieldName(FCurrentIndex.Fields, P);
    if Result <> '' then
      Result := Result + ';';
    Result := Result + Name;
    if Pos(';' + Name + ';', ';' + FCurrentIndex.DescFields + ';') > 0 then
      Result := Result + SDesc;
  end;
end;

procedure TCustomBufDataset.SetIndexFieldNames(const AValue: string);
begin
  FIndexFieldNames := AValue;
  if FClientRules and (AValue <> '') then
    FIndexName := '';
  if AValue <> '' then
  begin
    if FOpen then
      BuildCustomIndex;
  end
  else if FStore.DefaultIndex <> nil then
    UseIndex(FStore.DefaultIndex)
  else
    FCurrentIndex := nil;
end;

procedure TCustomBufDataset.SetMaxIndexesCount(const AValue: Integer);
begin
  CheckInactive;
  if AValue <= 1 then
    DatabaseError(SMinIndexes, Self);
  FMaxIndexesCount := AValue;
end;
