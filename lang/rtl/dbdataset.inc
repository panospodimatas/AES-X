{ DB's TDataSet: the records in memory around the current one, the states and the events }

const
  { at least this many records in memory }
  DefaultBufferCount = 10;

constructor TDataSet.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FFieldDefs := FieldDefsClass.Create(Self);
  FFieldList := FieldsClass.Create(Self);
  FDataSources := TFPList.Create;
  FConstraints := TCheckConstraints.Create(Self);
  SetLength(FBuffers, 1);
  FBufferCount := -1;
  FCurrentRecord := -1;
  FBOF := True;
  FEOF := True;
  FAutoCalcFields := True;
end;

destructor TDataSet.Destroy;
var
  I: Integer;
begin
  Active := False;
  FFieldDefs.Free;
  FFieldList.Free;
  FAggFields.Free;
  while FDataSources.Count > 0 do
    TDataSource(FDataSources.Last).DataSet := nil;
  FDataSources.Free;
  for I := 0 to FBufferCount do
    FreeRecordBuffer(FBuffers[I]);
  FConstraints.Free;
  inherited Destroy;
end;

class function TDataSet.FieldDefsClass: TFieldDefsClass;
begin
  Result := TFieldDefs;
end;

class function TDataSet.FieldsClass: TFieldsClass;
begin
  Result := TFields;
end;

{ --- the records in memory --- }

function TDataSet.AllocRecordBuffer: TRecordBuffer;
begin
  Result := nil;
end;

procedure TDataSet.FreeRecordBuffer(var Buffer: TRecordBuffer);
begin
end;

function TDataSet.GetBuffer(Index: LongInt): TRecordBuffer;
begin
  Result := FBuffers[Index];
end;

function TDataSet.ActiveBuffer: TRecordBuffer;
begin
  Result := FBuffers[FActiveRecord];
end;

function TDataSet.TempBuffer: TRecordBuffer;
begin
  Result := FBuffers[FRecordCount];
end;

procedure TDataSet.ActivateBuffers;
begin
  FBOF := False;
  FEOF := False;
  FActiveRecord := 0;
end;

procedure TDataSet.ClearBuffers;
begin
  FRecordCount := 0;
  FActiveRecord := 0;
  FCurrentRecord := -1;
  FBOF := True;
  FEOF := True;
end;

{ the first one becomes the spare one }
procedure TDataSet.ShiftBuffersBackward;
var
  First: TRecordBuffer;
  I: Integer;
begin
  First := FBuffers[0];
  for I := 1 to FBufferCount do
    FBuffers[I - 1] := FBuffers[I];
  FBuffers[FBufferCount] := First;
end;

{ the spare one becomes the first one }
procedure TDataSet.ShiftBuffersForward;
var
  Spare: TRecordBuffer;
  I: Integer;
begin
  Spare := FBuffers[FBufferCount];
  for I := FBufferCount downto 1 do
    FBuffers[I] := FBuffers[I - 1];
  FBuffers[0] := Spare;
end;

procedure TDataSet.SetBufListSize(Value: LongInt);
var
  I: Integer;
begin
  if Value = 0 then
    Value := -1;
  if Value = FBufferCount then
    Exit;
  if Value > FBufferCount then
  begin
    SetLength(FBuffers, Value + 1);
    { FBufferCount goes along: what there is stays known if one of them fails }
    for I := FBufferCount + 1 to Value do
    begin
      FBuffers[I] := AllocRecordBuffer;
      FBufferCount := I;
    end;
  end
  else
  begin
    if (Value > 0) and (FActiveRecord >= Value) then
    begin
      for I := Value to FActiveRecord do
        ShiftBuffersBackward;
      FActiveRecord := Value - 1;
    end;
    for I := Value + 1 to FBufferCount do
      FreeRecordBuffer(FBuffers[I]);
    if Value < 0 then
      SetLength(FBuffers, 1)
    else
      SetLength(FBuffers, Value + 1);
    if Value < 0 then
      FBuffers[0] := nil;
    FBufferCount := Value;
  end;
  if FRecordCount > FBufferCount then
    FRecordCount := FBufferCount;
  if FRecordCount < 0 then
    FRecordCount := 0;
end;

procedure TDataSet.RecalcBufListSize;
var
  I, J, Wanted: Integer;
  Source: TDataSource;
begin
  if not IsCursorOpen then
    Exit;
  Wanted := DefaultBufferCount;
  if FIsUniDirectional then
    Wanted := 1;
  for I := 0 to FDataSources.Count - 1 do
  begin
    Source := GetDataSources(I);
    for J := 0 to Source.DataLinkCount - 1 do
      if Source.DataLink[J].BufferCount > Wanted then
        Wanted := Source.DataLink[J].BufferCount;
  end;
  if FBufferCount = Wanted then
    Exit;
  SetBufListSize(Wanted);
  GetNextRecords;
  if (FRecordCount < FBufferCount) and not FIsUniDirectional then
  begin
    FActiveRecord := FActiveRecord + GetPriorRecords;
    CursorPosChanged;
  end;
  for I := 0 to FDataSources.Count - 1 do
  begin
    Source := GetDataSources(I);
    for J := 0 to Source.DataLinkCount - 1 do
      Source.DataLink[J].CalcRange;
  end;
end;

procedure TDataSet.CursorPosChanged;
begin
  FCurrentRecord := -1;
end;

{ the descendant's cursor to the record that a buffer has }
procedure TDataSet.SetCurrentRecord(Index: LongInt);
begin
  if FCurrentRecord = Index then
    Exit;
  if not FIsUniDirectional then
    case GetBookmarkFlag(FBuffers[Index]) of
      bfCurrent: InternalSetToRecord(FBuffers[Index]);
      bfBOF: InternalFirst;
      bfEOF: InternalLast;
    end;
  FCurrentRecord := Index;
end;

procedure TDataSet.UpdateCursorPos;
begin
  if FRecordCount > 0 then
    SetCurrentRecord(FActiveRecord);
end;

function TDataSet.GetNextRecord: Boolean;
var
  Spare: TRecordBuffer;
begin
  if FRecordCount > 0 then
    SetCurrentRecord(FRecordCount - 1);
  Result := GetRecord(FBuffers[FBufferCount], gmNext, True) = grOK;
  if not Result then
  begin
    CursorPosChanged;
    Exit;
  end;
  if FRecordCount = 0 then
    ActivateBuffers;
  if FRecordCount = FBufferCount then
    ShiftBuffersBackward
  else
  begin
    FCurrentRecord := FRecordCount;
    Inc(FRecordCount);
    Spare := FBuffers[FCurrentRecord];
    FBuffers[FCurrentRecord] := FBuffers[FBufferCount];
    FBuffers[FBufferCount] := Spare;
  end;
end;

function TDataSet.GetPriorRecord: Boolean;
begin
  CheckBiDirectional;
  if FRecordCount > 0 then
    SetCurrentRecord(0);
  Result := GetRecord(FBuffers[FBufferCount], gmPrior, True) = grOK;
  if not Result then
  begin
    CursorPosChanged;
    Exit;
  end;
  if FRecordCount = 0 then
    ActivateBuffers;
  ShiftBuffersForward;
  if FRecordCount < FBufferCount then
    Inc(FRecordCount);
end;

function TDataSet.GetNextRecords: LongInt;
begin
  Result := 0;
  while (FRecordCount < FBufferCount) and GetNextRecord do
    Inc(Result);
end;

function TDataSet.GetPriorRecords: LongInt;
begin
  Result := 0;
  while (FRecordCount < FBufferCount) and GetPriorRecord do
    Inc(Result);
end;

{ The records read again around the one the cursor is on or, when it is gone, the next or the one before }
procedure TDataSet.Resync(Mode: TResyncMode);
var
  Before, I: Integer;
begin
  if FIsUniDirectional then
    Exit;
  if GetRecord(FBuffers[0], gmCurrent, False) <> grOK then
  begin
    if rmExact in Mode then
      DatabaseError(SNoSuchRecord, Self);
    if (GetRecord(FBuffers[0], gmNext, True) <> grOK) and (GetRecord(FBuffers[0], gmPrior, True) <> grOK) then
    begin
      ClearBuffers;
      DataEvent(deDataSetChange, 0);
      Exit;
    end;
  end;
  if rmCenter in Mode then
    Before := FRecordCount div 2
  else
    Before := FActiveRecord;
  FCurrentRecord := 0;
  FBOF := False;
  FEOF := False;
  FRecordCount := 1;
  FActiveRecord := 0;
  I := 0;
  while (I < Before) and GetPriorRecord do
    Inc(I);
  FActiveRecord := I;
  GetNextRecords;
  if FRecordCount < FBufferCount then
    FActiveRecord := FActiveRecord + GetPriorRecords;
  DataEvent(deDataSetChange, 0);
end;

{ --- what a descendant does --- }

procedure TDataSet.InternalAddRecord(Buffer: Pointer; AAppend: Boolean);
begin
end;

procedure TDataSet.InternalCancel;
begin
end;

procedure TDataSet.InternalDelete;
begin
end;

procedure TDataSet.InternalEdit;
begin
end;

procedure TDataSet.InternalFirst;
begin
end;

procedure TDataSet.InternalGotoBookmark(ABookmark: Pointer);
begin
end;

procedure TDataSet.InternalInitRecord(Buffer: TRecordBuffer);
begin
end;

procedure TDataSet.InternalInsert;
begin
end;

procedure TDataSet.InternalLast;
begin
end;

procedure TDataSet.InternalRefresh;
begin
end;

procedure TDataSet.InternalSetToRecord(Buffer: TRecordBuffer);
begin
end;

procedure TDataSet.InternalPost;
var
  I: Integer;
  Field: TField;
begin
  for I := 0 to FFieldList.Count - 1 do
  begin
    Field := FFieldList[I];
    if Field.FRequired and not Field.FReadOnly and (Field.FFieldKind = fkData) and
      (Field.FDataType <> ftAutoInc) and Field.IsNull then
      DatabaseErrorFmt(SNeedField, [Field.DisplayName], Self);
  end;
end;

{ what an exception does that nobody handles }
procedure HandleException(Sender: TObject);
begin
  if Assigned(ApplicationHandleException) then
    ApplicationHandleException(Sender)
  else if ExceptObject is Exception then
    WriteLn(ErrOutput, Exception(ExceptObject).Message);
end;

procedure TDataSet.InternalHandleException;
begin
  HandleException(Self);
end;

procedure TDataSet.GetBookmarkData(Buffer: TRecordBuffer; Data: Pointer);
begin
end;

function TDataSet.GetBookmarkFlag(Buffer: TRecordBuffer): TBookmarkFlag;
begin
  Result := bfCurrent;
end;

procedure TDataSet.SetBookmarkData(Buffer: TRecordBuffer; Data: Pointer);
begin
end;

procedure TDataSet.SetBookmarkFlag(Buffer: TRecordBuffer; Value: TBookmarkFlag);
begin
end;

function TDataSet.GetDataSource: TDataSource;
begin
  Result := nil;
end;

function TDataSet.GetRecordSize: Word;
begin
  Result := 0;
end;

function TDataSet.GetRecordCount: LongInt;
begin
  Result := -1;
end;

function TDataSet.GetRecNo: LongInt;
begin
  Result := -1;
end;

procedure TDataSet.SetRecNo(Value: LongInt);
begin
end;

function TDataSet.GetCanModify: Boolean;
begin
  Result := not FIsUniDirectional;
end;

function TDataSet.IsSequenced: Boolean;
begin
  Result := True;
end;

function TDataSet.GetIsIndexField(Field: TField): Boolean;
begin
  Result := False;
end;

procedure TDataSet.UpdateIndexDefs;
begin
end;

function TDataSet.UpdateStatus: TUpdateStatus;
begin
  Result := usUnmodified;
end;

function TDataSet.CreateBlobStream(Field: TField; Mode: TBlobStreamMode): TStream;
begin
  Result := nil;
end;

procedure TDataSet.CloseBlob(Field: TField);
begin
end;

function TDataSet.Translate(Src, Dest: PChar; ToOem: Boolean): Integer;
begin
  Result := StrLen(Src);
  Move(Src^, Dest^, Result + 1);
end;

function TDataSet.GetCurrentRecord(Buffer: TRecordBuffer): Boolean;
begin
  Result := False;
end;

function TDataSet.FindRecord(Restart, GoForward: Boolean): Boolean;
begin
  Result := False;
end;

function TDataSet.FindFirst: Boolean;
begin
  Result := False;
end;

function TDataSet.FindLast: Boolean;
begin
  Result := False;
end;

function TDataSet.FindNext: Boolean;
begin
  Result := False;
end;

function TDataSet.FindPrior: Boolean;
begin
  Result := False;
end;

function TDataSet.Locate(const KeyFields: string; const KeyValues: Variant; Options: TLocateOptions): Boolean;
begin
  CheckBiDirectional;
  Result := False;
end;

function TDataSet.Lookup(const KeyFields: string; const KeyValues: Variant; const ResultFields: string): Variant;
begin
  CheckBiDirectional;
  Result := Null;
end;

{ --- the events --- }

procedure Notify(Event: TDataSetNotifyEvent; DataSet: TDataSet);
begin
  if Assigned(Event) then
    Event(DataSet);
end;

procedure TDataSet.DoAfterCancel;
begin
  Notify(FAfterCancel, Self);
end;

procedure TDataSet.DoAfterClose;
begin
  if not (csDestroying in ComponentState) then
    Notify(FAfterClose, Self);
end;

procedure TDataSet.DoAfterDelete;
begin
  Notify(FAfterDelete, Self);
end;

procedure TDataSet.DoAfterEdit;
begin
  Notify(FAfterEdit, Self);
end;

procedure TDataSet.DoAfterInsert;
begin
  Notify(FAfterInsert, Self);
end;

procedure TDataSet.DoAfterOpen;
begin
  Notify(FAfterOpen, Self);
end;

procedure TDataSet.DoAfterPost;
begin
  Notify(FAfterPost, Self);
end;

procedure TDataSet.DoAfterRefresh;
begin
  Notify(FAfterRefresh, Self);
end;

procedure TDataSet.DoAfterScroll;
begin
  Notify(FAfterScroll, Self);
end;

procedure TDataSet.DoBeforeCancel;
begin
  Notify(FBeforeCancel, Self);
end;

procedure TDataSet.DoBeforeClose;
begin
  if not (csDestroying in ComponentState) then
    Notify(FBeforeClose, Self);
end;

procedure TDataSet.DoBeforeDelete;
begin
  Notify(FBeforeDelete, Self);
end;

procedure TDataSet.DoBeforeEdit;
begin
  Notify(FBeforeEdit, Self);
end;

procedure TDataSet.DoBeforeInsert;
begin
  Notify(FBeforeInsert, Self);
end;

procedure TDataSet.DoBeforeOpen;
begin
  Notify(FBeforeOpen, Self);
end;

procedure TDataSet.DoBeforePost;
begin
  Notify(FBeforePost, Self);
end;

procedure TDataSet.DoBeforeRefresh;
begin
  Notify(FBeforeRefresh, Self);
end;

procedure TDataSet.DoBeforeScroll;
begin
  Notify(FBeforeScroll, Self);
end;

procedure TDataSet.DoOnCalcFields;
begin
  Notify(FOnCalcFields, Self);
end;

procedure TDataSet.DoOnNewRecord;
begin
  Notify(FOnNewRecord, Self);
end;

procedure TDataSet.HandleFieldChange(AField: TField);
begin
  if AField.FFieldKind in [fkData, fkInternalCalc] then
    SetModified(True);
  if FState = dsSetKey then
    Exit;
  if AField.FFieldKind = fkData then
  begin
    if FInternalCalcFields then
      RefreshInternalCalcFields(ActiveBuffer)
    else if FAutoCalcFields and (FCalcFieldsSize <> 0) then
      CalculateFields(ActiveBuffer);
  end;
  AField.Change;
end;

procedure TDataSet.DataEvent(Event: TDataEvent; Info: PtrInt);
var
  I: Integer;
begin
  case Event of
    deFieldChange: HandleFieldChange(TField(Info));
    deDataSetChange, deDataSetScroll:
      if FState <> dsInsert then
        UpdateCursorPos;
    deLayoutChange: FEnableControlsEvent := deLayoutChange;
  end;
  if (FDisableControlsCount = 0) and (FState <> dsBlockRead) then
    for I := 0 to FDataSources.Count - 1 do
      GetDataSources(I).ProcessEvent(Event, Info);
end;

procedure TDataSet.DisableControls;
begin
  if FDisableControlsCount = 0 then
  begin
    FDisableControlsState := FState;
    FEnableControlsEvent := deDataSetChange;
  end;
  Inc(FDisableControlsCount);
end;

procedure TDataSet.EnableControls;
begin
  if FDisableControlsCount > 0 then
    Dec(FDisableControlsCount);
  if FDisableControlsCount > 0 then
    Exit;
  if FState <> FDisableControlsState then
    DataEvent(deUpdateState, 0);
  if (FState <> dsInactive) and (FDisableControlsState <> dsInactive) then
    DataEvent(FEnableControlsEvent, 0);
end;

function TDataSet.ControlsDisabled: Boolean;
begin
  Result := FDisableControlsCount > 0;
end;

procedure TDataSet.RegisterDataSource(ADataSource: TDataSource);
begin
  FDataSources.Add(ADataSource);
  RecalcBufListSize;
end;

procedure TDataSet.UnRegisterDataSource(ADataSource: TDataSource);
begin
  FDataSources.Remove(ADataSource);
end;

function TDataSet.GetDataSourceCount: Integer;
begin
  Result := FDataSources.Count;
end;

function TDataSet.GetDataSources(AIndex: Integer): TDataSource;
begin
  Result := TDataSource(FDataSources[AIndex]);
end;

function TDataSet.IsLinkedTo(ADataSource: TDataSource): Boolean;
begin
  Result := False;
  while (ADataSource <> nil) and (ADataSource.DataSet <> nil) do
  begin
    if ADataSource.DataSet = Self then
      Exit(True);
    ADataSource := ADataSource.DataSet.DataSource;
  end;
end;

{ --- the state --- }

procedure TDataSet.SetState(Value: TDataSetState);
begin
  if Value = FState then
    Exit;
  FState := Value;
  if Value = dsBrowse then
    FModified := False;
  DataEvent(deUpdateState, 0);
end;

function TDataSet.SetTempState(const Value: TDataSetState): TDataSetState;
begin
  Result := FState;
  FState := Value;
  Inc(FDisableControlsCount);
end;

procedure TDataSet.RestoreState(const Value: TDataSetState);
begin
  FState := Value;
  Dec(FDisableControlsCount);
end;

procedure TDataSet.SetModified(Value: Boolean);
begin
  FModified := Value;
end;

procedure TDataSet.SetFound(const Value: Boolean);
begin
  FFound := Value;
end;

procedure TDataSet.SetDefaultFields(const Value: Boolean);
begin
  FDefaultFields := Value;
end;

procedure TDataSet.SetUniDirectional(const Value: Boolean);
begin
  FIsUniDirectional := Value;
end;

procedure TDataSet.CheckActive;
begin
  if not Active then
    DatabaseError(SInactiveDataset);
end;

procedure TDataSet.CheckInactive;
begin
  if Active then
    DatabaseError(SActiveDataset);
end;

procedure TDataSet.CheckBiDirectional;
begin
  if FIsUniDirectional then
    DatabaseError(SUniDirectional);
end;

procedure TDataSet.SetBlockReadSize(AValue: Integer);
begin
  FBlockReadSize := AValue;
  if AValue > 0 then
  begin
    CheckActive;
    SetState(dsBlockRead);
  end
  else if FState = dsBlockRead then
    SetState(dsBrowse);
end;

procedure TDataSet.SetFiltered(Value: Boolean);
begin
  if Value then
    CheckBiDirectional;
  FFiltered := Value;
end;

procedure TDataSet.SetFilterOptions(Value: TFilterOptions);
begin
  CheckBiDirectional;
  FFilterOptions := Value;
end;

procedure TDataSet.SetFilterText(const Value: string);
begin
  FFilterText := Value;
end;

procedure TDataSet.SetOnFilterRecord(const Value: TFilterRecordEvent);
begin
  CheckBiDirectional;
  FOnFilterRecord := Value;
end;

{ --- opening and closing --- }

procedure TDataSet.Open;
begin
  Active := True;
end;

procedure TDataSet.Close;
begin
  Active := False;
end;

function TDataSet.GetActive: Boolean;
begin
  Result := not (FState in [dsInactive, dsOpening]);
end;

procedure TDataSet.SetActive(Value: Boolean);
begin
  if Value and (FState = dsInactive) then
  begin
    if csLoading in ComponentState then
    begin
      FOpenAfterRead := True;
      Exit;
    end;
    DoBeforeOpen;
    FEnableControlsEvent := deLayoutChange;
    FInternalCalcFields := False;
    try
      FDefaultFields := FieldCount = 0;
      OpenCursor(False);
    finally
      if FState <> dsOpening then
        OpenCursorComplete;
    end;
  end
  else if not Value and (FState <> dsInactive) then
  begin
    DoBeforeClose;
    SetState(dsInactive);
    CloseCursor;
    DoAfterClose;
  end
  else
    Exit;
  FModified := False;
end;

procedure TDataSet.Loaded;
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

procedure TDataSet.OpenCursor(InfoQuery: Boolean);
begin
  if InfoQuery then
    InternalInitFieldDefs
  else if FState <> dsOpening then
    DoInternalOpen;
end;

procedure TDataSet.DoInternalOpen;
begin
  InternalOpen;
  FInternalOpenComplete := True;
  FRecordCount := 0;
  RecalcBufListSize;
  FBOF := True;
  FEOF := FRecordCount = 0;
end;

procedure TDataSet.OpenCursorComplete;
begin
  try
    if FState = dsOpening then
      DoInternalOpen;
  finally
    if FInternalOpenComplete then
    begin
      SetState(dsBrowse);
      DoAfterOpen;
      if not IsEmpty then
        DoAfterScroll;
    end
    else
    begin
      SetState(dsInactive);
      CloseCursor;
    end;
  end;
end;

procedure TDataSet.CloseCursor;
begin
  FreeFieldBuffers;
  ClearBuffers;
  SetBufListSize(0);
  FFieldList.ClearFieldDefs;
  InternalClose;
  FInternalOpenComplete := False;
end;

function TDataSet.IsEmpty: Boolean;
begin
  Result := FBOF and FEOF and (FState <> dsInsert);
end;

{ --- the fields --- }

function TDataSet.GetFieldClass(FieldType: TFieldType): TFieldClass;
begin
  Result := DefaultFieldClasses[FieldType];
end;

function TDataSet.GetFieldCount: Integer;
begin
  Result := FFieldList.Count;
end;

procedure TDataSet.SetFieldDefs(AFieldDefs: TFieldDefs);
begin
  FFieldList.ClearFieldDefs;
  FFieldDefs.Assign(AFieldDefs);
end;

procedure TDataSet.SetConstraints(Value: TCheckConstraints);
begin
  FConstraints.Assign(Value);
end;

procedure TDataSet.InitFieldDefs;
begin
  if IsCursorOpen then
    InternalInitFieldDefs
  else
    try
      OpenCursor(True);
    finally
      CloseCursor;
    end;
end;

procedure TDataSet.InitFieldDefsFromFields;
var
  I: Integer;
  Field: TField;
  Def: TFieldDef;
begin
  if FFieldDefs.Count > 0 then
    Exit;
  FFieldDefs.BeginUpdate;
  try
    for I := 0 to FFieldList.Count - 1 do
    begin
      Field := FFieldList[I];
      if Field.FFieldKind in [fkCalculated, fkLookup] then
        Continue;
      Def := FFieldDefs.FieldDefClass.Create(FFieldDefs, Field.FFieldName, Field.FDataType, Field.FSize,
        Field.FRequired, FFieldDefs.Count + 1);
      Field.FFieldDef := Def;
      if Field.FRequired then
        Include(Def.FAttributes, faRequired);
      if Field.FReadOnly then
        Include(Def.FAttributes, faReadOnly);
      if Field.FDataType = ftBCD then
        Def.FPrecision := (Field as TBCDField).Precision
      else if Field.FDataType = ftFMTBcd then
        Def.FPrecision := (Field as TFMTBCDField).Precision;
    end;
  finally
    FFieldDefs.EndUpdate;
  end;
end;

procedure TDataSet.CreateFields;
var
  I: Integer;
begin
  for I := 0 to FFieldDefs.Count - 1 do
    if FFieldDefs[I].DataType <> ftUnknown then
      FFieldDefs[I].CreateField(Self);
end;

procedure TDataSet.DestroyFields;
begin
  FFieldList.Clear;
end;

procedure TDataSet.FreeFieldBuffers;
var
  I: Integer;
begin
  for I := 0 to FFieldList.Count - 1 do
    FFieldList[I].FreeBuffers;
end;

procedure TDataSet.BindFields(Binding: Boolean);
var
  I, DefIndex: Integer;
  Field: TField;
  Def: TFieldDef;
begin
  FCalcFieldsSize := 0;
  FBlobFieldCount := 0;
  for I := 0 to FFieldList.Count - 1 do
  begin
    Field := FFieldList[I];
    Field.FFieldDef := nil;
    if not Binding then
      Field.FFieldNo := 0
    else if Field.FFieldKind in [fkCalculated, fkLookup] then
    begin
      Field.FFieldNo := -1;
      Field.FOffset := FCalcFieldsSize;
      { a byte before the value: whether there is one }
      Inc(FCalcFieldsSize, Field.DataSize + 1);
    end
    else
    begin
      DefIndex := FFieldDefs.IndexOf(Field.FFieldName);
      if DefIndex < 0 then
        DatabaseErrorFmt(SFieldNotFound, [Field.FFieldName], Self);
      Def := FFieldDefs[DefIndex];
      Field.FFieldDef := Def;
      Field.FFieldNo := Def.FFieldNo;
      if Def.FInternalCalcField then
        FInternalCalcFields := True;
      if Field.IsBlob then
      begin
        Field.FSize := Def.FSize;
        Field.FOffset := FBlobFieldCount;
        Inc(FBlobFieldCount);
      end;
      if Field is TStringField then
        TStringField(Field).FCodePage := Def.FCodePage
      else if Field is TMemoField then
        TMemoField(Field).FCodePage := Def.FCodePage;
    end;
    Field.Bind(Binding);
  end;
end;

function TDataSet.FieldByName(const FieldName: string): TField;
begin
  Result := FindField(FieldName);
  if Result = nil then
    DatabaseErrorFmt(SFieldNotFound, [FieldName], Self);
end;

function TDataSet.FindField(const FieldName: string): TField;
begin
  Result := FFieldList.FindField(FieldName);
  if (Result = nil) and (FAggFields <> nil) then
    Result := FAggFields.FindField(FieldName);
end;

function TDataSet.GetAggFields: TFields;
begin
  if FAggFields = nil then
  begin
    FAggFields := FieldsClass.Create(Self);
    FAggFields.FValidFieldKinds := [fkAggregate];
  end;
  Result := FAggFields;
end;

function TDataSet.GetAggregateValue(Field: TField): Variant;
begin
  Result := Null;
end;

function TDataSet.FieldByNumber(FieldNo: LongInt): TField;
begin
  Result := FFieldList.FieldByNumber(FieldNo);
end;

procedure TDataSet.GetFieldList(List: TList; const FieldNames: string);
var
  P: Integer;
begin
  if List = nil then
    Exit;
  P := 1;
  while P <= Length(FieldNames) do
    List.Add(FieldByName(ExtractFieldName(FieldNames, P)));
end;

procedure TDataSet.GetFieldNames(List: TStrings);
begin
  FFieldList.GetFieldNames(List);
end;

{ 'a;b': an array of the two }
function TDataSet.GetFieldValues(const FieldName: string): Variant;
var
  List: TList;
  I: Integer;
begin
  if Pos(';', FieldName) = 0 then
    Exit(FieldByName(FieldName).Value);
  List := TList.Create;
  try
    GetFieldList(List, FieldName);
    if List.Count = 1 then
      Result := TField(List[0]).Value
    else
    begin
      Result := VarArrayCreate([0, List.Count - 1], varVariant);
      for I := 0 to List.Count - 1 do
        Result[I] := TField(List[I]).Value;
    end;
  finally
    List.Free;
  end;
end;

procedure TDataSet.SetFieldValues(const FieldName: string; Value: Variant);
var
  List: TList;
  I, First: Integer;
begin
  if not VarIsArray(Value) then
  begin
    FieldByName(FieldName).Value := Value;
    Exit;
  end;
  List := TList.Create;
  try
    GetFieldList(List, FieldName);
    First := VarArrayLowBound(Value, 1);
    if (List.Count = 1) and (First < VarArrayHighBound(Value, 1)) then
      TField(List[0]).Value := Value
    else
      for I := 0 to List.Count - 1 do
        TField(List[I]).Value := Value[First + I];
  finally
    List.Free;
  end;
end;

procedure TDataSet.SetFields(const Values: array of const);
var
  I: Integer;
begin
  for I := 0 to High(Values) do
    FFieldList[I].AssignValue(Values[I]);
end;

{ values as the record has them: a date and a time as numbers, a TBCDField's as a TBCD }
procedure TDataSet.DataConvert(AField: TField; ASource, ADest: Pointer; AToNative: Boolean);
begin
  case AField.FDataType of
    ftDate, ftTime, ftDateTime:
      if AToNative then
        PDateTimeRec(ADest)^ := DateTimeToDateTimeRec(AField.FDataType, PDateTime(ASource)^)
      else
        PDateTime(ADest)^ := DateTimeRecToDateTime(AField.FDataType, PDateTimeRec(ASource)^);
    ftTimeStamp: PTimeStamp(ADest)^ := PTimeStamp(ASource)^;
    ftBCD:
      if AToNative then
        PBCD(ADest)^ := CurrToBCD(PDouble(ASource)^)
      else
        BCDToCurr(PBCD(ASource)^, PDouble(ADest)^);
    ftFMTBcd: PBCD(ADest)^ := PBCD(ASource)^;
    ftWideString, ftFixedWideChar: Move(ASource^, ADest^, AField.DataSize);
  end;
end;

function TDataSet.GetFieldData(Field: TField; Buffer: Pointer): Boolean;
begin
  Result := False;
end;

function TDataSet.GetFieldData(Field: TField; Buffer: Pointer; NativeFormat: Boolean): Boolean;
var
  Native: TBytes;
begin
  if NativeFormat or (Buffer = nil) then
    Exit(GetFieldData(Field, Buffer));
  SetLength(Native, Field.DataSize + SizeOf(TBCD));
  Result := GetFieldData(Field, @Native[0]);
  if Result then
    DataConvert(Field, @Native[0], Buffer, False);
end;

procedure TDataSet.SetFieldData(Field: TField; Buffer: Pointer);
begin
end;

procedure TDataSet.SetFieldData(Field: TField; Buffer: Pointer; NativeFormat: Boolean);
var
  Native: TBytes;
begin
  if NativeFormat or (Buffer = nil) then
  begin
    SetFieldData(Field, Buffer);
    Exit;
  end;
  SetLength(Native, Field.DataSize + SizeOf(TBCD));
  DataConvert(Field, Buffer, @Native[0], True);
  SetFieldData(Field, @Native[0]);
end;

{ calculated fields }

procedure TDataSet.ClearCalcFields(Buffer: TRecordBuffer);
begin
end;

procedure TDataSet.RefreshInternalCalcFields(Buffer: TRecordBuffer);
begin
end;

procedure TDataSet.GetCalcFields(Buffer: TRecordBuffer);
begin
  if (FCalcFieldsSize > 0) or FInternalCalcFields then
    CalculateFields(Buffer);
end;

procedure TDataSet.CalculateFields(Buffer: TRecordBuffer);
var
  I: Integer;
  Saved: TDataSetState;
begin
  FCalcBuffer := Buffer;
  if FState = dsInternalCalc then
    Exit;
  Saved := FState;
  FState := dsCalcFields;
  try
    ClearCalcFields(Buffer);
    if not FIsUniDirectional then
      for I := 0 to FFieldList.Count - 1 do
        if FFieldList[I].FFieldKind = fkLookup then
          FFieldList[I].CalcLookupValue;
    DoOnCalcFields;
  finally
    FState := Saved;
  end;
end;

{ --- moving --- }

procedure TDataSet.CheckBrowseMode;
begin
  CheckActive;
  DataEvent(deCheckBrowseMode, 0);
  case FState of
    dsEdit, dsInsert:
      begin
        UpdateRecord;
        if FModified then
          Post
        else
          Cancel;
      end;
    dsSetKey: Post;
  end;
end;

procedure TDataSet.First;
begin
  CheckBrowseMode;
  DoBeforeScroll;
  if not FIsUniDirectional then
    ClearBuffers
  else if not FBOF then
  begin
    Active := False;
    Active := True;
  end;
  try
    InternalFirst;
    if not FIsUniDirectional then
      GetNextRecords;
  finally
    FBOF := True;
    DataEvent(deDataSetChange, 0);
    DoAfterScroll;
  end;
end;

procedure TDataSet.Last;
begin
  CheckBiDirectional;
  CheckBrowseMode;
  DoBeforeScroll;
  ClearBuffers;
  try
    InternalLast;
    GetPriorRecords;
    if FRecordCount > 0 then
      FActiveRecord := FRecordCount - 1;
  finally
    FEOF := True;
    DataEvent(deDataSetChange, 0);
    DoAfterScroll;
  end;
end;

{ Result: how far the records in memory went the other way }
function TDataSet.ScrollForward(Distance: Integer; out Moved: Integer): Integer;
begin
  Result := 0;
  Moved := 0;
  FBOF := False;
  while (Moved < Distance) and not FEOF do
  begin
    if FActiveRecord < FRecordCount - 1 then
      Inc(FActiveRecord)
    else if GetNextRecord then
      Dec(Result)
    else
    begin
      FEOF := True;
      Break;
    end;
    Inc(Moved);
  end;
end;

function TDataSet.ScrollBackward(Distance: Integer; out Moved: Integer): Integer;
begin
  CheckBiDirectional;
  Result := 0;
  Moved := 0;
  FEOF := False;
  while (Moved > Distance) and not FBOF do
  begin
    if FActiveRecord > 0 then
      Dec(FActiveRecord)
    else if GetPriorRecord then
      Inc(Result)
    else
    begin
      FBOF := True;
      Break;
    end;
    Dec(Moved);
  end;
end;

function TDataSet.MoveBy(Distance: LongInt): LongInt;
var
  Scrolled: Integer;
begin
  CheckBrowseMode;
  Result := 0;
  DoBeforeScroll;
  if (Distance = 0) or (Distance > 0) and FEOF or (Distance < 0) and FBOF then
    Exit;
  Scrolled := 0;
  try
    if Distance > 0 then
      Scrolled := ScrollForward(Distance, Result)
    else
      Scrolled := ScrollBackward(Distance, Result);
  finally
    DataEvent(deDataSetScroll, Scrolled);
    DoAfterScroll;
  end;
end;

procedure TDataSet.Next;
begin
  if FBlockReadSize > 0 then
    BlockReadNext
  else
    MoveBy(1);
end;

procedure TDataSet.Prior;
begin
  MoveBy(-1);
end;

procedure TDataSet.BlockReadNext;
begin
  MoveBy(1);
end;

procedure TDataSet.Refresh;
begin
  CheckBrowseMode;
  DoBeforeRefresh;
  UpdateCursorPos;
  InternalRefresh;
  Resync([]);
  DoAfterRefresh;
end;

{ bookmarks }

function TDataSet.BookmarkAvailable: Boolean;
begin
  Result := not IsEmpty and not FIsUniDirectional and (FState in [dsBrowse, dsEdit, dsInsert]) and
    (GetBookmarkFlag(ActiveBuffer) = bfCurrent);
end;

function TDataSet.GetBookmark: TBookmark;
begin
  Result := nil;
  if not BookmarkAvailable then
    Exit;
  SetLength(Result, FBookmarkSize);
  GetBookmarkData(ActiveBuffer, Pointer(Result));
end;

procedure TDataSet.GotoBookmark(const ABookmark: TBookmark);
begin
  if Length(ABookmark) = 0 then
    Exit;
  CheckBrowseMode;
  DoBeforeScroll;
  InternalGotoBookmark(Pointer(ABookmark));
  Resync([rmExact, rmCenter]);
  DoAfterScroll;
end;

procedure TDataSet.FreeBookmark(ABookmark: TBookmark);
begin
end;

function TDataSet.BookmarkValid(ABookmark: TBookmark): Boolean;
begin
  Result := False;
end;

function TDataSet.CompareBookmarks(Bookmark1, Bookmark2: TBookmark): LongInt;
begin
  Result := 0;
end;

function TDataSet.GetBookmarkStr: TBookmarkStr;
begin
  Result := StringOf(GetBookmark);
end;

procedure TDataSet.SetBookmarkStr(const Value: TBookmarkStr);
begin
  GotoBookmark(BytesOf(Value));
end;

{ --- changing --- }

{ P, again as long as the event's handler wants it so }
function TDataSet.TryDoing(P: TDataOperation; Ev: TDataSetErrorEvent): Boolean;
var
  Action: TDataAction;
begin
  Result := True;
  repeat
    Action := daFail;
    try
      UpdateCursorPos;
      P;
      Exit;
    except
      on E: EDatabaseError do
      begin
        if Assigned(Ev) then
          Ev(Self, E, Action);
        if Action = daFail then
          raise;
      end;
    end;
    if Action = daAbort then
      Abort;
  until False;
end;

procedure TDataSet.InitRecord(Buffer: TRecordBuffer);
begin
  InternalInitRecord(Buffer);
  ClearCalcFields(Buffer);
end;

procedure TDataSet.Edit;
begin
  if FState in [dsEdit, dsInsert] then
    Exit;
  CheckBrowseMode;
  if not CanModify then
    DatabaseError(SDatasetReadOnly, Self);
  if FRecordCount = 0 then
  begin
    Append;
    Exit;
  end;
  DoBeforeEdit;
  if not TryDoing(InternalEdit, FOnEditError) then
    Exit;
  GetCalcFields(ActiveBuffer);
  SetState(dsEdit);
  DataEvent(deRecordChange, 0);
  DoAfterEdit;
end;

{ a new record's buffer among the others: before the current one or, for Append, after the last one }
procedure TDataSet.InsertBuffer(DoAppend: Boolean);
var
  Before: TBookmark;
  Buffer: TRecordBuffer;
  I: Integer;
begin
  if FRecordCount > 0 then
    Before := GetBookmark;
  if not DoAppend then
  begin
    if FRecordCount > 0 then
    begin
      Buffer := FBuffers[FBufferCount];
      for I := FBufferCount downto FActiveRecord + 1 do
        FBuffers[I] := FBuffers[I - 1];
      FBuffers[FActiveRecord] := Buffer;
    end;
  end
  else if FRecordCount = FBufferCount then
    ShiftBuffersBackward
  else if FRecordCount > 0 then
    Inc(FActiveRecord);
  InitRecord(FBuffers[FActiveRecord]);
  CursorPosChanged;
  if FRecordCount = 0 then
    SetBookmarkFlag(ActiveBuffer, bfEOF)
  else
  begin
    FBOF := False;
    if Length(Before) > 0 then
      SetBookmarkData(ActiveBuffer, Pointer(Before));
  end;
  InternalInsert;
  if FRecordCount < FBufferCount then
    Inc(FRecordCount);
end;

procedure TDataSet.DoInsertAppend(DoAppend: Boolean);
begin
  CheckBrowseMode;
  if not CanModify then
    DatabaseError(SDatasetReadOnly, Self);
  DoBeforeInsert;
  DoBeforeScroll;
  if DoAppend then
  begin
    ClearBuffers;
    InternalLast;
    GetPriorRecords;
    if FRecordCount > 0 then
      FActiveRecord := FRecordCount - 1;
  end;
  InsertBuffer(DoAppend);
  if DoAppend then
  begin
    SetBookmarkFlag(ActiveBuffer, bfEOF);
    FBOF := False;
    FEOF := True;
  end;
  SetState(dsInsert);
  try
    DoOnNewRecord;
  except
    SetCurrentRecord(FActiveRecord);
    Resync([]);
    raise;
  end;
  FModified := False;
  DataEvent(deDataSetChange, 0);
  DoAfterInsert;
  DoAfterScroll;
end;

procedure TDataSet.Append;
begin
  DoInsertAppend(True);
end;

procedure TDataSet.Insert;
begin
  DoInsertAppend(False);
end;

procedure TDataSet.DoInsertAppendRecord(const Values: array of const; DoAppend: Boolean);
begin
  if Length(Values) > FieldCount then
    DatabaseError(STooManyFields, Self);
  DoInsertAppend(DoAppend);
  SetFields(Values);
  Post;
end;

procedure TDataSet.AppendRecord(const Values: array of const);
begin
  DoInsertAppendRecord(Values, True);
end;

procedure TDataSet.InsertRecord(const Values: array of const);
begin
  DoInsertAppendRecord(Values, False);
end;

procedure TDataSet.ClearFields;
begin
  if not (FState in dsEditModes) then
    DatabaseError(SNotEditing, Self);
  DataEvent(deCheckBrowseMode, 0);
  FreeFieldBuffers;
  InternalInitRecord(ActiveBuffer);
  if FState <> dsSetKey then
    GetCalcFields(ActiveBuffer);
  DataEvent(deRecordChange, 0);
end;

procedure TDataSet.UpdateRecord;
begin
  if not (FState in dsEditModes) then
    DatabaseErrorFmt(SNotEditing, [Name], Self);
  DataEvent(deUpdateRecord, 0);
end;

procedure TDataSet.Post;
begin
  UpdateRecord;
  if FState = dsSetKey then
    Exit;
  DataEvent(deCheckBrowseMode, 0);
  DoBeforePost;
  if not TryDoing(InternalPost, FOnPostError) then
    Exit;
  CursorPosChanged;
  FreeFieldBuffers;
  SetState(dsBrowse);
  Resync([]);
  DoAfterPost;
end;

procedure TDataSet.Cancel;
begin
  if not (FState in [dsEdit, dsInsert]) then
    Exit;
  DataEvent(deCheckBrowseMode, 0);
  DoBeforeCancel;
  UpdateCursorPos;
  InternalCancel;
  FreeFieldBuffers;
  if (FState = dsInsert) and (FRecordCount = 1) then
  begin
    { it was the only one }
    FBOF := True;
    FEOF := True;
    FRecordCount := 0;
    InitRecord(ActiveBuffer);
    SetState(dsBrowse);
    DataEvent(deDataSetChange, 0);
  end
  else
  begin
    SetState(dsBrowse);
    SetCurrentRecord(FActiveRecord);
    Resync([]);
  end;
  DoAfterCancel;
end;

procedure TDataSet.Delete;
begin
  if not CanModify then
    DatabaseError(SDatasetReadOnly, Self);
  if IsEmpty then
    DatabaseError(SDatasetEmpty, Self);
  if FState = dsInsert then
  begin
    Cancel;
    Exit;
  end;
  DataEvent(deCheckBrowseMode, 0);
  DoBeforeDelete;
  DoBeforeScroll;
  if not TryDoing(InternalDelete, FOnDeleteError) then
    Exit;
  FreeFieldBuffers;
  SetState(dsBrowse);
  SetCurrentRecord(FActiveRecord);
  Resync([]);
  DoAfterDelete;
  DoAfterScroll;
end;

{ --- as a component --- }

procedure TDataSet.GetChildren(Proc: TGetChildProc; Root: TComponent);
var
  I: Integer;
begin
  for I := 0 to FFieldList.Count - 1 do
    if FFieldList[I].Owner = Root then
      Proc(FFieldList[I]);
  if FAggFields <> nil then
    for I := 0 to FAggFields.Count - 1 do
      if FAggFields[I].Owner = Root then
        Proc(FAggFields[I]);
end;

procedure TDataSet.SetChildOrder(Component: TComponent; Order: LongInt);
begin
  if FFieldList.IndexOf(Component as TField) >= 0 then
    TField(Component).Index := Order;
end;

{ in a designer the fields named after the dataset go along }
procedure TDataSet.SetName(const Value: TComponentName);
var
  I: Integer;
  OldName: string;
  Field: TField;
begin
  if Name = Value then
    Exit;
  OldName := Name;
  inherited SetName(Value);
  if not (csDesigning in ComponentState) then
    Exit;
  for I := 0 to FFieldList.Count - 1 do
  begin
    Field := FFieldList[I];
    if (Field.Name = OldName + Field.FFieldName) and
      ((Owner = nil) or (Owner.FindComponent(Value + Field.FFieldName) = nil)) then
      Field.Name := Value + Field.FFieldName;
  end;
end;

{ Those of IndexDefs with one of IndexTypes (all for []) whose fields are there }
function TDataSet.GetIndexDefs(IndexDefs: TIndexDefs; IndexTypes: TIndexOptions): TIndexDefs;
var
  I, P: Integer;
  Keep: Boolean;
begin
  IndexDefs.Update;
  Result := TIndexDefs.Create(Self);
  Result.Assign(IndexDefs);
  for I := Result.Count - 1 downto 0 do
  begin
    Keep := (IndexTypes * Result[I].Options <> []) or (IndexTypes = []) and (Result[I].Options = []);
    P := 1;
    while Keep and (P <= Length(Result[I].Fields)) do
      Keep := FindField(ExtractFieldName(Result[I].Fields, P)) <> nil;
    if not Keep then
      Result.Delete(I);
  end;
end;

{ --- IProviderSupport's, for descendants --- }

procedure TDataSet.NoProvider;
begin
  DatabaseError('Provider support not available', Self);
end;

procedure TDataSet.PSEndTransaction(Commit: Boolean);
begin
end;

procedure TDataSet.PSExecute;
begin
  NoProvider;
end;

function TDataSet.PSExecuteStatement(const ASQL: string; AParams: TParams; ResultSet: Pointer = nil): Integer;
begin
  Result := 0;
  NoProvider;
end;

procedure TDataSet.PSGetAttributes(List: TList);
begin
  NoProvider;
end;

function TDataSet.PSGetCommandText: string;
begin
  Result := '';
  NoProvider;
end;

function TDataSet.PSGetCommandType: TPSCommandType;
begin
  Result := ctUnknown;
  NoProvider;
end;

function TDataSet.PSGetDefaultOrder: TIndexDef;
begin
  Result := nil;
end;

function TDataSet.PSGetIndexDefs(IndexTypes: TIndexOptions = [ixPrimary..ixNonMaintained]): TIndexDefs;
begin
  Result := nil;
  NoProvider;
end;

function TDataSet.PSGetKeyFields: string;
begin
  Result := '';
end;

function TDataSet.PSGetParams: TParams;
begin
  Result := nil;
end;

function TDataSet.PSGetQuoteChar: string;
begin
  Result := '';
end;

function TDataSet.PSGetTableName: string;
begin
  Result := '';
end;

function TDataSet.PSGetUpdateException(E: Exception; Prev: EUpdateError): EUpdateError;
var
  PrevCode: Integer;
begin
  PrevCode := 0;
  if Prev <> nil then
    PrevCode := Prev.ErrorCode;
  Result := EUpdateError.Create(E.Message, '', 0, PrevCode, E);
end;

function TDataSet.PSInTransaction: Boolean;
begin
  Result := False;
end;

function TDataSet.PSIsSQLBased: Boolean;
begin
  Result := False;
end;

function TDataSet.PSIsSQLSupported: Boolean;
begin
  Result := False;
end;

procedure TDataSet.PSReset;
begin
end;

procedure TDataSet.PSSetCommandText(const CommandText: string);
begin
  NoProvider;
end;

procedure TDataSet.PSSetParams(AParams: TParams);
begin
  NoProvider;
end;

procedure TDataSet.PSStartTransaction;
begin
end;

function TDataSet.PSUpdateRecord(UpdateKind: TUpdateKind; Delta: TDataSet): Boolean;
begin
  Result := False;
end;

{ --- for R in DataSet --- }

constructor TDataSetEnumerator.Create(ADataSet: TDataSet);
begin
  inherited Create;
  FDataSet := ADataSet;
  FBOF := True;
  FDataSet.First;
end;

function TDataSetEnumerator.GetCurrent: TFields;
begin
  Result := FDataSet.Fields;
end;

function TDataSetEnumerator.MoveNext: Boolean;
begin
  if FBOF then
    FBOF := False
  else
    FDataSet.Next;
  Result := not FDataSet.EOF;
end;
