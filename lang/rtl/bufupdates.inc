{ BufDataset: what was changed, taken back or applied }

{ The change that isn't applied yet, nil if there is none }
function TCustomBufDataset.Pending(Rec: PBufRecord): TBufUpdate;
begin
  Result := Rec^.Update;
  if (Result <> nil) and Result.Applied then
    Result := nil;
end;

{ Rec, or the first one after it that isn't deleted }
function TCustomBufDataset.StillThere(Rec: PBufRecord): PBufRecord;
begin
  Result := Rec;
  while (Result <> nil) and (Result^.Update <> nil) and (Result^.Update.Kind = ukDelete) do
    Result := Result^.Update.NextRec;
end;

procedure TCustomBufDataset.InternalPost;
var
  Mark: PBufBookmark;
  Rec: PBufRecord;
  U: TBufUpdate;
begin
  inherited InternalPost;
  KeepEditBlobs;
  Mark := BookmarkOf(ActiveBuffer);
  if State = dsInsert then
  begin
    if FAutoIncField <> nil then
    begin
      FAutoIncField.AsInteger := FAutoIncValue;
      Inc(FAutoIncValue);
    end;
    Rec := NewRecord;
    if Mark^.BookmarkFlag = bfEOF then
      InsertIntoIndexes(Rec, nil)
    else
      InsertIntoIndexes(Rec, Mark^.BookmarkData);
    Mark^.BookmarkData := Rec;
    Mark^.BookmarkFlag := bfInserted;
  end
  else
    Rec := Mark^.BookmarkData;
  FCursor := Rec;
  FPlace := bpRecord;
  U := Pending(Rec);
  if U = nil then
  begin
    U := TBufUpdate.Create;
    U.Rec := Rec;
    U.Kind := ukInsert;
    if State = dsEdit then
    begin
      U.Kind := ukModify;
      U.OldValues := CopyOfData(DataOf(Rec));
    end;
    Rec^.Update := U;
    FUpdates.Add(U);
  end
  else
    FreeBlobs(DataOf(Rec), ActiveBuffer, U.OldValues);
  Move(ActiveBuffer^, DataOf(Rec)^, FRecordSize);
  ReorderInIndexes(Rec);
end;

procedure TCustomBufDataset.InternalCancel;
var
  I: Integer;
  B: PBlobBuffer;
begin
  for I := 0 to FEditBlobs.Count - 1 do
  begin
    B := PBlobBuffer(FEditBlobs[I]);
    FreeBlobBuffer(B);
  end;
  FEditBlobs.Clear;
end;

procedure TCustomBufDataset.InternalDelete;
var
  Rec: PBufRecord;
  U: TBufUpdate;
begin
  InternalSetToRecord(ActiveBuffer);
  Rec := FCursor;
  U := Pending(Rec);
  if U = nil then
  begin
    U := TBufUpdate.Create;
    U.Rec := Rec;
    U.OldValues := CopyOfData(DataOf(Rec));
    FUpdates.Add(U);
    Rec^.Update := U;
  end;
  U.Kind := ukDelete;
  U.NextRec := LinkOf(Rec, FDefaultIndex)^.Next;
  RemoveFromIndexes(Rec);
end;

function TCustomBufDataset.GetChangeCount: Integer;
begin
  Result := FUpdates.Count;
end;

function TCustomBufDataset.UpdateStatus: TUpdateStatus;
var
  Rec: PBufRecord;
  U: TBufUpdate;
begin
  Result := usUnmodified;
  if not FOpen then
    Exit;
  Rec := BookmarkOf(ActiveBuffer)^.BookmarkData;
  if Rec = nil then
    Exit;
  U := Pending(Rec);
  if U <> nil then
    case U.Kind of
      ukModify: Result := usModified;
      ukInsert: Result := usInserted;
    else
      Result := usDeleted;
    end;
end;

{ --- taking back --- }

{ The record as it was; U itself stays in the list }
procedure TCustomBufDataset.CancelUpdate(U: TBufUpdate);
var
  Rec: PBufRecord;
begin
  if U.Applied then
    Exit;
  Rec := U.Rec;
  Rec^.Update := nil;
  case U.Kind of
    ukModify:
      begin
        FreeBlobs(DataOf(Rec), U.OldValues, nil);
        Move(U.OldValues^, DataOf(Rec)^, FRecordSize);
        ReorderInIndexes(Rec);
      end;
    ukInsert:
      begin
        RemoveFromIndexes(Rec);
        FreeBlobs(DataOf(Rec), nil, nil);
        FreeMem(Rec);
      end;
  else
    if U.OldValues <> nil then
    begin
      FreeBlobs(DataOf(Rec), U.OldValues, nil);
      Move(U.OldValues^, DataOf(Rec)^, FRecordSize);
      InsertIntoIndexes(Rec, StillThere(U.NextRec));
      ReorderInIndexes(Rec);
    end
    else
    begin
      { it came and went }
      FreeBlobs(DataOf(Rec), nil, nil);
      Rec^.Update := U;
    end;
  end;
  FreeRecordBuffer(U.OldValues);
end;

procedure TCustomBufDataset.CancelUpdates;
var
  I: Integer;
  U: TBufUpdate;
begin
  CheckBrowseMode;
  if FUpdates.Count = 0 then
    Exit;
  UpdateCursorPos;
  for I := FUpdates.Count - 1 downto 0 do
    CancelUpdate(TBufUpdate(FUpdates[I]));
  { the deleted ones that weren't put back }
  for I := FUpdates.Count - 1 downto 0 do
  begin
    U := TBufUpdate(FUpdates[I]);
    if (U.Kind = ukDelete) and (U.Applied or (U.Rec^.Update = U)) then
      FreeMem(U.Rec);
    U.Free;
  end;
  FUpdates.Clear;
  Resync([]);
end;

procedure TCustomBufDataset.RevertRecord;
var
  U, Other: TBufUpdate;
  Next: PBufRecord;
  I: Integer;
begin
  CheckBrowseMode;
  if IsEmpty then
    Exit;
  UpdateCursorPos;
  U := Pending(FCursor);
  if U = nil then
    Exit;
  if U.Kind = ukInsert then
  begin
    Next := LinkOf(U.Rec, FDefaultIndex)^.Next;
    for I := 0 to FUpdates.Count - 1 do
    begin
      Other := TBufUpdate(FUpdates[I]);
      if (Other.Kind = ukDelete) and (Other.NextRec = U.Rec) then
        Other.NextRec := Next;
    end;
  end;
  CancelUpdate(U);
  FUpdates.Remove(U);
  U.Free;
  Resync([]);
end;

{ --- applying --- }

procedure TCustomBufDataset.ApplyRecUpdate(UpdateKind: TUpdateKind);
begin
  raise EDatabaseError.Create(SApplyRecNotSupported);
end;

procedure TCustomBufDataset.SetOnUpdateError(const AValue: TResolverErrorEvent);
begin
  FOnUpdateError := AValue;
end;

procedure TCustomBufDataset.HandleApplyError(E: Exception; U: TBufUpdate; MaxErrors: Integer;
  var Failed: Integer; var Response: TResolverResponse);
var
  Error: EUpdateError;
begin
  Inc(Failed);
  Response := rrSkip;
  if Failed > Word(MaxErrors) then
    Response := rrAbort;
  if not Assigned(FOnUpdateError) and (Response <> rrAbort) then
    Exit;
  Error := PSGetUpdateException(Exception(AcquireExceptionObject), nil);
  if not Assigned(FOnUpdateError) then
    raise Error;
  try
    FOnUpdateError(Self, Self, Error, U.Kind, Response);
  finally
    Error.Free;
  end;
  if Response in [rrApply, rrIgnore] then
    Dec(Failed);
end;

function TCustomBufDataset.ApplyOne(U: TBufUpdate; MaxErrors: Integer; var Failed: Integer): TResolverResponse;
var
  Again: Boolean;
begin
  Result := rrApply;
  { applied already, or a new record that was deleted again }
  if U.Applied or (U.Kind = ukDelete) and (U.OldValues = nil) then
    Exit;
  repeat
    Again := False;
    FCursor := U.Rec;
    FPlace := bpRecord;
    RecordToBuffer(U.Rec, ActiveBuffer);
    Result := rrApply;
    try
      ApplyRecUpdate(U.Kind);
    except
      on E: EDatabaseError do
      begin
        HandleApplyError(E, U, MaxErrors, Failed, Result);
        { the handler has put it right }
        Again := Result = rrApply;
      end;
    end;
  until not Again;
  if not (Result in [rrApply, rrIgnore]) then
    Exit;
  U.Applied := True;
  if U.Kind <> ukDelete then
    U.Rec^.Update := nil;
  FreeBlobs(U.OldValues, DataOf(U.Rec), nil);
  FreeRecordBuffer(U.OldValues);
end;

procedure TCustomBufDataset.ApplyUpdates;
begin
  ApplyUpdates(0);
end;

procedure TCustomBufDataset.ApplyUpdates(MaxErrors: Integer);
var
  I, Failed: Integer;
  Cursor: PBufRecord;
  Response: TResolverResponse;
begin
  CheckBrowseMode;
  UpdateCursorPos;
  Cursor := FCursor;
  Failed := 0;
  Response := rrApply;
  I := 0;
  DisableControls;
  try
    while (I < FUpdates.Count) and (Response <> rrAbort) do
    begin
      Response := ApplyOne(TBufUpdate(FUpdates[I]), MaxErrors, Failed);
      Inc(I);
    end;
  finally
    if (Failed = 0) and not FManualMerge then
      MergeChangeLog;
    FCursor := Cursor;
    FPlace := bpRecord;
    if Cursor = nil then
      FPlace := bpAfter;
    Resync([]);
    EnableControls;
  end;
end;

{ The records as they are now are what CancelUpdates goes back to }
procedure TCustomBufDataset.MergeChangeLog;
var
  I: Integer;
  U: TBufUpdate;
begin
  for I := 0 to FUpdates.Count - 1 do
  begin
    U := TBufUpdate(FUpdates[I]);
    if U.Rec^.Update = U then
      U.Rec^.Update := nil;
    FreeBlobs(U.OldValues, DataOf(U.Rec), nil);
  end;
  for I := 0 to FUpdates.Count - 1 do
  begin
    U := TBufUpdate(FUpdates[I]);
    if U.Kind = ukDelete then
    begin
      FreeBlobs(DataOf(U.Rec), nil, nil);
      FreeMem(U.Rec);
    end;
    FreeRecordBuffer(U.OldValues);
    U.Free;
  end;
  FUpdates.Clear;
end;
