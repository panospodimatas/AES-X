{
  gxPascal: the CustApp unit (Free Pascal's names, our own code): a console
  program as an object. A descendant's DoRun does the work until Terminate;
  the command line's options are read with HasOption, GetOptionValue and
  CheckOptions.
}
unit CustApp;

{$MODE DELPHI}{$H+}

interface

uses
  SysUtils, Classes;

type
  TStringArray = SysUtils.TStringArray;
  TExceptionEvent = procedure(Sender: TObject; E: Exception) of object;
  TEventLogTypes = set of TEventType;

  TCustomApplication = class(TComponent)
  private
    FEventLogFilter: TEventLogTypes;
    FOnException: TExceptionEvent;
    FTerminated: Boolean;
    FHelpFile: string;
    FTitle: string;
    FOptionChar: Char;
    FCaseSensitiveOptions: Boolean;
    FStopOnException: Boolean;
    FExceptionExitCode: Integer;
    function GetEnvironmentVar(VarName: string): string;
    function GetExeName: string;
    function GetLocation: string;
    procedure ListOptionValues(const S: string; var Values: TStringArray);
  protected
    { the value of the option at this parameter, '' when it has none }
    function GetOptionAtIndex(AIndex: Integer; IsLong: Boolean): string;
    procedure SetTitle(const AValue: string); virtual;
    function GetConsoleApplication: Boolean; virtual;
    procedure DoRun; virtual;
    function GetParams(Index: Integer): string; virtual;
    function GetParamCount: Integer; virtual;
    procedure DoLog(EventType: TEventType; const Msg: string); virtual;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure HandleException(Sender: TObject); virtual;
    procedure Initialize; virtual;
    procedure Run;
    procedure ShowException(E: Exception); virtual;
    procedure Terminate; overload; virtual;
    procedure Terminate(AExitCode: Integer); overload; virtual;
    { the last parameter that is the option, searched back from StartAt (-1: from the end); -1: it is not there }
    function FindOptionIndex(const S: string; var LongOpt: Boolean; StartAt: Integer = -1): Integer;
    { -c value, --name=value }
    function GetOptionValue(const S: string): string; overload;
    function GetOptionValue(const C: Char; const S: string): string; overload;
    function GetOptionValues(const C: Char; const S: string): TStringArray;
    function HasOption(const S: string): Boolean; overload;
    function HasOption(const C: Char; const S: string): Boolean; overload;
    { the options allowed: short ones as letters, long ones by name; after either a : wants an argument, :: may
      have one. What is wrong with the command line, '' when nothing is }
    function CheckOptions(const ShortOptions: string; const LongOpts: TStrings; Opts, NonOpts: TStrings; AllErrors: Boolean = False): string; overload;
    function CheckOptions(const ShortOptions: string; const LongOpts: array of string; Opts, NonOpts: TStrings; AllErrors: Boolean = False): string; overload;
    function CheckOptions(const ShortOptions: string; const LongOpts: TStrings; AllErrors: Boolean = False): string; overload;
    function CheckOptions(const ShortOptions: string; const LongOpts: array of string; AllErrors: Boolean = False): string; overload;
    function CheckOptions(const ShortOptions: string; const LongOpts: string; AllErrors: Boolean = False): string; overload;
    { the parameters that are no options and no option's argument }
    function GetNonOptions(const ShortOptions: string; const LongOpts: array of string): TStringArray; overload;
    procedure GetNonOptions(const ShortOptions: string; const LongOpts: array of string; NonOptions: TStrings); overload;
    procedure GetEnvironmentList(List: TStrings; NamesOnly: Boolean); overload;
    procedure GetEnvironmentList(List: TStrings); overload;
    procedure Log(EventType: TEventType; const Msg: string); overload;
    procedure Log(EventType: TEventType; const Fmt: string; const Args: array of const); overload;
    property ExeName: string read GetExeName;
    property HelpFile: string read FHelpFile write FHelpFile;
    property Terminated: Boolean read FTerminated;
    property Title: string read FTitle write SetTitle;
    property OnException: TExceptionEvent read FOnException write FOnException;
    property ConsoleApplication: Boolean read GetConsoleApplication;
    property Location: string read GetLocation;
    property Params[Index: Integer]: string read GetParams;
    property ParamCount: Integer read GetParamCount;
    property EnvironmentVariable[EnvName: string]: string read GetEnvironmentVar;
    property OptionChar: Char read FOptionChar write FOptionChar;
    property CaseSensitiveOptions: Boolean read FCaseSensitiveOptions write FCaseSensitiveOptions;
    property StopOnException: Boolean read FStopOnException write FStopOnException;
    property ExceptionExitCode: LongInt read FExceptionExitCode write FExceptionExitCode;
    property EventLogFilter: TEventLogTypes read FEventLogFilter write FEventLogFilter;
  end;

var
  CustomApplication: TCustomApplication = nil;

implementation

resourcestring
  SErrInvalidOption = 'Invalid option at position %d: "%s"';
  SErrNoOptionAllowed = 'Option at position %d does not allow an argument: %s';
  SErrOptionNeeded = 'Option at position %d needs an argument : %s';

constructor TCustomApplication.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FOptionChar := '-';
  FCaseSensitiveOptions := True;
end;

destructor TCustomApplication.Destroy;
begin
  inherited Destroy;
end;

{ ---- running ---- }

procedure TCustomApplication.Initialize;
begin
  FTerminated := False;
end;

procedure TCustomApplication.Run;
begin
  repeat
    try
      DoRun;
    except
      HandleException(Self);
    end;
  until FTerminated;
end;

procedure TCustomApplication.DoRun;
begin
end;

procedure TCustomApplication.Terminate;
begin
  Terminate(ExitCode);
end;

procedure TCustomApplication.Terminate(AExitCode: Integer);
begin
  ExitCode := AExitCode;
  FTerminated := True;
end;

procedure TCustomApplication.HandleException(Sender: TObject);
var
  O: TObject;
begin
  O := ExceptObject;
  if not (O is Exception) then
    SysUtils.ShowException(O, ExceptAddr)
  else if Assigned(FOnException) then
    FOnException(Sender, Exception(O))
  else
    ShowException(Exception(O));
  if FStopOnException then
    Terminate(FExceptionExitCode);
end;

procedure TCustomApplication.ShowException(E: Exception);
begin
  SysUtils.ShowException(E, ExceptAddr);
end;

{ ---- what it knows of itself ---- }

function TCustomApplication.GetExeName: string;
begin
  Result := ParamStr(0);
end;

function TCustomApplication.GetLocation: string;
begin
  Result := ExtractFilePath(GetExeName);
end;

procedure TCustomApplication.SetTitle(const AValue: string);
begin
  FTitle := AValue;
end;

function TCustomApplication.GetConsoleApplication: Boolean;
begin
  Result := IsConsole;
end;

function TCustomApplication.GetParams(Index: Integer): string;
begin
  Result := ParamStr(Index);
end;

function TCustomApplication.GetParamCount: Integer;
begin
  Result := System.ParamCount;
end;

function TCustomApplication.GetEnvironmentVar(VarName: string): string;
begin
  Result := GetEnvironmentVariable(VarName);
end;

procedure TCustomApplication.GetEnvironmentList(List: TStrings; NamesOnly: Boolean);
var
  I, P: Integer;
  S: string;
begin
  for I := 1 to GetEnvironmentVariableCount do
  begin
    S := GetEnvironmentString(I);
    P := Pos('=', S);
    if NamesOnly and (P > 0) then
      SetLength(S, P - 1);
    List.Add(S);
  end;
end;

procedure TCustomApplication.GetEnvironmentList(List: TStrings);
begin
  GetEnvironmentList(List, False);
end;

{ ---- the log ---- }

procedure TCustomApplication.DoLog(EventType: TEventType; const Msg: string);
begin
end;

procedure TCustomApplication.Log(EventType: TEventType; const Msg: string);
begin
  if (FEventLogFilter = []) or (EventType in FEventLogFilter) then
    DoLog(EventType, Msg);
end;

procedure TCustomApplication.Log(EventType: TEventType; const Fmt: string; const Args: array of const);
var
  Msg: string;
  Kind: TEventType;
begin
  Kind := EventType;
  try
    Msg := Format(Fmt, Args);
  except
    on E: Exception do
    begin
      Kind := etError;
      Msg := Format('Error formatting message "%s" with %d arguments: %s', [Fmt, Length(Args), E.Message]);
    end;
  end;
  Log(Kind, Msg);
end;

{ ---- options ---- }

function TCustomApplication.FindOptionIndex(const S: string; var LongOpt: Boolean; StartAt: Integer): Integer;
var
  P: string;
  Name, Eq: Integer;
  Same: Boolean;
begin
  Result := StartAt;
  if Result = -1 then
    Result := ParamCount;
  while Result > 0 do
  begin
    P := Params[Result];
    { a - alone is an argument }
    if (Length(P) > 1) and (P[1] = FOptionChar) then
    begin
      LongOpt := P[2] = FOptionChar;
      Name := 2 + Ord(LongOpt);
      Eq := 0;
      if LongOpt then
        Eq := Pos('=', P);
      if Eq = 0 then
        Eq := Length(P) + 1;
      P := Copy(P, Name, Eq - Name);
      if FCaseSensitiveOptions then
        Same := P = S
      else
        Same := UpperCase(P) = UpperCase(S);
      if Same then
        Exit;
    end;
    Dec(Result);
  end;
  Result := -1;
end;

function TCustomApplication.GetOptionAtIndex(AIndex: Integer; IsLong: Boolean): string;
var
  P: Integer;
begin
  Result := '';
  if AIndex = -1 then
    Exit;
  if IsLong then
  begin
    Result := Params[AIndex];
    P := Pos('=', Result);
    if P = 0 then
      P := Length(Result);
    Delete(Result, 1, P);
  end
  else if AIndex < ParamCount then
  begin
    Result := Params[AIndex + 1];
    if Copy(Result, 1, 1) = FOptionChar then
      Result := '';
  end;
end;

function TCustomApplication.GetOptionValue(const S: string): string;
begin
  Result := GetOptionValue(#255, S);
end;

function TCustomApplication.GetOptionValue(const C: Char; const S: string): string;
var
  I: Integer;
  IsLong: Boolean;
begin
  I := FindOptionIndex(C, IsLong);
  if I = -1 then
    I := FindOptionIndex(S, IsLong);
  Result := GetOptionAtIndex(I, IsLong);
end;

{ the option's values, from the last to the first }
procedure TCustomApplication.ListOptionValues(const S: string; var Values: TStringArray);
var
  I: Integer;
  IsLong: Boolean;
begin
  I := FindOptionIndex(S, IsLong);
  while I <> -1 do
  begin
    SetLength(Values, Length(Values) + 1);
    Values[High(Values)] := GetOptionAtIndex(I, IsLong);
    if I = 1 then
      Exit;
    I := FindOptionIndex(S, IsLong, I - 1);
  end;
end;

function TCustomApplication.GetOptionValues(const C: Char; const S: string): TStringArray;
begin
  Result := nil;
  ListOptionValues(C, Result);
  ListOptionValues(S, Result);
end;

function TCustomApplication.HasOption(const S: string): Boolean;
var
  IsLong: Boolean;
begin
  Result := FindOptionIndex(S, IsLong) <> -1;
end;

function TCustomApplication.HasOption(const C: Char; const S: string): Boolean;
begin
  Result := HasOption(C) or HasOption(S);
end;

function TCustomApplication.CheckOptions(const ShortOptions: string; const LongOpts: TStrings; Opts, NonOpts: TStrings; AllErrors: Boolean): string;
var
  I: Integer;
  Errors, Param: string;

  procedure Wrong(const Msg: string; const What: string);
  begin
    if Errors <> '' then
      Errors := Errors + LineEnding;
    Errors := Errors + Format(Msg, [I, What]);
  end;

  function GoOn: Boolean;
  begin
    Result := AllErrors or (Errors = '');
  end;

  function Known(const Name: string): Boolean;
  var
    K: Integer;
  begin
    Result := True;
    if LongOpts <> nil then
      for K := 0 to LongOpts.Count - 1 do
        if (LongOpts[K] = Name) or (not FCaseSensitiveOptions and (UpperCase(LongOpts[K]) = UpperCase(Name))) then
          Exit;
    Result := False;
  end;

  procedure Found(const Name, Value: string);
  begin
    if (Opts <> nil) and GoOn then
      Opts.Add(Name + '=' + Value);
  end;

  procedure LongOption;
  var
    Name: string;
    Eq: Integer;
  begin
    Name := Copy(Param, 3, Length(Param));
    Eq := Pos('=', Name);
    if Eq > 0 then
      SetLength(Name, Eq - 1);
    if Known(Name) then
    begin
      if Eq > 0 then
        Wrong(SErrNoOptionAllowed, Name);
    end
    else if Known(Name + ':') then
    begin
      if Eq = 0 then
        Wrong(SErrOptionNeeded, Name);
    end
    else if not Known(Name + '::') then
      Wrong(SErrInvalidOption, Name);
    if Eq > 0 then
      Found(Name, Copy(Param, Eq + 3, Length(Param)));
  end;

  { one or more letters; the last one's argument is the next parameter }
  procedure ShortOption;
  var
    Allowed, Next: string;
    J, P: Integer;
    HasNext, Takes: Boolean;
    Taker: Char;
  begin
    Allowed := ShortOptions;
    if not FCaseSensitiveOptions then
    begin
      Allowed := LowerCase(Allowed);
      Param := LowerCase(Param);
    end;
    Next := '';
    if I < ParamCount then
      Next := Params[I + 1];
    HasNext := (Next <> '') and (Next[1] <> FOptionChar);
    Takes := False;
    Taker := #0;
    J := 2;
    while GoOn and (J <= Length(Param)) do
    begin
      P := Pos(Param[J], Allowed);
      if (P = 0) or (Param[J] = ':') then
        Wrong(SErrInvalidOption, Param[J])
      else if Copy(Allowed, P + 1, 1) = ':' then
      begin
        Takes := True;
        Taker := Param[J];
        if (Copy(Allowed, P + 2, 1) <> ':') and ((J < Length(Param)) or not HasNext) then
          Wrong(SErrOptionNeeded, Param[J]);
      end;
      Inc(J);
    end;
    if Takes and HasNext then
    begin
      Inc(I);
      Found(Taker, Next);
    end;
  end;

begin
  Errors := '';
  I := 1;
  while (I <= ParamCount) and GoOn do
  begin
    Param := Params[I];
    if (Param = '') or (Param[1] <> FOptionChar) then
    begin
      if NonOpts <> nil then
        NonOpts.Add(Param);
    end
    else if Length(Param) = 1 then
      Wrong(SErrInvalidOption, Param)
    else if Param[2] = FOptionChar then
      LongOption
    else
      ShortOption;
    Inc(I);
  end;
  Result := Errors;
end;

function TCustomApplication.CheckOptions(const ShortOptions: string; const LongOpts: array of string; Opts, NonOpts: TStrings; AllErrors: Boolean): string;
var
  Names: TStringList;
  I: Integer;
begin
  Names := TStringList.Create;
  try
    for I := 0 to High(LongOpts) do
      Names.Add(LongOpts[I]);
    Result := CheckOptions(ShortOptions, Names, Opts, NonOpts, AllErrors);
  finally
    Names.Free;
  end;
end;

function TCustomApplication.CheckOptions(const ShortOptions: string; const LongOpts: TStrings; AllErrors: Boolean): string;
begin
  Result := CheckOptions(ShortOptions, LongOpts, nil, nil, AllErrors);
end;

function TCustomApplication.CheckOptions(const ShortOptions: string; const LongOpts: array of string; AllErrors: Boolean): string;
begin
  Result := CheckOptions(ShortOptions, LongOpts, nil, nil, AllErrors);
end;

{ the long options in one string, blanks between them }
function TCustomApplication.CheckOptions(const ShortOptions: string; const LongOpts: string; AllErrors: Boolean): string;
var
  Names: TStringList;
  First, I: Integer;
begin
  Names := TStringList.Create;
  try
    First := 1;
    for I := 1 to Length(LongOpts) + 1 do
      if (I > Length(LongOpts)) or (LongOpts[I] in [#9, #10, #13, ' ']) then
      begin
        if I > First then
          Names.Add(Copy(LongOpts, First, I - First));
        First := I + 1;
      end;
    Result := CheckOptions(ShortOptions, Names, nil, nil, AllErrors);
  finally
    Names.Free;
  end;
end;

procedure TCustomApplication.GetNonOptions(const ShortOptions: string; const LongOpts: array of string; NonOptions: TStrings);
var
  Wrong: string;
begin
  Wrong := CheckOptions(ShortOptions, LongOpts, nil, NonOptions, True);
  if Wrong <> '' then
    raise EListError.Create(Wrong);
end;

function TCustomApplication.GetNonOptions(const ShortOptions: string; const LongOpts: array of string): TStringArray;
var
  Found: TStringList;
  I: Integer;
begin
  Found := TStringList.Create;
  try
    GetNonOptions(ShortOptions, LongOpts, Found);
    SetLength(Result, Found.Count);
    for I := 0 to Found.Count - 1 do
      Result[I] := Found[I];
  finally
    Found.Free;
  end;
end;

end.
