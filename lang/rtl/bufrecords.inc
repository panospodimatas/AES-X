{ BufDataset: the records, their fields and blobs, and moving through them }

{ --- records --- }

function TCustomBufDataset.FieldSize(Def: TFieldDef): Integer;
begin
  case Def.DataType of
    ftUnknown: Result := 0;
    ftString, ftGuid, ftFixedChar: Result := Def.Size * Def.CharSize + 1;
    ftWideString, ftFixedWideChar: Result := (Def.Size + 1) * Def.CharSize;
    ftSmallint, ftInteger, ftAutoInc, ftWord: Result := SizeOf(LongInt);
    ftBoolean: Result := SizeOf(WordBool);
    ftFloat, ftCurrency, ftBCD: Result := SizeOf(Double);
    ftFMTBcd: Result := SizeOf(TBCD);
    ftLargeint: Result := SizeOf(Int64);
    ftTime, ftDate, ftDateTime: Result := SizeOf(TDateTime);
    ftBytes: Result := Def.Size;
    ftVarBytes: Result := Def.Size + 2;
    ftVariant: Result := SizeOf(Variant);
    ftBlob, ftMemo, ftGraphic, ftFmtMemo, ftParadoxOle, ftDBaseOle, ftTypedBinary, ftOraBlob, ftOraClob,
      ftWideMemo:
      Result := SizeOf(TBufBlobField);
  else
    DatabaseErrorFmt(SUnsupportedFieldType, [Fieldtypenames[Def.DataType]]);
    Result := 0;
  end;
end;

procedure TCustomBufDataset.CalcRecordSize;
var
  I, Size: Integer;
begin
  FStore.Slots := FMaxIndexesCount;
  FStore.HeaderSize := Aligned(Aligned(SizeOf(TBufRecord), 8) + FStore.Slots * SizeOf(TBufLink), 8);
  FStore.NullSize := (FieldDefs.Count + 7) div 8;
  FStore.RecordSize := FStore.NullSize;
  SetLength(FStore.Positions, FieldDefs.Count);
  FStore.BlobFields := nil;
  for I := 0 to FieldDefs.Count - 1 do
  begin
    Size := FieldSize(FieldDefs[I]);
    { numbers and pointers where this CPU can read them }
    if Size >= 8 then
      FStore.RecordSize := Aligned(FStore.RecordSize, 8)
    else
      FStore.RecordSize := Aligned(FStore.RecordSize, 4);
    FStore.Positions[I] := FStore.RecordSize;
    Inc(FStore.RecordSize, Size);
    if FieldDefs[I].DataType in ftBlobTypes then
    begin
      SetLength(FStore.BlobFields, Length(FStore.BlobFields) + 1);
      FStore.BlobFields[High(FStore.BlobFields)] := I;
    end;
  end;
  FStore.RecordSize := Aligned(FStore.RecordSize, 8);
end;

function TCustomBufDataset.DataOf(Rec: PBufRecord): TRecordBuffer;
begin
  Result := TRecordBuffer(Rec) + FStore.HeaderSize;
end;

function TCustomBufDataset.LinkOf(Rec: PBufRecord; Index: TBufDatasetIndex): PBufLink;
begin
  if Index.FSlot >= FStore.Slots then
    Exit(PBufLink(TRecordBuffer(Rec^.More) + (Index.FSlot - FStore.Slots) * SizeOf(TBufLink)));
  Result := PBufLink(TRecordBuffer(Rec) + (SizeOf(TBufRecord) + 7) div 8 * 8 + Index.FSlot * SizeOf(TBufLink));
end;

{ A record without any data: all null }
function TCustomBufDataset.NewRecord: PBufRecord;
begin
  Result := AllocMem(FStore.HeaderSize + FStore.RecordSize);
  FillChar(DataOf(Result)^, FStore.NullSize, 255);
  if FStore.MoreSlots > 0 then
    Result^.More := AllocMem(FStore.MoreSlots * SizeOf(TBufLink));
end;

procedure TCustomBufDataset.FreeRecord(Rec: PBufRecord);
begin
  if Rec^.More <> nil then
    FreeMem(Rec^.More);
  FreeMem(Rec);
end;

function TCustomBufDataset.CopyOfData(Data: TRecordBuffer): TRecordBuffer;
begin
  GetMem(Result, FStore.RecordSize);
  Move(Data^, Result^, FStore.RecordSize);
end;

{ The dataset's buffers: a record's data, a TBufBookmark, the calculated fields }
function TCustomBufDataset.AllocRecordBuffer: TRecordBuffer;
begin
  Result := AllocMem(FStore.RecordSize + BookmarkSize + CalcFieldsSize);
  InitRecord(Result);
end;

procedure TCustomBufDataset.FreeRecordBuffer(var Buffer: TRecordBuffer);
begin
  if Buffer <> nil then
    FreeMem(Buffer);
  Buffer := nil;
end;

function TCustomBufDataset.GetRecordSize: Word;
begin
  Result := FStore.RecordSize + BookmarkSize;
end;

procedure TCustomBufDataset.InternalInitRecord(Buffer: TRecordBuffer);
begin
  FillChar(Buffer^, FStore.RecordSize, 0);
  FillChar(Buffer^, FStore.NullSize, 255);
end;

procedure TCustomBufDataset.ClearCalcFields(Buffer: TRecordBuffer);
begin
  if CalcFieldsSize > 0 then
    FillChar((Buffer + RecordSize)^, CalcFieldsSize, 0);
end;

function TCustomBufDataset.BookmarkOf(Buffer: TRecordBuffer): PBufBookmark;
begin
  Result := PBufBookmark(Buffer + FStore.RecordSize);
end;

procedure TCustomBufDataset.RecordToBuffer(Rec: PBufRecord; Buffer: TRecordBuffer);
var
  B: PBufBookmark;
begin
  Move(DataOf(Rec)^, Buffer^, FStore.RecordSize);
  B := BookmarkOf(Buffer);
  B^.BookmarkData := Rec;
  B^.BookmarkFlag := bfCurrent;
  GetCalcFields(Buffer);
end;

function TCustomBufDataset.GetRecordCount: LongInt;
begin
  Result := 0;
  if not Active then
    Exit;
  if ShowsSome then
  begin
    NumberSeen;
    Exit(FSeenCount);
  end;
  Result := FStore.Count;
end;

{ TClientDataSet counts only the records that are to be seen }
function TCustomBufDataset.ShowsSome: Boolean;
begin
  Result := FRangeOn or (FStatusFilter <> []) or FClientRules and Filtered;
end;

function TCustomBufDataset.IsCursorOpen: Boolean;
begin
  Result := FOpen;
end;

{ --- fields --- }

function TCustomBufDataset.CurrentData: TRecordBuffer;
begin
  case State of
    dsFilter: Result := FFilterBuffer;
    dsCalcFields: Result := CalcBuffer;
    dsRefreshFields: Result := DataOf(FCursor);
    dsSetKey: Result := FKeys[FKeyIndex].Data;
  else
    Result := ActiveBuffer;
  end;
end;

{ What the field had before the change }
function OldData(DataSet: TCustomBufDataset): TRecordBuffer;
var
  Rec: PBufRecord;
  U: TBufUpdate;
begin
  Result := nil;
  if DataSet.FSavedState = dsInsert then
    Exit;
  Rec := DataSet.BookmarkOf(DataSet.ActiveBuffer)^.BookmarkData;
  if Rec = nil then
    Exit;
  U := DataSet.Pending(Rec);
  if U <> nil then
    Result := U.OldValues
  else
    Result := DataSet.DataOf(Rec);
end;

function TCustomBufDataset.GetFieldData(Field: TField; Buffer: Pointer): Boolean;
var
  Data: TRecordBuffer;
  I: Integer;
begin
  Result := False;
  if State = dsOldValue then
    Data := OldData(Self)
  else
    Data := CurrentData;
  if Data = nil then
    Exit;
  I := Field.FieldNo - 1;
  if I >= 0 then
  begin
    if IsNull(Data, I) then
      Exit;
    Result := True;
    if Buffer = nil then
      Exit;
    if Field.IsBlob then
      Move((Data + FStore.Positions[I])^, Buffer^, SizeOf(TBufBlobField))
    else
      Move((Data + FStore.Positions[I])^, Buffer^, Field.DataSize);
    Exit;
  end;
  Data := Data + RecordSize + Field.Offset;
  Result := Data^ <> #0;
  if Result and (Buffer <> nil) then
    Move((Data + 1)^, Buffer^, Field.DataSize);
end;

function TCustomBufDataset.GetFieldData(Field: TField; Buffer: Pointer; NativeFormat: Boolean): Boolean;
begin
  Result := GetFieldData(Field, Buffer);
end;

procedure TCustomBufDataset.SetFieldData(Field: TField; Buffer: Pointer);
var
  Data: TRecordBuffer;
  I: Integer;
begin
  if not (State in dsWriteModes) then
    DatabaseErrorFmt(SNotEditing, [Name], Self);
  I := Field.FieldNo - 1;
  if I >= 0 then
  begin
    if Field.ReadOnly and not (State in [dsSetKey, dsFilter, dsRefreshFields]) then
      DatabaseErrorFmt(SReadOnlyField, [Field.DisplayName]);
    if State in [dsEdit, dsInsert, dsNewValue] then
      Field.Validate(Buffer);
    Data := CurrentData;
    SetNull(Data, I, Buffer = nil);
    if Buffer <> nil then
      if Field.IsBlob then
        Move(Buffer^, (Data + FStore.Positions[I])^, SizeOf(TBufBlobField))
      else
        Move(Buffer^, (Data + FStore.Positions[I])^, Field.DataSize);
  end
  else
  begin
    Data := CurrentData + RecordSize + Field.Offset;
    Data^ := AnsiChar(Ord(Buffer <> nil));
    if Buffer <> nil then
      Move(Buffer^, (Data + 1)^, Field.DataSize);
  end;
  if not (State in [dsCalcFields, dsFilter, dsNewValue]) then
    DataEvent(deFieldChange, PtrInt(Pointer(Field)));
end;

procedure TCustomBufDataset.SetFieldData(Field: TField; Buffer: Pointer; NativeFormat: Boolean);
begin
  SetFieldData(Field, Buffer);
end;

{ --- blobs --- }

{ FStore.Blobs has all of them; a record's belong to the record }
function TCustomBufDataset.GetNewBlobBuffer: PBlobBuffer;
begin
  Result := AllocMem(SizeOf(TBlobBuffer));
  Result^.OrgBufID := FStore.Blobs.Add(Result);
end;

function TCustomBufDataset.GetNewWriteBlobBuffer: PBlobBuffer;
begin
  Result := GetNewBlobBuffer;
  FEditBlobs.Add(Result);
end;

procedure TCustomBufDataset.FreeBlobBuffer(var ABlobBuffer: PBlobBuffer);
var
  Last: PBlobBuffer;
  I: Integer;
begin
  if ABlobBuffer = nil then
    Exit;
  I := ABlobBuffer^.OrgBufID;
  if (I >= 0) and (I < FStore.Blobs.Count) and (FStore.Blobs[I] = Pointer(ABlobBuffer)) then
  begin
    Last := PBlobBuffer(FStore.Blobs[FStore.Blobs.Count - 1]);
    Last^.OrgBufID := I;
    FStore.Blobs[I] := Last;
    FStore.Blobs.Delete(FStore.Blobs.Count - 1);
  end;
  if ABlobBuffer^.Buffer <> nil then
    FreeMem(ABlobBuffer^.Buffer);
  FreeMem(ABlobBuffer);
  ABlobBuffer := nil;
end;

{ The buffer of the I'th blob field }
function TCustomBufDataset.BlobOf(Data: TRecordBuffer; I: Integer): PBlobBuffer;
begin
  Result := nil;
  if Data <> nil then
    Result := PBufBlobField(Data + FStore.Positions[FStore.BlobFields[I]])^.BlobBuffer;
end;

{ Data's blobs, but none that the two others have too }
procedure TCustomBufDataset.FreeBlobs(Data, Except1, Except2: TRecordBuffer);
var
  I: Integer;
  B: PBlobBuffer;
begin
  for I := 0 to High(FStore.BlobFields) do
  begin
    B := BlobOf(Data, I);
    if (B <> nil) and (B <> BlobOf(Except1, I)) and (B <> BlobOf(Except2, I)) then
      FreeBlobBuffer(B);
  end;
end;

{ The record is posted: the blobs it has stay, those written over in the same edit go }
procedure TCustomBufDataset.KeepEditBlobs;
var
  I: Integer;
  B: PBlobBuffer;
begin
  for I := 0 to FEditBlobs.Count - 1 do
  begin
    B := PBlobBuffer(FEditBlobs[I]);
    if PBufBlobField(ActiveBuffer + FStore.Positions[B^.FieldNo - 1])^.BlobBuffer = B then
      B^.FieldNo := -1
    else
      FreeBlobBuffer(B);
  end;
  FEditBlobs.Clear;
end;

{ A blob that was read when it was asked for: the record has it from now on }
procedure TCustomBufDataset.KeepLoadedBlob(Position: Integer; Blob: PBlobBuffer);
var
  Rec: PBufRecord;
begin
  if not (State in [dsBrowse, dsEdit]) then
    Exit;
  PBufBlobField(ActiveBuffer + Position)^.BlobBuffer := Blob;
  Rec := BookmarkOf(ActiveBuffer)^.BookmarkData;
  if (Rec <> nil) and (PBufBlobField(DataOf(Rec) + Position)^.BlobBuffer = nil) then
    PBufBlobField(DataOf(Rec) + Position)^.BlobBuffer := Blob;
end;

function TCustomBufDataset.CreateBlobStream(Field: TField; Mode: TBlobStreamMode): TStream;
begin
  Result := nil;
  if Mode = bmRead then
  begin
    if not GetFieldData(Field, nil) then
      Exit;
  end
  else if Mode = bmWrite then
  begin
    if not (State in [dsEdit, dsInsert, dsFilter, dsCalcFields]) then
      DatabaseErrorFmt(SNotEditing, [Name], Self);
    if Field.ReadOnly and not (State in [dsSetKey, dsFilter]) then
      DatabaseErrorFmt(SReadOnlyField, [Field.DisplayName]);
  end;
  Result := TBufBlobStream.Create(Field as TBlobField, Mode);
end;

constructor TBufBlobStream.Create(Field: TBlobField; Mode: TBlobStreamMode);
var
  F: TBufBlobField;
begin
  inherited Create;
  FField := Field;
  FDataSet := Field.DataSet as TCustomBufDataset;
  if Mode = bmRead then
  begin
    if not FDataSet.GetFieldData(Field, @F) then
      DatabaseError(SFieldIsNull);
    if F.BlobBuffer = nil then
    begin
      { read when it is asked for: the record gets it }
      F.BlobBuffer := FDataSet.GetNewBlobBuffer;
      FDataSet.LoadBlobIntoBuffer(FDataSet.FieldDefs[Field.FieldNo - 1], @F);
      FDataSet.KeepLoadedBlob(FDataSet.FStore.Positions[Field.FieldNo - 1], F.BlobBuffer);
    end;
  end
  else if Mode = bmWrite then
  begin
    FillChar(F, SizeOf(F), 0);
    F.BlobBuffer := FDataSet.GetNewWriteBlobBuffer;
    F.BlobBuffer^.FieldNo := Field.FieldNo;
    SetNull(FDataSet.CurrentData, Field.FieldNo - 1, False);
    Move(F, (FDataSet.CurrentData + FDataSet.FStore.Positions[Field.FieldNo - 1])^, SizeOf(F));
    FModified := True;
  end;
  FBlob := F.BlobBuffer;
end;

destructor TBufBlobStream.Destroy;
begin
  if FModified and not (FDataSet.State in [dsFilter, dsCalcFields, dsNewValue]) then
  begin
    if FBlob^.Size = 0 then
      SetNull(FDataSet.CurrentData, FField.FieldNo - 1, True);
    FDataSet.DataEvent(deFieldChange, PtrInt(Pointer(FField)));
  end;
  inherited Destroy;
end;

function TBufBlobStream.GetSize: Int64;
begin
  Result := FBlob^.Size;
end;

function TBufBlobStream.Seek(const Offset: Int64; Origin: TSeekOrigin): Int64;
begin
  case Origin of
    soBeginning: FPosition := Offset;
    soCurrent: FPosition := FPosition + Offset;
  else
    FPosition := FBlob^.Size + Offset;
  end;
  Result := FPosition;
end;

function TBufBlobStream.Read(var Buffer; Count: LongInt): LongInt;
begin
  Result := Count;
  if FPosition + Result > FBlob^.Size then
    Result := FBlob^.Size - FPosition;
  if Result <= 0 then
    Exit(0);
  Move((PAnsiChar(FBlob^.Buffer) + FPosition)^, Buffer, Result);
  Inc(FPosition, Result);
end;

function TBufBlobStream.Write(const Buffer; Count: LongInt): LongInt;
begin
  Result := Count;
  if Count <= 0 then
    Exit;
  if FPosition + Count > FBlob^.Size then
  begin
    ReAllocMem(FBlob^.Buffer, FPosition + Count);
    FBlob^.Size := FPosition + Count;
  end;
  Move(Buffer, (PAnsiChar(FBlob^.Buffer) + FPosition)^, Count);
  Inc(FPosition, Count);
  FModified := True;
end;

{ --- reading records --- }

function TCustomBufDataset.Fetch: Boolean;
begin
  Result := False;
end;

function TCustomBufDataset.LoadField(FieldDef: TFieldDef; Buffer: Pointer; out CreateBlob: Boolean): Boolean;
begin
  CreateBlob := False;
  Result := False;
end;

{ The next record from where they come, after the last one }
function TCustomBufDataset.ReadRecord: Boolean;
var
  Rec: PBufRecord;
  Data: TRecordBuffer;
  Blob: PBufBlobField;
  I: Integer;
  CreateBlob: Boolean;
begin
  Result := Fetch;
  if not Result then
    Exit;
  Rec := NewRecord;
  Data := DataOf(Rec);
  LinkBefore(FStore.DefaultIndex, Rec, nil);
  for I := 0 to FieldDefs.Count - 1 do
    if LoadField(FieldDefs[I], Data + FStore.Positions[I], CreateBlob) then
    begin
      SetNull(Data, I, False);
      if CreateBlob then
      begin
        Blob := PBufBlobField(Data + FStore.Positions[I]);
        Blob^.BlobBuffer := GetNewBlobBuffer;
        LoadBlobIntoBuffer(FieldDefs[I], Blob);
      end;
    end;
end;

function TCustomBufDataset.GetNextPacket: Integer;
var
  Limit: Integer;
begin
  Result := 0;
  if FStore.AllFetched then
    Exit;
  Limit := FPacketRecords;
  if FCurrentIndex <> FStore.DefaultIndex then
    Limit := -1;
  while ((Limit = -1) or (Result < Limit)) and not FStore.AllFetched do
    if ReadRecord then
      Inc(Result)
    else
      FStore.AllFetched := True;
  Inc(FStore.Count, Result);
  if FStore.AllFetched then
    BuildIndexes;
end;

procedure TCustomBufDataset.FetchAll;
begin
  while not FStore.AllFetched do
    GetNextPacket;
end;

{ --- moving --- }

procedure TCustomBufDataset.FreeUnidirectionalRecord(Rec: PBufRecord);
begin
  Unlink(FStore.DefaultIndex, Rec);
  FreeBlobs(DataOf(Rec), nil, nil);
  FreeRecord(Rec);
end;

function TCustomBufDataset.StepForward: Boolean;
var
  Next, Old: PBufRecord;
  Tried: Boolean;
begin
  Tried := False;
  repeat
    case FPlace of
      bpBefore: Next := RangeFirst;
      bpRecord: Next := LinkOf(FCursor, FCurrentIndex)^.Next;
    else
      Next := nil;
    end;
    if FRangeOn then
    begin
      while (Next <> nil) and (RangePlace(Next) < 0) do
        Next := LinkOf(Next, FCurrentIndex)^.Next;
      if (Next <> nil) and (RangePlace(Next) > 0) then
        Next := nil;
    end;
    if (Next <> nil) or Tried then
      Break;
    Tried := True;
    { the last one is where it goes on from when there are more }
    if (FPlace = bpAfter) and not FStore.AllFetched and (FCurrentIndex.FLast <> nil) then
    begin
      FCursor := FCurrentIndex.FLast;
      FPlace := bpRecord;
    end;
  until GetNextPacket = 0;
  Result := Next <> nil;
  if not Result then
    Exit;
  Old := FCursor;
  if FPlace <> bpRecord then
    Old := nil;
  FCursor := Next;
  FPlace := bpRecord;
  if IsUniDirectional and (Old <> nil) then
    FreeUnidirectionalRecord(Old);
end;

function TCustomBufDataset.StepBackward: Boolean;
var
  Prior: PBufRecord;
begin
  case FPlace of
    bpAfter: Prior := RangeLast;
    bpRecord: Prior := LinkOf(FCursor, FCurrentIndex)^.Prior;
  else
    Prior := nil;
  end;
  if FRangeOn then
  begin
    while (Prior <> nil) and (RangePlace(Prior) > 0) do
      Prior := LinkOf(Prior, FCurrentIndex)^.Prior;
    if (Prior <> nil) and (RangePlace(Prior) < 0) then
      Prior := nil;
  end;
  Result := (Prior <> nil) and not IsUniDirectional;
  if not Result then
    Exit;
  FCursor := Prior;
  FPlace := bpRecord;
end;

{ Whether there is a current record; at an end the record next to it becomes current }
function TCustomBufDataset.IsCurrentValid: Boolean;
begin
  if FPlace = bpBefore then
    FCursor := RangeFirst
  else if FPlace = bpAfter then
    FCursor := RangeLast
  else if (FCursor <> nil) and (RangePlace(FCursor) <> 0) then
    Exit(False);
  Result := FCursor <> nil;
  if Result then
    FPlace := bpRecord;
end;

function TCustomBufDataset.GetRecord(Buffer: TRecordBuffer; GetMode: TGetMode; DoCheck: Boolean): TGetResult;
var
  Accepted: Boolean;
  Saved: TDataSetState;
begin
  repeat
    Result := grOK;
    case GetMode of
      gmPrior:
        if not StepBackward then
          Exit(grBOF);
      gmNext:
        if not StepForward then
          Exit(grEOF);
    else
      if not IsCurrentValid then
      begin
        if DoCheck then
          DatabaseError('No record');
        Exit(grError);
      end;
    end;
    RecordToBuffer(FCursor, Buffer);
    if not Filtered then
      Exit;
    Saved := SetTempState(dsFilter);
    try
      FFilterBuffer := Buffer;
      DoFilterRecord(Accepted);
    finally
      RestoreState(Saved);
    end;
    if not Accepted and (GetMode = gmCurrent) then
      Exit(grError);
  until Accepted;
end;

procedure TCustomBufDataset.InternalFirst;
begin
  FPlace := bpBefore;
  FCursor := nil;
  if Filtered then
    ForgetSeen;
end;

procedure TCustomBufDataset.InternalLast;
begin
  FetchAll;
  FPlace := bpAfter;
  FCursor := nil;
end;

procedure TCustomBufDataset.InternalSetToRecord(Buffer: TRecordBuffer);
begin
  InternalGotoBookmark(BookmarkOf(Buffer));
end;

procedure TCustomBufDataset.InternalGotoBookmark(ABookmark: Pointer);
begin
  FCursor := PBufBookmark(ABookmark)^.BookmarkData;
  if FCursor <> nil then
    FPlace := bpRecord
  else
    FPlace := bpAfter;
end;

procedure TCustomBufDataset.SetBookmarkData(Buffer: TRecordBuffer; Data: Pointer);
begin
  BookmarkOf(Buffer)^ := PBufBookmark(Data)^;
end;

procedure TCustomBufDataset.GetBookmarkData(Buffer: TRecordBuffer; Data: Pointer);
begin
  PBufBookmark(Data)^ := BookmarkOf(Buffer)^;
end;

procedure TCustomBufDataset.SetBookmarkFlag(Buffer: TRecordBuffer; Value: TBookmarkFlag);
begin
  BookmarkOf(Buffer)^.BookmarkFlag := Value;
end;

function TCustomBufDataset.GetBookmarkFlag(Buffer: TRecordBuffer): TBookmarkFlag;
begin
  Result := BookmarkOf(Buffer)^.BookmarkFlag;
end;

{ a record there is: one that was deleted is in no index }
function TCustomBufDataset.BookmarkValid(ABookmark: TBookmark): Boolean;
var
  Rec, Want: PBufRecord;
begin
  Result := False;
  if not FOpen or (Length(ABookmark) < SizeOf(TBufBookmark)) then
    Exit;
  Want := PBufBookmark(@ABookmark[0])^.BookmarkData;
  if Want = nil then
    Exit;
  Rec := FCurrentIndex.FFirst;
  while (Rec <> nil) and (Rec <> Want) do
    Rec := LinkOf(Rec, FCurrentIndex)^.Next;
  Result := Rec <> nil;
end;

function TCustomBufDataset.CompareBookmarks(Bookmark1, Bookmark2: TBookmark): LongInt;
var
  A, B: PBufRecord;
begin
  if (Bookmark1 = nil) or (Bookmark2 = nil) then
    Exit(Ord(Bookmark2 <> nil) - Ord(Bookmark1 <> nil));
  A := PBufBookmark(@Bookmark1[0])^.BookmarkData;
  B := PBufBookmark(@Bookmark2[0])^.BookmarkData;
  if A = B then
    Exit(0);
  if not FOpen then
    Exit(-1);
  if (A = nil) or (B = nil) then
    Exit(Ord(A = nil) - Ord(B = nil));
  NumberRecords(FCurrentIndex);
  if LinkOf(A, FCurrentIndex)^.Number < LinkOf(B, FCurrentIndex)^.Number then
    Result := -1
  else
    Result := 1;
end;

procedure TCustomBufDataset.GotoRecord(Rec: PBufRecord; DoEvents: Boolean);
var
  B: TBookmark;
begin
  SetLength(B, SizeOf(TBufBookmark));
  FillChar(B[0], Length(B), 0);
  PBufBookmark(@B[0])^.BookmarkData := Rec;
  if DoEvents then
    GotoBookmark(B)
  else
  begin
    InternalGotoBookmark(@B[0]);
    Resync([rmExact, rmCenter]);
  end;
end;

function TCustomBufDataset.GetRecNo: LongInt;
begin
  if IsUniDirectional then
    Exit(-1);
  if (FStore.Count = 0) or (State = dsInsert) then
    Exit(0);
  UpdateCursorPos;
  if FPlace <> bpRecord then
    Exit(0);
  if ShowsSome then
    NumberSeen
  else
    NumberRecords(FCurrentIndex);
  Result := LinkOf(FCursor, FCurrentIndex)^.Number;
end;

procedure TCustomBufDataset.SetRecNo(Value: LongInt);
var
  Rec: PBufRecord;
begin
  CheckBrowseMode;
  if ShowsSome then
  begin
    NumberSeen;
    if (Value > FSeenCount) or (Value < 1) then
      DatabaseError(SNoSuchRecord, Self);
    Rec := FCurrentIndex.FFirst;
    while LinkOf(Rec, FCurrentIndex)^.Number <> Value do
      Rec := LinkOf(Rec, FCurrentIndex)^.Next;
    GotoRecord(Rec, True);
    Exit;
  end;
  while (Value > FStore.Count) and not FStore.AllFetched do
    GetNextPacket;
  if (Value > FStore.Count) or (Value < 1) then
    DatabaseError(SNoSuchRecord, Self);
  if Value > FStore.Count div 2 then
  begin
    Rec := FCurrentIndex.FLast;
    Value := FStore.Count - Value;
    while Value > 0 do
    begin
      Rec := LinkOf(Rec, FCurrentIndex)^.Prior;
      Dec(Value);
    end;
  end
  else
  begin
    Rec := FCurrentIndex.FFirst;
    while Value > 1 do
    begin
      Rec := LinkOf(Rec, FCurrentIndex)^.Next;
      Dec(Value);
    end;
  end;
  GotoRecord(Rec, True);
end;

{ --- filters and finding --- }

procedure TCustomBufDataset.ParseFilter(const AFilter: string);
begin
  if (AFilter = '') or not FOpen then
    Exit;
  if FParser = nil then
    FParser := TBufDatasetParser.Create(Self);
  FParser.PartialMatch := not (foNoPartialCompare in FilterOptions);
  FParser.CaseInsensitive := foCaseInsensitive in FilterOptions;
  FParser.ParseExpression(AFilter);
end;

procedure TCustomBufDataset.DoFilterRecord(out Acceptable: Boolean);
begin
  Acceptable := True;
  if Assigned(OnFilterRecord) then
    OnFilterRecord(Self, Acceptable);
  if Acceptable and (Filter <> '') and (FParser <> nil) then
    Acceptable := FParser.Accepts;
end;

procedure TCustomBufDataset.SetFilterText(const Value: string);
begin
  if Value = Filter then
    Exit;
  ParseFilter(Value);
  ForgetSeen;
  inherited SetFilterText(Value);
  if FOpen and Filtered then
    Resync([]);
end;

procedure TCustomBufDataset.SetFilterOptions(Value: TFilterOptions);
begin
  if Value = FilterOptions then
    Exit;
  inherited SetFilterOptions(Value);
  ParseFilter(Filter);
  ForgetSeen;
  if FOpen and Filtered and (Filter <> '') then
    Resync([]);
end;

procedure TCustomBufDataset.SetFiltered(Value: Boolean);
begin
  if Value = Filtered then
    Exit;
  inherited SetFiltered(Value);
  ForgetSeen;
  if FOpen then
    Resync([]);
end;

function TCustomBufDataset.KeyMatches(Rec: PBufRecord; const C: TBufCompares; Key, Buffer: TRecordBuffer):
  Boolean;
begin
  Result := (CompareData(C, Key, DataOf(Rec)) = 0) and (RangePlace(Rec) = 0);
  if Result and Filtered then
  begin
    RecordToBuffer(Rec, Buffer);
    FFilterBuffer := Buffer;
    DoFilterRecord(Result);
  end;
end;

{ The first record with these values, nil if there is none }
function TCustomBufDataset.FindRecordWith(const KeyFields: string; const KeyValues: Variant; Options: TLocateOptions):
  PBufRecord;
var
  List: TList;
  C: TBufCompares;
  Key, Buffer: TRecordBuffer;
  Saved: TDataSetState;
  I: Integer;
begin
  Result := nil;
  List := TList.Create;
  try
    GetFieldList(List, KeyFields);
    SetLength(C, List.Count);
    for I := 0 to List.Count - 1 do
    begin
      C[I] := MakeCompare(TField(List[I]));
      C[I].Options := Options;
    end;
  finally
    List.Free;
  end;
  if C = nil then
    Exit;
  Key := AllocRecordBuffer;
  Buffer := AllocRecordBuffer;
  Saved := SetTempState(dsFilter);
  try
    FFilterBuffer := Key;
    SetFieldValues(KeyFields, KeyValues);
    if FCurrentIndex.FFirst = nil then
      GetNextPacket;
    Result := FCurrentIndex.FFirst;
    while (Result <> nil) and not KeyMatches(Result, C, Key, Buffer) do
    begin
      if LinkOf(Result, FCurrentIndex)^.Next = nil then
        GetNextPacket;
      Result := LinkOf(Result, FCurrentIndex)^.Next;
    end;
  finally
    RestoreState(Saved);
    FreeRecordBuffer(Key);
    FreeRecordBuffer(Buffer);
  end;
end;

function TCustomBufDataset.DoLocate(const KeyFields: string; const KeyValues: Variant; Options: TLocateOptions;
  DoEvents: Boolean): Boolean;
var
  Rec: PBufRecord;
begin
  Result := inherited Locate(KeyFields, KeyValues, Options);
  CheckActive;
  if IsEmpty then
    Exit;
  Rec := FindRecordWith(KeyFields, KeyValues, Options);
  Result := Rec <> nil;
  if Result then
    GotoRecord(Rec, DoEvents);
end;

function TCustomBufDataset.Locate(const KeyFields: string; const KeyValues: Variant; Options: TLocateOptions):
  Boolean;
begin
  Result := DoLocate(KeyFields, KeyValues, Options, True);
end;

function TCustomBufDataset.Lookup(const KeyFields: string; const KeyValues: Variant; const ResultFields: string):
  Variant;
var
  Rec: PBufRecord;
  Buffer: TRecordBuffer;
  Saved: TDataSetState;
begin
  Result := Null;
  CheckBiDirectional;
  if IsEmpty then
    Exit;
  Rec := FindRecordWith(KeyFields, KeyValues, []);
  if Rec = nil then
    Exit;
  { the current record stays the current one }
  Buffer := AllocRecordBuffer;
  Saved := SetTempState(dsFilter);
  try
    RecordToBuffer(Rec, Buffer);
    FFilterBuffer := Buffer;
    Result := FieldValues[ResultFields];
  finally
    RestoreState(Saved);
    FreeRecordBuffer(Buffer);
  end;
end;
