{ (SQLDB) TSQLTransaction }

constructor TSQLTransaction.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FParams := TStringList.Create;
  FAction := caRollback;
end;

destructor TSQLTransaction.Destroy;
begin
  EndTransaction;
  FreeAndNil(FTrans);
  FreeAndNil(FParams);
  inherited Destroy;
end;

function TSQLTransaction.GetSQLConnection: TSQLConnection;
begin
  Result := TSQLConnection(Database);
end;

procedure TSQLTransaction.SetSQLConnection(AValue: TSQLConnection);
begin
  Database := AValue;
end;

procedure TSQLTransaction.SetParams(const AValue: TStringList);
begin
  FParams.Assign(AValue);
end;

procedure TSQLTransaction.CheckImplicit(Value: TSQLConnection; AOptions: TSQLTransactionOptions);
begin
  if (stoUseImplicit in AOptions) and (Value <> nil) and not (sqImplicitTransaction in Value.ConnOptions) then
    DatabaseErrorFmt(SErrNoImplicitTransaction, [Value.ClassName]);
end;

procedure TSQLTransaction.SetOptions(AValue: TSQLTransactionOptions);
begin
  CheckImplicit(SQLConnection, AValue);
  FOptions := AValue;
end;

procedure TSQLTransaction.SetDatabase(Value: TDatabase);
begin
  if Value = Database then
    Exit;
  if (Value <> nil) and not (Value is TSQLConnection) then
    DatabaseErrorFmt(SErrNotASQLConnection, [Value.Name], Self);
  CheckInactive;
  CheckImplicit(TSQLConnection(Value), FOptions);
  if (Database <> nil) and (SQLConnection.Transaction = Self) then
    SQLConnection.Transaction := nil;
  inherited SetDatabase(Value);
  { a connection's first transaction is the one it uses itself }
  if (Database <> nil) and not (csLoading in ComponentState) and (SQLConnection.Transaction = nil) then
    SQLConnection.Transaction := Self;
end;

function TSQLTransaction.GetHandle: Pointer;
begin
  Result := SQLConnection.GetTransactionHandle(FTrans);
end;

function TSQLTransaction.AllowClose(DS: TDBDataSet): Boolean;
begin
  if DS is TCustomSQLQuery then
    Result := not (sqoKeepOpenOnCommit in TCustomSQLQuery(DS).Options)
  else
    Result := inherited AllowClose(DS);
end;

function TSQLTransaction.LogEvent(EventType: TDBEventType): Boolean;
begin
  Result := (Database <> nil) and SQLConnection.LogEvent(EventType);
end;

procedure TSQLTransaction.Log(EventType: TDBEventType; const Msg: string);
begin
  if not LogEvent(EventType) then
    Exit;
  if Name <> '' then
    SQLConnection.Log(EventType, Name + ' : ' + Msg)
  else
    SQLConnection.Log(EventType, Msg);
end;

procedure TSQLTransaction.StartTransaction;
var
  C: TSQLConnection;
  Started: Boolean;
begin
  if Active then
    DatabaseError(SErrTransAlreadyActive);
  C := SQLConnection;
  if C = nil then
    DatabaseError(SErrDatabasenAssigned);
  C.MaybeConnect;
  if FTrans = nil then
    FTrans := C.AllocateTransactionHandle;
  if stoUseImplicit in FOptions then
    Started := C.StartImplicitTransaction(FTrans, FParams.CommaText)
  else
    Started := C.StartDBTransaction(FTrans, FParams.CommaText);
  if Started then
    OpenTrans;
end;

{ For a statement that needs one }
procedure TSQLTransaction.MaybeStartTransaction;
begin
  if Active then
    Exit;
  if stoExplicitStart in FOptions then
    DatabaseErrorFmt(SErrImplictTransactionStart, [Database.Name, Name]);
  StartTransaction;
end;

procedure TSQLTransaction.EndTransaction;
begin
  if FAction in [caCommit, caCommitRetaining] then
    Commit
  else if stoUseImplicit in FOptions then
    CloseTrans
  else
    Rollback;
end;

procedure TSQLTransaction.Ended;
begin
  CloseTrans;
  FreeAndNil(FTrans);
end;

{ (FTrans is nil when the connection was closed by force meanwhile) }
procedure TSQLTransaction.Commit;
begin
  if not Active then
    Exit;
  CloseDataSets;
  Log(detCommit, SCommitting);
  if (stoUseImplicit in FOptions) or SQLConnection.AttemptCommit(FTrans) or (FTrans = nil) then
    Ended;
end;

procedure TSQLTransaction.Rollback;
begin
  if not Active then
    Exit;
  if stoUseImplicit in FOptions then
    DatabaseError(SErrImplicitNoRollBack);
  CloseDataSets;
  Log(detRollBack, SRollingBack);
  if SQLConnection.AttemptRollBack(FTrans) or (FTrans = nil) then
    Ended;
end;

procedure TSQLTransaction.CommitRetaining;
begin
  if not Active then
    Exit;
  Log(detCommit, SCommitRetaining);
  SQLConnection.CommitRetaining(FTrans);
end;

procedure TSQLTransaction.RollbackRetaining;
begin
  if not Active then
    Exit;
  if stoUseImplicit in FOptions then
    DatabaseError(SErrImplicitNoRollBack);
  Log(detRollBack, SRollBackRetaining);
  SQLConnection.RollBackRetaining(FTrans);
end;
