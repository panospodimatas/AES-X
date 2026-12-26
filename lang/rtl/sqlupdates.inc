{ (SQLDB) TSQLConnection: writing a query's changes }

function TSQLConnection.QuotedName(const AName: string): string;
begin
  Result := FFieldNameQuoteChars[0] + AName + FFieldNameQuoteChars[1];
end;

{ S with T after a Separator }
procedure AddPart(var S: string; const Separator, T: string);
begin
  if S <> '' then
    S := S + Separator;
  S := S + T;
end;

{ The names of the fields with Flag }
function TSQLConnection.FieldNames(Query: TCustomSQLQuery; Flag: TProviderFlag): string;
var
  I: Integer;
begin
  Result := '';
  for I := 0 to Query.FieldCount - 1 do
    if Flag in Query.Fields[I].ProviderFlags then
      AddPart(Result, ',', QuotedName(Query.Fields[I].FieldName));
end;

{ ' returning' and the fields with Flag, when Wanted; Wanted then says whether there are any }
procedure TSQLConnection.AddReturning(var SQL: string; Query: TCustomSQLQuery; Flag: TProviderFlag;
  var Wanted: Boolean);
var
  S: string;
begin
  if not Wanted then
    Exit;
  S := FieldNames(Query, Flag);
  Wanted := S <> '';
  if Wanted then
    SQL := SQL + ' returning ' + S;
end;

{ F, when it is a part of what finds the old record }
procedure TSQLConnection.AddFieldToUpdateWherePart(var SQL_Where: string; UpdateMode: TUpdateMode; F: TField);
var
  Wanted: Boolean;
begin
  Wanted := pfInKey in F.ProviderFlags;
  if not Wanted and (pfInWhere in F.ProviderFlags) then
    case UpdateMode of
      upWhereAll: Wanted := True;
      upWhereChanged: Wanted := F.Value <> F.OldValue;
    end;
  if not Wanted then
    Exit;
  if (F.DataSet <> nil) and F.DataSet.Active and VarIsNull(F.OldValue) then
    AddPart(SQL_Where, ' and ', '(' + QuotedName(F.FieldName) + ' is null ) ')
  else
    AddPart(SQL_Where, ' and ', '(' + QuotedName(F.FieldName) + '= :"OLD_' + F.FieldName + '") ');
end;

function TSQLConnection.ConstructWhere(Query: TCustomSQLQuery; const Statement: string): string;
var
  I: Integer;
begin
  Result := '';
  for I := 0 to Query.FieldCount - 1 do
    AddFieldToUpdateWherePart(Result, Query.UpdateMode, Query.Fields[I]);
  if Result = '' then
    DatabaseErrorFmt(SNoWhereFields, [Statement], Self);
end;

{ insert: the fields with a value }
function TSQLConnection.ConstructInsertSQL(Query: TCustomSQLQuery; var ReturningClause: Boolean): string;
var
  I: Integer;
  F: TField;
  Names, Values: string;
begin
  for I := 0 to Query.FieldCount - 1 do
  begin
    F := Query.Fields[I];
    if (pfInUpdate in F.ProviderFlags) and not F.IsNull and not F.ReadOnly then
    begin
      AddPart(Names, ',', QuotedName(F.FieldName));
      AddPart(Values, ',', ':"' + F.FieldName + '"');
    end;
  end;
  if Names = '' then
    DatabaseErrorFmt(SNoUpdateFields, ['insert'], Self);
  Result := 'insert into ' + Query.FTableName + ' (' + Names + ') values (' + Values + ')';
  AddReturning(Result, Query, pfRefreshOnInsert, ReturningClause);
end;

function TSQLConnection.ConstructUpdateSQL(Query: TCustomSQLQuery; var ReturningClause: Boolean): string;
var
  I: Integer;
  F: TField;
  Sets, Where: string;
begin
  for I := 0 to Query.FieldCount - 1 do
  begin
    F := Query.Fields[I];
    if (pfInUpdate in F.ProviderFlags) and not F.ReadOnly then
      AddPart(Sets, ',', QuotedName(F.FieldName) + '=:"' + F.FieldName + '"');
  end;
  if Sets = '' then
    DatabaseErrorFmt(SNoUpdateFields, ['update'], Self);
  Where := ConstructWhere(Query, 'update');
  Result := 'update ' + Query.FTableName + ' set ' + Sets + ' where ' + Where;
  AddReturning(Result, Query, pfRefreshOnUpdate, ReturningClause);
end;

function TSQLConnection.ConstructDeleteSQL(Query: TCustomSQLQuery): string;
begin
  Result := 'delete from ' + Query.FTableName + ' where ' + ConstructWhere(Query, 'delete');
end;

{ What reads a written record again: RefreshSQL, or the fields to refresh by the key }
function TSQLConnection.ConstructRefreshSQL(Query: TCustomSQLQuery; UpdateKind: TUpdateKind): string;
var
  I: Integer;
  F: TField;
  Names, Where: string;
begin
  Result := Trim(Query.RefreshSQL.Text);
  if Result <> '' then
    Exit;
  for I := 0 to Query.FieldCount - 1 do
  begin
    F := Query.Fields[I];
    if RefreshFlags[UpdateKind] in F.ProviderFlags then
      if (F.Origin <> '') and (F.Origin <> F.FieldName) then
        AddPart(Names, ', ', F.Origin + ' AS ' + F.FieldName)
      else
        AddPart(Names, ', ', QuotedName(F.FieldName));
    if pfInKey in F.ProviderFlags then
      AddPart(Where, ' AND ', '(' + QuotedName(F.FieldName) + ' = :' + F.FieldName + ')');
  end;
  if Where = '' then
    DatabaseError(SErrNoKeyFieldForRefreshClause, Query);
  Result := 'SELECT ' + Names + ' FROM ' + Query.FTableName + ' WHERE ' + Where;
end;

{ The query that writes one kind of change, made the first time }
function TSQLConnection.InitialiseUpdateStatement(Query: TCustomSQLQuery; var Qry: TCustomSQLQuery):
  TCustomSQLQuery;
begin
  if Qry = nil then
  begin
    Qry := TCustomSQLQuery(TComponentClass(Query.ClassType).Create(nil));
    Qry.ParseSQL := False;
    Qry.Database := Self;
    Qry.Transaction := Query.SQLTransaction;
    Qry.UniDirectional := True;
    Qry.UsePrimaryKeyAsKey := False;
    Qry.PacketRecords := 1;
  end;
  Result := Qry;
end;

procedure TSQLConnection.ApplyFieldUpdate(C: TSQLCursor; P: TSQLDBParam; F: TField; UseOldValue: Boolean);
begin
  if UseOldValue then
    P.AssignFieldValue(F, F.OldValue)
  else
    P.AssignFieldValue(F, F.Value);
  P.FFieldDef := F.FieldDef;
end;

{ Query's own InsertSQL, UpdateSQL or DeleteSQL, or one made now, in the query that runs it }
function TSQLConnection.UpdateStatementFor(Query: TCustomSQLQuery; UpdateKind: TUpdateKind;
  out Returning: Boolean): TCustomSQLQuery;
var
  S: string;
  Own: Boolean;
begin
  Returning := (sqSupportReturning in ConnOptions) and not (sqoRefreshUsingSelect in Query.Options) and
    (Trim(Query.RefreshSQL.Text) = '');
  case UpdateKind of
    ukInsert: S := Trim(Query.FInsertSQL.Text);
    ukModify: S := Trim(Query.FUpdateSQL.Text);
  else
    S := Trim(Query.FDeleteSQL.Text);
  end;
  Own := S <> '';
  Returning := Returning and not Own and (UpdateKind <> ukDelete);
  if not Own then
    case UpdateKind of
      ukInsert: S := ConstructInsertSQL(Query, Returning);
      ukModify: S := ConstructUpdateSQL(Query, Returning);
    else
      S := ConstructDeleteSQL(Query);
    end;
  case UpdateKind of
    ukInsert: Result := InitialiseUpdateStatement(Query, Query.FInsertQry);
    ukModify: Result := InitialiseUpdateStatement(Query, Query.FUpdateQry);
  else
    Result := InitialiseUpdateStatement(Query, Query.FDeleteQry);
  end;
  { the same one again stays prepared }
  if TrimRight(Result.SQL.Text) <> S then
    Result.SQL.Text := S;
end;

{ P's value: the field of its name (OLD_name: what it was), or else Query's parameter }
procedure TSQLConnection.SetUpdateParam(Query: TCustomSQLQuery; P: TParam);
var
  S: string;
  Old: Boolean;
  F: TField;
  Q: TParam;
begin
  S := P.Name;
  Old := SameText(Copy(S, 1, 4), 'OLD_');
  if Old then
    F := Query.FieldByName(Copy(S, 5, MaxInt))
  else
    F := Query.FindField(S);
  if F <> nil then
    ApplyFieldUpdate(Query.Cursor, TSQLDBParam(P), F, Old)
  else
  begin
    Q := Query.Params.FindParam(S);
    if Q = nil then
      DatabaseErrorFmt(SFieldNotFound, [S], Query);
    P.Assign(Q);
  end;
end;

procedure TSQLConnection.ApplyRecUpdate(Query: TCustomSQLQuery; UpdateKind: TUpdateKind);
var
  Q: TCustomSQLQuery;
  I: Integer;
  Returning: Boolean;
begin
  Q := UpdateStatementFor(Query, UpdateKind, Returning);
  for I := 0 to Q.Params.Count - 1 do
    SetUpdateParam(Query, Q.Params[I]);
  if Returning then
  begin
    Q.Close;
    Q.Open;
  end
  else
    Q.ExecSQL;
  if (scoApplyUpdatesChecksRowsAffected in Options) and (Q.RowsAffected <> 1) then
  begin
    Q.Close;
    DatabaseErrorFmt(SErrFailedToUpdateRecord, [Q.RowsAffected], Query);
  end;
  if Returning then
    Query.ApplyReturningResult(Q, UpdateKind);
end;

function TSQLConnection.RefreshLastInsertID(Query: TCustomSQLQuery; Field: TField): Boolean;
begin
  Result := False;
end;
