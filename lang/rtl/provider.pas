unit Provider;
{ gxPascal's Provider, with the names of Delphi's: TDataSetProvider gives a client dataset (unit DBClient) the
  records of another dataset and writes its changes back.

  With a dataset that has SQL (TSQLQuery) each change is an insert, update or delete statement, all of them in
  one transaction: when there are more errors than ApplyUpdates allows, nothing is changed. If a transaction
  is active already it is left to who began it. Other datasets, or all when ResolveToDataSet is True, are
  changed by Locate, Edit and Post. }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, SysUtils, Variants, DB, BufDataset, DBClient;

type
  TProviderOption = (poFetchBlobsOnDemand, poFetchDetailsOnDemand, poIncFieldProps, poCascadeDeletes,
    poCascadeUpdates, poReadOnly, poAllowMultiRecordUpdates, poDisableInserts, poDisableEdits,
    poDisableDeletes, poNoReset, poAutoRefresh, poPropogateChanges, poAllowCommandText,
    poRetainServerOrder, poUseQuoteChar);
  { poFetch..., poIncFieldProps, poCascade..., poNoReset, poAutoRefresh and poRetainServerOrder are only kept }
  TProviderOptions = set of TProviderOption;

  TBeforeUpdateRecordEvent = procedure(Sender: TObject; SourceDS: TDataSet; DeltaDS: TCustomClientDataSet;
    UpdateKind: TUpdateKind; var Applied: Boolean) of object;
  TAfterUpdateRecordEvent = procedure(Sender: TObject; SourceDS: TDataSet; DeltaDS: TCustomClientDataSet;
    UpdateKind: TUpdateKind) of object;
  TResolverErrorEvent = procedure(Sender: TObject; DataSet: TCustomClientDataSet; E: EUpdateError;
    UpdateKind: TUpdateKind; var Response: TResolverResponse) of object;
  TProviderDataEvent = procedure(Sender: TObject; DataSet: TCustomClientDataSet) of object;
  TGetTableNameEvent = procedure(Sender: TObject; DataSet: TDataSet; var TableName: string) of object;

  TDataSetProvider = class(TCustomProvider)
  private
    FDataSet: TDataSet;
    FOptions: TProviderOptions;
    FResolveToDataSet, FExported: Boolean;
    FUpdateMode: TUpdateMode;
    { who reads, and how the dataset was before }
    FReader: TCustomClientDataSet;
    FOpened, FBegan: Boolean;
    FPlace: TBookmark;
    { while changes are written }
    FWriteOpened, FWriteBegan, FBySQL: Boolean;
    FSavePoint: Integer;
    FTable, FQuote: string;
    FOnGetTableName: TGetTableNameEvent;
    FOnUpdateData: TProviderDataEvent;
    FOnUpdateError: TResolverErrorEvent;
    FBeforeUpdateRecord: TBeforeUpdateRecordEvent;
    FAfterUpdateRecord: TAfterUpdateRecordEvent;
    FBeforeApplyUpdates, FAfterApplyUpdates, FBeforeGetRecords, FAfterGetRecords, FBeforeExecute,
      FAfterExecute: TRemoteEvent;
    procedure SetDataSet(Value: TDataSet);
    procedure CheckDataSet;
    procedure SetCommand(Params: TParams; const CommandText: string);
    function Begin_: Boolean;
    procedure Notify(Event: TRemoteEvent);
    function ColumnOf(F: TField): string;
    function GetData: OleVariant;
    procedure WriteBySQL(Client: TCustomClientDataSet; UpdateKind: TUpdateKind);
    procedure WriteToDataSet(Client: TCustomClientDataSet; UpdateKind: TUpdateKind);
    procedure WriteRecord(Client: TCustomClientDataSet; UpdateKind: TUpdateKind);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    function OpenSource(Client: TCustomClientDataSet; Params: TParams; const CommandText: string): TDataSet;
      override;
    procedure CloseSource(Client: TCustomClientDataSet); override;
    procedure StartUpdates(Client: TCustomClientDataSet); override;
    procedure UpdateRecord(Client: TCustomClientDataSet; UpdateKind: TUpdateKind); override;
    procedure EndUpdates(Client: TCustomClientDataSet; Commit: Boolean); override;
    procedure ExecuteSource(Client: TCustomClientDataSet; Params: TParams; const CommandText: string); override;
    procedure GetSourceParams(Params: TParams); override;
  public
    { All records, for a client dataset's Data }
    property Data: OleVariant read GetData;
  published
    property DataSet: TDataSet read FDataSet write SetDataSet;
    property Exported: Boolean read FExported write FExported default True;
    property Options: TProviderOptions read FOptions write FOptions default [];
    property ResolveToDataSet: Boolean read FResolveToDataSet write FResolveToDataSet default False;
    { How the old record is found: by all its fields, by the key and those that were changed, or the key }
    property UpdateMode: TUpdateMode read FUpdateMode write FUpdateMode default upWhereAll;
    property OnGetTableName: TGetTableNameEvent read FOnGetTableName write FOnGetTableName;
    { Before the first change; the place to change the fields' ProviderFlags }
    property OnUpdateData: TProviderDataEvent read FOnUpdateData write FOnUpdateData;
    property OnUpdateError: TResolverErrorEvent read FOnUpdateError write FOnUpdateError;
    { Applied := True: the event has written the change itself }
    property BeforeUpdateRecord: TBeforeUpdateRecordEvent read FBeforeUpdateRecord write FBeforeUpdateRecord;
    property AfterUpdateRecord: TAfterUpdateRecordEvent read FAfterUpdateRecord write FAfterUpdateRecord;
    property BeforeApplyUpdates: TRemoteEvent read FBeforeApplyUpdates write FBeforeApplyUpdates;
    property AfterApplyUpdates: TRemoteEvent read FAfterApplyUpdates write FAfterApplyUpdates;
    property BeforeGetRecords: TRemoteEvent read FBeforeGetRecords write FBeforeGetRecords;
    property AfterGetRecords: TRemoteEvent read FAfterGetRecords write FAfterGetRecords;
    property BeforeExecute: TRemoteEvent read FBeforeExecute write FBeforeExecute;
    property AfterExecute: TRemoteEvent read FAfterExecute write FAfterExecute;
    constructor Create(AOwner: TComponent); override;
  end;

  TProvider = TDataSetProvider;

implementation

const
  SNoDataSet = 'The provider has no DataSet';
  SBusy = 'Another client dataset is reading from the provider';
  SReadOnlyProvider = 'The provider is read only';
  SNoInserts = 'The provider doesn''t allow new records';
  SNoEdits = 'The provider doesn''t allow changed records';
  SNoDeletes = 'The provider doesn''t allow deleted records';
  SNoCommandText = 'The provider doesn''t allow a CommandText';
  SRecordChanged = 'Record not found or changed by another user';
  STooManyRecords = 'Update affected more than 1 record';
  SNoTable = 'The provider doesn''t know which table to change';
  SNoKey = 'No field finds the record: none has pfInKey or pfInWhere';

type
  { to what is protected in any dataset }
  TAnyDataSet = class(TDataSet);

function Source(P: TDataSetProvider): TAnyDataSet;
begin
  Result := TAnyDataSet(P.DataSet);
end;

function SameValue(const A, B: Variant): Boolean;
begin
  if VarIsNull(A) or VarIsNull(B) then
    Result := VarIsNull(A) and VarIsNull(B)
  else
    Result := A = B;
end;

constructor TDataSetProvider.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FExported := True;
end;

procedure TDataSetProvider.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if Operation <> opRemove then
    Exit;
  if AComponent = FDataSet then
    FDataSet := nil;
  if AComponent = FReader then
    FReader := nil;
end;

procedure TDataSetProvider.SetDataSet(Value: TDataSet);
begin
  FDataSet := Value;
  if Value <> nil then
    Value.FreeNotification(Self);
end;

procedure TDataSetProvider.CheckDataSet;
begin
  if FDataSet = nil then
    DatabaseError(SNoDataSet, Self);
end;

procedure TDataSetProvider.Notify(Event: TRemoteEvent);
var
  OwnerData: OleVariant;
begin
  if Assigned(Event) then
    Event(Self, OwnerData);
end;

procedure TDataSetProvider.SetCommand(Params: TParams; const CommandText: string);
begin
  if CommandText <> '' then
  begin
    if not (poAllowCommandText in FOptions) then
      DatabaseError(SNoCommandText, Self);
    FDataSet.Close;
    Source(Self).PSSetCommandText(CommandText);
  end;
  if (Params <> nil) and (Params.Count > 0) then
  begin
    FDataSet.Close;
    Source(Self).PSSetParams(Params);
  end;
end;

{ Begins a transaction when none is active: True then }
function TDataSetProvider.Begin_: Boolean;
begin
  Result := Source(Self).PSIsSQLBased and not Source(Self).PSInTransaction;
  if Result then
    Source(Self).PSStartTransaction;
end;

{ --- reading --- }

function TDataSetProvider.OpenSource(Client: TCustomClientDataSet; Params: TParams; const CommandText: string):
  TDataSet;
begin
  CheckDataSet;
  if (FReader <> nil) and (FReader <> Client) then
    DatabaseError(SBusy, Self);
  Notify(FBeforeGetRecords);
  SetCommand(Params, CommandText);
  FPlace := nil;
  FBegan := Begin_;
  FOpened := not FDataSet.Active;
  try
    FDataSet.DisableControls;
    try
      if FOpened then
        FDataSet.Open
      else
      begin
        FDataSet.CheckBrowseMode;
        FPlace := FDataSet.Bookmark;
        FDataSet.First;
      end;
    except
      FDataSet.EnableControls;
      raise;
    end;
  except
    if FBegan then
      Source(Self).PSEndTransaction(False);
    raise;
  end;
  FReader := Client;
  Client.FreeNotification(Self);
  Result := FDataSet;
end;

procedure TDataSetProvider.CloseSource(Client: TCustomClientDataSet);
begin
  if (FReader <> Client) or (FDataSet = nil) then
    Exit;
  FReader := nil;
  if FOpened then
    FDataSet.Close
  else if FDataSet.Active and FDataSet.BookmarkValid(FPlace) then
    FDataSet.Bookmark := FPlace;
  FPlace := nil;
  FDataSet.EnableControls;
  if FBegan then
    Source(Self).PSEndTransaction(True);
  FBegan := False;
  Notify(FAfterGetRecords);
end;

procedure TDataSetProvider.GetSourceParams(Params: TParams);
var
  P: TParams;
begin
  CheckDataSet;
  P := Source(Self).PSGetParams;
  if P <> nil then
    Params.Assign(P);
end;

procedure TDataSetProvider.ExecuteSource(Client: TCustomClientDataSet; Params: TParams;
  const CommandText: string);
var
  Began: Boolean;
begin
  CheckDataSet;
  Notify(FBeforeExecute);
  SetCommand(Params, CommandText);
  Began := Begin_;
  try
    Source(Self).PSExecute;
  except
    if Began then
      Source(Self).PSEndTransaction(False);
    raise;
  end;
  if Began then
    Source(Self).PSEndTransaction(True);
  Notify(FAfterExecute);
end;

function TDataSetProvider.GetData: OleVariant;
var
  C: TClientDataSet;
begin
  C := TClientDataSet.Create(nil);
  try
    C.SetProvider(Self);
    C.Open;
    Result := C.Data;
  finally
    C.Free;
  end;
end;

{ --- writing --- }

procedure TDataSetProvider.StartUpdates(Client: TCustomClientDataSet);
var
  I, P: Integer;
  Keys: string;
  F: TField;
  Known: Boolean;
begin
  CheckDataSet;
  if poReadOnly in FOptions then
    DatabaseError(SReadOnlyProvider, Self);
  Notify(FBeforeApplyUpdates);
  FBySQL := not FResolveToDataSet and Source(Self).PSIsSQLSupported;
  FWriteOpened := False;
  FWriteBegan := Begin_;
  try
    { records that came from a file don't know the table's key }
    Known := FUpdateMode = upWhereAll;
    for I := 0 to Client.FieldCount - 1 do
      if pfInKey in Client.Fields[I].ProviderFlags then
        Known := True;
    if not Known then
    begin
      Keys := Source(Self).PSGetKeyFields;
      P := 1;
      while P <= Length(Keys) do
      begin
        F := Client.FindField(ExtractFieldName(Keys, P));
        if F <> nil then
          F.ProviderFlags := F.ProviderFlags + [pfInKey];
      end;
    end;
    if FBySQL then
    begin
      FTable := Source(Self).PSGetTableName;
      if Assigned(FOnGetTableName) then
        FOnGetTableName(Self, FDataSet, FTable);
      FQuote := Source(Self).PSGetQuoteChar;
    end
    else
    begin
      FWriteOpened := not FDataSet.Active;
      FDataSet.Open;
      FDataSet.CheckBrowseMode;
      FDataSet.DisableControls;
      if FDataSet is TCustomClientDataSet then
        FSavePoint := TCustomClientDataSet(FDataSet).SavePoint;
    end;
    if Assigned(FOnUpdateData) then
      FOnUpdateData(Self, Client);
  except
    if FWriteBegan then
      Source(Self).PSEndTransaction(False);
    raise;
  end;
end;

procedure TDataSetProvider.EndUpdates(Client: TCustomClientDataSet; Commit: Boolean);
begin
  try
    if not FBySQL then
      try
        if FDataSet is TCustomClientDataSet then
        begin
          if not Commit then
            TCustomClientDataSet(FDataSet).SavePoint := FSavePoint;
        end
        else if (FDataSet is TCustomBufDataset) and Source(Self).PSIsSQLBased then
          if Commit then
            TCustomBufDataset(FDataSet).ApplyUpdates(0)
          else
            TCustomBufDataset(FDataSet).CancelUpdates;
      finally
        FDataSet.EnableControls;
        if FWriteOpened then
          FDataSet.Close;
      end;
  except
    if FWriteBegan then
      Source(Self).PSEndTransaction(False);
    raise;
  end;
  if FWriteBegan then
    Source(Self).PSEndTransaction(Commit);
  Notify(FAfterApplyUpdates);
end;

procedure TDataSetProvider.UpdateRecord(Client: TCustomClientDataSet; UpdateKind: TUpdateKind);
var
  Error: EUpdateError;
  Response: TResolverResponse;
  Again: Boolean;
  Text: string;
begin
  repeat
    Again := False;
    try
      WriteRecord(Client, UpdateKind);
    except
      on E: Exception do
      begin
        if not Assigned(FOnUpdateError) then
          raise;
        Response := rrSkip;
        Text := E.Message;
        { it frees the exception that it is given }
        Error := Source(Self).PSGetUpdateException(Exception(AcquireExceptionObject), nil);
        try
          FOnUpdateError(Self, Client, Error, UpdateKind, Response);
          case Response of
            rrSkip: raise EDatabaseError.Create(Text);
            rrAbort: raise EUpdateAbort.Create(Text);
            rrMerge, rrApply: Again := True;
          end;
        finally
          Error.Free;
        end;
      end;
    end;
  until not Again;
end;

procedure TDataSetProvider.WriteRecord(Client: TCustomClientDataSet; UpdateKind: TUpdateKind);
var
  Applied: Boolean;
begin
  case UpdateKind of
    ukInsert:
      if poDisableInserts in FOptions then
        DatabaseError(SNoInserts, Self);
    ukModify:
      if poDisableEdits in FOptions then
        DatabaseError(SNoEdits, Self);
  else
    if poDisableDeletes in FOptions then
      DatabaseError(SNoDeletes, Self);
  end;
  Applied := False;
  if Assigned(FBeforeUpdateRecord) then
  begin
    FBeforeUpdateRecord(Self, FDataSet, Client, UpdateKind, Applied);
    if (poPropogateChanges in FOptions) and (UpdateKind <> ukDelete) then
      Client.KeepShownRecord;
  end;
  if not Applied then
    if not FBySQL then
      WriteToDataSet(Client, UpdateKind)
    else if not Source(Self).PSUpdateRecord(UpdateKind, Client) then
      WriteBySQL(Client, UpdateKind);
  if Assigned(FAfterUpdateRecord) then
    FAfterUpdateRecord(Self, FDataSet, Client, UpdateKind);
end;

{ A field's column; its Origin may be TABLE.COLUMN }
function TDataSetProvider.ColumnOf(F: TField): string;
var
  I: Integer;
  Plain: Boolean;
begin
  Result := F.Origin;
  for I := Length(Result) downto 1 do
    if Result[I] = '.' then
    begin
      Delete(Result, 1, I);
      Break;
    end;
  Result := StringReplace(Result, '"', '', [rfReplaceAll]);
  Plain := Result <> '';
  for I := 1 to Length(Result) do
    if not (Result[I] in ['A'..'Z', 'a'..'z', '0'..'9', '_', '$']) then
      Plain := False;
  if not Plain then
    Result := F.FieldName;
  Plain := not (poUseQuoteChar in FOptions);
  for I := 1 to Length(Result) do
    if not (Result[I] in ['A'..'Z', 'a'..'z', '0'..'9', '_', '$', #128..#255]) then
      Plain := False;
  if not Plain and (FQuote <> '') then
    Result := FQuote + Result + FQuote;
end;

procedure AddPart(var S: string; const Separator, T: string);
begin
  if S <> '' then
    S := S + Separator;
  S := S + T;
end;

procedure TDataSetProvider.WriteBySQL(Client: TCustomClientDataSet; UpdateKind: TUpdateKind);
var
  Params: TParams;
  SQL, Names, Values, Where: string;
  I, Count: Integer;
  F: TField;
  V: Variant;

  function NewParam(const AValue: Variant): string;
  var
    P: TParam;
  begin
    Result := 'p' + IntToStr(Params.Count + 1);
    P := Params.CreateParam(ftUnknown, Result, ptInput);
    P.AssignFieldValue(F, AValue);
    Result := ':' + Result;
  end;

  function Finds: Boolean;
  begin
    Result := pfInKey in F.ProviderFlags;
    if not Result and (pfInWhere in F.ProviderFlags) and not F.IsBlob then
      case FUpdateMode of
        upWhereAll: Result := True;
        upWhereChanged: Result := (UpdateKind = ukModify) and not SameValue(F.OldValue, F.NewValue);
      end;
  end;

begin
  if FTable = '' then
    DatabaseError(SNoTable, Self);
  Params := TParams.Create(nil);
  try
    if UpdateKind <> ukDelete then
      for I := 0 to Client.FieldCount - 1 do
      begin
        F := Client.Fields[I];
        if (F.FieldKind <> fkData) or not (pfInUpdate in F.ProviderFlags) then
          Continue;
        V := F.NewValue;
        if UpdateKind = ukInsert then
        begin
          if VarIsNull(V) then
            Continue;
          AddPart(Names, ', ', ColumnOf(F));
          AddPart(Values, ', ', NewParam(V));
        end
        else if not SameValue(F.OldValue, V) then
          AddPart(Names, ', ', ColumnOf(F) + ' = ' + NewParam(V));
      end;
    if UpdateKind <> ukInsert then
    begin
      for I := 0 to Client.FieldCount - 1 do
      begin
        F := Client.Fields[I];
        if (F.FieldKind <> fkData) or not Finds then
          Continue;
        V := F.OldValue;
        if VarIsNull(V) then
          AddPart(Where, ' and ', ColumnOf(F) + ' is null')
        else
          AddPart(Where, ' and ', ColumnOf(F) + ' = ' + NewParam(V));
      end;
      if Where = '' then
        DatabaseError(SNoKey, Self);
    end;
    case UpdateKind of
      ukInsert: SQL := 'insert into ' + FTable + ' (' + Names + ') values (' + Values + ')';
      ukModify: SQL := 'update ' + FTable + ' set ' + Names + ' where ' + Where;
    else
      SQL := 'delete from ' + FTable + ' where ' + Where;
    end;
    { nothing of it is the table's }
    if (Names = '') and (UpdateKind <> ukDelete) then
      Exit;
    Count := Source(Self).PSExecuteStatement(SQL, Params);
    if UpdateKind = ukInsert then
      Exit;
    if Count = 0 then
      DatabaseError(SRecordChanged);
    if (Count > 1) and not (poAllowMultiRecordUpdates in FOptions) then
      DatabaseError(STooManyRecords);
  finally
    Params.Free;
  end;
end;

procedure TDataSetProvider.WriteToDataSet(Client: TCustomClientDataSet; UpdateKind: TUpdateKind);
var
  I, Pass: Integer;
  F, G: TField;
  Names: string;
  Values: array of Variant;
  Key: Variant;
begin
  if UpdateKind <> ukInsert then
  begin
    { by the key if there is one }
    for Pass := 1 to 2 do
      if Names = '' then
        for I := 0 to Client.FieldCount - 1 do
        begin
          F := Client.Fields[I];
          if (F.FieldKind = fkData) and not F.IsBlob and (FDataSet.FindField(F.FieldName) <> nil) and
            ((pfInKey in F.ProviderFlags) or (Pass = 2) and (pfInWhere in F.ProviderFlags)) then
          begin
            AddPart(Names, ';', F.FieldName);
            SetLength(Values, Length(Values) + 1);
            Values[High(Values)] := F.OldValue;
          end;
        end;
    if Names = '' then
      DatabaseError(SNoKey, Self);
    if Length(Values) = 1 then
      Key := Values[0]
    else
    begin
      Key := VarArrayCreate([0, High(Values)], varVariant);
      for I := 0 to High(Values) do
        Key[I] := Values[I];
    end;
    if not FDataSet.Locate(Names, Key, []) then
      DatabaseError(SRecordChanged);
    { changed meanwhile? }
    if FUpdateMode <> upWhereKeyOnly then
      for I := 0 to Client.FieldCount - 1 do
      begin
        F := Client.Fields[I];
        G := FDataSet.FindField(F.FieldName);
        if (G <> nil) and (F.FieldKind = fkData) and not F.IsBlob and (pfInWhere in F.ProviderFlags) and
          ((FUpdateMode = upWhereAll) or not SameValue(F.OldValue, F.NewValue)) and
          not SameValue(G.Value, F.OldValue) then
          DatabaseError(SRecordChanged);
      end;
  end;
  case UpdateKind of
    ukInsert: FDataSet.Append;
    ukModify: FDataSet.Edit;
  else
    FDataSet.Delete;
    Exit;
  end;
  try
    for I := 0 to Client.FieldCount - 1 do
    begin
      F := Client.Fields[I];
      G := FDataSet.FindField(F.FieldName);
      if (G = nil) or (F.FieldKind <> fkData) or not (pfInUpdate in F.ProviderFlags) or not G.CanModify then
        Continue;
      if (UpdateKind = ukInsert) and not F.IsNull or
        (UpdateKind = ukModify) and not SameValue(F.OldValue, F.NewValue) then
        G.Value := F.NewValue;
    end;
    FDataSet.Post;
  except
    FDataSet.Cancel;
    raise;
  end;
end;

end.
