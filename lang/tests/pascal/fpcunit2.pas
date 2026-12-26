program fpcunit2;
{ The console runner: its options, given here, and its reports as text, XML and LaTeX }
{$IFDEF FPC}{$MODE OBJFPC}{$H+}{$ENDIF}
uses SysUtils, Classes, FPCUnit, FPCUnitReport, PlainTestReport, TestRegistry, ConsoleTestRunner, SimpleTestRunner, IniFiles;
type
  TSums = class(TTestCase)
  published
    procedure Right;
    procedure Wrong;
    procedure Later;
  end;
  TWords = class(TTestCase)
  published
    procedure Breaks;
  end;
  TRunner = class(ConsoleTestRunner.TTestRunner)
  private
    FLine: TStringList;
  protected
    function GetParams(Index: Integer): string; override;
    function GetParamCount: Integer; override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
  end;

procedure TSums.Right; begin AssertEquals(4, 2 + 2); end;
procedure TSums.Wrong; begin AssertEquals('sum & <more>', 5, 2 + 2); end;
procedure TSums.Later; begin Ignore('100% {later}'); end;
procedure TWords.Breaks; begin raise EConvertError.Create('a_b \ ^c'); end;

constructor TRunner.Create(AOwner: TComponent);
begin
  FLine := TStringList.Create;
  inherited Create(AOwner);
  Title := 'Runner';
end;

destructor TRunner.Destroy;
begin
  inherited Destroy;
  FLine.Free;
end;

function TRunner.GetParamCount: Integer;
begin
  Result := FLine.Count;
end;

function TRunner.GetParams(Index: Integer): string;
begin
  Result := '';
  if (Index > 0) and (Index <= FLine.Count) then
    Result := FLine[Index - 1];
end;

{ the report without what changes from run to run }
procedure Show(const FileName: string);
var
  L: TStringList;
  I, P, Q: Integer;
  S: string;
begin
  L := TStringList.Create;
  L.LoadFromFile(FileName);
  DeleteFile(FileName);
  for I := 0 to L.Count - 1 do
  begin
    S := L[I];
    P := Pos('FPCUnit on ', S);
    if P > 0 then
      Delete(S, P + 11, 19);
    P := Pos('<DateTimeRan>', S);
    if P > 0 then
      Delete(S, P + 13, 19);
    P := Pos('  at ', S);
    Q := Length(S) - Length(TrimLeft(S)) + 1;
    if (P > 0) and (P + 2 = Q) then
      SetLength(S, P + 4);
    WriteLn('|', S);
  end;
  L.Free;
end;

procedure Run(const Options: array of string);
var
  R: TRunner;
  I: Integer;
begin
  Write('==');
  R := TRunner.Create(nil);
  for I := 0 to High(Options) do
  begin
    R.FLine.Add(Options[I]);
    Write(' ', Options[I]);
  end;
  WriteLn;
  ExitCode := 0;
  R.Initialize;
  R.Run;
  R.Free;
  WriteLn('exit code ', ExitCode);
  if FileExists('fpcunit2.tmp') then
    Show('fpcunit2.tmp');
end;

procedure Timed;
var
  R: TTestResult;
  W: TPlainResultsWriter;
  L: TStringList;
begin
  { with times: how the line looks }
  R := TTestResult.Create;
  W := TPlainResultsWriter.Create(nil);
  W.FileName := 'fpcunit2.tmp';
  R.AddListener(W);
  GetTestRegistry.FindTest('Right').Run(R);
  W.WriteResult(R);
  R.Free;
  W.Free;
  L := TStringList.Create;
  L.LoadFromFile('fpcunit2.tmp');
  DeleteFile('fpcunit2.tmp');
  WriteLn(Length(L[0]), ' ', Copy(L[0], Length(L[0]) - 4, 5));
  L.Free;
end;

function DefaultsFile: string;
begin
  Result := ExtractFilePath(ParamStr(0)) + 'testdefaults.ini';
end;

procedure Defaults;
var
  F: Text;
begin
  AssignFile(F, DefaultsFile);
  Rewrite(F);
  WriteLn(F, '[defaults]');
  WriteLn(F, 'format=plainnotiming');
  WriteLn(F, 'suite=Right');
  WriteLn(F, 'file=fpcunit2.tmp');
  CloseFile(F);
  Run(['--progress']);
  DeleteFile(DefaultsFile);
end;

begin
  DeleteFile(DefaultsFile);
  RegisterTest('Maths', TSums);
  RegisterTest(TWords);
  Run(['--all', '--format=plain', '--skiptiming', '--file=fpcunit2.tmp']);
  Run(['-a', '-p', '--format=xml', '--skiptiming', '--stylesheet=style.xsl', '--file=fpcunit2.tmp']);
  Run(['-a', '--format=latex', '--skiptiming', '--file=fpcunit2.tmp']);
  Run(['-a', '-p', '--format=PlainNoTiming', '--sparse', '--no-addresses', '--file=fpcunit2.tmp']);
  Run(['--suite=Maths.TSums.Right,Breaks', '--progress', '--format=plainnotiming', '--file=fpcunit2.tmp']);
  Run(['--suite=Nobody']);
  Run(['--suite=']);
  Run(['-l', '--format=plain']);
  Run(['--list']);
  Run(['-l', '--format=latex']);
  Timed;
  Defaults;
  if GetTestRegistry.CountTestCases = 4 then
    ExitCode := 0;
end.
