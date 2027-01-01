{ BufDataset: opening, closing, files and the properties }

constructor TCustomBufDataset.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FStore := TBufStore.Create(Self);
  FEditBlobs := TFPList.Create;
  FMaxIndexesCount := 2;
  FPacketRecords := 10;
  BookmarkSize := SizeOf(TBufBookmark);
end;

destructor TCustomBufDataset.Destroy;
begin
  Close;
  FCurrentIndex := nil;
  FreeAndNil(FStore);
  FreeAndNil(FEditBlobs);
  FreeAndNil(FPacketParams);
  inherited Destroy;
end;

{ --- opening and closing --- }

function TCustomBufDataset.LoadsFile: Boolean;
begin
  Result := FFileName <> '';
end;

procedure TCustomBufDataset.InternalInitFieldDefs;
begin
  if not LoadsFile then
    Exit;
  LoadFieldDefsFromFile;
  FreeAndNil(FPacketReader);
  FreeAndNil(FFileStream);
end;

procedure TCustomBufDataset.InternalOpen;
var
  I: Integer;
begin
  if not FCloned and ((FPacketReader <> nil) or LoadsFile) then
    LoadFieldDefsFromFile;
  if (Fields.Count = 0) or (FieldDefs.Count = 0) then
    DatabaseError(SErrNoDataset);
  FAutoIncField := nil;
  if FStore.AutoIncValue > -1 then
    for I := Fields.Count - 1 downto 0 do
      if Fields[I] is TAutoIncField then
        FAutoIncField := TAutoIncField(Fields[I]);
  InitDefaultIndexes;
  if FCloned then
  begin
    FPlace := bpBefore;
    FCursor := nil;
    FOpen := True;
    ParseFilter(Filter);
    if FIndexName <> '' then
      FCurrentIndex := FStore.Indexes.Find(FIndexName) as TBufDatasetIndex
    else if FIndexFieldNames <> '' then
    begin
      SetUpCustomIndex;
      FCurrentIndex := CustomIndex;
    end;
    if not FCurrentIndex.FReady then
      BuildIndex(FCurrentIndex);
    Exit;
  end;
  if FIndexName <> '' then
    FCurrentIndex := FStore.Indexes.Find(FIndexName) as TBufDatasetIndex
  else if FIndexFieldNames <> '' then
  begin
    SetUpCustomIndex;
    FCurrentIndex := CustomIndex;
    FPacketRecords := -1;
  end;
  CalcRecordSize;
  FStore.Count := 0;
  FStore.MoreSlots := 0;
  FStore.AllFetched := False;
  FPlace := bpBefore;
  FCursor := nil;
  FOpen := True;
  ParseFilter(Filter);
  if FPacketReader <> nil then
    LoadRecordsFromFile;
end;

procedure TCustomBufDataset.InternalClose;
var
  Rec, Next: PBufRecord;
  U: TBufUpdate;
  Index: TBufDatasetIndex;
  I: Integer;
begin
  FreeKeys;
  FStatusFilter := [];
  FStatusIndex := nil;
  FStatusOrder := nil;
  FSeenIndex := nil;
  FReadFromFile := False;
  FCursor := nil;
  FPlace := bpBefore;
  FreeAndNil(FParser);
  if FStore.Views.Count > 1 then
  begin
    { the others keep the records }
    FOpen := False;
    FEditBlobs.Clear;
    LeaveStore;
    FCloned := False;
    Exit;
  end;
  ClearUndo(nil);
  if FStore.DefaultIndex <> nil then
  begin
    Rec := FStore.DefaultIndex.FFirst;
    while Rec <> nil do
    begin
      Next := LinkOf(Rec, FStore.DefaultIndex)^.Next;
      FreeRecord(Rec);
      Rec := Next;
    end;
  end;
  FOpen := False;
  FStore.Count := 0;
  for I := 0 to FStore.Updates.Count - 1 do
  begin
    U := TBufUpdate(FStore.Updates[I]);
    if U.Kind = ukDelete then
      FreeRecord(U.Rec);
    FreeRecordBuffer(U.OldValues);
    U.Free;
  end;
  FStore.Updates.Clear;
  FEditBlobs.Clear;
  FreeAllBlobs;
  if FStore.AutoIncValue > -1 then
    FStore.AutoIncValue := 1;
  for I := FStore.Indexes.Count - 1 downto 0 do
  begin
    Index := FStore.Indexes.BufIndexDefs[I];
    Index.FFirst := nil;
    Index.FLast := nil;
    Index.FReady := False;
    Index.FList := nil;
    Index.FListed := False;
    { a clone that was the last one: the indexes were another's }
    if (Index.FKind <> itNormal) or FCloned or Index.FDiscardOnClose and not FRefreshing then
      Index.Free;
  end;
  FCloned := False;
  if (FCurrentIndex <> nil) and (FStore.Indexes.IndexOf(FCurrentIndex.Name) < 0) then
    FCurrentIndex := nil;
end;

procedure TCustomBufDataset.FreeAllBlobs;
var
  B: PBlobBuffer;
begin
  while FStore.Blobs.Count > 0 do
  begin
    B := PBlobBuffer(FStore.Blobs[FStore.Blobs.Count - 1]);
    FreeBlobBuffer(B);
  end;
end;

{ Fields that CreateDataset or CloneCursor made go again; with a client dataset's ways those of a file too }
procedure TCustomBufDataset.CloseCursor;
begin
  inherited CloseCursor;
  if not (FMadeFields or FClientRules and DefaultFields) then
    Exit;
  FMadeFields := False;
  Fields.Clear;
end;

procedure TCustomBufDataset.DoBeforeClose;
begin
  inherited DoBeforeClose;
  if (FFileName <> '') and not FCloned then
    SaveOnClose;
end;

procedure TCustomBufDataset.SaveOnClose;
begin
  SaveToFile(FFileName, dfDefault);
end;

function TCustomBufDataset.GetPacketParams: TStrings;
begin
  if FPacketParams = nil then
    FPacketParams := TStringList.Create;
  Result := FPacketParams;
end;

procedure TCustomBufDataset.BeforeRefreshOpenCursor;
begin
end;

procedure TCustomBufDataset.InternalRefresh;
var
  Default: Boolean;
begin
  if FStore.Updates.Count > 0 then
    DatabaseError(SErrApplyUpdBeforeRefresh, Self);
  FRefreshing := True;
  try
    Default := DefaultFields;
    SetDefaultFields(False);
    FreeFieldBuffers;
    ClearBuffers;
    InternalClose;
    BeforeRefreshOpenCursor;
    InternalOpen;
    SetDefaultFields(Default);
  finally
    FRefreshing := False;
  end;
end;

procedure TCustomBufDataset.DataEvent(Event: TDataEvent; Info: PtrInt);
begin
  if Event = deUpdateState then
    FSavedState := State;
  inherited DataEvent(Event, Info);
end;

procedure TCustomBufDataset.CreateDataset;
var
  Saved: TFileName;
begin
  CheckInactive;
  if (Fields.Count = 0) or (FieldDefs.Count = 0) then
    if FieldDefs.Count > 0 then
    begin
      CreateFields;
      FMadeFields := FClientRules;
    end
    else if Fields.Count > 0 then
    begin
      InitFieldDefsFromFields;
      BindFields(True);
    end
    else
      raise Exception.Create(SErrNoFieldsDefined)
  else
    BindFields(True);
  if FStore.AutoIncValue < 0 then
    FStore.AutoIncValue := 1;
  Saved := FFileName;
  FFileName := '';
  try
    Open;
  finally
    FFileName := Saved;
  end;
end;

procedure TCustomBufDataset.Clear;
begin
  Close;
  FieldDefs.Clear;
  Fields.Clear;
end;

{ --- properties --- }

procedure TCustomBufDataset.SetPacketRecords(AValue: Integer);
begin
  if (AValue <> -1) and (AValue <= 0) then
    DatabaseError(SInvPacketRecordsValue);
  if (AValue <> -1) and (IndexFieldNames <> '') then
    DatabaseError(SInvPacketRecordsValueFieldNames);
  if (AValue = -1) and UniDirectional then
    DatabaseError(SInvPacketRecordsValueUniDirectional);
  FPacketRecords := AValue;
end;

function TCustomBufDataset.GetBufUniDirectional: Boolean;
begin
  Result := IsUniDirectional;
end;

procedure TCustomBufDataset.SetBufUniDirectional(const AValue: Boolean);
begin
  CheckInactive;
  if AValue = IsUniDirectional then
    Exit;
  SetUniDirectional(AValue);
  ClearIndexes;
  FPacketRecords := 1;
end;

procedure TCustomBufDataset.SetReadOnly(AValue: Boolean);
begin
  FReadOnly := AValue;
end;

function TCustomBufDataset.GetCanModify: Boolean;
begin
  Result := not (UniDirectional or ReadOnly);
end;

{ --- another dataset's records --- }

procedure CopyField(Source, Dest: TField);
var
  S: TMemoryStream;
begin
  if Source.IsNull then
    Exit;
  case Dest.DataType of
    ftBoolean: Dest.AsBoolean := Source.AsBoolean;
    ftFloat: Dest.AsFloat := Source.AsFloat;
    ftAutoInc, ftSmallint, ftInteger: Dest.AsInteger := Source.AsInteger;
    ftLargeint: Dest.AsLargeInt := Source.AsLargeInt;
    ftDate, ftTime, ftTimeStamp, ftDateTime: Dest.AsDateTime := Source.AsDateTime;
    ftCurrency: Dest.AsCurrency := Source.AsCurrency;
    ftBCD, ftFMTBcd: Dest.AsBCD := Source.AsBCD;
  else
    if not (Dest.DataType in ftBlobTypes) then
    begin
      Dest.AsString := Source.AsString;
      Exit;
    end;
    S := TMemoryStream.Create;
    try
      TBlobField(Source).SaveToStream(S);
      S.Position := 0;
      TBlobField(Dest).LoadFromStream(S);
    finally
      S.Free;
    end;
  end;
end;

procedure CopyRecords(Source: TDataSet; Dest: TCustomBufDataset);
var
  I: Integer;
begin
  Source.First;
  while not Source.EOF do
  begin
    Dest.Append;
    try
      for I := 0 to Dest.FieldDefs.Count - 1 do
        CopyField(Source.FieldByName(Dest.FieldDefs[I].Name), Dest.FieldByName(Dest.FieldDefs[I].Name));
      Dest.Post;
    except
      Dest.Cancel;
      raise;
    end;
    Source.Next;
  end;
end;

procedure TCustomBufDataset.CopyFromDataset(DataSet: TDataSet; CopyData: Boolean);
var
  I: Integer;
  F: TField;
  Mark: TBookmark;
begin
  Close;
  Fields.Clear;
  FieldDefs.Clear;
  for I := 0 to DataSet.FieldCount - 1 do
  begin
    F := DataSet.Fields[I];
    TFieldDef.Create(FieldDefs, F.FieldName, F.DataType, F.Size, F.Required, F.FieldNo);
  end;
  CreateDataset;
  if not CopyData then
    Exit;
  DisableControls;
  DataSet.DisableControls;
  Mark := DataSet.GetBookmark;
  try
    DataSet.Open;
    CopyRecords(DataSet, Self);
  finally
    DataSet.GotoBookmark(Mark);
    DataSet.EnableControls;
    EnableControls;
  end;
end;

{ --- packets --- }

procedure RegisterDatapacketReader(ADatapacketReaderClass: TDatapacketReaderClass; AFormat: TDataPacketFormat);
begin
  SetLength(PacketReaders, Length(PacketReaders) + 1);
  PacketReaders[High(PacketReaders)].ReaderClass := ADatapacketReaderClass;
  PacketReaders[High(PacketReaders)].Format := AFormat;
end;

{ The registered class for the format, and for what is in the stream if there is one }
function FindPacketReader(AStream: TStream; AFormat: TDataPacketFormat): TDatapacketReaderClass;
var
  I: Integer;
  Good: Boolean;
begin
  Result := nil;
  for I := 0 to High(PacketReaders) do
    if (AFormat = dfAny) or (PacketReaders[I].Format = AFormat) then
    begin
      Good := True;
      if AStream <> nil then
      begin
        Good := PacketReaders[I].ReaderClass.RecognizeStream(AStream);
        AStream.Seek(0, soBeginning);
      end;
      if Good then
        Exit(PacketReaders[I].ReaderClass);
    end;
end;

class function TCustomBufDataset.DefaultReadFileFormat: TDataPacketFormat;
begin
  Result := dfAny;
end;

class function TCustomBufDataset.DefaultWriteFileFormat: TDataPacketFormat;
begin
  Result := dfBinary;
end;

class function TCustomBufDataset.DefaultPacketClass: TDatapacketReaderClass;
begin
  Result := TFpcBinaryDatapacketReader;
end;

function TCustomBufDataset.CreateDefaultPacketReader(AStream: TStream): TDataPacketReader;
begin
  Result := DefaultPacketClass.Create(Self, AStream);
end;

function TCustomBufDataset.IsReadFromPacket: Boolean;
begin
  Result := (FPacketReader <> nil) or (FFileName <> '') or FReadFromFile;
end;

function TCustomBufDataset.GetPacketReader(const Format: TDataPacketFormat; const AStream: TStream):
  TDataPacketReader;
var
  F: TDataPacketFormat;
  C: TDatapacketReaderClass;
begin
  F := Format;
  if F = dfDefault then
    F := DefaultReadFileFormat;
  if F = dfDefault then
    Exit(CreateDefaultPacketReader(AStream));
  C := FindPacketReader(AStream, F);
  if C = nil then
  begin
    if not TFpcBinaryDatapacketReader.RecognizeStream(AStream) then
      DatabaseError(SStreamNotRecognised, Self);
    AStream.Seek(0, soBeginning);
    C := TFpcBinaryDatapacketReader;
  end;
  Result := C.Create(Self, AStream);
end;

procedure TCustomBufDataset.LoadFieldDefsFromFile;
begin
  FReadFromFile := True;
  if FPacketReader = nil then
  begin
    FFileStream := TFileStream.Create(FFileName, fmOpenRead);
    FPacketReader := GetPacketReader(dfDefault, FFileStream);
  end;
  FieldDefs.Clear;
  FPacketReader.LoadFieldDefs(FStore.AutoIncValue);
  if DefaultFields then
    CreateFields
  else
    BindFields(True);
end;

{ One record with its changes. Orders has the changes by their order }
procedure TCustomBufDataset.LoadOneRecord(Orders: TFPList);
var
  Row: TRowState;
  Order: Integer;
  U: TBufUpdate;
  Rec: PBufRecord;

  procedure ReadInto(Data: TRecordBuffer);
  begin
    FillChar(Data^, FStore.NullSize, 0);
    FFilterBuffer := Data;
    FPacketReader.RestoreRecord;
  end;

  procedure NewUpdate(Kind: TUpdateKind);
  begin
    U := TBufUpdate.Create;
    U.Kind := Kind;
    U.Order := Order;
    U.Rec := Rec;
    Rec^.Update := U;
    while Orders.Count <= Order do
      Orders.Add(nil);
    Orders[Order] := U;
  end;

  { this record comes after the ones deleted before it }
  procedure SetNextOfDeleted(Before: Integer);
  var
    I: Integer;
    D: TBufUpdate;
  begin
    for I := FStore.Updates.Count - 1 downto 0 do
    begin
      D := TBufUpdate(FStore.Updates[I]);
      if D.Order < Before then
      begin
        D.NextRec := Rec;
        FStore.Updates.Delete(I);
      end;
    end;
  end;

begin
  Row := FPacketReader.GetRecordRowState(Order);
  if (Row <> []) and ((Order < 0) or (Order > $FFFFFF)) then
    DatabaseError(SStreamNotRecognised, Self);
  Rec := NewRecord;
  U := nil;
  if rsvDeleted in Row then
  begin
    { FStore.Updates: the deleted ones whose next record hasn't come yet }
    SetNextOfDeleted(Order);
    NewUpdate(ukDelete);
    ReadInto(DataOf(Rec));
    U.OldValues := CopyOfData(DataOf(Rec));
    FStore.Updates.Add(U);
    Exit;
  end;
  LinkBefore(FStore.DefaultIndex, Rec, nil);
  Inc(FStore.Count);
  SetNextOfDeleted(MaxInt);
  if rsvOriginal in Row then
  begin
    NewUpdate(ukModify);
    ReadInto(DataOf(Rec));
    U.OldValues := CopyOfData(DataOf(Rec));
    FPacketReader.GotoNextRecord;
    if not FPacketReader.GetCurrentRecord then
      DatabaseError(SStreamNotRecognised, Self);
    Row := FPacketReader.GetRecordRowState(Order);
    if not (rsvUpdated in Row) then
      DatabaseError(SStreamNotRecognised, Self);
    InternalInitRecord(DataOf(Rec));
  end
  else if rsvInserted in Row then
    NewUpdate(ukInsert);
  ReadInto(DataOf(Rec));
  Rec^.Status := FPacketReader.GetRowStatus;
end;

procedure TCustomBufDataset.LoadRecordsFromFile;
var
  Saved: TDataSetState;
  Orders: TFPList;
  I: Integer;
begin
  CheckBiDirectional;
  FPacketReader.InitLoadRecords;
  Orders := TFPList.Create;
  Saved := SetTempState(dsFilter);
  try
    while FPacketReader.GetCurrentRecord do
    begin
      LoadOneRecord(Orders);
      FPacketReader.GotoNextRecord;
    end;
  finally
    RestoreState(Saved);
    FStore.Updates.Clear;
    for I := 0 to Orders.Count - 1 do
      if Orders[I] <> nil then
        FStore.Updates.Add(Orders[I]);
    Orders.Free;
  end;
  FStore.AllFetched := True;
  if FFileStream <> nil then
  begin
    FreeAndNil(FFileStream);
    FreeAndNil(FPacketReader);
  end;
  BuildIndexes;
end;

procedure TCustomBufDataset.SetDatasetPacket(AReader: TDataPacketReader);
begin
  FPacketReader := AReader;
  try
    Open;
  finally
    FPacketReader := nil;
  end;
end;

procedure TCustomBufDataset.StoreData(Data: TRecordBuffer; State: TRowState; Order: Integer);
begin
  FFilterBuffer := Data;
  FPacketReader.StoreRecord(State, Order);
end;

{ The deleted records from U on, each after those that were deleted when it was the next one }
procedure TCustomBufDataset.StoreDeleted(U: TBufUpdate);
begin
  while U <> nil do
  begin
    StoreDeleted(U.Rec^.Deleted);
    if U.OldValues <> nil then
      StoreData(U.OldValues, [rsvDeleted], U.Order);
    U := U.Chain;
  end;
end;

procedure TCustomBufDataset.StoreRecordOf(Rec: PBufRecord);
var
  U: TBufUpdate;
begin
  StoreDeleted(Rec^.Deleted);
  U := Pending(Rec);
  if U = nil then
    StoreData(DataOf(Rec), [], 0)
  else if U.Kind = ukInsert then
    StoreData(DataOf(Rec), [rsvInserted], U.Order)
  else
  begin
    StoreData(U.OldValues, [rsvOriginal], U.Order);
    StoreData(DataOf(Rec), [rsvUpdated], U.Order);
  end;
end;

{ The deleted records into lists: one at each record that they were before, the last change first; the
  result has those that were at the end }
function TCustomBufDataset.ChainDeleted: TBufUpdate;
var
  I: Integer;
  U: TBufUpdate;
  Next: PBufRecord;
begin
  Result := nil;
  for I := 0 to FStore.Updates.Count - 1 do
  begin
    U := TBufUpdate(FStore.Updates[I]);
    U.Order := I;
    if U.Applied or (U.Kind <> ukDelete) then
      Continue;
    Next := U.NextRec;
    while (Next <> nil) and (Next^.Update <> nil) and Next^.Update.Applied do
      Next := Next^.Update.NextRec;
    if Next = nil then
    begin
      U.Chain := Result;
      Result := U;
    end
    else
    begin
      U.Chain := Next^.Deleted;
      Next^.Deleted := U;
    end;
  end;
end;

procedure TCustomBufDataset.GetDatasetPacket(AWriter: TDataPacketReader);
var
  Saved: TDataSetState;
  Rec: PBufRecord;
  AtEnd: TBufUpdate;
  Index: TBufDatasetIndex;
  I: Integer;
begin
  FetchAll;
  Index := FCurrentIndex;
  if FClientRules then
    Index := FStore.DefaultIndex;
  FPacketReader := AWriter;
  AtEnd := ChainDeleted;
  Saved := SetTempState(dsFilter);
  try
    AWriter.StoreFieldDefs(FStore.AutoIncValue);
    Rec := Index.FFirst;
    while Rec <> nil do
    begin
      StoreRecordOf(Rec);
      Rec := LinkOf(Rec, Index)^.Next;
    end;
    StoreDeleted(AtEnd);
    AWriter.FinalizeStoreRecords;
  finally
    RestoreState(Saved);
    FPacketReader := nil;
    for I := 0 to FStore.Updates.Count - 1 do
      if (TBufUpdate(FStore.Updates[I]).Kind = ukDelete) and (TBufUpdate(FStore.Updates[I]).NextRec <> nil) then
        TBufUpdate(FStore.Updates[I]).NextRec^.Deleted := nil;
  end;
end;

procedure TCustomBufDataset.GetDeltaPacket(AWriter: TDataPacketReader);
var
  Saved: TDataSetState;
  U: TBufUpdate;
  I: Integer;
begin
  FPacketReader := AWriter;
  Saved := SetTempState(dsFilter);
  try
    AWriter.StoreFieldDefs(-1);
    for I := 0 to FStore.Updates.Count - 1 do
    begin
      U := TBufUpdate(FStore.Updates[I]);
      if U.Applied then
        Continue;
      case U.Kind of
        ukInsert: StoreData(DataOf(U.Rec), [rsvInserted], I);
        ukModify:
          begin
            StoreData(U.OldValues, [rsvOriginal], I);
            StoreData(DataOf(U.Rec), [rsvUpdated], I);
          end;
      else
        if U.OldValues <> nil then
          StoreData(U.OldValues, [rsvDeleted], I);
      end;
    end;
    AWriter.FinalizeStoreRecords;
  finally
    RestoreState(Saved);
    FPacketReader := nil;
  end;
end;

procedure TCustomBufDataset.LoadFromStream(AStream: TStream; Format: TDataPacketFormat);
var
  Reader: TDataPacketReader;
begin
  CheckBiDirectional;
  Reader := GetPacketReader(Format, AStream);
  try
    SetDatasetPacket(Reader);
  finally
    Reader.Free;
  end;
end;

procedure TCustomBufDataset.SaveToStream(AStream: TStream; Format: TDataPacketFormat);
var
  Writer: TDataPacketReader;
  C: TDatapacketReaderClass;
begin
  CheckBiDirectional;
  if Format = dfDefault then
    Format := DefaultWriteFileFormat;
  if Format = dfDefault then
    Writer := CreateDefaultPacketReader(AStream)
  else
  begin
    C := FindPacketReader(nil, Format);
    if (C = nil) and (Format = dfBinary) then
      C := TFpcBinaryDatapacketReader;
    if C = nil then
      DatabaseError(SNoReaderClassRegistered, Self);
    Writer := C.Create(Self, AStream);
  end;
  try
    GetDatasetPacket(Writer);
  finally
    Writer.Free;
  end;
end;

procedure TCustomBufDataset.LoadFromFile(AFileName: string; Format: TDataPacketFormat);
var
  S: TFileStream;
begin
  if AFileName = '' then
    AFileName := FFileName;
  S := TFileStream.Create(AFileName, fmOpenRead);
  try
    LoadFromStream(S, Format);
  finally
    S.Free;
  end;
end;

procedure TCustomBufDataset.SaveToFile(AFileName: string; Format: TDataPacketFormat);
var
  S: TFileStream;
begin
  if AFileName = '' then
    AFileName := FFileName;
  S := TFileStream.Create(AFileName, fmCreate);
  try
    SaveToStream(S, Format);
  finally
    S.Free;
  end;
end;

{ --- the readers --- }

constructor TDataPacketReader.Create(ADataSet: TCustomBufDataset; AStream: TStream);
begin
  inherited Create;
  FDataSet := ADataSet;
  FStream := AStream;
end;

function TDataPacketReader.GetRowStatus: TUpdateStatus;
begin
  Result := usUnmodified;
end;

class function TDataPacketReader.RowStateToByte(const ARowState: TRowState): Byte;
var
  V: TRowStateValue;
begin
  Result := 0;
  for V := rsvOriginal to rsvUpdated do
    if V in ARowState then
      Result := Result or 1 shl Ord(V);
end;

class function TDataPacketReader.ByteToRowState(const AByte: Byte): TRowState;
var
  V: TRowStateValue;
begin
  Result := [];
  for V := rsvOriginal to rsvUpdated do
    if AByte and (1 shl Ord(V)) <> 0 then
      Include(Result, V);
end;

procedure TDataPacketReader.RestoreBlobField(AField: TField; ASource: Pointer; ASize: Integer);
var
  F: TBufBlobField;
begin
  FillChar(F, SizeOf(F), 0);
  F.BlobBuffer := FDataSet.GetNewBlobBuffer;
  F.BlobBuffer^.Size := ASize;
  if ASize > 0 then
  begin
    ReAllocMem(F.BlobBuffer^.Buffer, ASize);
    Move(ASource^, F.BlobBuffer^.Buffer^, ASize);
  end;
  AField.SetData(@F);
end;

{ Free Pascal's binary format 2.0: BinBufDataSet, the version, the fields, the records }
const
  BinaryName = 'BinBufDataSet';
  TextTypes = [ftString, ftFixedChar, ftWideString, ftFixedWideChar];

constructor TFpcBinaryDatapacketReader.Create(ADataSet: TCustomBufDataset; AStream: TStream);
begin
  inherited Create(ADataSet, AStream);
  FVersion := 20;
end;

class function TFpcBinaryDatapacketReader.RecognizeStream(AStream: TStream): Boolean;
var
  Buf: array[1..14] of AnsiChar;
begin
  Result := (AStream.Read(Buf, 14) = 14) and (Copy(string(Buf), 1, 13) = BinaryName) and (Ord(Buf[14]) = 20);
end;

procedure TFpcBinaryDatapacketReader.LoadFieldDefs(var AnAutoIncValue: Integer);
var
  I, N: Integer;
  Def: TFieldDef;
begin
  if not RecognizeStream(FStream) then
    DatabaseError(SStreamNotRecognised, FDataSet);
  FDataSet.FieldDefs.Clear;
  N := FStream.ReadWord;
  for I := 1 to N do
  begin
    Def := FDataSet.FieldDefs.AddFieldDef;
    Def.Name := FStream.ReadAnsiString;
    Def.DisplayName := FStream.ReadAnsiString;
    Def.Size := FStream.ReadWord;
    Def.DataType := TFieldType(FStream.ReadWord);
    if FStream.ReadByte = 1 then
      Def.Attributes := Def.Attributes + [faReadOnly];
  end;
  AnAutoIncValue := LongInt(FStream.ReadDWord);
  SetLength(FNullBits, (N + 7) div 8);
end;

procedure TFpcBinaryDatapacketReader.StoreFieldDefs(AnAutoIncValue: Integer);
var
  I: Integer;
  Name: string;
  Def: TFieldDef;
begin
  Name := BinaryName;
  FStream.WriteBuffer(Name[1], Length(Name));
  FStream.WriteByte(FVersion);
  FStream.WriteWord(FDataSet.FieldDefs.Count);
  for I := 0 to FDataSet.FieldDefs.Count - 1 do
  begin
    Def := FDataSet.FieldDefs[I];
    FStream.WriteAnsiString(Def.Name);
    FStream.WriteAnsiString(Def.DisplayName);
    FStream.WriteWord(Def.Size);
    FStream.WriteWord(Ord(Def.DataType));
    FStream.WriteByte(Ord(faReadOnly in Def.Attributes));
  end;
  FStream.WriteDWord(LongWord(AnAutoIncValue));
  SetLength(FNullBits, (FDataSet.FieldDefs.Count + 7) div 8);
end;

procedure TFpcBinaryDatapacketReader.InitLoadRecords;
begin
end;

function TFpcBinaryDatapacketReader.GetCurrentRecord: Boolean;
var
  B: Byte;
begin
  Result := (FStream.Read(B, 1) = 1) and (B = $FE);
end;

function TFpcBinaryDatapacketReader.GetRecordRowState(out AUpdOrder: Integer): TRowState;
begin
  Result := ByteToRowState(FStream.ReadByte);
  AUpdOrder := 0;
  if Result <> [] then
    AUpdOrder := LongInt(FStream.ReadDWord);
end;

procedure TFpcBinaryDatapacketReader.GotoNextRecord;
begin
end;

procedure TFpcBinaryDatapacketReader.ReadField(AField: TField);
var
  B: TBytes;
  L: Integer;
  C: Currency;
begin
  if AField.DataType in TextTypes then
  begin
    AField.AsString := FStream.ReadAnsiString;
    Exit;
  end;
  if AField.DataType = ftBCD then
  begin
    { there it is a whole number of 1/10000 }
    C := Int64(FStream.ReadQWord) / 10000;
    AField.SetData(@C, False);
    Exit;
  end;
  if AField.DataType in ftBlobTypes + [ftBytes, ftVarBytes] then
  begin
    L := LongInt(FStream.ReadDWord);
    if (L < 0) or (L > FStream.Size - FStream.Position) then
      DatabaseError(SStreamNotRecognised, FDataSet);
  end
  else
    L := AField.DataSize;
  { one byte more: there is something to point to }
  SetLength(B, L + 1);
  FStream.ReadBuffer(B[0], L);
  if AField.IsBlob then
    RestoreBlobField(AField, @B[0], L)
  else
  begin
    if Length(B) < AField.DataSize then
      SetLength(B, AField.DataSize);
    AField.SetData(@B[0], False);
  end;
end;

procedure TFpcBinaryDatapacketReader.WriteField(AField: TField);
var
  B: TBytes;
begin
  if AField.DataType in TextTypes then
    FStream.WriteAnsiString(AField.AsString)
  else if AField.DataType = ftBCD then
    FStream.WriteQWord(QWord(Round(AField.AsCurrency * 10000)))
  else
  begin
    B := AField.AsBytes;
    if AField.DataType in ftBlobTypes + [ftBytes, ftVarBytes] then
      FStream.WriteDWord(Length(B));
    if Length(B) > 0 then
      FStream.WriteBuffer(B[0], Length(B));
  end;
end;

procedure TFpcBinaryDatapacketReader.RestoreRecord;
var
  I: Integer;
  F: TField;
begin
  FStream.ReadBuffer(FNullBits[0], Length(FNullBits));
  for I := 0 to FDataSet.FieldDefs.Count - 1 do
  begin
    F := FDataSet.Fields.FieldByNumber(FDataSet.FieldDefs[I].FieldNo);
    if F = nil then
      Continue;
    if FNullBits[I div 8] and (1 shl (I mod 8)) <> 0 then
      F.SetData(nil)
    else
      ReadField(F);
  end;
end;

procedure TFpcBinaryDatapacketReader.StoreRecord(ARowState: TRowState; AUpdOrder: Integer);
var
  I: Integer;
  F: TField;
begin
  FStream.WriteByte($FE);
  FStream.WriteByte(RowStateToByte(ARowState));
  if ARowState <> [] then
    FStream.WriteDWord(LongWord(AUpdOrder));
  for I := 0 to High(FNullBits) do
    FNullBits[I] := 0;
  for I := 0 to FDataSet.FieldDefs.Count - 1 do
  begin
    F := FDataSet.Fields.FieldByNumber(FDataSet.FieldDefs[I].FieldNo);
    if (F <> nil) and F.IsNull then
      FNullBits[I div 8] := FNullBits[I div 8] or 1 shl (I mod 8);
  end;
  FStream.WriteBuffer(FNullBits[0], Length(FNullBits));
  for I := 0 to FDataSet.FieldDefs.Count - 1 do
  begin
    F := FDataSet.Fields.FieldByNumber(FDataSet.FieldDefs[I].FieldNo);
    if (F <> nil) and not F.IsNull then
      WriteField(F);
  end;
end;

procedure TFpcBinaryDatapacketReader.FinalizeStoreRecords;
begin
end;
