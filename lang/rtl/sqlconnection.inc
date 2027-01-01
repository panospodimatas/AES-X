{ (SQLDB) TSQLConnection }

constructor TSQLConnection.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FSQLFormatSettings := DefaultSQLFormatSettings;
  FFieldNameQuoteChars := DoubleQuotes;
  FLogEvents := LogAllEvents;
  FStatements := TThreadList.Create;
  FStatements.Duplicates := dupIgnore;
end;

destructor TSQLConnection.Destroy;
begin
  { the statements go with the connection }
  Connected := False;
  FreeAndNil(FStatements);
  inherited Destroy;
end;

{ --- connecting --- }

procedure TSQLConnection.DoConnect;
begin
  inherited DoConnect;
  FCodePage := CharSetToCodePage(GetConnectionCharSet);
end;

procedure TSQLConnection.DoInternalConnect;
begin
  if (DatabaseName = '') and not (sqSupportEmptyDatabaseName in FConnOptions) then
    DatabaseError(SErrNoDatabaseName, Self);
end;

procedure TSQLConnection.DoInternalDisconnect;
var
  L: TList;
  I: Integer;
begin
  L := FStatements.LockList;
  try
    for I := 0 to L.Count - 1 do
      TCustomSQLStatement(L[I]).Unprepare;
    L.Clear;
  finally
    FStatements.UnlockList;
  end;
end;

procedure TSQLConnection.MaybeConnect;
begin
  if Connected then
    Exit;
  if scoExplicitConnect in Options then
    DatabaseErrorFmt(SErrImplicitConnect, [Name]);
  Connected := True;
end;

function TSQLConnection.GetConnectionCharSet: string;
begin
  Result := LowerCase(FCharSet);
end;

function TSQLConnection.GetHandle: Pointer;
begin
  Result := nil;
end;

function TSQLConnection.GetPort: Cardinal;
begin
  Result := StrToIntDef(Params.Values['Port'], 0);
end;

procedure TSQLConnection.SetPort(const AValue: Cardinal);
var
  I: Integer;
begin
  I := Params.IndexOfName('Port');
  if AValue <> 0 then
    Params.Values['Port'] := IntToStr(AValue)
  else if I >= 0 then
    Params.Delete(I);
end;

procedure TSQLConnection.CreateDB;
begin
  DatabaseError(SNotSupported);
end;

procedure TSQLConnection.DropDB;
begin
  DatabaseError(SNotSupported);
end;

function TSQLConnection.GetConnectionInfo(InfoType: TConnInfoType): string;
var
  I: TConnInfoType;
begin
  Result := '';
  if InfoType <> citAll then
    Exit;
  for I := citServerType to citClientVersion do
  begin
    if I <> citServerType then
      Result := Result + ',';
    Result := Result + '"' + GetConnectionInfo(I) + '"';
  end;
end;

{ --- its transaction --- }

procedure TSQLConnection.SetTransaction(Value: TSQLTransaction);
begin
  if FTransaction = Value then
    Exit;
  if (FTransaction <> nil) and FTransaction.Active then
    DatabaseError(SErrAssTransaction);
  if Value <> nil then
    Value.Database := Self;
  FTransaction := Value;
  if (Value <> nil) and (Value.Database = nil) then
    Value.Database := Self;
end;

procedure TSQLConnection.StartTransaction;
begin
  if FTransaction = nil then
    DatabaseError(SErrConnTransactionnSet);
  FTransaction.StartTransaction;
end;

procedure TSQLConnection.EndTransaction;
begin
  if FTransaction = nil then
    DatabaseError(SErrConnTransactionnSet);
  FTransaction.EndTransaction;
end;

{ When the connection is closed by force, a transaction ends even if the database says no }
function TSQLConnection.AttemptCommit(Trans: TSQLHandle): Boolean;
begin
  try
    Result := Commit(Trans);
  except
    if not ForcedClose then
      raise;
    Result := True;
  end;
end;

function TSQLConnection.AttemptRollBack(Trans: TSQLHandle): Boolean;
begin
  try
    Result := RollBack(Trans);
  except
    if not ForcedClose then
      raise;
    Result := True;
  end;
end;

function TSQLConnection.StartImplicitTransaction(Trans: TSQLHandle; AParams: string): Boolean;
begin
  Result := False;
end;

{ --- statements --- }

function TSQLConnection.StrToStatementType(S: string): TStatementType;
var
  T: TStatementType;
begin
  Result := stUnknown;
  for T := stSelect to stRollback do
    if SameText(S, StatementTokens[T]) then
      Exit(T);
end;

procedure TSQLConnection.ExecuteDirect(SQL: string);
begin
  ExecuteDirect(SQL, FTransaction);
end;

procedure TSQLConnection.ExecuteDirect(SQL: string; ATransaction: TSQLTransaction);
var
  C: TSQLCursor;
begin
  if ATransaction = nil then
    DatabaseError(SErrTransactionnSet);
  if not Connected then
    Open;
  ATransaction.MaybeStartTransaction;
  SQL := TrimRight(SQL);
  if SQL = '' then
    DatabaseError(SErrNoStatement);
  C := AllocateCursorHandle;
  try
    C.FStatementType := stUnknown;
    Log(detPrepare, SQL);
    PrepareStatement(C, ATransaction, SQL, nil);
    try
      Log(detExecute, SQL);
      Execute(C, ATransaction, nil);
    finally
      UnPrepareStatement(C);
    end;
  finally
    DeAllocateCursorHandle(C);
  end;
end;

function TSQLConnection.RowsAffected(Cursor: TSQLCursor): TRowsCount;
begin
  Result := -1;
end;

procedure TSQLConnection.FreeFldBuffers(Cursor: TSQLCursor);
begin
end;

{ ASize is in bytes when AByteSize, a character's four at most }
function TSQLConnection.AddFieldDef(AFieldDefs: TFieldDefs; AFieldNo: LongInt; const AName: string;
  ADataType: TFieldType; ASize, APrecision: Integer; AByteSize, ARequired, AReadOnly: Boolean): TFieldDef;
var
  CP: TSystemCodePage;
begin
  CP := 0;
  if ADataType in [ftString, ftFixedChar, ftMemo] then
  begin
    CP := FCodePage;
    if AByteSize and (CP = CP_UTF8) then
      ASize := ASize div 4;
  end;
  Result := AFieldDefs.Add(AName, ADataType, ASize, APrecision, ARequired, AReadOnly, AFieldNo, CP);
end;

procedure TSQLConnection.RegisterStatement(S: TCustomSQLStatement);
begin
  FStatements.Add(S);
end;

procedure TSQLConnection.UnRegisterStatement(S: TCustomSQLStatement);
begin
  { (nil while the connection is destroyed) }
  if FStatements <> nil then
    FStatements.Remove(S);
end;

{ --- values as SQL --- }

function TSQLConnection.GetAsString(Param: TParam): RawByteString;
begin
  if FCodePage = CP_UTF8 then
    Result := Param.AsUTF8String
  else
    Result := Param.AsAnsiString;
end;

function TSQLConnection.GetAsSQLText(Field: TField): string;
begin
  if (Field = nil) or Field.IsNull then
    Exit('Null');
  case Field.DataType of
    ftString: Result := QuotedStr(Field.AsString);
    ftDate: Result := QuotedStr(FormatDateTime('yyyy-mm-dd', Field.AsDateTime, FSQLFormatSettings));
    ftDateTime:
      Result := QuotedStr(FormatDateTime('yyyy-mm-dd hh:nn:ss.zzz', Field.AsDateTime, FSQLFormatSettings));
    ftTime: Result := QuotedStr(TimeIntervalToString(Field.AsDateTime));
  else
    Result := Field.AsString;
  end;
end;

function TSQLConnection.GetAsSQLText(Param: TParam): string;
begin
  if (Param = nil) or Param.IsNull then
    Exit('Null');
  case Param.DataType of
    ftGuid, ftMemo, ftFixedChar, ftString: Result := QuotedStr(GetAsString(Param));
    ftDate: Result := QuotedStr(FormatDateTime('yyyy-mm-dd', Param.AsDateTime, FSQLFormatSettings));
    ftDateTime:
      Result := QuotedStr(FormatDateTime('yyyy-mm-dd hh:nn:ss.zzz', Param.AsDateTime, FSQLFormatSettings));
    ftTime: Result := QuotedStr(TimeIntervalToString(Param.AsDateTime));
    ftCurrency, ftBCD: Result := CurrToStr(Param.AsCurrency, FSQLFormatSettings);
    ftFloat: Result := FloatToStr(Param.AsFloat, FSQLFormatSettings);
    ftFMTBcd: Result := StringReplace(Param.AsString, FormatSettings.DecimalSeparator,
        FSQLFormatSettings.DecimalSeparator, []);
  else
    Result := Param.AsString;
  end;
end;

{ --- the log --- }

function TSQLConnection.LogEvent(EventType: TDBEventType): Boolean;
begin
  Result := (EventType in FLogEvents) and (Assigned(FOnLog) or Assigned(GlobalDBLogHook));
end;

procedure TSQLConnection.Log(EventType: TDBEventType; const Msg: string);
var
  Who: string;
begin
  if not LogEvent(EventType) then
    Exit;
  if Assigned(FOnLog) then
    FOnLog(Self, EventType, Msg);
  if Assigned(GlobalDBLogHook) then
  begin
    Who := Name;
    if Who = '' then
      Who := ClassName;
    GlobalDBLogHook(Self, EventType, Who + ' : ' + Msg);
  end;
end;

procedure TSQLConnection.LogParams(const AParams: TParams);
var
  I: Integer;
  P: TParam;
  S: string;
begin
  if (AParams = nil) or not LogEvent(detParamValue) then
    Exit;
  for I := 0 to AParams.Count - 1 do
  begin
    P := AParams[I];
    if P.IsNull then
      S := '<NULL>'
    else if (P.DataType in ftBlobTypes) and not (P.DataType in [ftMemo, ftFmtMemo, ftWideMemo]) then
      S := '<BLOB>'
    else
      S := P.AsString;
    Log(detParamValue, Format(SLogParamValue, [P.Name, S]));
  end;
end;

{ --- the database about itself --- }

procedure TSQLConnection.UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string);
begin
end;

function TSQLConnection.GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern: string):
  string;
const
  FromInfo = ' FROM INFORMATION_SCHEMA.';
begin
  case SchemaType of
    stTables: Result := 'SELECT *' + FromInfo + 'TABLES WHERE TABLE_TYPE=''BASE TABLE''';
    stColumns: Result := 'SELECT *' + FromInfo + 'COLUMNS WHERE TABLE_NAME=' + QuotedStr(SchemaObjectName);
    stProcedures: Result := 'SELECT *, ROUTINE_NAME AS PROCEDURE_NAME' + FromInfo + 'ROUTINES';
    stSchemata: Result := 'SELECT *' + FromInfo + 'SCHEMATA';
    stSequences: Result := 'SELECT *' + FromInfo + 'SEQUENCES';
  else
    DatabaseError(SMetadataUnavailable);
  end;
end;

function TSQLConnection.StartStep(ATransaction: TSQLTransaction): Boolean;
begin
  Result := False;
end;

procedure TSQLConnection.EndStep(ATransaction: TSQLTransaction; Failed: Boolean);
begin
end;

function TSQLConnection.CreateCustomQuery(AOwner: TComponent): TCustomSQLQuery;
begin
  Result := TCustomSQLQuery.Create(AOwner);
end;

procedure TSQLConnection.GetDBInfo(const ASchemaType: TSchemaType; const ASchemaObjectName,
  AReturnField: string; AList: TStrings);
var
  Q: TCustomSQLQuery;
begin
  if FTransaction = nil then
    DatabaseError(SErrConnTransactionnSet);
  Q := CreateCustomQuery(nil);
  try
    Q.Transaction := FTransaction;
    Q.Database := Self;
    Q.ParseSQL := False;
    Q.SetSchemaInfo(ASchemaType, ASchemaObjectName, '');
    Q.Open;
    AList.Clear;
    while not Q.EOF do
    begin
      AList.Add(Trim(Q.FieldByName(AReturnField).AsString));
      Q.Next;
    end;
  finally
    Q.Free;
  end;
end;

function TSQLConnection.GetObjectNames(ASchemaType: TSchemaType; AList: TSqlObjectIdentifierList): Integer;
var
  Q: TCustomSQLQuery;
  Schema: TField;
  S: string;
begin
  Result := 0;
  if FTransaction = nil then
    DatabaseError(SErrConnTransactionnSet);
  Q := CreateCustomQuery(nil);
  try
    Q.Transaction := FTransaction;
    Q.Database := Self;
    Q.ParseSQL := False;
    Q.SetSchemaInfo(ASchemaType, TSchemaObjectNames[ASchemaType], '');
    Q.Open;
    Schema := Q.FindField(TSchemaObjectNames[stSchemata]);
    while not Q.EOF do
    begin
      S := '';
      if Schema <> nil then
        S := Schema.AsString;
      AList.AddIdentifier(Q.FieldByName(TSchemaObjectNames[ASchemaType]).AsString, S);
      Inc(Result);
      Q.Next;
    end;
  finally
    Q.Free;
  end;
end;

procedure TSQLConnection.GetTableNames(List: TStrings; SystemTables: Boolean);
const
  Kinds: array[Boolean] of TSchemaType = (stTables, stSysTables);
begin
  GetDBInfo(Kinds[SystemTables], '', 'table_name', List);
end;

procedure TSQLConnection.GetProcedureNames(List: TStrings);
begin
  GetDBInfo(stProcedures, '', 'procedure_name', List);
end;

procedure TSQLConnection.GetFieldNames(const TableName: string; List: TStrings);
begin
  GetDBInfo(stColumns, TableName, 'column_name', List);
end;

procedure TSQLConnection.GetSchemaNames(List: TStrings);
begin
  GetDBInfo(stSchemata, '', 'SCHEMA_NAME', List);
end;

procedure TSQLConnection.GetSequenceNames(List: TStrings);
begin
  GetDBInfo(stSequences, '', 'SEQUENCE_NAME', List);
end;

function TSQLConnection.GetNextValueSQL(const SequenceName: string; IncrementBy: Integer): string;
begin
  Result := 'SELECT NEXT VALUE FOR ' + SequenceName;
end;

function TSQLConnection.GetNextValue(const SequenceName: string; IncrementBy: Integer): Int64;
var
  Q: TCustomSQLQuery;
begin
  Result := 0;
  Q := CreateCustomQuery(nil);
  try
    Q.Database := Self;
    Q.Transaction := FTransaction;
    Q.SQL.Text := GetNextValueSQL(SequenceName, IncrementBy);
    Q.Open;
    if not Q.EOF then
      Result := Q.Fields[0].AsLargeInt;
    Q.Close;
  finally
    Q.Free;
  end;
end;
