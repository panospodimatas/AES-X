program custapp1;
{ TCustomApplication: the command line's options, given here; what stops it; its log }
{$IFDEF FPC}{$MODE OBJFPC}{$H+}{$ENDIF}
uses SysUtils, Classes, CustApp;
type
  TApp = class(TCustomApplication)
  private
    FLine: TStringList;
    FRound: Integer;
  protected
    procedure DoRun; override;
    procedure DoLog(EventType: TEventType; const Msg: string); override;
    function GetParams(Index: Integer): string; override;
    function GetParamCount: Integer; override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Given(const Options: array of string);
    procedure Told(Sender: TObject; E: Exception);
  end;

constructor TApp.Create(AOwner: TComponent);
begin
  FLine := TStringList.Create;
  inherited Create(AOwner);
end;

destructor TApp.Destroy;
begin
  inherited Destroy;
  FLine.Free;
end;

function TApp.GetParamCount: Integer;
begin
  Result := FLine.Count;
end;

function TApp.GetParams(Index: Integer): string;
begin
  Result := '';
  if (Index > 0) and (Index <= FLine.Count) then
    Result := FLine[Index - 1];
end;

procedure TApp.DoLog(EventType: TEventType; const Msg: string);
begin
  WriteLn('log ', Ord(EventType), ' ', Msg);
end;

procedure TApp.Told(Sender: TObject; E: Exception);
begin
  WriteLn('told ', E.Message);
end;

procedure TApp.DoRun;
begin
  Inc(FRound);
  WriteLn('round ', FRound);
  if FRound = 2 then
    raise Exception.Create('second');
  if FRound = 3 then
    Terminate(3);
end;

procedure TApp.Given(const Options: array of string);
var
  O, N: TStringList;
  A: TStringArray;
  I: Integer;
  S: string;
begin
  FLine.Clear;
  for I := 0 to High(Options) do
    FLine.Add(Options[I]);
  WriteLn('== ', FLine.CommaText);
  O := TStringList.Create;
  N := TStringList.Create;
  WriteLn('[', StringReplace(CheckOptions('abc:d::F', ['alpha', 'beta:', 'gamma::', 'File:'], O, N, True), LineEnding, ' / ', [rfReplaceAll]), ']');
  WriteLn(O.CommaText, ' | ', N.CommaText);
  O.Free;
  N.Free;
  WriteLn(HasOption('a', 'alpha'), ' ', HasOption('c', 'beta'), ' ', HasOption('FILE'), ' "', GetOptionValue('c', 'beta'), '" "', GetOptionValue('gamma'), '"');
  A := GetOptionValues('c', 'beta');
  S := '';
  for I := 0 to High(A) do
    S := S + A[I] + ';';
  WriteLn(S);
  try
    WriteLn(Length(GetNonOptions('abc:d::F', ['alpha', 'beta:', 'gamma::', 'File:'])));
  except
    on E: EListError do
      WriteLn('list error');
  end;
end;

var
  A: TApp;
  L: TStringList;
begin
  A := TApp.Create(nil);
  A.Given(['-a', '--beta=2', '-c', 'x', 'file']);
  A.Given(['-ab', '-c', 'one', '-c', 'two', '--beta=three', '--gamma']);
  A.Given(['-z', '-', '--alpha=1', '--beta', '--none', 'v']);
  A.Given(['-d', 'opt', '-d', '--gamma=g=h']);
  A.Given(['-A', '--ALPHA', '--file=F']);
  A.CaseSensitiveOptions := False;
  A.Given(['-A', '--ALPHA', '--file=F']);
  A.OptionChar := '/';
  A.Given(['/a', '-x', '//beta=1']);
  WriteLn(A.CheckOptions('a', 'alpha  beta:'));
  A.Log(etInfo, 'one');
  A.Log(etWarning, '%d and %s', [2, 'three']);
  A.EventLogFilter := [etError];
  A.Log(etInfo, 'hidden');
  A.Log(etError, 'seen');
  A.OnException := @A.Told;
  A.Title := 'Title';
  A.Initialize;
  A.Run;
  WriteLn(A.Title, ' ', A.Terminated, ' ', ExitCode, ' ', A.ConsoleApplication);
  A.StopOnException := True;
  A.ExceptionExitCode := 9;
  A.FRound := 1;
  A.Initialize;
  A.Run;
  WriteLn(A.FRound, ' ', ExitCode);
  L := TStringList.Create;
  A.GetEnvironmentList(L, True);
  WriteLn(L.Count = GetEnvironmentVariableCount, ' ', (L.Count = 0) or (Pos('=', L[L.Count - 1]) = 0));
  L.Free;
  WriteLn(A.ExeName = ParamStr(0), ' ', A.Location = ExtractFilePath(ParamStr(0)));
  A.Free;
  ExitCode := 0;
end.
