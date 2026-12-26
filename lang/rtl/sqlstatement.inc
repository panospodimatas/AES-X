{ (SQLDB) TCustomSQLStatement, TSQLSequence }

constructor TCustomSQLStatement.Create(AOwner: TComponent);
var
  L: TStringList;
begin
  inherited Create(AOwner);
  L := TStringList.Create;
  L.OnChange := OnChangeSQL;
  FSQL := L;
  FParams := CreateParams;
  FMacros := CreateParams;
  FParamCheck := True;
  FParseSQL := True;
  FMacroChar := DefaultMacroChar;
  FRowsAffected := -1;
end;

destructor TCustomSQLStatement.Destroy;
begin
  Unprepare;
  Transaction := nil;
  Database := nil;
  DataSource := nil;
  FreeAndNil(FDataLink);
  FreeAndNil(FParams);
  FreeAndNil(FMacros);
  FreeAndNil(FSQL);
  inherited Destroy;
end;

procedure TCustomSQLStatement.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if Operation <> opRemove then
    Exit;
  if AComponent = FTransaction then
    FTransaction := nil
  else if AComponent = FDatabase then
  begin
    Unprepare;
    FDatabase := nil;
  end;
end;

{ --- the database and the transaction, each bringing the other --- }

procedure TCustomSQLStatement.SetDatabase(AValue: TSQLConnection);
begin
  if FDatabase = AValue then
    Exit;
  Unprepare;
  if FDatabase <> nil then
  begin
    FDatabase.UnRegisterStatement(Self);
    FDatabase.RemoveFreeNotification(Self);
  end;
  FDatabase := AValue;
  if AValue = nil then
    Exit;
  AValue.FreeNotification(Self);
  AValue.RegisterStatement(Self);
  if (AValue.Transaction <> nil) and ((FTransaction = nil) or (FTransaction.Database <> AValue)) then
    Transaction := AValue.Transaction;
  { it may quote in another way }
  OnChangeSQL(Self);
end;

procedure TCustomSQLStatement.SetTransaction(AValue: TSQLTransaction);
begin
  if FTransaction = AValue then
    Exit;
  Unprepare;
  if FTransaction <> nil then
    FTransaction.RemoveFreeNotification(Self);
  FTransaction := AValue;
  if AValue = nil then
    Exit;
  AValue.FreeNotification(Self);
  if (AValue.Database <> nil) and (AValue.Database <> FDatabase) then
    Database := TSQLConnection(AValue.Database);
end;

{ --- parameters and macros --- }

function TCustomSQLStatement.CreateParams: TSQLDBParams;
begin
  Result := TSQLDBParams.Create(nil);
end;

function TCustomSQLStatement.ParseOptions(Macro: Boolean): TSQLParseOptions;
var
  Can: TConnOptions;
begin
  Can := [sqEscapeRepeat, sqEscapeSlash];
  if FDatabase <> nil then
    Can := FDatabase.ConnOptions;
  Result := [spoCreate];
  if Macro then
    Include(Result, spoUseMacro);
  if sqEscapeSlash in Can then
    Include(Result, spoEscapeSlash);
  if sqEscapeRepeat in Can then
    Include(Result, spoEscapeRepeat);
end;

{ The SQL's parameters or macros into Into, which keeps the values of those it had }
procedure TCustomSQLStatement.ReadParams(Into: TParams; Macro: Boolean);
var
  P: TSQLDBParams;
  Binding: TParamBinding;
  Mark: string;
begin
  P := CreateParams;
  try
    P.ParseSQL(FSQL.Text, ParseOptions(Macro), psInterbase, Binding, FMacroChar, Mark);
    P.AssignValues(Into);
    Into.Assign(P);
  finally
    P.Free;
  end;
end;

procedure TCustomSQLStatement.RecreateMacros;
begin
  if FMacroCheck then
    ReadParams(FMacros, True);
end;

procedure TCustomSQLStatement.OnChangeSQL(Sender: TObject);
begin
  Unprepare;
  RecreateMacros;
  if FParamCheck then
    ReadParams(FParams, False);
end;

procedure TCustomSQLStatement.SetSQL(AValue: TStrings);
begin
  if FSQL <> AValue then
    FSQL.Assign(AValue);
end;

procedure TCustomSQLStatement.SetParams(AValue: TParams);
begin
  if FParams <> AValue then
    FParams.Assign(AValue);
end;

procedure TCustomSQLStatement.SetMacros(AValue: TParams);
begin
  if FMacros <> AValue then
    FMacros.Assign(AValue);
end;

procedure TCustomSQLStatement.SetMacroChar(AValue: Char);
begin
  if FMacroChar = AValue then
    Exit;
  FMacroChar := AValue;
  RecreateMacros;
end;

procedure TCustomSQLStatement.SetMacroCheck(AValue: Boolean);
begin
  if FMacroCheck = AValue then
    Exit;
  FMacroCheck := AValue;
  RecreateMacros;
end;

function TCustomSQLStatement.ParamByName(const AParamName: string): TParam;
begin
  Result := FParams.ParamByName(AParamName);
end;

{ OrigSQL with %name replaced by the macro's text; names that are no macro stay }
function TCustomSQLStatement.ExpandMacros(const OrigSQL: string): string;
const
  NameEnds = [#0, #9, #10, #13, ' ', ';', ',', '(', ')', '=', '+', '-', '*', '\', '/', '[', ']', '|'];
var
  I, J: Integer;
  M: TParam;
begin
  if not FMacroCheck then
    Exit(OrigSQL);
  Result := '';
  I := 1;
  while I <= Length(OrigSQL) do
  begin
    J := I + 1;
    if OrigSQL[I] <> FMacroChar then
      Result := Result + OrigSQL[I]
    else
    begin
      while (J <= Length(OrigSQL)) and not (OrigSQL[J] in NameEnds) and (OrigSQL[J] <> FMacroChar) do
        Inc(J);
      M := FMacros.FindParam(Copy(OrigSQL, I + 1, J - I - 1));
      if M <> nil then
        Result := Result + M.AsString
      else
        Result := Result + Copy(OrigSQL, I, J - I);
    end;
    I := J;
  end;
end;

{ --- the data source --- }

function TCustomSQLStatement.CreateDataLink: TDataLink;
begin
  Result := TDataLink.Create;
end;

function TCustomSQLStatement.GetDataSource: TDataSource;
begin
  Result := nil;
  if FDataLink <> nil then
    Result := FDataLink.DataSource;
end;

procedure TCustomSQLStatement.SetDataSource(AValue: TDataSource);
begin
  if GetDataSource = AValue then
    Exit;
  if FDataLink = nil then
    FDataLink := CreateDataLink;
  FDataLink.DataSource := AValue;
end;

procedure TCustomSQLStatement.CopyParamsFromMaster(CopyBound: Boolean);
begin
  if (DataSource <> nil) and (DataSource.DataSet <> nil) then
    FParams.CopyParamValuesFromDataset(DataSource.DataSet, CopyBound);
end;

{ --- what a descendant can say --- }

function TCustomSQLStatement.GetSchemaType: TSchemaType;
begin
  Result := stNoSchema;
end;

function TCustomSQLStatement.GetSchemaObjectName: string;
begin
  Result := '';
end;

function TCustomSQLStatement.GetSchemaPattern: string;
begin
  Result := '';
end;

function TCustomSQLStatement.IsSelectable: Boolean;
begin
  Result := False;
end;

procedure TCustomSQLStatement.GetStatementInfo(var ASQL: string; out Info: TSQLStatementInfo);
begin
  Info := FDatabase.GetStatementInfo(ASQL);
end;

{ --- preparing and running --- }

function TCustomSQLStatement.GetPrepared: Boolean;
begin
  Result := (FCursor <> nil) and (FCursor.FPrepared or FCursor.FDirect);
end;

procedure TCustomSQLStatement.AllocateCursor;
begin
  if FCursor = nil then
    FCursor := FDatabase.AllocateCursorHandle;
end;

procedure TCustomSQLStatement.DeAllocateCursor;
begin
  if (FCursor <> nil) and (FDatabase <> nil) then
    FDatabase.DeAllocateCursorHandle(FCursor);
end;

procedure TCustomSQLStatement.CheckPrepare;
begin
  if Prepared then
    Exit;
  FDoUnPrepare := True;
  Prepare;
end;

procedure TCustomSQLStatement.CheckUnprepare;
begin
  if not FDoUnPrepare then
    Exit;
  Unprepare;
  FDoUnPrepare := False;
end;

procedure TCustomSQLStatement.Prepare;
begin
  if Prepared then
    Exit;
  if FDatabase = nil then
    DatabaseError(SErrDatabasenAssigned);
  if FTransaction = nil then
    DatabaseError(SErrTransactionnSet);
  FDatabase.MaybeConnect;
  FTransaction.MaybeStartTransaction;
  try
    DoPrepare;
  except
    DeAllocateCursor;
    raise;
  end;
end;

procedure TCustomSQLStatement.DoPrepare;
var
  Info: TSQLStatementInfo;
  S: string;
begin
  if GetSchemaType = stNoSchema then
    S := TrimRight(FSQL.Text)
  else
    S := FDatabase.GetSchemaInfoSQL(GetSchemaType, GetSchemaObjectName, GetSchemaPattern);
  if S = '' then
    DatabaseError(SErrNoStatement);
  S := ExpandMacros(S);
  GetStatementInfo(S, Info);
  FServerSQL := S;
  AllocateCursor;
  FCursor.FSelectable := True; { the connection says so if it isn't }
  FCursor.FStatementType := Info.StatementType;
  FCursor.FSchemaType := GetSchemaType;
  Log(detPrepare, S);
  FDatabase.PrepareStatement(FCursor, FTransaction, S, FParams);
  FCursor.FInitFieldDef := FCursor.FSelectable;
end;

procedure TCustomSQLStatement.Unprepare;
begin
  if FCursor <> nil then
    DoUnPrepare;
end;

procedure TCustomSQLStatement.DoUnPrepare;
begin
  if FCursor = nil then
    Exit;
  if FDatabase = nil then
  begin
    FreeAndNil(FCursor);
    Exit;
  end;
  FDatabase.UnPrepareStatement(FCursor);
  DeAllocateCursor;
end;

procedure TCustomSQLStatement.Execute;
begin
  CheckPrepare;
  try
    DoExecute;
  finally
    CheckUnprepare;
  end;
end;

procedure TCustomSQLStatement.DoExecute;
begin
  FRowsAffected := -1;
  if (FParams.Count > 0) and (DataSource <> nil) then
    CopyParamsFromMaster(False);
  Log(detExecute, FServerSQL);
  FDatabase.Execute(FCursor, FTransaction, FParams);
end;

function TCustomSQLStatement.RowsAffected: TRowsCount;
begin
  { asked for the first time after running it }
  if (FRowsAffected = -1) and (FDatabase <> nil) then
    FRowsAffected := FDatabase.RowsAffected(FCursor);
  Result := FRowsAffected;
end;

{ --- the log --- }

function TCustomSQLStatement.LogEvent(EventType: TDBEventType): Boolean;
begin
  Result := (FDatabase <> nil) and FDatabase.LogEvent(EventType);
end;

procedure TCustomSQLStatement.Log(EventType: TDBEventType; const Msg: string);
begin
  if not LogEvent(EventType) then
    Exit;
  if Name <> '' then
    FDatabase.Log(EventType, Name + ' : ' + Msg)
  else
    FDatabase.Log(EventType, ClassName + ' : ' + Msg);
end;

{ --- TSQLSequence --- }

constructor TSQLSequence.Create(AQuery: TCustomSQLQuery);
begin
  inherited Create;
  FQuery := AQuery;
  FIncrementBy := 1;
end;

procedure TSQLSequence.Assign(Source: TPersistent);
var
  S: TSQLSequence;
begin
  if not (Source is TSQLSequence) then
  begin
    inherited Assign(Source);
    Exit;
  end;
  S := TSQLSequence(Source);
  FFieldName := S.FFieldName;
  FSequenceName := S.FSequenceName;
  FIncrementBy := S.FIncrementBy;
  FApplyEvent := S.FApplyEvent;
end;

function TSQLSequence.GetNextValue: Int64;
begin
  if (FQuery = nil) or (FQuery.SQLConnection = nil) then
    DatabaseError(SErrDatabasenAssigned);
  Result := FQuery.SQLConnection.GetNextValue(FSequenceName, FIncrementBy);
end;

procedure TSQLSequence.Apply;
var
  F: TField;
begin
  if (FQuery = nil) or (FSequenceName = '') or (FFieldName = '') then
    Exit;
  F := FQuery.FindField(FFieldName);
  if (F <> nil) and F.IsNull then
    F.AsLargeInt := GetNextValue;
end;
