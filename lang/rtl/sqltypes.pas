unit SQLTypes;
{ gxPascal's SQLTypes: the types SQLDB and its connections share, by Free Pascal's names }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes;

type
  { What to ask a database about itself }
  TSchemaType = (stNoSchema, stTables, stSysTables, stProcedures, stColumns, stProcedureParams, stIndexes,
    stPackages, stSchemata, stSequences);

  TStatementType = (stUnknown, stSelect, stInsert, stUpdate, stDelete, stDDL, stGetSegment, stPutSegment,
    stExecProcedure, stStartTrans, stCommit, stRollback, stSelectForUpd);

  { What a connection tells of in OnLog }
  TDBEventType = (detCustom, detPrepare, detExecute, detFetch, detCommit, detRollBack, detParamValue,
    detActualSQL);
  TDBEventTypes = set of TDBEventType;

  { What stands before and after a field's name }
  TQuoteChars = array[0..1] of Char;

  TSqlObjectIdentifierList = class;

  { A table's (procedure's ...) name, with its schema's (Free Pascal spells it so) }
  TSqlObjectIdenfier = class(TCollectionItem)
  private
    FObjectName, FSchemaName: string;
  public
    constructor Create(ACollection: TSqlObjectIdentifierList; const AObjectName: string;
      const ASchemaName: string = '');
    { schema.name, or only the name }
    function FullName: string;
    property SchemaName: string read FSchemaName write FSchemaName;
    property ObjectName: string read FObjectName write FObjectName;
  end;

  TSqlObjectIdentifierList = class(TCollection)
  private
    function GetIdentifier(Index: Integer): TSqlObjectIdenfier;
    procedure SetIdentifier(Index: Integer; AValue: TSqlObjectIdenfier);
  public
    function AddIdentifier: TSqlObjectIdenfier; overload;
    function AddIdentifier(const AObjectName: string; const ASchemaName: string = ''): TSqlObjectIdenfier;
      overload;
    property Identifiers[Index: Integer]: TSqlObjectIdenfier read GetIdentifier write SetIdentifier; default;
  end;

implementation

constructor TSqlObjectIdenfier.Create(ACollection: TSqlObjectIdentifierList; const AObjectName: string;
  const ASchemaName: string);
begin
  inherited Create(ACollection);
  FObjectName := AObjectName;
  FSchemaName := ASchemaName;
end;

function TSqlObjectIdenfier.FullName: string;
begin
  if FSchemaName = '' then
    Result := FObjectName
  else
    Result := FSchemaName + '.' + FObjectName;
end;

function TSqlObjectIdentifierList.GetIdentifier(Index: Integer): TSqlObjectIdenfier;
begin
  Result := TSqlObjectIdenfier(Items[Index]);
end;

procedure TSqlObjectIdentifierList.SetIdentifier(Index: Integer; AValue: TSqlObjectIdenfier);
begin
  Items[Index] := AValue;
end;

function TSqlObjectIdentifierList.AddIdentifier: TSqlObjectIdenfier;
begin
  Result := TSqlObjectIdenfier(Add);
end;

function TSqlObjectIdentifierList.AddIdentifier(const AObjectName: string; const ASchemaName: string):
  TSqlObjectIdenfier;
begin
  Result := AddIdentifier;
  Result.FObjectName := AObjectName;
  Result.FSchemaName := ASchemaName;
end;

end.
