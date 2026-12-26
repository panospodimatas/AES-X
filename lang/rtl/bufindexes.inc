{ BufDataset: the indexes, each a list through all the records in its order }

destructor TBufDatasetIndex.Destroy;
var
  D: TCustomBufDataset;
begin
  if Collection is TBufDatasetIndexDefs then
  begin
    D := TBufDatasetIndexDefs(Collection).DataSet as TCustomBufDataset;
    if (D <> nil) and (D.FCurrentIndex = Self) then
      if D.FDefaultIndex <> Self then
        D.FCurrentIndex := D.FDefaultIndex
      else
        D.FCurrentIndex := nil;
    if (D <> nil) and (D.FDefaultIndex = Self) then
      D.FDefaultIndex := nil;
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
  Result.Offset := FPositions[Result.Index];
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
function TCustomBufDataset.CompareData(const C: TBufCompares; A, B: TRecordBuffer): Integer;
var
  I, F: Integer;
begin
  Result := 0;
  for I := 0 to High(C) do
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
  end
  else
  begin
    L^.Prior := Index.FLast;
    Index.FLast := Rec;
    if L^.Prior = nil then
      Index.FNumbered := False
    else
      L^.Number := LinkOf(L^.Prior, Index)^.Number + 1;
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
  end
  else
    Index.FLast := L^.Prior;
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
  for I := 0 to FIndexes.Count - 1 do
    if IsKept(FIndexes.BufIndexDefs[I]) then
      LinkBefore(FIndexes.BufIndexDefs[I], Rec, Before);
  Inc(FCount);
end;

procedure TCustomBufDataset.ReorderInIndexes(Rec: PBufRecord);
var
  I: Integer;
begin
  for I := 0 to FIndexes.Count - 1 do
    if IsKept(FIndexes.BufIndexDefs[I]) then
      Reorder(FIndexes.BufIndexDefs[I], Rec);
end;

{ If it is the current record, the next one becomes that }
procedure TCustomBufDataset.RemoveFromIndexes(Rec: PBufRecord);
var
  I: Integer;
begin
  if (FPlace = bpRecord) and (FCursor = Rec) then
  begin
    FCursor := LinkOf(Rec, FCurrentIndex)^.Next;
    if FCursor = nil then
      FPlace := bpAfter;
  end;
  for I := 0 to FIndexes.Count - 1 do
    if IsKept(FIndexes.BufIndexDefs[I]) then
      Unlink(FIndexes.BufIndexDefs[I], Rec);
  Dec(FCount);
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
      if NoCase.IndexOf(Sorted[I]) >= 0 then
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
  SetLength(A, FCount);
  N := 0;
  Rec := FDefaultIndex.FFirst;
  while Rec <> nil do
  begin
    A[N] := Rec;
    Inc(N);
    Rec := LinkOf(Rec, FDefaultIndex)^.Next;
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
  for I := 0 to N - 1 do
    LinkBefore(Index, A[I], nil);
  Index.FNumbered := False;
  Index.FReady := True;
end;

{ All records are there: the indexes that are in use }
procedure TCustomBufDataset.BuildIndexes;
var
  I: Integer;
  Index: TBufDatasetIndex;
begin
  for I := 0 to FIndexes.Count - 1 do
  begin
    Index := FIndexes.BufIndexDefs[I];
    if (Index.FKind = itNormal) or (Index.FKind = itCustom) and (Index = FCurrentIndex) then
      BuildIndex(Index);
  end;
end;

{ --- the dataset's --- }

function TCustomBufDataset.InternalAddIndex(const AName, AFields: string; AOptions: TIndexOptions;
  const ADescFields: string; const ACaseInsFields: string): TBufDatasetIndex;
var
  I, J: Integer;
  Unused: Boolean;
begin
  if FOpen then
    FetchAll;
  Result := FIndexes.AddIndexDef as TBufDatasetIndex;
  Result.Name := AName;
  Result.Fields := AFields;
  Result.Options := AOptions;
  Result.DescFields := ADescFields;
  Result.CaseInsFields := ACaseInsFields;
  if not FOpen then
  begin
    if FIndexes.Count + 2 > FMaxIndexesCount then
      FMaxIndexesCount := FIndexes.Count + 2;
    Exit;
  end;
  { the first link that no other index uses }
  Result.FSlot := -1;
  for I := FSlots - 1 downto 0 do
  begin
    Unused := True;
    for J := 0 to FIndexes.Count - 2 do
      if FIndexes.BufIndexDefs[J].FSlot = I then
        Unused := False;
    if Unused then
      Result.FSlot := I;
  end;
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
  if FOpen and (FIndexes.Count = FMaxIndexesCount) then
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
  for I := 0 to FIndexes.Count - 1 do
    FIndexes.BufIndexDefs[I].FReady := False;
end;

{ Before the records come: the default order, the one for IndexFieldNames, and a link for each index }
procedure TCustomBufDataset.InitDefaultIndexes;
var
  Custom: TBufDatasetIndex;
  I: Integer;
begin
  FDefaultIndex := FIndexes.FindIndex(SDefaultIndex);
  if FDefaultIndex = nil then
  begin
    FDefaultIndex := InternalAddIndex(SDefaultIndex, '', [], '', '');
    FDefaultIndex.FKind := itDefault;
  end;
  if not IsUniDirectional and (FIndexes.FindIndex(SCustomIndex) = nil) then
  begin
    Custom := InternalAddIndex(SCustomIndex, '', [], '', '');
    Custom.FKind := itCustom;
  end;
  if FIndexes.Count > FMaxIndexesCount then
    FMaxIndexesCount := FIndexes.Count;
  for I := 0 to FIndexes.Count - 1 do
    FIndexes.BufIndexDefs[I].FSlot := I;
  FDefaultIndex.FReady := True;
  FCurrentIndex := FDefaultIndex;
end;

{ The records in this index's order from now on; the current one stays that }
procedure TCustomBufDataset.UseIndex(Index: TBufDatasetIndex);
begin
  if FOpen then
  begin
    UpdateCursorPos;
    FetchAll;
    if not Index.FReady then
      BuildIndex(Index);
  end;
  if (FCurrentIndex <> nil) and (FCurrentIndex <> Index) and (FCurrentIndex.FKind = itCustom) then
    FCurrentIndex.FReady := False;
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
  Index := FIndexes.FindIndex(SCustomIndex);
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
  UseIndex(FIndexes.FindIndex(SCustomIndex));
  FPacketRecords := -1;
end;

function TCustomBufDataset.GetIndexDefs: TIndexDefs;
begin
  Result := FIndexes;
end;

function TCustomBufDataset.GetIndexName: string;
begin
  if FCurrentIndex <> nil then
    Result := FCurrentIndex.Name
  else
    Result := FIndexName;
end;

procedure TCustomBufDataset.SetIndexName(AValue: string);
var
  Index: TBufDatasetIndex;
begin
  if AValue = '' then
    Index := FIndexes.FindIndex(SDefaultIndex)
  else
    Index := FIndexes.FindIndex(AValue);
  if (Index = nil) and (AValue <> '') and not (csLoading in ComponentState) then
    DatabaseErrorFmt(SIndexNotFound, [AValue], Self);
  FIndexName := AValue;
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
  if FCurrentIndex = nil then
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
  if AValue <> '' then
  begin
    if FOpen then
      BuildCustomIndex;
  end
  else if FDefaultIndex <> nil then
    UseIndex(FDefaultIndex)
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
