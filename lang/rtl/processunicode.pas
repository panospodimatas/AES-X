unit processunicode;

{ gxPascal's RTL: Free Pascal's processunicode unit -- TProcess with UnicodeString parameters. UnicodeString is
  AnsiString here (UTF-8), so this TProcess is Process's: the unit only gives Process's names again. }

{$MODE OBJFPC}
{$H+}

interface

uses
  Classes, Pipes, SysUtils, Process;

type
  TProcessOption = Process.TProcessOption;
  TShowWindowOptions = Process.TShowWindowOptions;
  TStartupOption = Process.TStartupOption;
  TProcessPriority = Process.TProcessPriority;
  TProcessOptions = Process.TProcessOptions;
  TStartupOptions = Process.TStartupOptions;
  TRunCommandEventCode = Process.TRunCommandEventCode;
  TRunCommandEventCodeSet = Process.TRunCommandEventCodeSet;
  TOnRunCommandEvent = Process.TOnRunCommandEvent;
  EProcess = Process.EProcess;
  TProcessChar = Process.TProcessChar;
  TProcessString = Process.TProcessString;
  TProcessStrings = Process.TProcessStrings;
  TProcessStringList = Process.TProcessStringList;
  TProcess = Process.TProcess;
  TProcessClass = Process.TProcessClass;

procedure CommandToList(S: TProcessString; List: TProcessStrings);

function RunCommandIndir(const CurDir: TProcessString; const ExeName: TProcessString;
  const Commands: array of TProcessString; out OutputString: string; out ExitStatus: Integer;
  Options: TProcessOptions = []; SWOptions: TShowWindowOptions = swoNone): Integer; overload;
function RunCommandIndir(const CurDir: TProcessString; const ExeName: TProcessString;
  const Commands: array of TProcessString; out OutputString: string; Options: TProcessOptions = [];
  SWOptions: TShowWindowOptions = swoNone): Boolean; overload;
function RunCommand(const ExeName: TProcessString; const Commands: array of TProcessString;
  out OutputString: string; Options: TProcessOptions = []; SWOptions: TShowWindowOptions = swoNone): Boolean; overload;
function RunCommandInDir(const CurDir, CmdLine: TProcessString; out OutputString: string): Boolean; deprecated;
function RunCommand(const CmdLine: TProcessString; out OutputString: string): Boolean; overload; deprecated;

implementation

procedure CommandToList(S: TProcessString; List: TProcessStrings);
begin
  Process.CommandToList(S, List);
end;

function RunCommandIndir(const CurDir: TProcessString; const ExeName: TProcessString;
  const Commands: array of TProcessString; out OutputString: string; out ExitStatus: Integer;
  Options: TProcessOptions; SWOptions: TShowWindowOptions): Integer;
begin
  Result := Process.RunCommandIndir(CurDir, ExeName, Commands, OutputString, ExitStatus, Options, SWOptions);
end;

function RunCommandIndir(const CurDir: TProcessString; const ExeName: TProcessString;
  const Commands: array of TProcessString; out OutputString: string; Options: TProcessOptions;
  SWOptions: TShowWindowOptions): Boolean;
begin
  Result := Process.RunCommandIndir(CurDir, ExeName, Commands, OutputString, Options, SWOptions);
end;

function RunCommand(const ExeName: TProcessString; const Commands: array of TProcessString;
  out OutputString: string; Options: TProcessOptions; SWOptions: TShowWindowOptions): Boolean;
begin
  Result := Process.RunCommand(ExeName, Commands, OutputString, Options, SWOptions);
end;

function RunCommandInDir(const CurDir, CmdLine: TProcessString; out OutputString: string): Boolean;
begin
  Result := Process.RunCommandInDir(CurDir, CmdLine, OutputString);
end;

function RunCommand(const CmdLine: TProcessString; out OutputString: string): Boolean;
begin
  Result := Process.RunCommand(CmdLine, OutputString);
end;

end.
