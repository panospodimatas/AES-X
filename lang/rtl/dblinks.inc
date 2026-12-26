{ DB's links and sources (what controls and detail datasets hang on), connections and transactions }

{ --- a data link --- }

constructor TDataLink.Create;
begin
  inherited Create;
  FBufferCount := 1;
end;

destructor TDataLink.Destroy;
begin
  FActive := False;
  FEditing := False;
  FDataSourceFixed := False;
  DataSource := nil;
  inherited Destroy;
end;

function TDataLink.GetDataSet: TDataSet;
begin
  Result := nil;
  if FDataSource <> nil then
    Result := FDataSource.DataSet;
end;

procedure TDataLink.SetDataSource(Value: TDataSource);
begin
  if (Value = FDataSource) or FDataSourceFixed then
    Exit;
  if FDataSource <> nil then
  begin
    FDataSource.UnregisterDataLink(Self);
    FDataSource := nil;
    CheckActiveAndEditing;
  end;
  FDataSource := Value;
  if Value <> nil then
  begin
    Value.RegisterDataLink(Self);
    CheckActiveAndEditing;
  end;
end;

procedure TDataLink.SetActive(AActive: Boolean);
begin
  if AActive = FActive then
    Exit;
  FActive := AActive;
  ActiveChanged;
end;

procedure TDataLink.SetReadOnly(Value: Boolean);
begin
  if Value = FReadOnly then
    Exit;
  FReadOnly := Value;
  CheckActiveAndEditing;
end;

procedure TDataLink.CheckActiveAndEditing;
var
  NowEditing: Boolean;
begin
  SetActive((FDataSource <> nil) and not (FDataSource.State in [dsInactive, dsOpening]));
  NowEditing := (FDataSource <> nil) and (FDataSource.State in dsEditModes) and not FReadOnly;
  if NowEditing = FEditing then
    Exit;
  FEditing := NowEditing;
  EditingChanged;
end;

{ FFirstRecord moved along with the buffers by Index and, then, so that the current record is among
  the link's; Result: by how many for that }
function TDataLink.CalcFirstRecord(Index: Integer): Integer;
var
  Current: Integer;
begin
  Current := DataSet.FActiveRecord;
  Inc(FFirstRecord, Index);
  Result := 0;
  if Current >= FFirstRecord + FBufferCount then
    Result := Current - (FFirstRecord + FBufferCount - 1)
  else if Current < FFirstRecord then
    Result := Current - FFirstRecord;
  Inc(FFirstRecord, Result);
end;

procedure TDataLink.CalcRange;
var
  Low, High, Current: Integer;
begin
  if DataSet = nil then
  begin
    FFirstRecord := 0;
    Exit;
  end;
  Current := DataSet.FActiveRecord;
  Low := Current - FBufferCount + 1;
  if Low < 0 then
    Low := 0;
  High := DataSet.FBufferCount - FBufferCount;
  if High < 0 then
    High := 0;
  if High > Current then
    High := Current;
  if FFirstRecord < Low then
    FFirstRecord := Low;
  if FFirstRecord > High then
    FFirstRecord := High;
  if (FFirstRecord <> 0) and (Current - FFirstRecord < FBufferCount - 1) then
    Dec(FFirstRecord);
end;

procedure TDataLink.DataEvent(Event: TDataEvent; Info: PtrInt);
begin
  case Event of
    deFieldChange, deRecordChange:
      if not FUpdatingRecord then
        RecordChanged(TField(Info));
    deDataSetChange:
      begin
        SetActive(DataSet.Active);
        CalcRange;
        CalcFirstRecord(Info);
        DataSetChanged;
      end;
    deDataSetScroll: DataSetScrolled(CalcFirstRecord(Info));
    deLayoutChange:
      begin
        CalcFirstRecord(Info);
        LayoutChanged;
      end;
    deUpdateRecord: UpdateRecord;
    deUpdateState: CheckActiveAndEditing;
    deCheckBrowseMode: CheckBrowseMode;
    deFocusControl: FocusControl(TFieldRef(Info));
  end;
end;

procedure TDataLink.ActiveChanged;
begin
  FFirstRecord := 0;
end;

procedure TDataLink.CheckBrowseMode;
begin
end;

procedure TDataLink.DataSetChanged;
begin
  RecordChanged(nil);
end;

procedure TDataLink.DataSetScrolled(Distance: Integer);
begin
  DataSetChanged;
end;

procedure TDataLink.EditingChanged;
begin
end;

procedure TDataLink.FocusControl(Field: TFieldRef);
begin
end;

procedure TDataLink.LayoutChanged;
begin
  DataSetChanged;
end;

procedure TDataLink.RecordChanged(Field: TField);
begin
end;

procedure TDataLink.UpdateData;
begin
end;

function TDataLink.GetActiveRecord: Integer;
begin
  Result := DataSet.FActiveRecord - FFirstRecord;
end;

procedure TDataLink.SetActiveRecord(Value: Integer);
begin
  DataSet.FActiveRecord := Value + FFirstRecord;
end;

function TDataLink.GetBOF: Boolean;
begin
  Result := DataSet.BOF;
end;

function TDataLink.GetEOF: Boolean;
begin
  Result := DataSet.EOF;
end;

function TDataLink.GetBufferCount: Integer;
begin
  Result := FBufferCount;
end;

procedure TDataLink.SetBufferCount(Value: Integer);
begin
  if Value = FBufferCount then
    Exit;
  FBufferCount := Value;
  if not FActive then
    Exit;
  DataSet.RecalcBufListSize;
  CalcRange;
end;

function TDataLink.GetRecordCount: Integer;
begin
  Result := DataSet.FRecordCount;
  if Result > BufferCount then
    Result := BufferCount;
end;

function TDataLink.MoveBy(Distance: Integer): Integer;
begin
  Result := DataSet.MoveBy(Distance);
end;

function TDataLink.Edit: Boolean;
begin
  if not FReadOnly then
    FDataSource.Edit;
  Result := FEditing;
end;

procedure TDataLink.UpdateRecord;
begin
  FUpdatingRecord := True;
  try
    UpdateData;
  finally
    FUpdatingRecord := False;
  end;
end;

function TDataLink.ExecuteAction(Action: TBasicAction): Boolean;
begin
  Result := Action.HandlesTarget(FDataSource);
  if Result then
    Action.ExecuteTarget(FDataSource);
end;

function TDataLink.UpdateAction(Action: TBasicAction): Boolean;
begin
  Result := Action.HandlesTarget(FDataSource);
  if Result then
    Action.UpdateTarget(FDataSource);
end;

{ --- a detail dataset's link to its master --- }

function TDetailDataLink.GetDetailDataSet: TDataSet;
begin
  Result := nil;
end;

constructor TMasterDataLink.Create(ADataSet: TDataSet);
begin
  inherited Create;
  FDetailDataSet := ADataSet;
  FFields := TList.Create;
end;

destructor TMasterDataLink.Destroy;
begin
  FFields.Free;
  FFields := nil;
  inherited Destroy;
end;

function TMasterDataLink.GetDetailDataSet: TDataSet;
begin
  Result := FDetailDataSet;
end;

procedure TMasterDataLink.SetFieldNames(const Value: string);
begin
  if Value = FFieldNames then
    Exit;
  FFieldNames := Value;
  ActiveChanged;
end;

procedure TMasterDataLink.ActiveChanged;
begin
  if FFields = nil then
    Exit;
  FFields.Clear;
  if Active then
    try
      DataSet.GetFieldList(FFields, FFieldNames);
    except
      FFields.Clear;
      raise;
    end;
  if not FDetailDataSet.Active or (csDestroying in FDetailDataSet.ComponentState) then
    Exit;
  if Active and (FFields.Count > 0) then
    DoMasterChange
  else
    DoMasterDisable;
end;

procedure TMasterDataLink.LayoutChanged;
begin
  ActiveChanged;
end;

procedure TMasterDataLink.CheckBrowseMode;
begin
  if FDetailDataSet.Active then
    FDetailDataSet.CheckBrowseMode;
end;

procedure TMasterDataLink.RecordChanged(Field: TField);
begin
  if (DataSource.State <> dsSetKey) and FDetailDataSet.Active and (FFields.Count > 0) and
    ((Field = nil) or (FFields.IndexOf(Field) >= 0)) then
    DoMasterChange;
end;

procedure TMasterDataLink.DoMasterChange;
begin
  if Assigned(FOnMasterChange) then
    FOnMasterChange(Self);
end;

procedure TMasterDataLink.DoMasterDisable;
begin
  if Assigned(FOnMasterDisable) then
    FOnMasterDisable(Self);
end;

constructor TMasterParamsDataLink.Create(ADataSet: TDataSet);
begin
  inherited Create(ADataSet);
  if (ADataSet <> nil) and IsPublishedProp(ADataSet, 'Params') then
    Params := TParams(GetObjectProp(ADataSet, 'Params', TParams));
end;

procedure TMasterParamsDataLink.SetParams(AValue: TParams);
begin
  FParams := AValue;
  if AValue <> nil then
    RefreshParamNames;
end;

{ the master's fields: those named as the parameters that have no value of their own }
procedure TMasterParamsDataLink.RefreshParamNames;
var
  I: Integer;
  Names: string;
begin
  Names := '';
  if FParams <> nil then
    for I := 0 to FParams.Count - 1 do
      if not FParams[I].Bound and ((DataSet = nil) or not DataSet.Active or
        (DataSet.FindField(FParams[I].Name) <> nil)) then
      begin
        if Names <> '' then
          Names := Names + ';';
        Names := Names + FParams[I].Name;
      end;
  FieldNames := Names;
end;

procedure TMasterParamsDataLink.CopyParamsFromMaster(CopyBound: Boolean);
begin
  if FParams <> nil then
    FParams.CopyParamValuesFromDataset(DataSet, CopyBound);
end;

procedure TMasterParamsDataLink.DoMasterDisable;
begin
  inherited DoMasterDisable;
end;

procedure TMasterParamsDataLink.DoMasterChange;
begin
  inherited DoMasterChange;
  if (FParams = nil) or (DetailDataSet = nil) or not DetailDataSet.Active then
    Exit;
  DetailDataSet.CheckBrowseMode;
  DetailDataSet.Close;
  DetailDataSet.Open;
end;

{ --- a data source --- }

constructor TDataSource.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FDataLinks := TList.Create;
  FEnabled := True;
  FAutoEdit := True;
end;

destructor TDataSource.Destroy;
begin
  FOnStateChange := nil;
  DataSet := nil;
  while FDataLinks.Count > 0 do
  begin
    { also a link that is fixed to it }
    TDataLink(FDataLinks.Last).FDataSourceFixed := False;
    TDataLink(FDataLinks.Last).DataSource := nil;
  end;
  FDataLinks.Free;
  inherited Destroy;
end;

procedure TDataSource.Edit;
begin
  if (FState = dsBrowse) and FAutoEdit then
    FDataSet.Edit;
end;

function TDataSource.IsLinkedTo(ADataset: TDataSet): Boolean;
var
  Source: TDataSource;
begin
  Result := False;
  while (ADataset <> nil) and not Result do
  begin
    Source := ADataset.DataSource;
    Result := Source = Self;
    ADataset := nil;
    if Source <> nil then
      ADataset := Source.DataSet;
  end;
end;

procedure TDataSource.SetDataSet(ADataSet: TDataSet);
begin
  if FDataSet <> nil then
  begin
    FDataSet.UnRegisterDataSource(Self);
    FDataSet := nil;
    ProcessEvent(deUpdateState, 0);
  end;
  if ADataSet = nil then
    Exit;
  if IsLinkedTo(ADataSet) then
    DatabaseError(SErrCircularDataSourceReferenceNotAllowed, Self);
  FDataSet := ADataSet;
  ADataSet.RegisterDataSource(Self);
  ProcessEvent(deUpdateState, 0);
end;

procedure TDataSource.SetEnabled(Value: Boolean);
begin
  FEnabled := Value;
end;

procedure TDataSource.RegisterDataLink(DataLink: TDataLink);
begin
  FDataLinks.Add(DataLink);
  if FDataSet <> nil then
    FDataSet.RecalcBufListSize;
end;

procedure TDataSource.UnregisterDataLink(DataLink: TDataLink);
begin
  FDataLinks.Remove(DataLink);
  if FDataSet <> nil then
    FDataSet.RecalcBufListSize;
end;

function TDataSource.GetLink(AIndex: Integer): TDataLink;
begin
  Result := TDataLink(FDataLinks[AIndex]);
end;

function TDataSource.GetLinkCount: Integer;
begin
  Result := FDataLinks.Count;
end;

{ controls last: a detail dataset is then where they expect it }
procedure TDataSource.DistributeEvent(Event: TDataEvent; Info: PtrInt);
var
  I: Integer;
  Visual: Boolean;
begin
  for Visual := False to True do
    for I := 0 to FDataLinks.Count - 1 do
      if (I < FDataLinks.Count) and (GetLink(I).VisualControl = Visual) then
        GetLink(I).DataEvent(Event, Info);
end;

procedure TDataSource.ProcessEvent(Event: TDataEvent; Info: PtrInt);
var
  Before: TDataSetState;
begin
  Before := dsInactive;
  if Event = deUpdateState then
  begin
    Before := FState;
    FState := dsInactive;
    if FDataSet <> nil then
      FState := FDataSet.State;
    if FState = Before then
      Exit;
  end
  else if FState = dsInactive then
    Exit;
  DistributeEvent(Event, Info);
  if csDestroying in ComponentState then
    Exit;
  case Event of
    deUpdateState:
      begin
        DoStateChange;
        if Before = dsInactive then
          DoDataChange(nil);
      end;
    deRecordChange, deDataSetChange, deDataSetScroll, deLayoutChange: DoDataChange(nil);
    deFieldChange: DoDataChange(Pointer(Info));
    deUpdateRecord: DoUpdateData;
  end;
end;

procedure TDataSource.DoDataChange(Info: Pointer);
begin
  if Assigned(FOnDataChange) then
    FOnDataChange(Self, TField(Info));
end;

procedure TDataSource.DoStateChange;
begin
  if Assigned(FOnStateChange) then
    FOnStateChange(Self);
end;

procedure TDataSource.DoUpdateData;
begin
  if Assigned(FOnUpdateData) then
    FOnUpdateData(Self);
end;

{ --- lists of datasets and transactions --- }

function ListCount(List: TThreadList): Integer;
begin
  Result := 0;
  if List = nil then
    Exit;
  Result := List.LockList.Count;
  List.UnlockList;
end;

function ListItem(List: TThreadList; Index: Integer): Pointer;
begin
  try
    Result := List.LockList[Index];
  finally
    List.UnlockList;
  end;
end;

{ Item into the list or out of it; Msg, about its Name, when it is there already or isn't }
procedure ListChange(List: TThreadList; Item: TComponent; Adding: Boolean; const Msg: string);
var
  Items: TList;
  Index: Integer;
begin
  Items := List.LockList;
  try
    Index := Items.IndexOf(Item);
    if Adding = (Index >= 0) then
      DatabaseErrorFmt(Msg, [Item.Name]);
    if Adding then
      Items.Add(Item)
    else
      Items.Delete(Index);
  finally
    List.UnlockList;
  end;
end;

{ --- a dataset of a database --- }

destructor TDBDataSet.Destroy;
begin
  DataBase := nil;
  Transaction := nil;
  inherited Destroy;
end;

procedure TDBDataSet.CheckDatabase;
begin
  if FDatabase = nil then
    DatabaseError(SErrNoDatabaseAvailable, Self);
end;

procedure TDBDataSet.SetDatabase(Value: TDatabase);
begin
  if Value = FDatabase then
    Exit;
  CheckInactive;
  if FDatabase <> nil then
    ListChange(FDatabase.FDataSets, Self, False, SNoDatasetRegistered);
  if Value <> nil then
    ListChange(Value.FDataSets, Self, True, SDatasetRegistered);
  FDatabase := Value;
end;

procedure TDBDataSet.SetTransaction(Value: TDBTransaction);
begin
  CheckInactive;
  if Value = FTransaction then
    Exit;
  if FTransaction <> nil then
    ListChange(FTransaction.FDataSets, Self, False, SNoDatasetRegistered);
  if Value <> nil then
    ListChange(Value.FDataSets, Self, True, SDatasetRegistered);
  FTransaction := Value;
end;

{ --- a transaction --- }

constructor TDBTransaction.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FDataSets := TThreadList.Create;
end;

destructor TDBTransaction.Destroy;
begin
  DataBase := nil;
  CloseDataSets;
  RemoveDataSets;
  FDataSets.Free;
  inherited Destroy;
end;

procedure TDBTransaction.SetDatabase(Value: TDatabase);
begin
  if Value = FDatabase then
    Exit;
  CheckInactive;
  if FDatabase <> nil then
    ListChange(FDatabase.FTransactions, Self, False, SNoTransactionRegistered);
  if Value <> nil then
    ListChange(Value.FTransactions, Self, True, STransactionRegistered);
  FDatabase := Value;
end;

procedure TDBTransaction.CheckDatabase;
begin
  if FDatabase = nil then
    DatabaseError(SErrNoDatabaseAvailable, Self);
end;

procedure TDBTransaction.CheckActive;
begin
  if not FActive then
    DatabaseError(STransNotActive, Self);
end;

procedure TDBTransaction.CheckInactive;
begin
  if FActive then
    DatabaseError(STransActive, Self);
end;

procedure TDBTransaction.SetActive(Value: Boolean);
begin
  if Value = FActive then
    Exit;
  if not Value then
    EndTransaction
  else if csLoading in ComponentState then
    FOpenAfterRead := True
  else
    StartTransaction;
end;

procedure TDBTransaction.Loaded;
begin
  inherited Loaded;
  if not FOpenAfterRead then
    Exit;
  try
    SetActive(True);
  except
    if not (csDesigning in ComponentState) then
      raise;
    InternalHandleException;
  end;
end;

procedure TDBTransaction.InternalHandleException;
begin
  HandleException(Self);
end;

procedure TDBTransaction.OpenTrans;
begin
  FActive := True;
end;

procedure TDBTransaction.CloseTrans;
begin
  FActive := False;
end;

procedure TDBTransaction.Commit;
begin
  EndTransaction;
end;

procedure TDBTransaction.CommitRetaining;
begin
  Commit;
  StartTransaction;
end;

procedure TDBTransaction.Rollback;
begin
  EndTransaction;
end;

procedure TDBTransaction.RollbackRetaining;
begin
  Rollback;
  StartTransaction;
end;

function TDBTransaction.AllowClose(DS: TDBDataSet): Boolean;
begin
  Result := DS <> nil;
end;

procedure TDBTransaction.CloseDataSets;
var
  I: Integer;
begin
  for I := GetDataSetCount - 1 downto 0 do
    if AllowClose(GetDataSet(I)) then
      GetDataSet(I).Close;
end;

procedure TDBTransaction.RemoveDataSets;
var
  I: Integer;
begin
  for I := GetDataSetCount - 1 downto 0 do
    GetDataSet(I).Transaction := nil;
end;

function TDBTransaction.GetDataSetCount: LongInt;
begin
  Result := ListCount(FDataSets);
end;

function TDBTransaction.GetDataSet(Index: LongInt): TDBDataSet;
begin
  Result := TDBDataSet(ListItem(FDataSets, Index));
end;

{ --- a connection --- }

destructor TCustomConnection.Destroy;
begin
  Connected := False;
  inherited Destroy;
end;

procedure TCustomConnection.Open;
begin
  Connected := True;
end;

procedure TCustomConnection.Close(ForceClose: Boolean = False);
begin
  FForcedClose := ForceClose;
  try
    Connected := False;
  finally
    FForcedClose := False;
  end;
end;

function TCustomConnection.GetConnected: Boolean;
begin
  Result := False;
end;

procedure TCustomConnection.SetConnected(Value: Boolean);
begin
  if Value = Connected then
    Exit;
  if not Value then
  begin
    if Assigned(FBeforeDisconnect) then
      FBeforeDisconnect(Self);
    DoDisconnect;
    if Assigned(FAfterDisconnect) then
      FAfterDisconnect(Self);
  end
  else if csReading in ComponentState then
    FStreamedConnected := True
  else
  begin
    if Assigned(FBeforeConnect) then
      FBeforeConnect(Self);
    DoLoginPrompt;
    DoConnect;
    if Assigned(FAfterConnect) then
      FAfterConnect(Self);
  end;
end;

procedure TCustomConnection.DoConnect;
begin
end;

procedure TCustomConnection.DoDisconnect;
begin
end;

procedure TCustomConnection.DoLoginPrompt;
var
  ADatabaseName, AUserName, APassword: string;
begin
  if not FLoginPrompt then
    Exit;
  GetLoginParams(ADatabaseName, AUserName, APassword);
  if Assigned(FOnLogin) then
    FOnLogin(Self, AUserName, APassword)
  else if Assigned(LoginDialogExProc) then
  begin
    LoginDialogExProc(ADatabaseName, AUserName, APassword, False);
    SetLoginParams(ADatabaseName, AUserName, APassword);
  end;
end;

function ReadStrProp(Instance: TObject; const PropName: string): string;
begin
  Result := '';
  if IsPublishedProp(Instance, PropName) then
    Result := GetStrProp(Instance, PropName);
end;

procedure WriteStrProp(Instance: TObject; const PropName, AValue: string);
begin
  if IsPublishedProp(Instance, PropName) then
    SetStrProp(Instance, PropName, AValue);
end;

procedure TCustomConnection.GetLoginParams(out ADatabaseName, AUserName, APassword: string);
begin
  ADatabaseName := ReadStrProp(Self, 'DatabaseName');
  AUserName := ReadStrProp(Self, 'UserName');
  APassword := ReadStrProp(Self, 'Password');
end;

procedure TCustomConnection.SetLoginParams(const ADatabaseName, AUserName, APassword: string);
begin
  WriteStrProp(Self, 'DatabaseName', ADatabaseName);
  WriteStrProp(Self, 'UserName', AUserName);
  WriteStrProp(Self, 'Password', APassword);
end;

procedure TCustomConnection.Loaded;
begin
  inherited Loaded;
  if not FStreamedConnected then
    Exit;
  try
    SetConnected(True);
  except
    if not (csDesigning in ComponentState) then
      raise;
    InternalHandleException;
  end;
end;

procedure TCustomConnection.InternalHandleException;
begin
  HandleException(Self);
end;

function TCustomConnection.GetDataSet(Index: LongInt): TDataSet;
begin
  Result := nil;
end;

function TCustomConnection.GetDataSetCount: LongInt;
begin
  Result := 0;
end;

{ --- a database --- }

constructor TDatabase.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FParams := TStringList.Create;
  FDataSets := TThreadList.Create;
  FTransactions := TThreadList.Create;
end;

destructor TDatabase.Destroy;
begin
  Connected := False;
  RemoveDataSets;
  RemoveTransactions;
  FDataSets.Free;
  FTransactions.Free;
  FParams.Free;
  inherited Destroy;
end;

procedure TDatabase.CheckConnected;
begin
  if not Connected then
    DatabaseError(SNotConnected, Self);
end;

procedure TDatabase.CheckDisConnected;
begin
  if Connected then
    DatabaseError(SConnected, Self);
end;

function TDatabase.GetConnected: Boolean;
begin
  Result := FConnected;
end;

procedure TDatabase.DoConnect;
begin
  DoInternalConnect;
  FConnected := True;
end;

procedure TDatabase.DoDisconnect;
begin
  CloseDataSets;
  CloseTransactions;
  DoInternalDisConnect;
  if csLoading in ComponentState then
    FOpenAfterRead := False;
  FConnected := False;
end;

procedure TDatabase.SetParams(AValue: TStrings);
begin
  if AValue <> nil then
    FParams.Assign(AValue);
end;

function TDatabase.GetDataSetCount: LongInt;
begin
  Result := ListCount(FDataSets);
end;

function TDatabase.GetDataSet(Index: LongInt): TDataSet;
begin
  Result := TDataSet(ListItem(FDataSets, Index));
end;

function TDatabase.GetTransactionCount: LongInt;
begin
  Result := ListCount(FTransactions);
end;

function TDatabase.GetTransaction(Index: LongInt): TDBTransaction;
begin
  Result := TDBTransaction(ListItem(FTransactions, Index));
end;

procedure TDatabase.CloseDataSets;
var
  I: Integer;
begin
  for I := GetDataSetCount - 1 downto 0 do
    GetDataSet(I).Close;
end;

procedure TDatabase.CloseTransactions;
var
  I: Integer;
begin
  for I := GetTransactionCount - 1 downto 0 do
    try
      GetTransaction(I).EndTransaction;
    except
      if not ForcedClose then
        raise;
    end;
end;

procedure TDatabase.RemoveDataSets;
var
  I: Integer;
begin
  for I := GetDataSetCount - 1 downto 0 do
    TDBDataSet(GetDataSet(I)).DataBase := nil;
end;

procedure TDatabase.RemoveTransactions;
var
  I: Integer;
begin
  for I := GetTransactionCount - 1 downto 0 do
    GetTransaction(I).DataBase := nil;
end;
