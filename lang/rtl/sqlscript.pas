unit SQLScript;
{ gxPascal's SQLScript: a text of many SQL statements run one after the other, by Free Pascal's names.
  Statements end at Terminator (;), not in comments, 'texts' and "names", nor in $$ ... $$ when UseDollarString
  is on. SET TERM changes the terminator, COMMIT commits, and #IFDEF, #IFNDEF, #ELSE, #ENDIF, #DEFINE and
  #UNDEF, each ended by a terminator too, leave parts out }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, SysUtils;

const
  { the separators there always are }
  MinSQLSeps = 5;

type
  TSQLScriptStatementEvent = procedure(Sender: TObject; Statement: TStrings; var StopExecution: Boolean) of
    object;
  TSQLScriptDirectiveEvent = procedure(Sender: TObject; Directive, Argument: AnsiString;
    var StopExecution: Boolean) of object;
  TSQLScriptExceptionEvent = procedure(Sender: TObject; Statement: TStrings; TheException: Exception;
    var Continue: Boolean) of object;
  TSQLSkipMode = (smNone, smIfBranch, smElseBranch, smAll);

  ESQLScript = class(Exception);

  TCustomSQLScript = class(TComponent)
  private
    FScript, FStatement, FStripped, FDirectives, FDefines, FDollarStrings: TStrings;
    FTerminator: AnsiString;
    { where the next statement starts }
    FLine, FCol: Integer;
    FAutoCommit, FCommentsInSQL, FUseSetTerm, FUseCommit, FUseDefines, FUseDollarString, FAborted: Boolean;
    { conditionals: which branch is left out, whether we are in it, and those around it }
    FSkipMode: TSQLSkipMode;
    FSkipping: Boolean;
    FOuterModes: array of TSQLSkipMode;
    FOuterSkipping: array of Boolean;
    FOnException: TSQLScriptExceptionEvent;
    procedure ScriptChanged(Sender: TObject);
    procedure SetScript(Value: TStrings);
    procedure SetDefines(const Value: TStrings);
    procedure SetDirectives(Value: TStrings);
    procedure SetDollarStrings(AValue: TStrings);
    function GetLine: Integer;
    procedure Put(const S: string; NewLine, Comment: Boolean);
    function TakeUntil(const Ends: array of string; Comment, Drop: Boolean): Integer;
    procedure TakeEnd(const S: string; Comment, Drop: Boolean);
    procedure TakeQuoted(const Quote: string);
    function DollarQuotes: TStringList;
    function FindDirective(const S: string): string;
    procedure RunDirective(const Directive, Argument: string);
    function GoOnAfter(E: Exception; Statement: TStrings; const Text, Argument: string): Boolean;
    procedure OpenConditional(Skip: Boolean);
    procedure CloseConditional;
  protected
    procedure ClearStatement; virtual;
    procedure InternalStatement(Statement: TStrings; var StopExecution: Boolean); virtual;
    procedure InternalDirective(Directive, Argument: string; var StopExecution: Boolean); virtual;
    procedure InternalCommit(CommitRetaining: Boolean = True); virtual;
    { #IFDEF and its like: False when Directive is something else }
    function ProcessConditional(Directive: string; Param: string): Boolean; virtual;
    { Reads the next statement, and gives its text }
    function NextStatement: AnsiString; virtual;
    procedure ProcessStatement; virtual;
    { Whether there is more of the script }
    function Available: Boolean; virtual;
    { Adds the directives we know to Directives }
    procedure DefaultDirectives; virtual;
    procedure ExecuteStatement(Statement: TStrings; var StopExecution: Boolean); virtual; abstract;
    procedure ExecuteDirective(Directive, Argument: string; var StopExecution: Boolean); virtual; abstract;
    procedure ExecuteCommit(CommitRetaining: Boolean = True); virtual; abstract;
    property Aborted: Boolean read FAborted;
    property Line: Integer read GetLine;
    property AutoCommit: Boolean read FAutoCommit write FAutoCommit;
    property CommentsInSQL: Boolean read FCommentsInSQL write FCommentsInSQL;
    property UseSetTerm: Boolean read FUseSetTerm write FUseSetTerm;
    property UseCommit: Boolean read FUseCommit write FUseCommit;
    property UseDefines: Boolean read FUseDefines write FUseDefines;
    property UseDollarString: Boolean read FUseDollarString write FUseDollarString;
    { the names of $name$ ... $name$ }
    property DollarStrings: TStrings read FDollarStrings write SetDollarStrings;
    property Defines: TStrings read FDefines write SetDefines;
    property Directives: TStrings read FDirectives write SetDirectives;
    property Script: TStrings read FScript write SetScript;
    property Terminator: AnsiString read FTerminator write FTerminator;
    property OnException: TSQLScriptExceptionEvent read FOnException write FOnException;
  public
    constructor Create(AnOwner: TComponent); override;
    destructor Destroy; override;
    procedure Execute; virtual;
  end;

  { A script whose statements go to events }
  TEventSQLScript = class(TCustomSQLScript)
  private
    FOnSQLStatement: TSQLScriptStatementEvent;
    FOnDirective: TSQLScriptDirectiveEvent;
    FOnCommit, FBeforeExecute, FAfterExecute: TNotifyEvent;
  protected
    procedure ExecuteStatement(SQLStatement: TStrings; var StopExecution: Boolean); override;
    procedure ExecuteDirective(Directive, Argument: string; var StopExecution: Boolean); override;
    procedure ExecuteCommit(CommitRetaining: Boolean = True); override;
  public
    procedure Execute; override;
    property Aborted;
    property Line;
  published
    property UseDollarString;
    property DollarStrings;
    property Directives;
    property Defines;
    property Script;
    property Terminator;
    property CommentsInSQL;
    property UseSetTerm;
    property UseCommit;
    property UseDefines;
    property OnException;
    property OnSQLStatement: TSQLScriptStatementEvent read FOnSQLStatement write FOnSQLStatement;
    property OnDirective: TSQLScriptDirectiveEvent read FOnDirective write FOnDirective;
    property OnCommit: TNotifyEvent read FOnCommit write FOnCommit;
    property BeforeExecute: TNotifyEvent read FBeforeExecute write FBeforeExecute;
    property AfterExecute: TNotifyEvent read FAfterExecute write FAfterExecute;
  end;

implementation

resourcestring
  SErrIfXXXNestingLimitReached = '#IFDEF nesting limit reached';
  SErrInvalidEndif = '#ENDIF without #IFDEF';
  SErrInvalidElse = '#ELSE without #IFDEF';

const
  MaxNesting = 255;

constructor TCustomSQLScript.Create(AnOwner: TComponent);
var
  L: TStringList;
begin
  inherited Create(AnOwner);
  L := TStringList.Create;
  L.OnChange := ScriptChanged;
  FScript := L;
  L := TStringList.Create;
  L.Sorted := True;
  L.Duplicates := dupIgnore;
  FDefines := L;
  FStatement := TStringList.Create;
  FStripped := TStringList.Create;
  FDirectives := TStringList.Create;
  FDollarStrings := TStringList.Create;
  FTerminator := ';';
  FCommentsInSQL := True;
  FUseSetTerm := True;
  FUseCommit := True;
  FUseDefines := True;
  ScriptChanged(nil);
  DefaultDirectives;
end;

destructor TCustomSQLScript.Destroy;
begin
  FScript.Free;
  FDefines.Free;
  FStatement.Free;
  FStripped.Free;
  FDirectives.Free;
  FDollarStrings.Free;
  inherited Destroy;
end;

procedure TCustomSQLScript.ScriptChanged(Sender: TObject);
begin
  FLine := 1;
  FCol := 1;
end;

procedure TCustomSQLScript.SetScript(Value: TStrings);
begin
  FScript.Assign(Value);
  ScriptChanged(nil);
end;

procedure TCustomSQLScript.SetDefines(const Value: TStrings);
begin
  FDefines.Assign(Value);
end;

procedure TCustomSQLScript.SetDollarStrings(AValue: TStrings);
begin
  FDollarStrings.Assign(AValue);
end;

procedure TCustomSQLScript.SetDirectives(Value: TStrings);
var
  I: Integer;
  S: string;
begin
  FDirectives.Clear;
  if Value <> nil then
    for I := 0 to Value.Count - 1 do
    begin
      S := UpperCase(Trim(StringReplace(StringReplace(Value[I], #13, ' ', [rfReplaceAll]), #10, ' ',
        [rfReplaceAll])));
      if S <> '' then
        FDirectives.Add(S);
    end;
  DefaultDirectives;
end;

{ The order matters: the first one a statement starts with counts }
procedure TCustomSQLScript.DefaultDirectives;

  procedure Know(const Names: array of string);
  var
    I: Integer;
  begin
    for I := 0 to High(Names) do
      if FDirectives.IndexOf(Names[I]) < 0 then
        FDirectives.Add(Names[I]);
  end;

begin
  if FUseSetTerm then
    Know(['SET TERM']);
  if FUseCommit then
    Know(['COMMIT WORK', 'COMMIT RETAIN', 'COMMIT']);
  if FUseDefines then
    Know(['#IFDEF', '#IFNDEF', '#ELSE', '#ENDIF', '#DEFINE', '#UNDEF', '#UNDEFINE']);
end;

function TCustomSQLScript.GetLine: Integer;
begin
  Result := FLine - 1;
end;

{ --- reading statements --- }

procedure TCustomSQLScript.ClearStatement;
begin
  FStatement.Clear;
  FStripped.Clear;
end;

function TCustomSQLScript.Available: Boolean;
begin
  Result := (FLine < FScript.Count) or ((FLine = FScript.Count) and (FCol < Length(FScript[FLine - 1])));
end;

{ S to the end of the statement, and of the one without comments }
procedure TCustomSQLScript.Put(const S: string; NewLine, Comment: Boolean);

  procedure PutTo(L: TStrings);
  begin
    if NewLine or (L.Count = 0) then
      L.Add(S)
    else
      L[L.Count - 1] := L[L.Count - 1] + S;
  end;

begin
  PutTo(FStatement);
  if not Comment then
    PutTo(FStripped);
end;

{ The script up to the first of Ends (its number; -1 when the script ends before), which stays unread }
function TCustomSQLScript.TakeUntil(const Ends: array of string; Comment, Drop: Boolean): Integer;
var
  S: string;
  I, P, First: Integer;
begin
  Result := -1;
  while (Result < 0) and (FLine <= FScript.Count) do
  begin
    S := Copy(FScript[FLine - 1], FCol, MaxInt);
    First := Length(S) + 1;
    for I := 0 to High(Ends) do
    begin
      P := Pos(Ends[I], S);
      if (P > 0) and (P < First) then
      begin
        First := P;
        Result := I;
      end;
    end;
    if not Drop then
      Put(Copy(S, 1, First - 1), FCol = 1, Comment);
    if Result >= 0 then
      Inc(FCol, First - 1)
    else
    begin
      Inc(FLine);
      FCol := 1;
    end;
  end;
end;

{ S, which is what comes next }
procedure TCustomSQLScript.TakeEnd(const S: string; Comment, Drop: Boolean);
begin
  if not Drop then
    Put(S, False, Comment);
  Inc(FCol, Length(S));
end;

{ A text from Quote to Quote }
procedure TCustomSQLScript.TakeQuoted(const Quote: string);
begin
  TakeEnd(Quote, False, False);
  if TakeUntil([Quote], False, False) >= 0 then
    TakeEnd(Quote, False, False);
end;

function TCustomSQLScript.DollarQuotes: TStringList;
var
  I: Integer;
begin
  Result := TStringList.Create;
  Result.Add('$$');
  for I := 0 to FDollarStrings.Count - 1 do
    Result.Add('$' + FDollarStrings[I] + '$');
end;

function TCustomSQLScript.NextStatement: AnsiString;
var
  Ends: array of string;
  Dollars: TStringList;
  I: Integer;

  { the empty lines at the start }
  procedure CutTop(L: TStrings);
  begin
    while (L.Count > 0) and (Trim(L[0]) = '') do
      L.Delete(0);
  end;

begin
  ClearStatement;
  SetLength(Ends, MinSQLSeps);
  Ends[0] := FTerminator;
  Ends[1] := '/*';
  Ends[2] := '--';
  Ends[3] := '"';
  Ends[4] := '''';
  if FUseDollarString then
  begin
    Dollars := DollarQuotes;
    SetLength(Ends, MinSQLSeps + Dollars.Count);
    for I := 0 to Dollars.Count - 1 do
      Ends[MinSQLSeps + I] := Dollars[I];
    Dollars.Free;
  end;
  repeat
    I := TakeUntil(Ends, False, False);
    case I of
      -1: ;
      0: Inc(FCol, Length(FTerminator));
      1:
        begin
          TakeEnd('/*', True, not FCommentsInSQL);
          if TakeUntil(['*/'], True, not FCommentsInSQL) >= 0 then
            TakeEnd('*/', True, not FCommentsInSQL);
        end;
      2:
        begin
          { to the end of the line }
          if FCommentsInSQL then
            Put(Copy(FScript[FLine - 1], FCol, MaxInt), False, True);
          Inc(FLine);
          FCol := 1;
        end;
    else
      TakeQuoted(Ends[I]);
    end;
  until I <= 0;
  CutTop(FStatement);
  CutTop(FStripped);
  Result := FStatement.Text;
end;

{ --- running them --- }

procedure TCustomSQLScript.Execute;
begin
  FSkipMode := smNone;
  FSkipping := False;
  FOuterModes := nil;
  FOuterSkipping := nil;
  FAborted := False;
  ScriptChanged(nil);
  DefaultDirectives;
  repeat
    NextStatement;
    if Trim(FStripped.Text) <> '' then
      ProcessStatement;
  until FAborted or not Available;
end;

{ The directive S starts with, '' when it is a statement }
function TCustomSQLScript.FindDirective(const S: string): string;
var
  I, L: Integer;
begin
  for I := 0 to FDirectives.Count - 1 do
  begin
    Result := FDirectives[I];
    L := Length(Result);
    if (L > 0) and SameText(Copy(S, 1, L), Result) and ((Length(S) = L) or (S[L + 1] = ' ')) then
      Exit;
  end;
  Result := '';
end;

procedure TCustomSQLScript.ProcessStatement;
var
  S, Directive: string;
begin
  if FStatement.Count = 0 then
    Exit;
  S := Trim(FStripped.Text);
  Directive := FindDirective(S);
  if Directive <> '' then
    RunDirective(Directive, Trim(Copy(S, Length(Directive) + 1, MaxInt)))
  else if not FSkipping then
  begin
    InternalStatement(FStatement, FAborted);
    if FAutoCommit and not FAborted then
      InternalCommit;
  end;
end;

procedure TCustomSQLScript.RunDirective(const Directive, Argument: string);
begin
  if (Directive[1] = '#') and FUseDefines and ProcessConditional(Directive, Argument) then
    Exit;
  if FSkipping then
    Exit;
  if FUseCommit and not FAutoCommit and ((Directive = 'COMMIT') or (Directive = 'COMMIT WORK')) then
    InternalCommit(False)
  else if FUseCommit and not FAutoCommit and (Directive = 'COMMIT RETAIN') then
    InternalCommit(True)
  else if FUseSetTerm and (Directive = 'SET TERM') then
    FTerminator := Argument
  else
    InternalDirective(Directive, Argument, FAborted);
end;

{ Asks OnException whether to go on after E, about Statement or the lines Text and Argument }
function TCustomSQLScript.GoOnAfter(E: Exception; Statement: TStrings; const Text, Argument: string): Boolean;
var
  L: TStringList;
begin
  Result := False;
  if Assigned(FOnException) then
  begin
    L := TStringList.Create;
    try
      if Statement = nil then
      begin
        L.Add(Text);
        if Argument <> '' then
          L.Add(Argument);
        Statement := L;
      end;
      FOnException(Self, Statement, E, Result);
    finally
      L.Free;
    end;
  end;
end;

procedure TCustomSQLScript.InternalStatement(Statement: TStrings; var StopExecution: Boolean);
begin
  try
    ExecuteStatement(Statement, StopExecution);
  except
    on E: Exception do
      if not GoOnAfter(E, Statement, '', '') then
        raise;
  end;
end;

procedure TCustomSQLScript.InternalDirective(Directive, Argument: string; var StopExecution: Boolean);
begin
  try
    ExecuteDirective(Directive, Argument, StopExecution);
  except
    on E: Exception do
      if not GoOnAfter(E, nil, Directive, Argument) then
        raise;
  end;
end;

procedure TCustomSQLScript.InternalCommit(CommitRetaining: Boolean);
begin
  try
    ExecuteCommit(CommitRetaining);
  except
    on E: Exception do
      if not GoOnAfter(E, nil, 'COMMIT', '') then
        raise;
  end;
end;

{ --- conditionals --- }

procedure TCustomSQLScript.OpenConditional(Skip: Boolean);
var
  N: Integer;
begin
  N := Length(FOuterModes);
  if N = MaxNesting then
    raise ESQLScript.Create(SErrIfXXXNestingLimitReached);
  SetLength(FOuterModes, N + 1);
  SetLength(FOuterSkipping, N + 1);
  FOuterModes[N] := FSkipMode;
  FOuterSkipping[N] := FSkipping;
  if FSkipping then
    FSkipMode := smAll { inside a part left out: both branches are }
  else if Skip then
    FSkipMode := smIfBranch
  else
    FSkipMode := smElseBranch;
  FSkipping := FSkipping or Skip;
end;

procedure TCustomSQLScript.CloseConditional;
var
  N: Integer;
begin
  N := Length(FOuterModes) - 1;
  if N < 0 then
    raise ESQLScript.Create(SErrInvalidEndif);
  FSkipMode := FOuterModes[N];
  FSkipping := FOuterSkipping[N];
  SetLength(FOuterModes, N);
  SetLength(FOuterSkipping, N);
end;

function TCustomSQLScript.ProcessConditional(Directive: string; Param: string): Boolean;
var
  I: Integer;
begin
  Result := True;
  I := FDefines.IndexOf(Param);
  if Directive = '#IFDEF' then
    OpenConditional(I < 0)
  else if Directive = '#IFNDEF' then
    OpenConditional(I >= 0)
  else if Directive = '#ENDIF' then
    CloseConditional
  else if Directive = '#ELSE' then
  begin
    if FOuterModes = nil then
      raise ESQLScript.Create(SErrInvalidElse);
    case FSkipMode of
      smIfBranch: FSkipping := False;
      smElseBranch: FSkipping := True;
    end;
  end
  else if Directive = '#DEFINE' then
  begin
    if not FSkipping then
      FDefines.Add(Param);
  end
  else if (Directive = '#UNDEF') or (Directive = '#UNDEFINE') then
  begin
    if not FSkipping and (I >= 0) then
      FDefines.Delete(I);
  end
  else
    Result := False;
end;

{ --- the script of events --- }

procedure TEventSQLScript.Execute;
begin
  if Assigned(FBeforeExecute) then
    FBeforeExecute(Self);
  inherited Execute;
  if Assigned(FAfterExecute) then
    FAfterExecute(Self);
end;

procedure TEventSQLScript.ExecuteStatement(SQLStatement: TStrings; var StopExecution: Boolean);
begin
  if Assigned(FOnSQLStatement) then
    FOnSQLStatement(Self, SQLStatement, StopExecution);
end;

procedure TEventSQLScript.ExecuteDirective(Directive, Argument: string; var StopExecution: Boolean);
begin
  if Assigned(FOnDirective) then
    FOnDirective(Self, Directive, Argument, StopExecution);
end;

procedure TEventSQLScript.ExecuteCommit(CommitRetaining: Boolean);
begin
  if Assigned(FOnCommit) then
    FOnCommit(Self);
end;

end.
