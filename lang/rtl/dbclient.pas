unit DBClient;
{ gxPascal's DBClient, with the names of Delphi's: TClientDataSet, a dataset whose records are all in memory.
  It works on its own (CreateDataSet, LoadFromFile, SaveToFile) or with the records of another dataset,
  through a TDataSetProvider (unit Provider): Open gets them, ApplyUpdates brings the changes back.

  It is BufDataset's TCustomBufDataset, which has most of it: indexes, FindKey, SetRange, filters,
  UndoLastChange, StatusFilter, CloneCursor. Here are the master and detail link, aggregates, packets
  (Data, Delta, XMLData), the provider and parameters.

  Files: dfXML and dfXMLUTF8 are Delphi's format, with the change log. dfBinary is Free Pascal's; Delphi's own
  binary .cds files can't be read (save them as XML there). There are no nested datasets and no remote
  servers. }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, SysUtils, Variants, DB, BufDataset, BufDataset_Parser;

const
  dfBinary = BufDataset.dfBinary;
  dfXML = BufDataset.dfXML;
  dfXMLUTF8 = BufDataset.dfXMLUTF8;
  gbFirst = BufDataset.gbFirst;
  gbMiddle = BufDataset.gbMiddle;
  gbLast = BufDataset.gbLast;

type
  TDataPacketFormat = BufDataset.TDataPacketFormat;
  TGroupPosInd = BufDataset.TGroupPosInd;
  TGroupPosInds = BufDataset.TGroupPosInds;
  TCustomClientDataSet = class;
  TClientDataSet = class;

  EDBClient = class(EDatabaseError);

  { Why a change couldn't be applied }
  EReconcileError = class(EDatabaseError)
  private
    FContext: string;
    FErrorCode, FPreviousError: Integer;
  public
    constructor Create(const NativeError, AContext: string; AErrorCode, APreviousError: Integer);
    property Context: string read FContext;
    property ErrorCode: Integer read FErrorCode;
    property PreviousError: Integer read FPreviousError;
  end;
  TReconcileAction = (raSkip, raAbort, raMerge, raCorrect, raCancel, raRefresh);
  TReconcileErrorEvent = procedure(DataSet: TCustomClientDataSet; E: EReconcileError; UpdateKind: TUpdateKind;
    var Action: TReconcileAction) of object;
  TRemoteEvent = procedure(Sender: TObject; var OwnerData: OleVariant) of object;

  { What a client dataset gets its records from and brings its changes to }
  TCustomProvider = class(TComponent)
  protected
    { The dataset with the records, open; how it was before is for the provider to know }
    function OpenSource(Client: TCustomClientDataSet; Params: TParams; const CommandText: string): TDataSet;
      virtual; abstract;
    procedure CloseSource(Client: TCustomClientDataSet); virtual; abstract;
    { The changes one by one, between these two: the record is the active one }
    procedure StartUpdates(Client: TCustomClientDataSet); virtual; abstract;
    procedure UpdateRecord(Client: TCustomClientDataSet; UpdateKind: TUpdateKind); virtual; abstract;
    procedure EndUpdates(Client: TCustomClientDataSet; Commit: Boolean); virtual; abstract;
    procedure ExecuteSource(Client: TCustomClientDataSet; Params: TParams; const CommandText: string);
      virtual; abstract;
    procedure GetSourceParams(Params: TParams); virtual; abstract;
  end;

  TAggregate = class;
  TAggUpdateEvent = procedure(Agg: TAggregate) of object;

  { A value of all records, or of those with the same values in an index's first GroupingLevel fields:
    Sum, Avg, Min, Max and Count, as in 'Sum(Price * Number) / Count(*)' }
  TAggregate = class(TCollectionItem)
  private
    FExpression, FIndexName, FName: string;
    FGroupingLevel: Integer;
    FActive, FVisible: Boolean;
    FOnUpdate: TAggUpdateEvent;
    FCalc: TObject;
    procedure SetActive(Value: Boolean);
    procedure SetExpression(const Value: string);
    function GetDataSet: TCustomClientDataSet;
  protected
    function GetDisplayName: string; override;
  public
    constructor Create(ACollection: TCollection); override;
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    { Null without records, or when it isn't active }
    function Value: Variant;
    function InUse: Boolean;
    property DataSet: TCustomClientDataSet read GetDataSet;
  published
    property Active: Boolean read FActive write SetActive default False;
    property AggregateName: string read FName write FName;
    property Expression: string read FExpression write SetExpression;
    property GroupingLevel: Integer read FGroupingLevel write FGroupingLevel default 0;
    property IndexName: string read FIndexName write FIndexName;
    property Visible: Boolean read FVisible write FVisible default True;
    property OnUpdate: TAggUpdateEvent read FOnUpdate write FOnUpdate;
  end;

  TAggregates = class(TOwnedCollection)
  private
    function GetItem(Index: Integer): TAggregate;
    procedure SetItem(Index: Integer; Value: TAggregate);
  public
    constructor Create(AOwner: TPersistent);
    function Add: TAggregate;
    function Find(const AName: string): TAggregate;
    function IndexOf(const AName: string): Integer;
    property Items[Index: Integer]: TAggregate read GetItem write SetItem; default;
  end;

  TCustomClientDataSet = class(TCustomBufDataset)
  private
    FMasterLink: TMasterDataLink;
    FAggregates: TAggregates;
    FAggregatesActive: Boolean;
    { the calculations of AggFields, by field }
    FFieldCalcs: TStringList;
    FProviderName, FCommandText: string;
    FProvider: TCustomProvider;
    FParams: TParams;
    FFetchOnDemand, FStoreDefs, FObjectView, FDisableStringTrim, FFromPacket: Boolean;
    { where records come from while there are more of them }
    FSource: TDataSet;
    FSourceFields: array of TField;
    FFirstRead: Boolean;
    FOnReconcileError: TReconcileErrorEvent;
    FBeforeApplyUpdates, FAfterApplyUpdates, FBeforeGetRecords, FAfterGetRecords, FBeforeExecute,
      FAfterExecute: TRemoteEvent;
    procedure MasterChanged(Sender: TObject);
    procedure MasterDisabled(Sender: TObject);
    function LinksByIndex: Boolean;
    function GetMasterFields: string;
    procedure SetMasterFields(const Value: string);
    procedure SetMasterSource(Value: TDataSource);
    procedure SetAggregates(Value: TAggregates);
    procedure SetAggregatesActive(Value: Boolean);
    procedure UpdateAggregates;
    procedure SetProviderName(const Value: string);
    procedure SetParams(Value: TParams);
    function Provider: TCustomProvider;
    procedure FieldDefsOfSource;
    procedure LeaveSource;
    procedure Notify(Event: TRemoteEvent);
    function GetData: OleVariant;
    procedure SetData(const Value: OleVariant);
    function GetDelta: OleVariant;
    function GetXMLData: string;
    procedure SetXMLData(const Value: string);
    procedure LoadPacket(const S: string);
    function GetDataSize: Integer;
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    procedure InternalInitFieldDefs; override;
    procedure InternalOpen; override;
    procedure InternalClose; override;
    procedure InternalRefresh; override;
    procedure DoOnNewRecord; override;
    procedure DoAfterPost; override;
    procedure DoAfterDelete; override;
    procedure DoAfterOpen; override;
    function LoadsFile: Boolean; override;
    procedure SaveOnClose; override;
    function Fetch: Boolean; override;
    function LoadField(FieldDef: TFieldDef; Buffer: Pointer; out CreateBlob: Boolean): Boolean; override;
    procedure LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField); override;
    function GetDataSource: TDataSource; override;
    function GetAggregateValue(Field: TField): Variant; override;
    procedure ApplyRecUpdate(UpdateKind: TUpdateKind); override;
    procedure ApplyStart; override;
    procedure ApplyFinish(Commit: Boolean); override;
    function OnReconcileUpdate(E: EUpdateError; Kind: TUpdateKind): TBufReconcile; override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    { An empty dataset with the fields of FieldDefs, or those that were added at design time }
    procedure CreateDataSet; reintroduce;
    procedure AddIndex(const Name, Fields: string; Options: TIndexOptions; const DescFields: string = '';
      const CaseInsFields: string = ''; const GroupingLevel: Integer = 0); reintroduce;
    procedure GetIndexNames(List: TStrings);
    procedure LoadFromFile(const AFileName: string = ''); reintroduce;
    procedure LoadFromStream(Stream: TStream); reintroduce;
    { A name that ends in .xml makes it XML }
    procedure SaveToFile(const AFileName: string = ''; Format: TDataPacketFormat = dfBinary); reintroduce;
    procedure SaveToStream(Stream: TStream; Format: TDataPacketFormat = dfBinary); reintroduce;
    { The records of a packet after those that are here }
    procedure AppendData(const Data: OleVariant; HitEOF: Boolean);
    { How many changes couldn't be applied. When there are more than MaxErrors (-1: any number), none is }
    function ApplyUpdates(MaxErrors: Integer): Integer; reintroduce; virtual;
    procedure CloneCursor(Source: TCustomBufDataset; Reset: Boolean; KeepSettings: Boolean = False); override;
    procedure Execute; virtual;
    procedure FetchParams;
    { The next PacketRecords records; how many there were }
    function GetNextPacket: Integer;
    procedure SetProvider(AProvider: TComponent);
    procedure SetOptionalParam(const ParamName: string; const Value: OleVariant; IncludeInDelta: Boolean = False);
    function GetOptionalParam(const ParamName: string): OleVariant;
    { The records and the changes, for another client dataset's Data }
    property Data: OleVariant read GetData write SetData;
    { Only the changes: of a changed record as it was (usUnmodified) and then what is different (usModified) }
    property Delta: OleVariant read GetDelta;
    property XMLData: string read GetXMLData write SetXMLData;
    property DataSize: Integer read GetDataSize;
    property Aggregates: TAggregates read FAggregates write SetAggregates;
    property AggregatesActive: Boolean read FAggregatesActive write SetAggregatesActive default False;
    property CommandText: string read FCommandText write FCommandText;
    property FetchOnDemand: Boolean read FFetchOnDemand write FFetchOnDemand default True;
    property MasterFields: string read GetMasterFields write SetMasterFields;
    property MasterSource: TDataSource read GetDataSource write SetMasterSource;
    property Params: TParams read FParams write SetParams;
    { A TDataSetProvider of the same form or data module }
    property ProviderName: string read FProviderName write SetProviderName;
    property StoreDefs: Boolean read FStoreDefs write FStoreDefs default False;
    { Only kept: there are no nested datasets, and strings stay as they are }
    property ObjectView: Boolean read FObjectView write FObjectView default True;
    property DisableStringTrim: Boolean read FDisableStringTrim write FDisableStringTrim default False;
    property OnReconcileError: TReconcileErrorEvent read FOnReconcileError write FOnReconcileError;
    property BeforeApplyUpdates: TRemoteEvent read FBeforeApplyUpdates write FBeforeApplyUpdates;
    property AfterApplyUpdates: TRemoteEvent read FAfterApplyUpdates write FAfterApplyUpdates;
    property BeforeGetRecords: TRemoteEvent read FBeforeGetRecords write FBeforeGetRecords;
    property AfterGetRecords: TRemoteEvent read FAfterGetRecords write FAfterGetRecords;
    property BeforeExecute: TRemoteEvent read FBeforeExecute write FBeforeExecute;
    property AfterExecute: TRemoteEvent read FAfterExecute write FAfterExecute;
    property PacketRecords default -1;
  end;

  TClientDataSet = class(TCustomClientDataSet)
  published
    property Active;
    property Aggregates;
    property AggregatesActive;
    property AutoCalcFields;
    property CommandText;
    property Constraints;
    property FetchOnDemand;
    property FieldDefs;
    property FileName;
    property Filter;
    property Filtered;
    property FilterOptions;
    property IndexDefs;
    property IndexFieldNames;
    property IndexName;
    property MasterFields;
    property MasterSource;
    property ObjectView;
    property DisableStringTrim;
    property PacketRecords default -1;
    property Params;
    property ProviderName;
    property ReadOnly;
    property StoreDefs;
    property BeforeOpen;
    property AfterOpen;
    property BeforeClose;
    property AfterClose;
    property BeforeInsert;
    property AfterInsert;
    property BeforeEdit;
    property AfterEdit;
    property BeforePost;
    property AfterPost;
    property BeforeCancel;
    property AfterCancel;
    property BeforeDelete;
    property AfterDelete;
    property BeforeScroll;
    property AfterScroll;
    property BeforeRefresh;
    property AfterRefresh;
    property OnCalcFields;
    property OnDeleteError;
    property OnEditError;
    property OnFilterRecord;
    property OnNewRecord;
    property OnPostError;
    property OnReconcileError;
    property BeforeApplyUpdates;
    property AfterApplyUpdates;
    property BeforeGetRecords;
    property AfterGetRecords;
    property BeforeExecute;
    property AfterExecute;
  end;

implementation

uses
  DBConst, XMLDatapacketReader;

const
  SNoDataProvider = 'Missing data provider or data packet';
  SAggExpression = 'Aggregate "%s": %s';
  SDelphiBinary = 'Delphi''s binary client dataset files can''t be read; save it as XML there';

type
  TAggKind = (apSum, apAvg, apMin, apMax, apCount);

  { One Sum, Avg, Min, Max or Count of an aggregate, with what is inside the brackets }
  TAggPart = class
    Kind: TAggKind;
    Parser: TBufDatasetParser;
    Count: Int64;
    Sum: Double;
    Best: Variant;
    destructor Destroy; override;
    procedure AddRecord;
    function Value: Variant;
  end;

  { An aggregate's calculation. Text is the expression with #1, #2 ... for its parts }
  TAggCalc = class
    DataSet: TCustomClientDataSet;
    Expression, Text: string;
    Parts: TList;
    Version: Int64;
    Known: Boolean;
    Last: Variant;
    P: Integer;
    constructor Create(ADataSet: TCustomClientDataSet; const AExpression: string);
    destructor Destroy; override;
    procedure Fail(const S: string);
    procedure ReadParts;
    procedure AddRecord;
    function Calculate(Level: Integer): Variant;
    procedure Blanks;
    function Sum: Variant;
    function Product: Variant;
    function Factor: Variant;
  end;

{ --- aggregates: the calculation --- }

destructor TAggPart.Destroy;
begin
  Parser.Free;
  inherited Destroy;
end;

procedure TAggPart.AddRecord;
var
  V: Variant;
begin
  if Parser = nil then
  begin
    { Count(*) }
    Inc(Count);
    Exit;
  end;
  V := Parser.Value;
  if VarIsNull(V) then
    Exit;
  Inc(Count);
  case Kind of
    apSum, apAvg: Sum := Sum + Double(V);
    apMin:
      if VarIsNull(Best) or (V < Best) then
        Best := V;
    apMax:
      if VarIsNull(Best) or (V > Best) then
        Best := V;
  end;
end;

function TAggPart.Value: Variant;
begin
  Result := Null;
  if Kind = apCount then
    Result := Count
  else if Count > 0 then
    case Kind of
      apSum: Result := Sum;
      apAvg: Result := Sum / Count;
    else
      Result := Best;
    end;
end;

constructor TAggCalc.Create(ADataSet: TCustomClientDataSet; const AExpression: string);
begin
  inherited Create;
  DataSet := ADataSet;
  Expression := AExpression;
  Parts := TList.Create;
  ReadParts;
end;

destructor TAggCalc.Destroy;
var
  I: Integer;
begin
  for I := 0 to Parts.Count - 1 do
    TAggPart(Parts[I]).Free;
  Parts.Free;
  inherited Destroy;
end;

procedure TAggCalc.Fail(const S: string);
begin
  DatabaseErrorFmt(SAggExpression, [Expression, S], DataSet);
end;

procedure TAggCalc.ReadParts;
const
  Names: array[0..4] of string = ('SUM', 'AVG', 'MIN', 'MAX', 'COUNT');
var
  I, J, K, Depth: Integer;
  Word, Inner: string;
  Quote: Char;
  Part: TAggPart;
begin
  I := 1;
  while I <= Length(Expression) do
  begin
    if not (Expression[I] in ['A'..'Z', 'a'..'z']) then
    begin
      Text := Text + Expression[I];
      Inc(I);
      Continue;
    end;
    J := I;
    while (J <= Length(Expression)) and (Expression[J] in ['A'..'Z', 'a'..'z', '0'..'9', '_']) do
      Inc(J);
    Word := UpperCase(Copy(Expression, I, J - I));
    K := High(Names);
    while (K >= 0) and (Names[K] <> Word) do
      Dec(K);
    while (J <= Length(Expression)) and (Expression[J] = ' ') do
      Inc(J);
    if (K < 0) or (J > Length(Expression)) or (Expression[J] <> '(') then
      Fail(Word + ' is none of Sum, Avg, Min, Max and Count');
    { up to the bracket that closes it }
    I := J + 1;
    Depth := 1;
    Quote := #0;
    while (I <= Length(Expression)) and (Depth > 0) do
    begin
      if Quote <> #0 then
      begin
        if Expression[I] = Quote then
          Quote := #0;
      end
      else
        case Expression[I] of
          '''', '"': Quote := Expression[I];
          '(': Inc(Depth);
          ')': Dec(Depth);
        end;
      Inc(I);
    end;
    if Depth > 0 then
      Fail('")" missing');
    Inner := Trim(Copy(Expression, J + 1, I - J - 2));
    Part := TAggPart.Create;
    Parts.Add(Part);
    Part.Kind := TAggKind(K);
    if Inner <> '*' then
    begin
      Part.Parser := TBufDatasetParser.Create(DataSet);
      Part.Parser.ParseExpression(Inner);
      if (Part.Kind in [apSum, apAvg]) and not (Part.Parser.ResultType in [etInteger, etLargeInt, etFloat]) then
        Fail('Sum and Avg need numbers');
    end
    else if Part.Kind <> apCount then
      Fail('* is for Count only');
    Text := Text + '#' + IntToStr(Parts.Count);
  end;
  if Parts.Count = 0 then
    Fail('none of Sum, Avg, Min, Max and Count');
end;

procedure TAggCalc.AddRecord;
var
  I: Integer;
begin
  for I := 0 to Parts.Count - 1 do
    TAggPart(Parts[I]).AddRecord;
end;

function TAggCalc.Calculate(Level: Integer): Variant;
var
  I: Integer;
begin
  if Known and (Level = 0) and (Version = DataSet.SeenVersion) then
    Exit(Last);
  for I := 0 to Parts.Count - 1 do
    with TAggPart(Parts[I]) do
    begin
      Count := 0;
      Sum := 0;
      Best := Null;
    end;
  DataSet.EachRecord(Level, AddRecord);
  P := 1;
  Result := Self.Sum;
  Blanks;
  if P <= Length(Text) then
    Fail('"' + Text[P] + '" is not expected');
  Last := Result;
  Known := Level = 0;
  Version := DataSet.SeenVersion;
end;

procedure TAggCalc.Blanks;
begin
  while (P <= Length(Text)) and (Text[P] = ' ') do
    Inc(P);
end;

function TAggCalc.Sum: Variant;
var
  C: Char;
  V: Variant;
begin
  Result := Product;
  repeat
    Blanks;
    if (P > Length(Text)) or not (Text[P] in ['+', '-']) then
      Exit;
    C := Text[P];
    Inc(P);
    V := Product;
    if VarIsNull(V) or VarIsNull(Result) then
      Result := Null
    else if C = '+' then
      Result := Double(Result) + Double(V)
    else
      Result := Double(Result) - Double(V);
  until False;
end;

function TAggCalc.Product: Variant;
var
  C: Char;
  V: Variant;
begin
  Result := Factor;
  repeat
    Blanks;
    if (P > Length(Text)) or not (Text[P] in ['*', '/']) then
      Exit;
    C := Text[P];
    Inc(P);
    V := Factor;
    if VarIsNull(V) or VarIsNull(Result) then
      Result := Null
    else if C = '*' then
      Result := Double(Result) * Double(V)
    else if Double(V) = 0 then
      Result := Null
    else
      Result := Double(Result) / Double(V);
  until False;
end;

function TAggCalc.Factor: Variant;
var
  Start, Code: Integer;
  X: Double;
begin
  Blanks;
  if P > Length(Text) then
    Fail('a value is missing');
  Start := P;
  case Text[P] of
    '-':
      begin
        Inc(P);
        Result := Factor;
        if not VarIsNull(Result) then
          Result := -Double(Result);
      end;
    '(':
      begin
        Inc(P);
        Result := Sum;
        Blanks;
        if (P > Length(Text)) or (Text[P] <> ')') then
          Fail('")" missing');
        Inc(P);
      end;
    '#':
      begin
        Inc(P);
        while (P <= Length(Text)) and (Text[P] in ['0'..'9']) do
          Inc(P);
        Result := TAggPart(Parts[StrToInt(Copy(Text, Start + 1, P - Start - 1)) - 1]).Value;
      end;
  else
    while (P <= Length(Text)) and (Text[P] in ['0'..'9', '.']) do
      Inc(P);
    Val(Copy(Text, Start, P - Start), X, Code);
    if (Code <> 0) or (P = Start) then
      Fail('"' + Text[Start] + '" is not expected');
    Result := X;
  end;
end;

{ --- aggregates: the collection --- }

constructor TAggregate.Create(ACollection: TCollection);
begin
  inherited Create(ACollection);
  FVisible := True;
end;

destructor TAggregate.Destroy;
begin
  FCalc.Free;
  inherited Destroy;
end;

procedure TAggregate.Assign(Source: TPersistent);
var
  A: TAggregate;
begin
  if not (Source is TAggregate) then
  begin
    inherited Assign(Source);
    Exit;
  end;
  A := TAggregate(Source);
  Active := False;
  FName := A.FName;
  Expression := A.FExpression;
  FGroupingLevel := A.FGroupingLevel;
  FIndexName := A.FIndexName;
  FVisible := A.FVisible;
  FOnUpdate := A.FOnUpdate;
  Active := A.FActive;
end;

function TAggregate.GetDataSet: TCustomClientDataSet;
begin
  Result := Collection.Owner as TCustomClientDataSet;
end;

function TAggregate.GetDisplayName: string;
begin
  Result := FName;
  if Result = '' then
    Result := FExpression;
  if Result = '' then
    Result := inherited GetDisplayName;
end;

procedure TAggregate.SetActive(Value: Boolean);
begin
  FActive := Value;
  FreeAndNil(FCalc);
end;

procedure TAggregate.SetExpression(const Value: string);
begin
  FExpression := Value;
  FreeAndNil(FCalc);
end;

{ The group's index has to be the one that the dataset is ordered by }
function FitsIndex(D: TCustomClientDataSet; const IndexName: string; Level: Integer): Boolean;
begin
  Result := (Level = 0) or (Level <= D.IndexFieldCount) and ((IndexName = '') or SameText(IndexName, D.IndexName));
end;

function TAggregate.InUse: Boolean;
begin
  Result := FActive and DataSet.FAggregatesActive and DataSet.Active and
    FitsIndex(DataSet, FIndexName, FGroupingLevel);
end;

function TAggregate.Value: Variant;
begin
  Result := Null;
  if not InUse then
    Exit;
  if FCalc = nil then
    FCalc := TAggCalc.Create(DataSet, FExpression);
  Result := TAggCalc(FCalc).Calculate(FGroupingLevel);
end;

constructor TAggregates.Create(AOwner: TPersistent);
begin
  inherited Create(AOwner, TAggregate);
end;

function TAggregates.Add: TAggregate;
begin
  Result := TAggregate(inherited Add);
end;

function TAggregates.GetItem(Index: Integer): TAggregate;
begin
  Result := TAggregate(inherited Items[Index]);
end;

procedure TAggregates.SetItem(Index: Integer; Value: TAggregate);
begin
  inherited Items[Index] := Value;
end;

function TAggregates.IndexOf(const AName: string): Integer;
begin
  for Result := 0 to Count - 1 do
    if SameText(Items[Result].AggregateName, AName) then
      Exit;
  Result := -1;
end;

function TAggregates.Find(const AName: string): TAggregate;
var
  I: Integer;
begin
  I := IndexOf(AName);
  Result := nil;
  if I >= 0 then
    Result := Items[I];
end;

{ --- the dataset --- }

constructor EReconcileError.Create(const NativeError, AContext: string; AErrorCode, APreviousError: Integer);
begin
  inherited Create(NativeError);
  FContext := AContext;
  FErrorCode := AErrorCode;
  FPreviousError := APreviousError;
end;

constructor TCustomClientDataSet.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  ClientRules := True;
  inherited SetPacketRecords(-1);
  FFetchOnDemand := True;
  FObjectView := True;
  FParams := TParams.Create(Self);
  FAggregates := TAggregates.Create(Self);
  FFieldCalcs := TStringList.Create;
  FFieldCalcs.OwnsObjects := True;
  FMasterLink := TMasterDataLink.Create(Self);
  FMasterLink.OnMasterChange := MasterChanged;
  FMasterLink.OnMasterDisable := MasterDisabled;
end;

destructor TCustomClientDataSet.Destroy;
begin
  Close;
  FMasterLink.Free;
  FMasterLink := nil;
  FreeAndNil(FAggregates);
  FreeAndNil(FFieldCalcs);
  FreeAndNil(FParams);
  inherited Destroy;
end;

procedure TCustomClientDataSet.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if Operation <> opRemove then
    Exit;
  if AComponent = FProvider then
    FProvider := nil;
  if AComponent = FSource then
  begin
    FSource := nil;
    FSourceFields := nil;
  end;
  if (FMasterLink <> nil) and (AComponent = FMasterLink.DataSource) then
    FMasterLink.DataSource := nil;
end;

procedure TCustomClientDataSet.Notify(Event: TRemoteEvent);
var
  OwnerData: OleVariant;
begin
  if Assigned(Event) then
    Event(Self, OwnerData);
end;

procedure TCustomClientDataSet.CreateDataSet;
begin
  FFromPacket := True;
  try
    inherited CreateDataset;
  finally
    FFromPacket := False;
  end;
end;

{ --- opening --- }

function TCustomClientDataSet.LoadsFile: Boolean;
begin
  Result := inherited LoadsFile and not FFromPacket and FileExists(FileName);
end;

procedure TCustomClientDataSet.SaveOnClose;
begin
  SaveToFile(FileName);
end;

procedure TCustomClientDataSet.SetProviderName(const Value: string);
begin
  if Value = FProviderName then
    Exit;
  FProviderName := Value;
  FProvider := nil;
end;

procedure TCustomClientDataSet.SetProvider(AProvider: TComponent);
begin
  FProviderName := '';
  FProvider := nil;
  if AProvider = nil then
    Exit;
  if not (AProvider is TCustomProvider) then
    DatabaseErrorFmt('%s is not a provider', [AProvider.Name], Self);
  FProvider := TCustomProvider(AProvider);
  FProvider.FreeNotification(Self);
end;

{ nil when there is none }
function TCustomClientDataSet.Provider: TCustomProvider;
var
  C: TComponent;
begin
  if (FProvider = nil) and (FProviderName <> '') then
  begin
    C := nil;
    if Owner <> nil then
      C := Owner.FindComponent(FProviderName);
    if not (C is TCustomProvider) then
      DatabaseErrorFmt('Provider "%s" not found', [FProviderName], Self);
    FProvider := TCustomProvider(C);
    FProvider.FreeNotification(Self);
  end;
  Result := FProvider;
end;

{ FSource's fields as field definitions }
procedure TCustomClientDataSet.FieldDefsOfSource;
var
  I: Integer;
  F: TField;
  Def: TFieldDef;
  Kind: TFieldType;
begin
  FieldDefs.Clear;
  FSourceFields := nil;
  for I := 0 to FSource.FieldCount - 1 do
  begin
    F := FSource.Fields[I];
    Kind := F.DataType;
    { the numbers are the source's to give }
    if Kind = ftAutoInc then
      Kind := ftInteger;
    Def := TFieldDef.Create(FieldDefs, F.FieldName, Kind, F.Size, F.Required and (F.DataType <> ftAutoInc) and
      (F.FieldKind = fkData), FieldDefs.Count + 1);
    if F is TNumericField then
      Def.Precision := 0;
    if F.ReadOnly or not (F.FieldKind in [fkData, fkInternalCalc]) then
      Def.Attributes := Def.Attributes + [faReadOnly];
    SetLength(FSourceFields, Length(FSourceFields) + 1);
    FSourceFields[High(FSourceFields)] := F;
  end;
end;

procedure TCustomClientDataSet.InternalInitFieldDefs;
begin
  if LoadsFile or (Provider = nil) then
  begin
    inherited InternalInitFieldDefs;
    Exit;
  end;
  FSource := FProvider.OpenSource(Self, FParams, FCommandText);
  try
    FieldDefsOfSource;
  finally
    LeaveSource;
  end;
end;

procedure TCustomClientDataSet.LeaveSource;
begin
  if FSource = nil then
    Exit;
  FSource := nil;
  FSourceFields := nil;
  if FProvider <> nil then
    FProvider.CloseSource(Self);
end;

procedure TCustomClientDataSet.InternalOpen;
var
  I: Integer;
  F: TField;
begin
  if not FFromPacket and not LoadsFile then
  begin
    if Provider <> nil then
    begin
      Notify(FBeforeGetRecords);
      FSource := FProvider.OpenSource(Self, FParams, FCommandText);
      FSource.FreeNotification(Self);
      FieldDefsOfSource;
      FFirstRead := True;
    end
    else if (FieldDefs.Count = 0) and (Fields.Count = 0) then
      DatabaseError(SNoDataProvider, Self)
    else if FieldDefs.Count = 0 then
      InitFieldDefsFromFields;
    if DefaultFields then
      CreateFields;
    BindFields(True);
  end;
  try
    inherited InternalOpen;
  except
    LeaveSource;
    raise;
  end;
  { the provider finds the records by the source's flags }
  for I := 0 to High(FSourceFields) do
  begin
    F := FindField(FSourceFields[I].FieldName);
    if F = nil then
      Continue;
    F.ProviderFlags := [];
    if FSourceFields[I].FieldKind = fkData then
      F.ProviderFlags := FSourceFields[I].ProviderFlags;
    F.Origin := FSourceFields[I].Origin;
  end;
  if LinksByIndex then
    SetLinkRange(FMasterLink.Fields);
  if (FSource <> nil) and (PacketRecords = -1) then
    while GetNextPacket > 0 do;
end;

procedure TCustomClientDataSet.InternalClose;
var
  I: Integer;
begin
  LeaveSource;
  { calculations know the fields, which may go }
  FFieldCalcs.Clear;
  if FAggregates <> nil then
    for I := 0 to FAggregates.Count - 1 do
      FreeAndNil(FAggregates[I].FCalc);
  inherited InternalClose;
end;

{ The records again; only a provider has other ones }
procedure TCustomClientDataSet.InternalRefresh;
begin
  if ChangeCount > 0 then
    DatabaseError(SErrApplyUpdBeforeRefresh, Self);
  if Provider <> nil then
    inherited InternalRefresh;
end;

{ --- the source's records --- }

function TCustomClientDataSet.Fetch: Boolean;
begin
  Result := False;
  if FSource = nil then
    Exit;
  if not FFirstRead then
    FSource.Next;
  FFirstRead := False;
  Result := not FSource.EOF;
  if Result then
    Exit;
  LeaveSource;
  Notify(FAfterGetRecords);
end;

function TCustomClientDataSet.LoadField(FieldDef: TFieldDef; Buffer: Pointer; out CreateBlob: Boolean): Boolean;
var
  F: TField;
  B: TBytes;
begin
  F := FSourceFields[FieldDef.FieldNo - 1];
  CreateBlob := F.IsBlob;
  Result := not F.IsNull;
  if CreateBlob or not Result then
    Exit;
  if F.FieldKind in [fkData, fkCalculated, fkInternalCalc] then
  begin
    { with room for what this dataset would read }
    SetLength(B, F.DataSize + 8);
    Result := F.GetData(@B[0], False);
    if Result then
      Move(B[0], Buffer^, F.DataSize);
    Exit;
  end;
  { a lookup field's value is no data of the source's }
  Result := False;
end;

procedure TCustomClientDataSet.LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField);
var
  B: TBytes;
begin
  B := FSourceFields[FieldDef.FieldNo - 1].AsBytes;
  ABlobBuf^.BlobBuffer^.Size := Length(B);
  if Length(B) = 0 then
    Exit;
  ReAllocMem(ABlobBuf^.BlobBuffer^.Buffer, Length(B));
  Move(B[0], ABlobBuf^.BlobBuffer^.Buffer^, Length(B));
end;

function TCustomClientDataSet.GetNextPacket: Integer;
begin
  Result := inherited GetNextPacket;
end;

{ --- parameters --- }

procedure TCustomClientDataSet.SetParams(Value: TParams);
begin
  FParams.Assign(Value);
end;

procedure TCustomClientDataSet.FetchParams;
begin
  if Provider = nil then
    DatabaseError(SNoDataProvider, Self);
  FParams.Clear;
  FProvider.GetSourceParams(FParams);
end;

procedure TCustomClientDataSet.Execute;
begin
  if Provider = nil then
    DatabaseError(SNoDataProvider, Self);
  Notify(FBeforeExecute);
  FProvider.ExecuteSource(Self, FParams, FCommandText);
  Notify(FAfterExecute);
end;

procedure TCustomClientDataSet.SetOptionalParam(const ParamName: string; const Value: OleVariant;
  IncludeInDelta: Boolean);
begin
  PacketParams.Values[ParamName] := VarToStr(Value);
end;

function TCustomClientDataSet.GetOptionalParam(const ParamName: string): OleVariant;
begin
  Result := Null;
  if PacketParams.IndexOfName(ParamName) >= 0 then
    Result := PacketParams.Values[ParamName];
end;

{ --- applying --- }

function TCustomClientDataSet.ApplyUpdates(MaxErrors: Integer): Integer;
begin
  CheckBrowseMode;
  if Provider = nil then
    DatabaseError(SNoDataProvider, Self);
  Notify(FBeforeApplyUpdates);
  Result := ApplyChanges(MaxErrors);
  Notify(FAfterApplyUpdates);
end;

procedure TCustomClientDataSet.ApplyStart;
begin
  FProvider.StartUpdates(Self);
end;

procedure TCustomClientDataSet.ApplyRecUpdate(UpdateKind: TUpdateKind);
begin
  FProvider.UpdateRecord(Self, UpdateKind);
end;

procedure TCustomClientDataSet.ApplyFinish(Commit: Boolean);
begin
  FProvider.EndUpdates(Self, Commit);
end;

function TCustomClientDataSet.OnReconcileUpdate(E: EUpdateError; Kind: TUpdateKind): TBufReconcile;
var
  Error: EReconcileError;
  Action: TReconcileAction;
begin
  Action := raSkip;
  if Assigned(FOnReconcileError) then
  begin
    Error := EReconcileError.Create(E.Message, E.Context, E.ErrorCode, E.PreviousError);
    try
      FOnReconcileError(Self, Error, Kind, Action);
    finally
      Error.Free;
    end;
  end;
  Result := TBufReconcile(Ord(Action));
end;

{ --- packets --- }

procedure TCustomClientDataSet.SaveToStream(Stream: TStream; Format: TDataPacketFormat);
begin
  CheckActive;
  inherited SaveToStream(Stream, Format);
end;

procedure TCustomClientDataSet.LoadFromStream(Stream: TStream);
const
  { how Delphi's own binary packets begin }
  Delphis: array[0..3] of Byte = ($96, $19, $E0, $BD);
var
  B: array[0..3] of Byte;
  Start: Int64;
begin
  Close;
  Start := Stream.Position;
  if (Stream.Read(B, 4) = 4) and CompareMem(@B, @Delphis, 4) then
    DatabaseError(SDelphiBinary, Self);
  Stream.Position := Start;
  FFromPacket := True;
  try
    inherited LoadFromStream(Stream, dfAny);
  finally
    FFromPacket := False;
  end;
end;

procedure TCustomClientDataSet.LoadFromFile(const AFileName: string);
var
  S: TFileStream;
  Name: string;
begin
  Name := AFileName;
  if Name = '' then
    Name := FileName;
  Close;
  S := TFileStream.Create(Name, fmOpenRead or fmShareDenyWrite);
  try
    LoadFromStream(S);
  finally
    S.Free;
  end;
end;

procedure TCustomClientDataSet.SaveToFile(const AFileName: string; Format: TDataPacketFormat);
var
  S: TFileStream;
  Name: string;
begin
  CheckActive;
  Name := AFileName;
  if Name = '' then
    Name := FileName;
  if (Format = dfBinary) and SameText(ExtractFileExt(Name), '.xml') then
    Format := dfXML;
  S := TFileStream.Create(Name, fmCreate);
  try
    SaveToStream(S, Format);
  finally
    S.Free;
  end;
end;

{ A packet's bytes as a string }
function PacketOf(D: TCustomClientDataSet; Format: TDataPacketFormat): string;
var
  S: TMemoryStream;
begin
  Result := '';
  S := TMemoryStream.Create;
  try
    D.SaveToStream(S, Format);
    SetString(Result, PAnsiChar(S.Memory), S.Size);
  finally
    S.Free;
  end;
end;

procedure TCustomClientDataSet.LoadPacket(const S: string);
var
  M: TMemoryStream;
begin
  M := TMemoryStream.Create;
  try
    if S <> '' then
      M.WriteBuffer(S[1], Length(S));
    M.Position := 0;
    LoadFromStream(M);
  finally
    M.Free;
  end;
end;

function TCustomClientDataSet.GetData: OleVariant;
begin
  Result := Null;
  if Active then
  begin
    CheckBrowseMode;
    Result := PacketOf(Self, dfBinary);
  end;
end;

procedure TCustomClientDataSet.SetData(const Value: OleVariant);
begin
  if VarIsNull(Value) or VarIsEmpty(Value) then
    Close
  else
    LoadPacket(string(Value));
end;

function TCustomClientDataSet.GetXMLData: string;
begin
  Result := '';
  if Active then
  begin
    CheckBrowseMode;
    Result := PacketOf(Self, dfXML);
  end;
end;

procedure TCustomClientDataSet.SetXMLData(const Value: string);
begin
  if Value = '' then
    Close
  else
    LoadPacket(Value);
end;

function TCustomClientDataSet.GetDelta: OleVariant;
var
  M: TMemoryStream;
  W: TXMLDatapacketReader;
  S: string;
begin
  CheckBrowseMode;
  Result := Null;
  if ChangeCount = 0 then
    Exit;
  M := TMemoryStream.Create;
  try
    W := TXMLUTF8DatapacketReader.Create(Self, M);
    try
      W.Delta := True;
      GetDeltaPacket(W);
    finally
      W.Free;
    end;
    SetString(S, PAnsiChar(M.Memory), M.Size);
    Result := S;
  finally
    M.Free;
  end;
end;

function TCustomClientDataSet.GetDataSize: Integer;
begin
  Result := 0;
  if Active then
    Result := Length(PacketOf(Self, dfBinary));
end;

procedure TCustomClientDataSet.AppendData(const Data: OleVariant; HitEOF: Boolean);
var
  D: TClientDataSet;
  I: Integer;
  F: TField;
  Log: Boolean;
begin
  if VarIsNull(Data) or VarIsEmpty(Data) then
    Exit;
  if not Active then
  begin
    Self.Data := Data;
    Exit;
  end;
  CheckBrowseMode;
  D := TClientDataSet.Create(nil);
  DisableControls;
  Log := LogChanges;
  try
    D.Data := Data;
    { records that were there from the start, not changes }
    if Log and (ChangeCount = 0) then
      LogChanges := False;
    while not D.EOF do
    begin
      Append;
      for I := 0 to D.FieldCount - 1 do
      begin
        F := FindField(D.Fields[I].FieldName);
        if (F <> nil) and not D.Fields[I].IsNull then
          if F.IsBlob then
            F.AsBytes := D.Fields[I].AsBytes
          else
            F.Assign(D.Fields[I]);
      end;
      Post;
      D.Next;
    end;
  finally
    if LogChanges <> Log then
      LogChanges := Log;
    EnableControls;
    D.Free;
  end;
end;

{ --- indexes and the master --- }

procedure TCustomClientDataSet.AddIndex(const Name, Fields: string; Options: TIndexOptions;
  const DescFields: string; const CaseInsFields: string; const GroupingLevel: Integer);
begin
  if Active then
    CheckBrowseMode;
  inherited AddIndex(Name, Fields, Options, DescFields, CaseInsFields);
end;

procedure TCustomClientDataSet.GetIndexNames(List: TStrings);
var
  I: Integer;
begin
  List.BeginUpdate;
  try
    List.Clear;
    for I := 0 to IndexDefs.Count - 1 do
      if Pos('_ORDER', IndexDefs[I].Name) = 0 then
        List.Add(IndexDefs[I].Name);
  finally
    List.EndUpdate;
  end;
end;

function TCustomClientDataSet.GetDataSource: TDataSource;
begin
  Result := nil;
  if FMasterLink <> nil then
    Result := FMasterLink.DataSource;
end;

procedure TCustomClientDataSet.SetMasterSource(Value: TDataSource);
begin
  if (Value <> nil) and IsLinkedTo(Value) then
    DatabaseError(SErrCircularDataSourceReferenceNotAllowed, Self);
  FMasterLink.DataSource := Value;
  if Value <> nil then
    Value.FreeNotification(Self);
end;

function TCustomClientDataSet.GetMasterFields: string;
begin
  Result := FMasterLink.FieldNames;
end;

procedure TCustomClientDataSet.SetMasterFields(const Value: string);
begin
  FMasterLink.FieldNames := Value;
end;

{ Only the records of the master's current one are to be seen }
function TCustomClientDataSet.LinksByIndex: Boolean;
begin
  Result := (FMasterLink <> nil) and FMasterLink.Active and (FMasterLink.Fields.Count > 0);
end;

procedure TCustomClientDataSet.MasterChanged(Sender: TObject);
begin
  if not Active or not LinksByIndex then
    Exit;
  CheckBrowseMode;
  SetLinkRange(FMasterLink.Fields);
  First;
end;

procedure TCustomClientDataSet.MasterDisabled(Sender: TObject);
begin
  if Active then
    CancelRange;
end;

{ A new record belongs to the master's current one }
procedure TCustomClientDataSet.DoOnNewRecord;
var
  I: Integer;
begin
  if LinksByIndex then
    for I := 0 to FMasterLink.Fields.Count - 1 do
      if I < IndexFieldCount then
        IndexFields[I].Assign(TField(FMasterLink.Fields[I]));
  inherited DoOnNewRecord;
end;

procedure TCustomClientDataSet.CloneCursor(Source: TCustomBufDataset; Reset: Boolean; KeepSettings: Boolean);
var
  S: TCustomClientDataSet;
begin
  if not KeepSettings then
  begin
    MasterSource := nil;
    MasterFields := '';
    AggregatesActive := False;
    Aggregates.Clear;
    FProvider := nil;
    FProviderName := '';
  end;
  FFromPacket := True;
  try
    inherited CloneCursor(Source, Reset, KeepSettings);
  finally
    FFromPacket := False;
  end;
  if KeepSettings or Reset or not (Source is TCustomClientDataSet) then
    Exit;
  S := TCustomClientDataSet(Source);
  ReadOnly := S.ReadOnly;
  FProvider := S.FProvider;
  if FProvider <> nil then
    FProvider.FreeNotification(Self);
  Aggregates := S.Aggregates;
  AggregatesActive := S.AggregatesActive;
  MasterFields := S.MasterFields;
  MasterSource := S.MasterSource;
end;

{ --- aggregates in the dataset --- }

procedure TCustomClientDataSet.SetAggregates(Value: TAggregates);
begin
  FAggregates.Assign(Value);
end;

procedure TCustomClientDataSet.SetAggregatesActive(Value: Boolean);
begin
  if Value = FAggregatesActive then
    Exit;
  FAggregatesActive := Value;
  if Active then
  begin
    UpdateAggregates;
    DataEvent(deRecordChange, 0);
  end;
end;

procedure TCustomClientDataSet.UpdateAggregates;
var
  I: Integer;
begin
  if FAggregatesActive and (FAggregates <> nil) then
    for I := 0 to FAggregates.Count - 1 do
      if Assigned(FAggregates[I].OnUpdate) and FAggregates[I].InUse then
        FAggregates[I].OnUpdate(FAggregates[I]);
end;

procedure TCustomClientDataSet.DoAfterOpen;
begin
  UpdateAggregates;
  inherited DoAfterOpen;
end;

procedure TCustomClientDataSet.DoAfterPost;
begin
  UpdateAggregates;
  inherited DoAfterPost;
end;

procedure TCustomClientDataSet.DoAfterDelete;
begin
  UpdateAggregates;
  inherited DoAfterDelete;
end;

function TCustomClientDataSet.GetAggregateValue(Field: TField): Variant;
var
  F: TAggregateField;
  I: Integer;
begin
  Result := Null;
  F := Field as TAggregateField;
  if not FAggregatesActive or not Active or not FitsIndex(Self, F.IndexName, F.GroupingLevel) then
    Exit;
  I := FFieldCalcs.IndexOf(F.Expression);
  if I < 0 then
    I := FFieldCalcs.AddObject(F.Expression, TAggCalc.Create(Self, F.Expression));
  Result := TAggCalc(FFieldCalcs.Objects[I]).Calculate(F.GroupingLevel);
end;

end.
