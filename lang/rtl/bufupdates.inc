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
  Mark := BookmarkOf(ActiveBuffer);
  Rec := nil;
  if State <> dsInsert then
    Rec := Mark^.BookmarkData;
  if FClientRules then
    CheckUnique(ActiveBuffer, Rec);
  KeepEditBlobs;
  BeforeChange(Rec, False);
  if State = dsInsert then
  begin
    if FAutoIncField <> nil then
    begin
      FAutoIncField.AsInteger := FStore.AutoIncValue;
      Inc(FStore.AutoIncValue);
    end;
    Rec := NewRecord;
    if Mark^.BookmarkFlag = bfEOF then
      InsertIntoIndexes(Rec, nil)
    else
      InsertIntoIndexes(Rec, Mark^.BookmarkData);
    Mark^.BookmarkData := Rec;
    Mark^.BookmarkFlag := bfInserted;
    if FClientRules and FStore.LogChanges then
      AddUndo(ukInsert, Rec, nil);
  end
  else if FClientRules and FStore.LogChanges then
    AddUndo(ukModify, Rec, CopyOfData(DataOf(Rec)));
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
    FStore.Updates.Add(U);
  end
  else if not FClientRules then
    { with them UndoLastChange may still want these }
    FreeBlobs(DataOf(Rec), ActiveBuffer, U.OldValues);
  Move(ActiveBuffer^, DataOf(Rec)^, FStore.RecordSize);
  ReorderInIndexes(Rec);
  if not FStore.LogChanges then
    MergeUpdate(U);
  AfterChange;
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
  if (U <> nil) and (U.Kind = ukDelete) then
    Exit;
  BeforeChange(Rec, True);
  if FClientRules and FStore.LogChanges then
    AddUndo(ukDelete, Rec, nil);
  if U = nil then
  begin
    U := TBufUpdate.Create;
    U.Rec := Rec;
    U.OldValues := CopyOfData(DataOf(Rec));
    FStore.Updates.Add(U);
    Rec^.Update := U;
  end;
  U.Kind := ukDelete;
  U.NextRec := LinkOf(Rec, FStore.DefaultIndex)^.Next;
  RemoveFromIndexes(Rec);
  if not FStore.LogChanges then
    MergeUpdate(U);
  AfterChange;
end;

function TCustomBufDataset.GetChangeCount: Integer;
begin
  Result := FStore.Updates.Count;
end;

function TCustomBufDataset.UpdateStatus: TUpdateStatus;
var
  Rec: PBufRecord;
begin
  Result := usUnmodified;
  if not FOpen then
    Exit;
  Rec := BookmarkOf(ActiveBuffer)^.BookmarkData;
  if Rec <> nil then
    Result := StatusOf(Rec);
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
        Move(U.OldValues^, DataOf(Rec)^, FStore.RecordSize);
        ReorderInIndexes(Rec);
      end;
    ukInsert:
      begin
        RemoveFromIndexes(Rec);
        FreeBlobs(DataOf(Rec), nil, nil);
        FreeRecord(Rec);
      end;
  else
    if U.OldValues <> nil then
    begin
      FreeBlobs(DataOf(Rec), U.OldValues, nil);
      Move(U.OldValues^, DataOf(Rec)^, FStore.RecordSize);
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
  StatusFilter := [];
  if FStore.Updates.Count = 0 then
    Exit;
  UpdateCursorPos;
  BeforeChange(nil, True);
  ClearUndo(nil);
  for I := FStore.Updates.Count - 1 downto 0 do
    CancelUpdate(TBufUpdate(FStore.Updates[I]));
  { the deleted ones that weren't put back }
  for I := FStore.Updates.Count - 1 downto 0 do
  begin
    U := TBufUpdate(FStore.Updates[I]);
    if (U.Kind = ukDelete) and (U.Applied or (U.Rec^.Update = U)) then
      FreeRecord(U.Rec);
    U.Free;
  end;
  FStore.Updates.Clear;
  AfterChange;
  CursorPosChanged;
  Resync([]);
end;

{ One change back; the record, nil when there is none any more }
function TCustomBufDataset.TakeBack(U: TBufUpdate): PBufRecord;
begin
  Result := U.Rec;
  ClearUndo(Result);
  if U.Kind = ukInsert then
    ForgetNext(Result, LinkOf(Result, FStore.DefaultIndex)^.Next);
  CancelUpdate(U);
  FStore.Updates.Remove(U);
  if U.Kind = ukInsert then
    Result := nil
  else if (U.Kind = ukDelete) and (Result^.Update = U) then
  begin
    ForgetNext(Result, U.NextRec);
    FreeRecord(Result);
    Result := nil;
  end;
  U.Free;
end;

procedure TCustomBufDataset.RevertRecord;
var
  U: TBufUpdate;
begin
  CheckBrowseMode;
  if IsEmpty then
    Exit;
  UpdateCursorPos;
  U := Pending(FCursor);
  if U = nil then
    Exit;
  BeforeChange(FCursor, U.Kind = ukInsert);
  TakeBack(U);
  AfterChange;
  CursorPosChanged;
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
  StatusFilter := [];
  UpdateCursorPos;
  Cursor := FCursor;
  Failed := 0;
  Response := rrApply;
  I := 0;
  DisableControls;
  try
    while (I < FStore.Updates.Count) and (Response <> rrAbort) do
    begin
      Response := ApplyOne(TBufUpdate(FStore.Updates[I]), MaxErrors, Failed);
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
  if FStatusFilter <> [] then
    StatusFilter := [];
  ClearUndo(nil);
  Inc(FStore.Stamp);
  for I := 0 to FStore.Updates.Count - 1 do
  begin
    U := TBufUpdate(FStore.Updates[I]);
    if U.Rec^.Update = U then
      U.Rec^.Update := nil;
    FreeBlobs(U.OldValues, DataOf(U.Rec), nil);
  end;
  for I := 0 to FStore.Updates.Count - 1 do
  begin
    U := TBufUpdate(FStore.Updates[I]);
    if U.Kind = ukDelete then
    begin
      FreeBlobs(DataOf(U.Rec), nil, nil);
      FreeRecord(U.Rec);
    end;
    FreeRecordBuffer(U.OldValues);
    U.Free;
  end;
  FStore.Updates.Clear;
end;
