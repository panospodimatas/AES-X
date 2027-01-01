{ (SQLDB) TCustomSQLQuery }

type
  { A query's statement: it tells the query what it reads in the SQL }
  TQuerySQLStatement = class(TCustomSQLStatement)
  protected
    FQuery: TCustomSQLQuery;
    function CreateParams: TSQLDBParams; override;
    function CreateDataLink: TDataLink; override;
    function GetSchemaType: TSchemaType; override;
    function GetSchemaObjectName: string; override;
    function GetSchemaPattern: string; override;
    procedure GetStatementInfo(var ASQL: string; out Info: TSQLStatementInfo); override;
    procedure OnChangeSQL(Sender: TObject); override;
  public
    constructor Create(AOwner: TComponent); override;
  end;

constructor TQuerySQLStatement.Create(AOwner: TComponent);
begin
  FQuery := TCustomSQLQuery(AOwner);
  inherited Create(AOwner);
end;

function TQuerySQLStatement.CreateParams: TSQLDBParams;
begin
  Result := FQuery.CreateParams;
end;

function TQuerySQLStatement.CreateDataLink: TDataLink;
begin
  Result := TMasterParamsDataLink.Create(FQuery);
end;

function TQuerySQLStatement.GetSchemaType: TSchemaType;
begin
  Result := FQuery.FSchemaType;
end;

function TQuerySQLStatement.GetSchemaObjectName: string;
begin
  Result := FQuery.FSchemaObjectName;
end;

function TQuerySQLStatement.GetSchemaPattern: string;
begin
  Result := FQuery.FSchemaPattern;
end;

procedure TQuerySQLStatement.GetStatementInfo(var ASQL: string; out Info: TSQLStatementInfo);
var
  Read: Boolean;
begin
  inherited GetStatementInfo(ASQL, Info);
  Read := FParseSQL and (FQuery.FSchemaType = stNoSchema);
  if not Read then
  begin
    Info.Updateable := False;
    Info.TableName := '';
    Info.WhereStartPos := 0;
    Info.WhereStopPos := 0;
  end;
  FQuery.FUpdateable := Info.Updateable;
  FQuery.FTableName := Info.TableName;
  FQuery.FWhereStartPos := Info.WhereStartPos;
  FQuery.FWhereStopPos := Info.WhereStopPos;
  if Read and FQuery.FServerFiltered then
    ASQL := FQuery.AddFilter(ASQL);
end;

procedure TQuerySQLStatement.OnChangeSQL(Sender: TObject);
begin
  inherited OnChangeSQL(Sender);
  if FParamCheck and (FDataLink <> nil) then
    TMasterParamsDataLink(FDataLink).RefreshParamNames;
  if FQuery.FServerIndexDefs <> nil then
    FQuery.FServerIndexDefs.Updated := False;
end;

{ --- making it --- }

function TCustomSQLQuery.NewModifySQL: TStringList;
begin
  Result := TStringList.Create;
  Result.OnChange := ModifySQLChanged;
end;

procedure TCustomSQLQuery.ModifySQLChanged(Sender: TObject);
begin
  CheckInactive;
end;

function TCustomSQLQuery.CreateSQLStatement(AOwner: TComponent): TCustomSQLStatement;
begin
  Result := TQuerySQLStatement.Create(Self);
end;

function TCustomSQLQuery.CreateParams: TSQLDBParams;
begin
  Result := TSQLDBParams.Create(nil);
end;

class function TCustomSQLQuery.FieldDefsClass: TFieldDefsClass;
begin
  Result := TSQLDBFieldDefs;
end;

constructor TCustomSQLQuery.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FServerIndexDefs := TServerIndexDefs.Create(Self);
  FStatement := CreateSQLStatement(Self);
  FInsertSQL := NewModifySQL;
  FUpdateSQL := NewModifySQL;
  FDeleteSQL := NewModifySQL;
  FRefreshSQL := NewModifySQL;
  FSequence := TSQLSequence.Create(Self);
  FUpdateMode := upWhereKeyOnly;
  FUsePrimaryKeyAsKey := True;
end;

destructor TCustomSQLQuery.Destroy;
begin
  if Active then
    Close;
  UnPrepare;
  FreeAndNil(FStatement);
  FreeAndNil(FInsertSQL);
  FreeAndNil(FUpdateSQL);
  FreeAndNil(FDeleteSQL);
  FreeAndNil(FRefreshSQL);
  FreeAndNil(FSequence);
  FreeAndNil(FServerIndexDefs);
  inherited Destroy;
end;

procedure TCustomSQLQuery.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if (Operation = opRemove) and (AComponent = DataSource) then
    DataSource := nil;
end;

{ --- the database and the transaction --- }

procedure TCustomSQLQuery.SetDatabase(Value: TDatabase);
var
  C: TSQLConnection;
begin
  if Database = Value then
    Exit;
  if (Value <> nil) and not (Value is TSQLConnection) then
    DatabaseErrorFmt(SErrNotASQLConnection, [Value.Name], Self);
  UnPrepare;
  C := TSQLConnection(Value);
  if FStatement <> nil then
    FStatement.Database := C;
  inherited SetDatabase(Value);
  if (C <> nil) and (C.Transaction <> nil) and ((Transaction = nil) or (Transaction.Database <> C)) then
    Transaction := C.Transaction;
end;

procedure TCustomSQLQuery.SetTransaction(Value: TDBTransaction);
begin
  if Transaction = Value then
    Exit;
  UnPrepare;
  inherited SetTransaction(Value);
  if FStatement <> nil then
    FStatement.Transaction := TSQLTransaction(Value);
  if (Value <> nil) and (Value.Database <> nil) and (Value.Database <> Database) then
    Database := Value.Database;
end;

function TCustomSQLQuery.GetSQLConnection: TSQLConnection;
begin
  Result := TSQLConnection(Database);
end;

procedure TCustomSQLQuery.SetSQLConnection(AValue: TSQLConnection);
begin
  Database := AValue;
end;

function TCustomSQLQuery.GetSQLTransaction: TSQLTransaction;
begin
  Result := TSQLTransaction(Transaction);
end;

procedure TCustomSQLQuery.SetSQLTransaction(AValue: TSQLTransaction);
begin
  Transaction := AValue;
end;

{ --- what the statement has --- }

function TCustomSQLQuery.GetSQL: TStringList;
begin
  Result := TStringList(FStatement.SQL);
end;

procedure TCustomSQLQuery.SetSQL(const AValue: TStringList);
begin
  FStatement.SQL := AValue;
end;

function TCustomSQLQuery.GetParams: TParams;
begin
  Result := FStatement.Params;
end;

procedure TCustomSQLQuery.SetParams(AValue: TParams);
begin
  FStatement.Params := AValue;
end;

function TCustomSQLQuery.GetParamCheck: Boolean;
begin
  Result := FStatement.ParamCheck;
end;

procedure TCustomSQLQuery.SetParamCheck(AValue: Boolean);
begin
  FStatement.ParamCheck := AValue;
end;

function TCustomSQLQuery.GetMacros: TParams;
begin
  Result := FStatement.Macros;
end;

procedure TCustomSQLQuery.SetMacros(AValue: TParams);
begin
  FStatement.Macros := AValue;
end;

function TCustomSQLQuery.GetMacroCheck: Boolean;
begin
  Result := FStatement.MacroCheck;
end;

procedure TCustomSQLQuery.SetMacroCheck(AValue: Boolean);
begin
  FStatement.MacroCheck := AValue;
end;

function TCustomSQLQuery.GetMacroChar: Char;
begin
  Result := FStatement.MacroChar;
end;

procedure TCustomSQLQuery.SetMacroChar(AValue: Char);
begin
  FStatement.MacroChar := AValue;
end;

function TCustomSQLQuery.GetParseSQL: Boolean;
begin
  Result := FStatement.ParseSQL;
end;

procedure TCustomSQLQuery.SetParseSQL(AValue: Boolean);
begin
  CheckInactive;
  FStatement.ParseSQL := AValue;
  if not AValue then
    FServerFiltered := False;
end;

function TCustomSQLQuery.ParamByName(const AParamName: string): TParam;
begin
  Result := Params.ParamByName(AParamName);
end;

function TCustomSQLQuery.MacroByName(const AParamName: string): TParam;
begin
  Result := Macros.ParamByName(AParamName);
end;

function TCustomSQLQuery.Cursor: TSQLCursor;
begin
  Result := FStatement.Cursor;
end;

function TCustomSQLQuery.GetStatementType: TStatementType;
begin
  Result := stUnknown;
  if Cursor <> nil then
    Result := Cursor.FStatementType;
end;

function TCustomSQLQuery.RowsAffected: TRowsCount;
begin
  Result := FStatement.RowsAffected;
end;

function TCustomSQLQuery.GetDataSource: TDataSource;
begin
  Result := nil;
  if FStatement <> nil then
    Result := FStatement.DataSource;
end;

procedure TCustomSQLQuery.SetDataSource(AValue: TDataSource);
begin
  if AValue = DataSource then
    Exit;
  if (AValue <> nil) and (AValue.DataSet = Self) then
    DatabaseError(SErrCircularDataSourceReferenceNotAllowed, Self);
  if DataSource <> nil then
    DataSource.RemoveFreeNotification(Self);
  FStatement.DataSource := AValue;
  if AValue <> nil then
    AValue.FreeNotification(Self);
end;

{ --- its own properties --- }

procedure TCustomSQLQuery.SetInsertSQL(const AValue: TStringList);
begin
  FInsertSQL.Assign(AValue);
end;

procedure TCustomSQLQuery.SetUpdateSQL(const AValue: TStringList);
begin
  FUpdateSQL.Assign(AValue);
end;

procedure TCustomSQLQuery.SetDeleteSQL(const AValue: TStringList);
begin
  FDeleteSQL.Assign(AValue);
end;

procedure TCustomSQLQuery.SetRefreshSQL(const AValue: TStringList);
begin
  FRefreshSQL.Assign(AValue);
end;

procedure TCustomSQLQuery.SetOptions(AValue: TSQLQueryOptions);
begin
  if FOptions = AValue then
    Exit;
  CheckInactive;
  FOptions := AValue;
  { without its transaction it can't read on: it has to read all at once }
  if sqoKeepOpenOnCommit in AValue then
    PacketRecords := -1;
end;

procedure TCustomSQLQuery.SetPacketRecords(AValue: Integer);
begin
  if AValue = PacketRecords then
    Exit;
  if (AValue <> -1) and (sqoKeepOpenOnCommit in FOptions) then
    DatabaseError(SErrDisconnectedPacketRecords);
  inherited SetPacketRecords(AValue);
end;

procedure TCustomSQLQuery.SetReadOnly(AValue: Boolean);
begin
  CheckInactive;
  inherited SetReadOnly(AValue);
end;

procedure TCustomSQLQuery.SetUsePrimaryKeyAsKey(AValue: Boolean);
begin
  if Active then
    DatabaseError(SActiveDataset);
  FUsePrimaryKeyAsKey := AValue;
end;

procedure TCustomSQLQuery.SetSchemaInfo(ASchemaType: TSchemaType; ASchemaObjectName, ASchemaPattern: string);
begin
  FSchemaType := ASchemaType;
  FSchemaObjectName := ASchemaObjectName;
  FSchemaPattern := ASchemaPattern;
end;

{ --- the filter of the database --- }

{ SQLStr with ServerFilter besides its own condition }
function TCustomSQLQuery.AddFilter(SQLStr: string): string;
begin
  if FWhereStartPos = 0 then
    Result := SQLStr + ' where (' + FServerFilterText + ')'
  else if FWhereStopPos > 0 then
    Result := Copy(SQLStr, 1, FWhereStartPos) + ' (' +
      Trim(Copy(SQLStr, FWhereStartPos + 1, FWhereStopPos - FWhereStartPos - 1)) + ') and (' +
      FServerFilterText + ') ' + Copy(SQLStr, FWhereStopPos, MaxInt)
  else
    Result := TrimRight(Copy(SQLStr, 1, FWhereStartPos - 1)) + ' where (' + FServerFilterText + ') ' +
      Copy(SQLStr, FWhereStartPos, MaxInt);
end;

procedure TCustomSQLQuery.ApplyFilter;
begin
  FStatement.Unprepare;
  InternalRefresh;
  First;
end;

procedure TCustomSQLQuery.SetServerFiltered(Value: Boolean);
begin
  if Value and not ParseSQL then
    DatabaseErrorFmt(SNoParseSQL, ['Filtering ']);
  if FServerFiltered = Value then
    Exit;
  FServerFiltered := Value;
  if Active then
    ApplyFilter;
end;

procedure TCustomSQLQuery.SetServerFilterText(const Value: string);
begin
  if FServerFilterText = Value then
    Exit;
  FServerFilterText := Value;
  if Active then
    ApplyFilter;
end;

{ --- preparing and running --- }

function TCustomSQLQuery.IsPrepared: Boolean;
begin
  Result := (FStatement <> nil) and FStatement.Prepared;
end;

procedure TCustomSQLQuery.Prepare;
begin
  FStatement.Prepare;
end;

procedure TCustomSQLQuery.UnPrepare;
begin
  if not Refreshing then
    CheckInactive;
  if FStatement <> nil then
    FStatement.Unprepare;
end;

procedure TCustomSQLQuery.CheckPrepare;
begin
  if IsPrepared then
    Exit;
  Prepare;
  FDoUnPrepare := True;
end;

procedure TCustomSQLQuery.CheckUnPrepare;
begin
  if not FDoUnPrepare then
    Exit;
  FDoUnPrepare := False;
  UnPrepare;
end;

procedure TCustomSQLQuery.Execute;
begin
  FStatement.DoExecute;
end;

procedure TCustomSQLQuery.ExecSQL;
begin
  CheckPrepare;
  try
    Execute;
    { read before the statement goes }
    RowsAffected;
    if sqoAutoCommit in FOptions then
      SQLTransaction.Commit;
  finally
    CheckUnPrepare;
  end;
end;

procedure TCustomSQLQuery.BeforeRefreshOpenCursor;
begin
  { run again from the start }
  if IsPrepared then
    SQLConnection.UnPrepareStatement(Cursor);
end;

{ --- opening and reading --- }

procedure TCustomSQLQuery.OpenCursor(InfoQuery: Boolean);
begin
  if InfoQuery then
    CheckPrepare;
  try
    inherited OpenCursor(InfoQuery);
  finally
    if InfoQuery then
      CheckUnPrepare;
  end;
end;

procedure TCustomSQLQuery.InternalInitFieldDefs;
begin
  if FReadingDefs then
    Exit;
  FReadingDefs := True;
  try
    FieldDefs.Clear;
    SQLConnection.AddFieldDefs(Cursor, FieldDefs);
  finally
    FReadingDefs := False;
    if Cursor <> nil then
      Cursor.FInitFieldDef := False;
  end;
end;

procedure TCustomSQLQuery.UpdateServerIndexDefs;
begin
  FServerIndexDefs.Clear;
  if (Database <> nil) and (FTableName <> '') then
    SQLConnection.UpdateIndexDefs(FServerIndexDefs, FTableName);
end;

{ The fields of the table's primary key find the records }
procedure TCustomSQLQuery.MarkPrimaryKey;
var
  I, P: Integer;
  F: TField;
begin
  for I := 0 to FServerIndexDefs.Count - 1 do
    if ixPrimary in FServerIndexDefs[I].Options then
    begin
      P := 1;
      while P <= Length(FServerIndexDefs[I].Fields) do
      begin
        F := FindField(ExtractFieldName(FServerIndexDefs[I].Fields, P));
        if F <> nil then
          F.ProviderFlags := F.ProviderFlags + [pfInKey];
      end;
    end;
end;

procedure TCustomSQLQuery.InternalOpen;
var
  WithKey: Boolean;
begin
  if IsReadFromPacket then
    FUpdateable := True { from a file: without a database, but its changes can be applied }
  else
  begin
    CheckPrepare;
    if not Cursor.FSelectable then
      DatabaseError(SErrNoSelectStatement, Self);
    WithKey := DefaultFields and FUpdateable and FUsePrimaryKeyAsKey and not IsUniDirectional;
    { before the statement runs: some databases can't do both at once }
    if WithKey then
      UpdateServerIndexDefs;
    FStatement.Execute;
    if (Cursor = nil) or not Cursor.FSelectable then
      DatabaseError(SErrNoSelectStatement, Self);
    if Cursor.FInitFieldDef then
      InternalInitFieldDefs;
    if DefaultFields then
      CreateFields;
    if WithKey then
      MarkPrimaryKey;
  end;
  BindFields(True);
  { with statements of its own any query can be changed }
  if not ReadOnly and not FUpdateable and (FSchemaType = stNoSchema) then
    FUpdateable := (Trim(FInsertSQL.Text) <> '') or (Trim(FUpdateSQL.Text) <> '') or
      (Trim(FDeleteSQL.Text) <> '');
  inherited InternalOpen;
end;

procedure TCustomSQLQuery.FreeFldBuffers;
begin
  if Cursor <> nil then
    SQLConnection.FreeFldBuffers(Cursor);
end;

procedure TCustomSQLQuery.InternalClose;
begin
  if Cursor <> nil then
  begin
    if Cursor.FSelectable then
      FreeFldBuffers;
    CheckUnPrepare;
  end;
  if DefaultFields then
    DestroyFields;
  FAtEnd := False;
  FreeAndNil(FInsertQry);
  FreeAndNil(FUpdateQry);
  FreeAndNil(FDeleteQry);
  inherited InternalClose;
end;

procedure TCustomSQLQuery.InternalRefresh;
begin
  if (sqoCancelUpdatesOnRefresh in FOptions) and (ChangeCount > 0) then
    CancelUpdates;
  inherited InternalRefresh;
end;

function TCustomSQLQuery.Fetch: Boolean;
begin
  Result := False;
  if (Cursor = nil) or not Cursor.FSelectable then
    Exit;
  Log(detFetch, FStatement.FServerSQL);
  if not FAtEnd then
    FAtEnd := not SQLConnection.Fetch(Cursor);
  Result := not FAtEnd;
end;

function TCustomSQLQuery.LoadField(FieldDef: TFieldDef; Buffer: Pointer; out CreateBlob: Boolean): Boolean;
begin
  Result := SQLConnection.LoadField(Cursor, FieldDef, Buffer, CreateBlob);
  if Result and (sqoKeepOpenOnCommit in FOptions) and (FieldDef.DataType in ftBlobTypes) then
    CreateBlob := True;
end;

procedure TCustomSQLQuery.LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField);
begin
  SQLConnection.LoadBlobIntoBuffer(FieldDef, ABlobBuf, Cursor, SQLTransaction);
end;

{ --- changing --- }

function TCustomSQLQuery.GetCanModify: Boolean;
begin
  Result := (Cursor <> nil) and (Cursor.FStatementType = stSelect) and FUpdateable and not ReadOnly and
    not IsUniDirectional;
end;

procedure TCustomSQLQuery.InternalAddRecord(Buffer: Pointer; AAppend: Boolean);
begin
end;

procedure TCustomSQLQuery.DoOnNewRecord;
begin
  inherited DoOnNewRecord;
  if FSequence.ApplyEvent = saeOnNewRecord then
    FSequence.Apply;
end;

procedure TCustomSQLQuery.DoBeforePost;
begin
  if (State = dsInsert) and (FSequence.ApplyEvent = saeOnPost) then
    FSequence.Apply;
  inherited DoBeforePost;
end;

procedure TCustomSQLQuery.Post;
begin
  inherited Post;
  if sqoAutoApplyUpdates in FOptions then
    ApplyUpdates;
end;

procedure TCustomSQLQuery.Delete;
begin
  inherited Delete;
  if sqoAutoApplyUpdates in FOptions then
    ApplyUpdates;
end;

procedure TCustomSQLQuery.ApplyUpdates(MaxErrors: Integer);
begin
  inherited ApplyUpdates(MaxErrors);
  if sqoAutoCommit in FOptions then
  begin
    RowsAffected;
    SQLTransaction.Commit;
  end;
end;

procedure TCustomSQLQuery.ApplyRecUpdate(UpdateKind: TUpdateKind);
var
  Id: TField;
  Again: Boolean;
  Old: TDataSetState;
begin
  SQLConnection.ApplyRecUpdate(Self, UpdateKind);
  Id := nil;
  if UpdateKind = ukInsert then
    Id := NeedLastInsertID;
  Again := (UpdateKind <> ukDelete) and NeedRefreshRecord(UpdateKind);
  if (Id = nil) and not Again then
    Exit;
  { what the database put in goes into the record itself }
  Old := SetTempState(dsRefreshFields);
  try
    if Id <> nil then
      RefreshLastInsertID(Id);
    if Again then
      RefreshRecord(UpdateKind);
  finally
    RestoreState(Old);
  end;
end;

{ The field the database numbered itself }
function TCustomSQLQuery.NeedLastInsertID: TField;
var
  I: Integer;
begin
  if sqLastInsertID in SQLConnection.ConnOptions then
    for I := 0 to FieldCount - 1 do
    begin
      Result := Fields[I];
      if (Result.DataType = ftAutoInc) and Result.IsNull then
        Exit;
    end;
  Result := nil;
end;

function TCustomSQLQuery.RefreshLastInsertID(Field: TField): Boolean;
begin
  Result := SQLConnection.RefreshLastInsertID(Self, Field);
end;

function TCustomSQLQuery.NeedRefreshRecord(UpdateKind: TUpdateKind): Boolean;
var
  I: Integer;
begin
  Result := Trim(FRefreshSQL.Text) <> '';
  { a RETURNING clause has brought them already }
  if Result or ((sqSupportReturning in SQLConnection.ConnOptions) and not (sqoRefreshUsingSelect in FOptions))
    then
    Exit;
  for I := 0 to FieldCount - 1 do
    if RefreshFlags[UpdateKind] in Fields[I].ProviderFlags then
      Exit(True);
end;

{ Reads the active record again from the database }
function TCustomSQLQuery.RefreshRecord(UpdateKind: TUpdateKind): Boolean;
var
  Q: TCustomSQLQuery;
  I: Integer;
  F: TField;
  S: string;
begin
  Result := False;
  Q := SQLConnection.CreateCustomQuery(nil);
  try
    Q.Database := Database;
    Q.Transaction := Transaction;
    Q.SQL.Text := SQLConnection.ConstructRefreshSQL(Self, UpdateKind);
    for I := 0 to Q.Params.Count - 1 do
    begin
      S := Q.Params[I].Name;
      if SameText(Copy(S, 1, 4), 'OLD_') then
        System.Delete(S, 1, 4);
      F := FindField(S);
      if F <> nil then
        Q.Params[I].AssignField(F);
    end;
    Q.Open;
    if Q.IsEmpty then
      DatabaseError(SErrRefreshEmptyResult, Self);
    if Q.RecordCount <> 1 then
      DatabaseErrorFmt(SErrRefreshNotSingleton, [Q.RecordCount], Self);
    for I := 0 to Q.FieldCount - 1 do
    begin
      F := FindField(Q.Fields[I].FieldName);
      if F <> nil then
      begin
        F.Assign(Q.Fields[I]);
        Result := True;
      end;
    end;
  finally
    Q.Free;
  end;
end;

procedure TCustomSQLQuery.ApplyReturningResult(Q: TCustomSQLQuery; UpdateKind: TUpdateKind);
var
  Old: TDataSetState;
  I: Integer;
begin
  Old := SetTempState(dsRefreshFields);
  try
    for I := 0 to FieldCount - 1 do
      if RefreshFlags[UpdateKind] in Fields[I].ProviderFlags then
        Fields[I].Assign(Q.FieldByName(Fields[I].FieldName));
  finally
    RestoreState(Old);
  end;
end;

function TCustomSQLQuery.PSGetTableName: string;
begin
  Result := FTableName;
end;

function TCustomSQLQuery.PSGetUpdateException(E: Exception; Prev: EUpdateError): EUpdateError;
var
  Code, PrevCode: Integer;
begin
  Code := 0;
  PrevCode := 0;
  if E is ESQLDatabaseError then
    Code := ESQLDatabaseError(E).ErrorCode;
  if Prev <> nil then
    PrevCode := Prev.ErrorCode;
  Result := EUpdateError.Create(SOnUpdateError, E.Message, Code, PrevCode, E);
end;

{ --- for a provider --- }

function TCustomSQLQuery.PSIsSQLBased: Boolean;
begin
  Result := True;
end;

function TCustomSQLQuery.PSIsSQLSupported: Boolean;
begin
  Result := True;
end;

function TCustomSQLQuery.PSInTransaction: Boolean;
begin
  Result := (SQLTransaction <> nil) and SQLTransaction.Active;
end;

procedure TCustomSQLQuery.PSStartTransaction;
begin
  if SQLTransaction = nil then
    DatabaseError(SErrTransactionnSet, Self);
  if (SQLConnection <> nil) and not SQLConnection.Connected then
    SQLConnection.Open;
  SQLTransaction.StartTransaction;
end;

procedure TCustomSQLQuery.PSEndTransaction(Commit: Boolean);
begin
  if Commit then
    SQLTransaction.Commit
  else
    SQLTransaction.Rollback;
end;

procedure TCustomSQLQuery.PSExecute;
begin
  ExecSQL;
end;

{ How many records it changed }
{ A provider goes on after an error: it mustn't cost what was done before }
procedure TCustomSQLQuery.ExecStep(Q: TCustomSQLQuery);
var
  Step: Boolean;
begin
  Step := SQLConnection.StartStep(SQLTransaction);
  try
    Q.ExecSQL;
  except
    if Step then
      SQLConnection.EndStep(SQLTransaction, True);
    raise;
  end;
  if Step then
    SQLConnection.EndStep(SQLTransaction, False);
end;

function TCustomSQLQuery.PSExecuteStatement(const ASQL: string; AParams: TParams; ResultSet: Pointer): Integer;
var
  Q: TCustomSQLQuery;
  I: Integer;
  P: TParam;
begin
  Q := SQLConnection.CreateCustomQuery(nil);
  try
    Q.Database := Database;
    Q.Transaction := Transaction;
    Q.ParseSQL := False;
    Q.SQL.Text := ASQL;
    if AParams <> nil then
      for I := 0 to Q.Params.Count - 1 do
      begin
        P := AParams.FindParam(Q.Params[I].Name);
        if P <> nil then
          Q.Params[I].Assign(P);
      end;
    ExecStep(Q);
    Result := Q.RowsAffected;
  finally
    Q.Free;
  end;
end;

function TCustomSQLQuery.PSGetCommandText: string;
begin
  Result := SQL.Text;
end;

function TCustomSQLQuery.PSGetCommandType: TPSCommandType;
begin
  Result := ctQuery;
end;

procedure TCustomSQLQuery.PSSetCommandText(const CommandText: string);
begin
  SQL.Text := CommandText;
end;

function TCustomSQLQuery.PSGetParams: TParams;
begin
  Result := Params;
end;

procedure TCustomSQLQuery.PSSetParams(AParams: TParams);
begin
  Params.AssignValues(AParams);
end;

function TCustomSQLQuery.PSGetQuoteChar: string;
begin
  Result := '';
  if SQLConnection <> nil then
    Result := SQLConnection.FieldNameQuoteChars[0];
  { brackets are two: this is the standard's, which works where they do }
  if Result = '[' then
    Result := '"';
end;

{ The fields of the table's primary key }
function TCustomSQLQuery.PSGetKeyFields: string;
var
  I: Integer;
begin
  Result := '';
  if not Prepared and (FTableName = '') then
    Prepare;
  UpdateServerIndexDefs;
  for I := 0 to FServerIndexDefs.Count - 1 do
    if ixPrimary in FServerIndexDefs[I].Options then
      Result := FServerIndexDefs[I].Fields;
end;

{ With the query's own InsertSQL, UpdateSQL or DeleteSQL; False when it has none }
function TCustomSQLQuery.PSUpdateRecord(UpdateKind: TUpdateKind; Delta: TDataSet): Boolean;
var
  S, Name: string;
  Q: TCustomSQLQuery;
  I: Integer;
  F: TField;
begin
  case UpdateKind of
    ukInsert: S := Trim(FInsertSQL.Text);
    ukModify: S := Trim(FUpdateSQL.Text);
  else
    S := Trim(FDeleteSQL.Text);
  end;
  Result := S <> '';
  if not Result then
    Exit;
  Q := SQLConnection.CreateCustomQuery(nil);
  try
    Q.Database := Database;
    Q.Transaction := Transaction;
    Q.ParseSQL := False;
    Q.SQL.Text := S;
    for I := 0 to Q.Params.Count - 1 do
    begin
      Name := Q.Params[I].Name;
      F := Delta.FindField(Name);
      if F <> nil then
      begin
        if UpdateKind = ukDelete then
          Q.Params[I].AssignFieldValue(F, F.OldValue)
        else
          Q.Params[I].AssignFieldValue(F, F.NewValue);
      end
      else if SameText(Copy(Name, 1, 4), 'OLD_') then
      begin
        F := Delta.FieldByName(Copy(Name, 5, MaxInt));
        Q.Params[I].AssignFieldValue(F, F.OldValue);
      end;
    end;
    ExecStep(Q);
    if (UpdateKind <> ukInsert) and (Q.RowsAffected = 0) then
      DatabaseError('Record not found or changed by another user');
  finally
    Q.Free;
  end;
end;

{ --- the log --- }

function TCustomSQLQuery.LogEvent(EventType: TDBEventType): Boolean;
begin
  Result := (Database <> nil) and SQLConnection.LogEvent(EventType);
end;

procedure TCustomSQLQuery.Log(EventType: TDBEventType; const Msg: string);
begin
  if not LogEvent(EventType) then
    Exit;
  if Name <> '' then
    SQLConnection.Log(EventType, Name + ' : ' + Msg)
  else
    SQLConnection.Log(EventType, Msg);
end;
