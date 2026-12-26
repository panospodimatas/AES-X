unit process;

{ gxPascal's RTL: Free Pascal's Process unit -- TProcess starts a program: Executable and Parameters (or the old
  CommandLine), CurrentDirectory, Environment (empty: the program's own), Options (poWaitOnExit waits for it,
  poUsePipes gives Input, Output and Stderr as pipe streams, poStderrToOutPut puts its errors in Output ...);
  Running, WaitOnExit, ExitStatus, ExitCode, Terminate. RunCommand and RunCommandInDir run one and collect what
  it printed. nprt's npproc.c starts it: Windows's CreateProcessW (the command line quoted as Free Pascal
  quotes it: a word with a space and no quote in quotes), fork and exec on Linux, BSD and GemX. The web page and
  the Atari start none: Execute raises EProcess there.

  As Free Pascal's: on Windows ExitStatus is the exit code; on Unix it is waitpid's status (the exit code times
  256) once Running saw the end, the exit code after WaitOnExit; ExitCode is the exit code on both (Free Pascal
  3.2.2 on Unix gives 0 after WaitOnExit). Written from Free Pascal's documentation and declarations. }

{$MODE OBJFPC}
{$H+}

interface

uses
  Classes, Pipes, SysUtils, Types;

type
  TProcessOption = (poRunSuspended, poWaitOnExit, poUsePipes, poStderrToOutPut, poNoConsole, poNewConsole,
    poDefaultErrorMode, poNewProcessGroup, poDebugProcess, poDebugOnlyThisProcess, poDetached, poPassInput,
    poRunIdle);

  TShowWindowOptions = (swoNone, swoHIDE, swoMaximize, swoMinimize, swoRestore, swoShow, swoShowDefault,
    swoShowMaximized, swoShowMinimized, swoshowMinNOActive, swoShowNA, swoShowNoActivate, swoShowNormal);

  TStartupOption = (suoUseShowWindow, suoUseSize, suoUsePosition, suoUseCountChars, suoUseFillAttribute);

  { (Windows's priority classes; Unix doesn't use them) }
  TProcessPriority = (ppHigh, ppIdle, ppNormal, ppRealTime, ppBelowNormal, ppAboveNormal);

  TProcessOptions = set of TProcessOption;
  TStartupOptions = set of TStartupOption;
  TRunCommandEventCode = (RunCommandIdle, RunCommandReadOutputString, RunCommandReadOutputStream,
    RunCommandFinished, RunCommandException);
  TRunCommandEventCodeSet = set of TRunCommandEventCode;
  TOnRunCommandEvent = procedure(Sender, Context: TObject; Status: TRunCommandEventCode;
    const Message: string) of object;
  EProcess = class(Exception);

  { (UnicodeString is AnsiString here, UTF-8: processunicode's TProcess is this one) }
  TProcessChar = Char;
  TProcessString = AnsiString;
  TProcessStrings = TStrings;
  TProcessStringList = TStringList;

  TProcess = class(TComponent)
  private
    FOnRunCommandEvent: TOnRunCommandEvent;
    FProcessOptions: TProcessOptions;
    FRunCommandSleepTime: Integer;
    FStartupOptions: TStartupOptions;
    FFillAttribute: Cardinal;
    FApplicationName: TProcessString;
    FConsoleTitle: TProcessString;
    FCommandLine: TProcessString;
    FCurrentDirectory: TProcessString;
    FDesktop: string;
    FEnvironment: TProcessStrings;
    FExecutable: TProcessString;
    FParameters: TProcessStrings;
    FShowWindow: TShowWindowOptions;
    FInheritHandles: Boolean;
    FProcessPriority: TProcessPriority;
    dwXCountChars, dwXSize, dwYSize, dwX, dwYCountChars, dwY: Cardinal;
    FXTermProgram: string;
    FPipeBufferSize: Cardinal;
    FStatus: LongInt;   { (Unix) waitpid's status once the program ended, else -1 }
    procedure FreeStreams;
    function GetExitStatus: Integer;
    function GetExitCode: Integer;
    function GetRunning: Boolean;
    function GetWindowRect: TRect;
    procedure SetCommandLine(const AValue: TProcessString);
    procedure SetParameters(const AValue: TProcessStrings);
    procedure SetWindowRect(Value: TRect);
    procedure SetShowWindow(Value: TShowWindowOptions);
    procedure SetWindowColumns(Value: Cardinal);
    procedure SetWindowHeight(Value: Cardinal);
    procedure SetWindowLeft(Value: Cardinal);
    procedure SetWindowRows(Value: Cardinal);
    procedure SetWindowTop(Value: Cardinal);
    procedure SetWindowWidth(Value: Cardinal);
    procedure SetApplicationName(const Value: TProcessString);
    procedure SetProcessOptions(const Value: TProcessOptions);
    procedure SetActive(const Value: Boolean);
    procedure SetEnvironment(const Value: TProcessStrings);
    procedure ConvertCommandLine;
    function PeekExitStatus: Boolean;
    procedure IntOnIdleSleep(Sender, Context: TObject; Status: TRunCommandEventCode; const Message: string);
  protected
    FRunning: Boolean;
    FExitCode: Integer;
    FInputStream: TOutputPipeStream;
    FOutputStream: TInputPipeStream;
    FStderrStream: TInputPipeStream;
    FProcessID: Integer;
    FThreadID: Integer;
    FProcessHandle: THandle;
    FThreadHandle: THandle;
    procedure CloseProcessHandles; virtual;
    procedure CreateStreams(InHandle, OutHandle, ErrHandle: Longint); virtual;
    procedure FreeStream(var AStream: THandleStream);
    procedure Loaded; override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Execute; virtual;
    procedure CloseInput; virtual;
    procedure CloseOutput; virtual;
    procedure CloseStderr; virtual;
    function Resume: Integer; virtual;
    function Suspend: Integer; virtual;
    function Terminate(AExitCode: Integer): Boolean; virtual;
    function WaitOnExit: Boolean; overload;
    function WaitOnExit(Timeout: DWord): Boolean; overload;
    function ReadInputStream(p: TInputPipeStream; var BytesRead: Integer; var DataLength: Integer;
      var Data: string; MaxLoops: Integer = 10): Boolean; overload; virtual;
    function ReadInputStream(p: TInputPipeStream; Data: TStream; MaxLoops: Integer = 10): Boolean; overload; virtual;
    function RunCommandLoop(out OutputString: string; out StderrString: string;
      out AnExitStatus: Integer): Integer; virtual;

    property WindowRect: TRect read GetWindowRect write SetWindowRect;
    property Handle: THandle read FProcessHandle;
    property ProcessHandle: THandle read FProcessHandle;
    property ThreadHandle: THandle read FThreadHandle;
    property ProcessID: Integer read FProcessID;
    property ThreadID: Integer read FThreadID;
    property Input: TOutputPipeStream read FInputStream;
    property Output: TInputPipeStream read FOutputStream;
    property Stderr: TInputPipeStream read FStderrStream;
    property ExitStatus: Integer read GetExitStatus;
    property ExitCode: Integer read GetExitCode;
    property InheritHandles: Boolean read FInheritHandles write FInheritHandles;
    property OnRunCommandEvent: TOnRunCommandEvent read FOnRunCommandEvent write FOnRunCommandEvent;
    property RunCommandSleepTime: Integer read FRunCommandSleepTime write FRunCommandSleepTime;
  published
    property PipeBufferSize: Cardinal read FPipeBufferSize write FPipeBufferSize default 1024;
    property Active: Boolean read GetRunning write SetActive;
    { (these two are deprecated in Free Pascal; gxPascal takes no hint directive after a property yet) }
    property ApplicationName: TProcessString read FApplicationName write SetApplicationName;
    property CommandLine: TProcessString read FCommandLine write SetCommandLine;
    property Executable: TProcessString read FExecutable write FExecutable;
    property Parameters: TProcessStrings read FParameters write SetParameters;
    property ConsoleTitle: TProcessString read FConsoleTitle write FConsoleTitle;
    property CurrentDirectory: TProcessString read FCurrentDirectory write FCurrentDirectory;
    property Desktop: string read FDesktop write FDesktop;
    property Environment: TProcessStrings read FEnvironment write SetEnvironment;
    property Options: TProcessOptions read FProcessOptions write SetProcessOptions;
    property Priority: TProcessPriority read FProcessPriority write FProcessPriority;
    property StartupOptions: TStartupOptions read FStartupOptions write FStartupOptions;
    property Running: Boolean read GetRunning;
    property ShowWindow: TShowWindowOptions read FShowWindow write SetShowWindow;
    property WindowColumns: Cardinal read dwXCountChars write SetWindowColumns;
    property WindowHeight: Cardinal read dwYSize write SetWindowHeight;
    property WindowLeft: Cardinal read dwX write SetWindowLeft;
    property WindowRows: Cardinal read dwYCountChars write SetWindowRows;
    property WindowTop: Cardinal read dwY write SetWindowTop;
    property WindowWidth: Cardinal read dwXSize write SetWindowWidth;
    property FillAttribute: Cardinal read FFillAttribute write FFillAttribute;
    property XTermProgram: string read FXTermProgram write FXTermProgram;
  end;

  TProcessClass = class of TProcess;

procedure CommandToList(S: TProcessString; List: TProcessStrings);

{$IFNDEF WINDOWS}
var
  TryTerminals: array of string;
  XTermProgram: string;

function DetectXTerm: string;
{$ENDIF}

function RunCommandIndir(const CurDir: TProcessString; const ExeName: TProcessString;
  const Commands: array of TProcessString; out OutputString: string; out ExitStatus: Integer;
  Options: TProcessOptions = []; SWOptions: TShowWindowOptions = swoNone): Integer; overload;
function RunCommandIndir(const CurDir: TProcessString; const ExeName: TProcessString;
  const Commands: array of TProcessString; out OutputString: string; Options: TProcessOptions = [];
  SWOptions: TShowWindowOptions = swoNone): Boolean; overload;
function RunCommand(const ExeName: TProcessString; const Commands: array of TProcessString;
  out OutputString: string; Options: TProcessOptions = []; SWOptions: TShowWindowOptions = swoNone): Boolean; overload;

{ (a command line, split as CommandLine is) }
function RunCommandInDir(const CurDir, CmdLine: TProcessString; out OutputString: string): Boolean; deprecated;
function RunCommand(const CmdLine: TProcessString; out OutputString: string): Boolean; overload; deprecated;

var
  { the class RunCommand and RunCommandInDir make }
  DefaultTProcess: TProcessClass = TProcess;

implementation

const
  SNoCommandLine = 'Cannot execute empty command-line';
  SErrCannotExecute = 'Failed to execute %s : %d';
  SErrNoSuchProgram = 'Executable not found: "%s"';
  SErrNoTerminalProgram = 'Could not detect X-Terminal program';
  SErrCannotFork = 'Failed to Fork process';
  SErrCannotCreatePipes = 'Failed to create pipes';
  SErrNoProcesses = 'Programs cannot be started on this platform';

  { np_proc_start's failures }
  NP_PROC_NOTFOUND = -2;
  NP_PROC_NOPIPE = -3;
  NP_PROC_NOFORK = -4;
  NP_PROC_NONE = -5;

{$IFDEF WINDOWS}
  STILL_ACTIVE = 259;
{$ENDIF}

function np_proc_start(const App, Cmd, Cwd, Env: AnsiString; Opts, Inherit, PipeBuf: LongInt; Win: Pointer;
  Res: Pointer): LongInt; external;
function np_proc_wait(Proc: PtrInt; Timeout: LongInt; Status: Pointer): LongInt; external;
function np_proc_kill(Proc: PtrInt; Hard, Code: LongInt): LongInt; external;
function np_proc_suspend(Proc, Thread: PtrInt; DoResume: LongInt): LongInt; external;
procedure np_proc_close(Proc, Thread: PtrInt); external;
function np_proc_exitcode(Status: LongInt): LongInt; external;
function np_proc_waitvalue(Status: LongInt): LongInt; external;

{ ---- CommandToList ---- }

{ Words split at white space; a word may hold white space inside quotes (" or '), and a word that starts and
  ends with the same quote loses those two }
procedure CommandToList(S: TProcessString; List: TProcessStrings);
var
  I, N, Start: Integer;
  Quote: Char;
  W: TProcessString;
begin
  N := Length(S);
  I := 1;
  while I <= N do
  begin
    while (I <= N) and (S[I] in [' ', #9, #10, #13]) do
      Inc(I);
    if I > N then
      Break;
    Start := I;
    Quote := #0;
    while (I <= N) and ((Quote <> #0) or not (S[I] in [' ', #9, #10, #13])) do
    begin
      if S[I] in ['"', ''''] then
      begin
        if Quote = #0 then
          Quote := S[I]
        else if S[I] = Quote then
          Quote := #0;
      end;
      Inc(I);
    end;
    W := Copy(S, Start, I - Start);
    if (Length(W) > 0) and (W[1] = W[Length(W)]) and (W[1] in ['"', '''']) then
      W := Copy(W, 2, Length(W) - 2);
    if W <> '' then
      List.Add(W);
  end;
end;

{$IFNDEF WINDOWS}
{ ---- DetectXTerm ---- }

function DetectXTerm: string;

  function Found(const Name: string): Boolean;
  begin
    Result := FileSearch(Name, GetEnvironmentVariable('PATH')) <> '';
    if Result then
      XTermProgram := Name;
  end;

  function FoundOne(const Names: array of string): Boolean;
  var
    I: Integer;
  begin
    Result := False;
    for I := Low(Names) to High(Names) do
      if Found(Names[I]) then
      begin
        Result := True;
        Exit;
      end;
  end;

var
  D: string;
begin
  if XTermProgram = '' then
  begin
    if Length(TryTerminals) > 0 then
      FoundOne(TryTerminals);
    if XTermProgram = '' then
    begin
      D := LowerCase(GetEnvironmentVariable('DESKTOP_SESSION'));
      if Pos('kde', D) <> 0 then
        Found('konsole')
      else if D = 'gnome' then
        Found('gnome-terminal')
      else if D = 'windowmaker' then
      begin
        if not Found('aterm') then
          Found('wterm');
      end
      else if D = 'xfce' then
        Found('xfce4-terminal');
    end;
    if XTermProgram = '' then
      FoundOne(['x-terminal-emulator', 'xterm', 'aterm', 'wterm', 'rxvt', 'xfce4-terminal']);
  end;
  Result := XTermProgram;
  if Result = '' then
    raise EProcess.Create(SErrNoTerminalProgram);
end;
{$ENDIF}

{ ---- TProcess ---- }

constructor TProcess.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FProcessPriority := ppNormal;
  FShowWindow := swoNone;
  FInheritHandles := True;
  FPipeBufferSize := 1024;
  FEnvironment := TProcessStringList.Create;
  FParameters := TProcessStringList.Create;
  FRunCommandSleepTime := 100;
  FOnRunCommandEvent := @IntOnIdleSleep;
  FStatus := -1;
end;

destructor TProcess.Destroy;
begin
  FParameters.Free;
  FEnvironment.Free;
  FreeStreams;
  CloseProcessHandles;
  inherited Destroy;
end;

procedure TProcess.FreeStreams;
begin
  if FStderrStream <> FOutputStream then
    FreeAndNil(FStderrStream);
  FreeAndNil(FOutputStream);
  FreeAndNil(FInputStream);
  FStderrStream := nil;
end;

procedure TProcess.FreeStream(var AStream: THandleStream);
begin
  if AStream <> nil then
    FreeAndNil(AStream);
end;

procedure TProcess.CloseProcessHandles;
begin
  if (FProcessHandle <> 0) or (FThreadHandle <> 0) then
    np_proc_close(PtrInt(FProcessHandle), PtrInt(FThreadHandle));
  FProcessHandle := 0;
  FThreadHandle := 0;
end;

procedure TProcess.CreateStreams(InHandle, OutHandle, ErrHandle: Longint);
begin
  FreeStreams;
  if InHandle >= 0 then
    FInputStream := TOutputPipeStream.Create(THandle(InHandle));
  if OutHandle >= 0 then
    FOutputStream := TInputPipeStream.Create(THandle(OutHandle));
  if not (poStderrToOutPut in FProcessOptions) and (ErrHandle >= 0) then
    FStderrStream := TInputPipeStream.Create(THandle(ErrHandle));
end;

procedure TProcess.Loaded;
begin
  inherited Loaded;
  if (csDesigning in ComponentState) and (FCommandLine <> '') then
    ConvertCommandLine;
end;

procedure TProcess.CloseInput;
begin
  FreeAndNil(FInputStream);
end;

procedure TProcess.CloseOutput;
begin
  FreeAndNil(FOutputStream);
end;

procedure TProcess.CloseStderr;
begin
  FreeAndNil(FStderrStream);
end;

function TProcess.PeekExitStatus: Boolean;
var
  St, R: LongInt;
begin
  St := 0;
  R := np_proc_wait(PtrInt(FProcessHandle), 0, @St);
{$IFDEF WINDOWS}
  if R >= 0 then
    FExitCode := St;   { (STILL_ACTIVE while it runs) }
{$ELSE}
  if R = 1 then
  begin
    FExitCode := St;
    FStatus := St;
  end
  else
    FExitCode := -1;
{$ENDIF}
  { (a program that can't be asked any more, -1, has ended too) }
  Result := R <> 0;
end;

function TProcess.GetExitStatus: Integer;
begin
  GetRunning;
  Result := FExitCode;
end;

function TProcess.GetExitCode: Integer;
begin
{$IFDEF WINDOWS}
  if not Running then
    Result := GetExitStatus
  else
    Result := 0;
{$ELSE}
  Result := 0;
  if not Running and (FStatus <> -1) then
  begin
    Result := np_proc_exitcode(FStatus);
    if Result < 0 then
      Result := 0;
  end;
{$ENDIF}
end;

function TProcess.GetRunning: Boolean;
begin
  if FRunning then
    FRunning := not PeekExitStatus;
  Result := FRunning;
end;

function TProcess.GetWindowRect: TRect;
begin
  Result.Left := dwX;
  Result.Right := dwX + dwXSize;
  Result.Top := dwY;
  Result.Bottom := dwY + dwYSize;
end;

procedure TProcess.SetWindowRect(Value: TRect);
begin
  Include(FStartupOptions, suoUseSize);
  Include(FStartupOptions, suoUsePosition);
  dwX := Value.Left;
  dwXSize := Value.Right - Value.Left;
  dwY := Value.Top;
  dwYSize := Value.Bottom - Value.Top;
end;

procedure TProcess.SetShowWindow(Value: TShowWindowOptions);
begin
  FShowWindow := Value;
end;

procedure TProcess.SetWindowColumns(Value: Cardinal);
begin
  if Value <> 0 then
    Include(FStartupOptions, suoUseCountChars);
  dwXCountChars := Value;
end;

procedure TProcess.SetWindowRows(Value: Cardinal);
begin
  if Value <> 0 then
    Include(FStartupOptions, suoUseCountChars);
  dwYCountChars := Value;
end;

{ (the startup options these four set are Free Pascal's choice, kept) }
procedure TProcess.SetWindowHeight(Value: Cardinal);
begin
  if Value <> 0 then
    Include(FStartupOptions, suoUsePosition);
  dwYSize := Value;
end;

procedure TProcess.SetWindowLeft(Value: Cardinal);
begin
  if Value <> 0 then
    Include(FStartupOptions, suoUseSize);
  dwX := Value;
end;

procedure TProcess.SetWindowTop(Value: Cardinal);
begin
  if Value <> 0 then
    Include(FStartupOptions, suoUsePosition);
  dwY := Value;
end;

procedure TProcess.SetWindowWidth(Value: Cardinal);
begin
  if Value <> 0 then
    Include(FStartupOptions, suoUseSize);
  dwXSize := Value;
end;

procedure TProcess.SetCommandLine(const AValue: TProcessString);
begin
  if FCommandLine = AValue then
    Exit;
  FCommandLine := AValue;
  if not (csLoading in ComponentState) then
    ConvertCommandLine;
end;

procedure TProcess.SetParameters(const AValue: TProcessStrings);
begin
  FParameters.Assign(AValue);
end;

procedure TProcess.SetApplicationName(const Value: TProcessString);
begin
  FApplicationName := Value;
  if (csDesigning in ComponentState) and (FCommandLine = '') then
    FCommandLine := Value;
end;

procedure TProcess.SetProcessOptions(const Value: TProcessOptions);
begin
  FProcessOptions := Value;
  if poNewConsole in FProcessOptions then
    Exclude(FProcessOptions, poNoConsole);
  if poRunSuspended in FProcessOptions then
    Exclude(FProcessOptions, poWaitOnExit);
end;

procedure TProcess.SetActive(const Value: Boolean);
begin
  if Value <> GetRunning then
    if Value then
      Execute
    else
      Terminate(0);
end;

procedure TProcess.SetEnvironment(const Value: TProcessStrings);
begin
  FEnvironment.Assign(Value);
end;

procedure TProcess.ConvertCommandLine;
begin
  FParameters.Clear;
  CommandToList(FCommandLine, FParameters);
  if FParameters.Count > 0 then
  begin
    Executable := FParameters[0];
    FParameters.Delete(0);
  end;
end;

{$IFDEF WINDOWS}
{ A word with a space, and no quote of its own, in quotes }
function MaybeQuoteIfNotQuoted(const S: TProcessString): TProcessString;
begin
  if (Pos(' ', S) <> 0) and (Pos('"', S) = 0) then
    Result := '"' + S + '"'
  else
    Result := S;
end;
{$ENDIF}

procedure TProcess.Execute;
var
  App, Cmd, Env: AnsiString;
  Win: array[0..9] of LongInt;
  Res: array[0..6] of PtrInt;
  I, R, Bits: LongInt;
  O: TProcessOption;
  SO: TStartupOption;
{$IFNDEF WINDOWS}
  L: TStringList;
{$ENDIF}
begin
  if (FApplicationName = '') and (FCommandLine = '') and (FExecutable = '') then
    raise EProcess.Create(SNoCommandLine);
  App := '';
  Cmd := '';
{$IFDEF WINDOWS}
  if FApplicationName <> '' then
  begin
    App := FApplicationName;
    Cmd := FCommandLine;
  end
  else if FCommandLine <> '' then
    Cmd := FCommandLine
  else
  begin
    Cmd := MaybeQuoteIfNotQuoted(FExecutable);
    for I := 0 to FParameters.Count - 1 do
      Cmd := Cmd + ' ' + MaybeQuoteIfNotQuoted(FParameters[I]);
  end;
{$ELSE}
  { the arguments, the program first, each followed by a #0 }
  L := TStringList.Create;
  try
    if (FApplicationName = '') and (FCommandLine = '') then
    begin
      L.Assign(FParameters);
      L.Insert(0, FExecutable);
    end
    else if FCommandLine = '' then
      CommandToList(FApplicationName, L)
    else
      CommandToList(FCommandLine, L);
    if poNewConsole in FProcessOptions then
    begin
      L.Insert(0, '-e');
      if FApplicationName <> '' then
      begin
        L.Insert(0, FApplicationName);
        L.Insert(0, '-title');
      end;
      if suoUseCountChars in FStartupOptions then
      begin
        L.Insert(0, Format('%dx%d', [dwXCountChars, dwYCountChars]));
        L.Insert(0, '-geometry');
      end;
      if FXTermProgram <> '' then
        L.Insert(0, FXTermProgram)
      else
        L.Insert(0, DetectXTerm);
    end;
    for I := 0 to L.Count - 1 do
      Cmd := Cmd + L[I] + #0;
  finally
    L.Free;
  end;
{$ENDIF}
  Env := '';
  for I := 0 to FEnvironment.Count - 1 do
    Env := Env + FEnvironment[I] + #0;
  Bits := 0;
  for O := Low(TProcessOption) to High(TProcessOption) do
    if O in FProcessOptions then
      Bits := Bits or (1 shl Ord(O));
  Win[0] := Ord(FShowWindow);
  Win[1] := 0;
  for SO := Low(TStartupOption) to High(TStartupOption) do
    if SO in FStartupOptions then
      Win[1] := Win[1] or (1 shl Ord(SO));
  Win[2] := LongInt(dwX);
  Win[3] := LongInt(dwY);
  Win[4] := LongInt(dwXSize);
  Win[5] := LongInt(dwYSize);
  Win[6] := LongInt(dwXCountChars);
  Win[7] := LongInt(dwYCountChars);
  Win[8] := LongInt(FFillAttribute);
  Win[9] := Ord(FProcessPriority);
  for I := 0 to 6 do
    Res[I] := -1;

  FreeStreams;
  CloseProcessHandles;
  R := np_proc_start(App, Cmd, FCurrentDirectory, Env, Bits, Ord(FInheritHandles), LongInt(FPipeBufferSize),
    @Win[0], @Res[0]);
  if R <> 0 then
  begin
    if R = NP_PROC_NONE then
      raise EProcess.Create(SErrNoProcesses);
{$IFDEF WINDOWS}
    if R = NP_PROC_NOPIPE then
      raise EProcess.Create(SErrCannotCreatePipes);
    raise EProcess.CreateFmt(SErrCannotExecute, [FCommandLine, R]);
{$ELSE}
    if R = NP_PROC_NOPIPE then
      raise EProcess.Create(SErrCannotCreatePipes);
    if R = NP_PROC_NOFORK then
      raise EProcess.Create(SErrCannotFork);
    I := Pos(#0, Cmd);
    raise EProcess.CreateFmt(SErrNoSuchProgram, [Copy(Cmd, 1, I - 1)]);
{$ENDIF}
  end;
  FProcessHandle := THandle(Res[0]);
  FThreadHandle := THandle(Res[1]);
  FProcessID := Integer(Res[2]);
  FThreadID := Integer(Res[3]);
  if poUsePipes in FProcessOptions then
    CreateStreams(Longint(Res[4]), Longint(Res[5]), Longint(Res[6]));
  FStatus := -1;
  FExitCode := 0;
  FRunning := True;
  if not (csDesigning in ComponentState) and (poWaitOnExit in FProcessOptions) and
    not (poRunSuspended in FProcessOptions) then
    WaitOnExit;
end;

function TProcess.WaitOnExit: Boolean;
var
  St, R: LongInt;
begin
  St := 0;
{$IFDEF WINDOWS}
  R := np_proc_wait(PtrInt(FProcessHandle), -1, @St);
  Result := R <> -1;
  if Result then
    FExitCode := St;
{$ELSE}
  Result := True;
  if FRunning then
  begin
    R := np_proc_wait(PtrInt(FProcessHandle), -1, @St);
    if R = 1 then
    begin
      FStatus := St;
      FExitCode := np_proc_waitvalue(St);
    end
    else
    begin
      FExitCode := -1;
      Result := False;
    end;
  end;
{$ENDIF}
  FRunning := False;
end;

function TProcess.WaitOnExit(Timeout: DWord): Boolean;
var
  St, R: LongInt;
begin
  St := 0;
  R := np_proc_wait(PtrInt(FProcessHandle), LongInt(Timeout), @St);
  Result := R = 1;
  if Result then
  begin
    FExitCode := St;
{$IFNDEF WINDOWS}
    FStatus := St;
{$ENDIF}
    FRunning := False;
  end
{$IFNDEF WINDOWS}
  else
    FExitCode := -1
{$ENDIF};
end;

function TProcess.Suspend: Integer;
begin
{$IFDEF WINDOWS}
  Result := np_proc_suspend(PtrInt(FProcessHandle), PtrInt(FThreadHandle), 0);
{$ELSE}
  if np_proc_suspend(PtrInt(FProcessHandle), 0, 0) <> 0 then
    Result := -1
  else
    Result := 1;
{$ENDIF}
end;

function TProcess.Resume: Integer;
begin
{$IFDEF WINDOWS}
  Result := np_proc_suspend(PtrInt(FProcessHandle), PtrInt(FThreadHandle), 1);
{$ELSE}
  if np_proc_suspend(PtrInt(FProcessHandle), 0, 1) <> 0 then
    Result := -1
  else
    Result := 0;
{$ENDIF}
end;

function TProcess.Terminate(AExitCode: Integer): Boolean;
begin
  Result := False;
{$IFDEF WINDOWS}
  if ExitStatus = STILL_ACTIVE then
    Result := np_proc_kill(PtrInt(FProcessHandle), 0, AExitCode) <> 0;
{$ELSE}
  { SIGTERM, SIGKILL when that didn't end it at once; then the end is waited for }
  Result := np_proc_kill(PtrInt(FProcessHandle), 0, AExitCode) <> 0;
  if Result and Running then
    Result := np_proc_kill(PtrInt(FProcessHandle), 1, AExitCode) <> 0;
  if Result then
    WaitOnExit;
{$ENDIF}
end;

const
  READ_BYTES = 65536;

function TProcess.ReadInputStream(p: TInputPipeStream; var BytesRead: Integer; var DataLength: Integer;
  var Data: string; MaxLoops: Integer): Boolean;
var
  Available, NumBytes: Integer;
begin
  Available := Integer(p.NumBytesAvailable);
  Result := Available > 0;
  if not Result then
    Exit;
  while (Available > 0) and (MaxLoops > 0) do
  begin
    if BytesRead + Available > DataLength then
    begin
      if Available > READ_BYTES then
        DataLength := BytesRead + Available
      else
        DataLength := BytesRead + READ_BYTES;
      SetLength(Data, DataLength);
    end;
    NumBytes := p.Read(Data[1 + BytesRead], Available);
    if NumBytes > 0 then
      Inc(BytesRead, NumBytes);
    Available := Integer(p.NumBytesAvailable);
    Dec(MaxLoops);
  end;
end;

function TProcess.ReadInputStream(p: TInputPipeStream; Data: TStream; MaxLoops: Integer): Boolean;
var
  Buffer: array[0..4095] of Byte;
  ReadBytes, Available: Integer;
begin
  Available := Integer(p.NumBytesAvailable);
  Result := Available > 0;
  if not Result then
    Exit;
  while (Available > 0) and (MaxLoops > 0) do
  begin
    if Available > SizeOf(Buffer) then
      Available := SizeOf(Buffer);
    ReadBytes := p.Read(Buffer, Available);
    if ReadBytes > 0 then
      Data.Write(Buffer, ReadBytes);
    Available := Integer(p.NumBytesAvailable);
    Dec(MaxLoops);
  end;
end;

procedure TProcess.IntOnIdleSleep(Sender, Context: TObject; Status: TRunCommandEventCode; const Message: string);
begin
  if Status = RunCommandIdle then
    Sleep(FRunCommandSleepTime);
end;

{ Run the program with pipes and collect what it writes to its output and its error output (both: a full error
  pipe would stop it) until it ends. 0, or 1 when an exception stopped it }
function TProcess.RunCommandLoop(out OutputString: string; out StderrString: string;
  out AnExitStatus: Integer): Integer;
var
  BytesRead, OutputLength, StderrLength, StderrBytesRead: Integer;
  GotOutput, GotStderr: Boolean;
begin
  Result := -1;
  OutputString := '';
  StderrString := '';
  AnExitStatus := 0;
  BytesRead := 0;
  OutputLength := 0;
  StderrBytesRead := 0;
  StderrLength := 0;
  try
    Options := Options + [poUsePipes];
    Execute;
    while Running do
    begin
      { (only what is there already is read: a read waits on a pipe with nothing in it) }
      GotOutput := ReadInputStream(Output, BytesRead, OutputLength, OutputString, 1);
      GotStderr := False;
      if Assigned(Stderr) then
        GotStderr := ReadInputStream(Stderr, StderrBytesRead, StderrLength, StderrString, 1);
      if (poRunIdle in Options) and not GotOutput and not GotStderr and Assigned(FOnRunCommandEvent) then
        FOnRunCommandEvent(Self, nil, RunCommandIdle, '');
    end;
    { what is left once it ended }
    ReadInputStream(Output, BytesRead, OutputLength, OutputString, 250);
    SetLength(OutputString, BytesRead);
    if Assigned(Stderr) then
      ReadInputStream(Stderr, StderrBytesRead, StderrLength, StderrString, 250);
    SetLength(StderrString, StderrBytesRead);
    AnExitStatus := ExitStatus;
    Result := 0;
    if Assigned(FOnRunCommandEvent) then
      FOnRunCommandEvent(Self, nil, RunCommandFinished, '');
  except
    on E: Exception do
    begin
      Result := 1;
      SetLength(OutputString, BytesRead);
      SetLength(StderrString, StderrBytesRead);
      if Assigned(FOnRunCommandEvent) then
        FOnRunCommandEvent(Self, nil, RunCommandException, E.Message);
    end;
  end;
end;

{ ---- RunCommand and RunCommandInDir ---- }

const
  ForbiddenOptions = [poRunSuspended, poWaitOnExit];

function NewProcess(const CurDir, ExeName: TProcessString; const Commands: array of TProcessString;
  Options: TProcessOptions; SWOptions: TShowWindowOptions): TProcess;
var
  I: Integer;
begin
  Result := DefaultTProcess.Create(nil);
  if Options <> [] then
    Result.Options := Options - ForbiddenOptions;
  Result.ShowWindow := SWOptions;
  Result.Executable := ExeName;
  if CurDir <> '' then
    Result.CurrentDirectory := CurDir;
  for I := Low(Commands) to High(Commands) do
    Result.Parameters.Add(Commands[I]);
end;

function RunCommandIndir(const CurDir: TProcessString; const ExeName: TProcessString;
  const Commands: array of TProcessString; out OutputString: string; out ExitStatus: Integer;
  Options: TProcessOptions; SWOptions: TShowWindowOptions): Integer;
var
  P: TProcess;
  ErrorString: string;
begin
  P := NewProcess(CurDir, ExeName, Commands, Options, SWOptions);
  try
    Result := P.RunCommandLoop(OutputString, ErrorString, ExitStatus);
  finally
    P.Free;
  end;
end;

function RunCommandIndir(const CurDir: TProcessString; const ExeName: TProcessString;
  const Commands: array of TProcessString; out OutputString: string; Options: TProcessOptions;
  SWOptions: TShowWindowOptions): Boolean;
var
  P: TProcess;
  ErrorString: string;
  ExitStatus: Integer;
begin
  ExitStatus := 0;
  P := NewProcess(CurDir, ExeName, Commands, Options, SWOptions);
  try
    Result := P.RunCommandLoop(OutputString, ErrorString, ExitStatus) = 0;
  finally
    P.Free;
  end;
  if ExitStatus <> 0 then
    Result := False;
end;

function RunCommand(const ExeName: TProcessString; const Commands: array of TProcessString;
  out OutputString: string; Options: TProcessOptions; SWOptions: TShowWindowOptions): Boolean;
begin
  Result := RunCommandIndir('', ExeName, Commands, OutputString, Options, SWOptions);
end;

function RunCommandInDir(const CurDir, CmdLine: TProcessString; out OutputString: string): Boolean;
var
  P: TProcess;
  ErrorString: string;
  ExitStatus: Integer;
begin
  ExitStatus := 0;
  P := DefaultTProcess.Create(nil);
  P.CommandLine := CmdLine;
  if CurDir <> '' then
    P.CurrentDirectory := CurDir;
  try
    Result := P.RunCommandLoop(OutputString, ErrorString, ExitStatus) = 0;
  finally
    P.Free;
  end;
  if ExitStatus <> 0 then
    Result := False;
end;

function RunCommand(const CmdLine: TProcessString; out OutputString: string): Boolean;
begin
  Result := RunCommandInDir('', CmdLine, OutputString);
end;

end.
