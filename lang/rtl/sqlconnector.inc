{ (SQLDB) TSQLScript, the kinds of connections, TSQLConnector }

constructor TSQLScript.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FQuery := CreateQuery;
end;

destructor TSQLScript.Destroy;
begin
  FQuery.Free;
  inherited Destroy;
end;

function TSQLScript.CreateQuery: TCustomSQLQuery;
begin
  Result := TCustomSQLQuery.Create(nil);
  { a script's :name is the database's own }
  Result.ParamCheck := False;
end;

procedure TSQLScript.SetDatabase(Value: TDatabase);
begin
  FDatabase := Value;
end;

procedure TSQLScript.SetTransaction(Value: TDBTransaction);
begin
  FTransaction := Value;
end;

procedure TSQLScript.CheckDatabase;
begin
  if FDatabase = nil then
    DatabaseError(SErrNoDatabaseAvailable, Self);
end;

procedure TSQLScript.Execute;
begin
  FQuery.Database := FDatabase;
  FQuery.Transaction := FTransaction;
  inherited Execute;
end;

procedure TSQLScript.ExecuteScript;
begin
  Execute;
end;

procedure TSQLScript.ExecuteStatement(SQLStatement: TStrings; var StopExecution: Boolean);
begin
  FQuery.SQL.Assign(SQLStatement);
  FQuery.ExecSQL;
end;

procedure TSQLScript.ExecuteDirective(Directive, Argument: string; var StopExecution: Boolean);
begin
  if Assigned(FOnDirective) then
    FOnDirective(Self, Directive, Argument, StopExecution);
end;

procedure TSQLScript.ExecuteCommit(CommitRetaining: Boolean);
begin
  if not (FTransaction is TSQLTransaction) then
  begin
    FTransaction.Active := False;
    FTransaction.Active := True;
  end
  else if CommitRetaining then
    TSQLTransaction(FTransaction).CommitRetaining
  else
  begin
    TSQLTransaction(FTransaction).Commit;
    TSQLTransaction(FTransaction).StartTransaction;
  end;
end;

{ --- the kinds of connections --- }

class function TConnectionDef.TypeName: string;
begin
  Result := '';
end;

class function TConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := nil;
end;

class function TConnectionDef.Description: string;
begin
  Result := '';
end;

class function TConnectionDef.DefaultLibraryName: string;
begin
  Result := '';
end;

class function TConnectionDef.LoadedLibraryName: string;
begin
  Result := '';
end;

class function TConnectionDef.LoadFunction: TLibraryLoadFunction;
begin
  Result := nil;
end;

class function TConnectionDef.UnLoadFunction: TLibraryUnLoadFunction;
begin
  Result := nil;
end;

procedure TConnectionDef.ApplyParams(Params: TStrings; AConnection: TSQLConnection);
begin
  AConnection.Params.Assign(Params);
end;

var
  { a TConnectionDef for each kind, by its name }
  ConnDefs: TStringList;

function Kinds: TStringList;
begin
  if ConnDefs = nil then
  begin
    ConnDefs := TStringList.Create;
    ConnDefs.OwnsObjects := True;
    ConnDefs.Sorted := True;
    ConnDefs.Duplicates := dupError;
  end;
  Result := ConnDefs;
end;

procedure RegisterConnection(Def: TConnectionDefClass);
begin
  { the new one takes an old one's place }
  UnRegisterConnection(Def);
  Kinds.AddObject(Def.TypeName, Def.Create);
end;

procedure UnRegisterConnection(Def: TConnectionDefClass);
begin
  UnRegisterConnection(Def.TypeName);
end;

procedure UnRegisterConnection(ConnectionName: string);
var
  I: Integer;
begin
  if ConnDefs = nil then
    Exit;
  I := ConnDefs.IndexOf(ConnectionName);
  if I >= 0 then
    ConnDefs.Delete(I);
end;

function GetConnectionDef(ConnectorName: string): TConnectionDef;
var
  I: Integer;
begin
  Result := nil;
  I := Kinds.IndexOf(ConnectorName);
  if I >= 0 then
    Result := TConnectionDef(ConnDefs.Objects[I]);
end;

procedure GetConnectionList(List: TStrings);
begin
  List.Text := Kinds.Text;
end;

{ --- TSQLConnector: all goes on to the connection inside --- }

destructor TSQLConnector.Destroy;
begin
  { while the one inside is still there }
  Connected := False;
  inherited Destroy;
end;

procedure TSQLConnector.SetConnectorType(const AValue: string);
begin
  if FConnectorType = AValue then
    Exit;
  CheckDisConnected;
  if FProxy <> nil then
    FreeProxy;
  FConnectorType := AValue;
  CreateProxy;
end;

procedure TSQLConnector.CreateProxy;
var
  Def: TConnectionDef;
begin
  Def := GetConnectionDef(FConnectorType);
  if Def = nil then
    DatabaseErrorFmt(SErrUnknownConnectorType, [FConnectorType], Self);
  FProxy := Def.ConnectionClass.Create(Self);
  FFieldNameQuoteChars := FProxy.FieldNameQuoteChars;
  FConnOptions := FProxy.ConnOptions;
end;

procedure TSQLConnector.FreeProxy;
begin
  FProxy.Connected := False;
  FreeAndNil(FProxy);
end;

procedure TSQLConnector.CheckProxy;
begin
  if FProxy = nil then
    CreateProxy;
end;

procedure TSQLConnector.SetTransaction(Value: TSQLTransaction);
begin
  inherited SetTransaction(Value);
  if FProxy <> nil then
    FProxy.FTransaction := Value;
end;

procedure TSQLConnector.DoInternalConnect;
begin
  inherited DoInternalConnect;
  CheckProxy;
  FProxy.DatabaseName := DatabaseName;
  FProxy.HostName := HostName;
  FProxy.UserName := UserName;
  FProxy.Password := Password;
  FProxy.Role := Role;
  FProxy.CharSet := CharSet;
  FProxy.Options := Options;
  FProxy.LogEvents := LogEvents;
  FProxy.OnLog := OnLog;
  FProxy.FTransaction := Transaction;
  GetConnectionDef(FConnectorType).ApplyParams(Params, FProxy);
  FProxy.Connected := True;
end;

procedure TSQLConnector.DoInternalDisconnect;
begin
  { the statements first: they are the inner connection's }
  inherited DoInternalDisconnect;
  FProxy.Connected := False;
end;

function TSQLConnector.GetHandle: Pointer;
begin
  CheckProxy;
  Result := FProxy.GetHandle;
end;

function TSQLConnector.GetConnectionCharSet: string;
begin
  CheckProxy;
  Result := FProxy.GetConnectionCharSet;
end;

function TSQLConnector.StrToStatementType(S: string): TStatementType;
begin
  CheckProxy;
  Result := FProxy.StrToStatementType(S);
end;

function TSQLConnector.GetAsSQLText(Field: TField): string;
begin
  CheckProxy;
  Result := FProxy.GetAsSQLText(Field);
end;

function TSQLConnector.GetAsSQLText(Param: TParam): string;
begin
  CheckProxy;
  Result := FProxy.GetAsSQLText(Param);
end;

function TSQLConnector.RefreshLastInsertID(Query: TCustomSQLQuery; Field: TField): Boolean;
begin
  CheckProxy;
  Result := FProxy.RefreshLastInsertID(Query, Field);
end;

function TSQLConnector.AllocateCursorHandle: TSQLCursor;
begin
  CheckProxy;
  Result := FProxy.AllocateCursorHandle;
end;

procedure TSQLConnector.DeAllocateCursorHandle(var Cursor: TSQLCursor);
begin
  CheckProxy;
  FProxy.DeAllocateCursorHandle(Cursor);
end;

procedure TSQLConnector.PrepareStatement(Cursor: TSQLCursor; ATransaction: TSQLTransaction; Buf: string;
  AParams: TParams);
begin
  CheckProxy;
  FProxy.PrepareStatement(Cursor, ATransaction, Buf, AParams);
end;

procedure TSQLConnector.UnPrepareStatement(Cursor: TSQLCursor);
begin
  CheckProxy;
  FProxy.UnPrepareStatement(Cursor);
end;

procedure TSQLConnector.Execute(Cursor: TSQLCursor; ATransaction: TSQLTransaction; AParams: TParams);
begin
  CheckProxy;
  FProxy.Execute(Cursor, ATransaction, AParams);
end;

function TSQLConnector.RowsAffected(Cursor: TSQLCursor): TRowsCount;
begin
  CheckProxy;
  Result := FProxy.RowsAffected(Cursor);
end;

function TSQLConnector.Fetch(Cursor: TSQLCursor): Boolean;
begin
  CheckProxy;
  Result := FProxy.Fetch(Cursor);
end;

procedure TSQLConnector.AddFieldDefs(Cursor: TSQLCursor; FieldDefs: TFieldDefs);
begin
  CheckProxy;
  FProxy.AddFieldDefs(Cursor, FieldDefs);
end;

function TSQLConnector.LoadField(Cursor: TSQLCursor; FieldDef: TFieldDef; Buffer: Pointer;
  out CreateBlob: Boolean): Boolean;
begin
  CheckProxy;
  Result := FProxy.LoadField(Cursor, FieldDef, Buffer, CreateBlob);
end;

procedure TSQLConnector.LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField; Cursor: TSQLCursor;
  ATransaction: TSQLTransaction);
begin
  CheckProxy;
  FProxy.LoadBlobIntoBuffer(FieldDef, ABlobBuf, Cursor, ATransaction);
end;

procedure TSQLConnector.FreeFldBuffers(Cursor: TSQLCursor);
begin
  CheckProxy;
  FProxy.FreeFldBuffers(Cursor);
end;

function TSQLConnector.AllocateTransactionHandle: TSQLHandle;
begin
  CheckProxy;
  Result := FProxy.AllocateTransactionHandle;
end;

function TSQLConnector.GetTransactionHandle(Trans: TSQLHandle): Pointer;
begin
  CheckProxy;
  Result := FProxy.GetTransactionHandle(Trans);
end;

function TSQLConnector.StartDBTransaction(Trans: TSQLHandle; AParams: string): Boolean;
begin
  CheckProxy;
  Result := FProxy.StartDBTransaction(Trans, AParams);
end;

function TSQLConnector.Commit(Trans: TSQLHandle): Boolean;
begin
  CheckProxy;
  Result := FProxy.Commit(Trans);
end;

function TSQLConnector.RollBack(Trans: TSQLHandle): Boolean;
begin
  CheckProxy;
  Result := FProxy.RollBack(Trans);
end;

procedure TSQLConnector.CommitRetaining(Trans: TSQLHandle);
begin
  CheckProxy;
  FProxy.CommitRetaining(Trans);
end;

procedure TSQLConnector.RollBackRetaining(Trans: TSQLHandle);
begin
  CheckProxy;
  FProxy.RollBackRetaining(Trans);
end;

procedure TSQLConnector.UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string);
begin
  CheckProxy;
  FProxy.UpdateIndexDefs(IndexDefs, TableName);
end;

function TSQLConnector.GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern: string):
  string;
begin
  CheckProxy;
  Result := FProxy.GetSchemaInfoSQL(SchemaType, SchemaObjectName, SchemaPattern);
end;

function TSQLConnector.GetNextValueSQL(const SequenceName: string; IncrementBy: Integer): string;
begin
  CheckProxy;
  Result := FProxy.GetNextValueSQL(SequenceName, IncrementBy);
end;

function TSQLConnector.StartStep(ATransaction: TSQLTransaction): Boolean;
begin
  CheckProxy;
  Result := FProxy.StartStep(ATransaction);
end;

procedure TSQLConnector.EndStep(ATransaction: TSQLTransaction; Failed: Boolean);
begin
  CheckProxy;
  FProxy.EndStep(ATransaction, Failed);
end;

{ (Free Pascal's looks for the names in a field SQLite's answer doesn't have) }
procedure TSQLConnector.GetFieldNames(const TableName: string; List: TStrings);
begin
  if not Connected then
    Connected := True;
  FProxy.GetFieldNames(TableName, List);
end;
