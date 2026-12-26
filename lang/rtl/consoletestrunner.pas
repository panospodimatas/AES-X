{
  gxPascal: the ConsoleTestRunner unit (Free Pascal's names and options, our
  own code): the registered tests run from the command line.

    uses ConsoleTestRunner, MyTests;
    var App: TTestRunner;
    begin
      App := TTestRunner.Create(nil);
      App.Initialize;
      App.Run;
      App.Free;
    end.

  The exit code's bit 0 says that tests failed, bit 1 that there were errors.
}
unit ConsoleTestRunner;

{$MODE DELPHI}{$H+}

interface

uses
  CustApp, Classes, SysUtils, FPCUnit, FPCUnitReport, DOM;

const
  Version = '0.3';

type
  TFormat = (fPlain, fLatex, fXML, fPlainNoTiming);
  TRunMode = (rmUnknown, rmList, rmSuite, rmAll);

var
  DefaultFormat: TFormat = fXML;
  { True: without options all the tests are run }
  DefaultRunAllTests: Boolean = False;

type
  TTestRunner = class(TCustomApplication)
  private
    FShowProgress: Boolean;
    FFileName: string;
    FStyleSheet: string;
    FLongOpts: TStrings;
    FFormatParam: TFormat;
    FSkipTiming: Boolean;
    FSparse: Boolean;
    FSkipAddressInfo: Boolean;
    FSuite: string;
    FRunMode: TRunMode;
  protected
    class function StrToFormat(S: string): TFormat;
    { the options' defaults: FPCUNITCONFIG's file, else testdefaults.ini beside the program }
    function DefaultsFileName: string;
    procedure RunSuite; virtual;
    procedure ShowTestList; virtual;
    procedure ReadDefaults; virtual;
    procedure Usage; virtual;
    procedure DoRun; override;
    procedure DoTestRun(ATest: TTest); virtual;
    function GetShortOpts: string; virtual;
    procedure AppendLongOpts; virtual;
    procedure WriteCustomHelp; virtual;
    function ParseOptions: Boolean; virtual;
    procedure ExtendXmlDocument(Doc: TXMLDocument); virtual;
    function GetResultsWriter: TCustomResultsWriter; virtual;
    property FileName: string read FFileName write FFileName;
    property LongOpts: TStrings read FLongOpts write FLongOpts;
    property ShowProgress: Boolean read FShowProgress write FShowProgress;
    property StyleSheet: string read FStyleSheet write FStyleSheet;
    property FormatParam: TFormat read FFormatParam write FFormatParam;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
  end;

implementation

uses
  IniFiles, TestUtils, TestRegistry, PlainTestReport, LatexTestReport, XMLTestReport;

const
  LongNames: array[1..11] of string = ('all', 'list', 'progress', 'help', 'skiptiming', 'sparse', 'no-addresses',
    'suite:', 'format:', 'file:', 'stylesheet:');

type
  { tests chosen from the registry, which keeps them }
  TChosenTests = class(TTestSuite)
  public
    constructor Create; override;
  end;

  { the counts for the exit code; a sign for each test when the progress is wanted }
  TProgressWriter = class(TNoRefCountObject, ITestListener)
  private
    FShow: Boolean;
    FPassed: Boolean;
    FFailed: Integer;
    FErrors: Integer;
    procedure Sign(C: Char);
  public
    constructor Create(AShow: Boolean);
    destructor Destroy; override;
    function GetExitCode: Integer;
    procedure AddFailure(ATest: TTest; AFailure: TTestFailure);
    procedure AddError(ATest: TTest; AError: TTestFailure);
    procedure StartTest(ATest: TTest);
    procedure EndTest(ATest: TTest);
    procedure StartTestSuite(ATestSuite: TTestSuite);
    procedure EndTestSuite(ATestSuite: TTestSuite);
  end;

constructor TChosenTests.Create;
begin
  inherited Create;
  OwnsTests := False;
end;

{ ---- TProgressWriter ---- }

constructor TProgressWriter.Create(AShow: Boolean);
begin
  inherited Create;
  FShow := AShow;
end;

destructor TProgressWriter.Destroy;
begin
  { the signs' line ended }
  WriteLn;
  inherited Destroy;
end;

procedure TProgressWriter.Sign(C: Char);
begin
  if not FShow then
    Exit;
  Write(C);
  Flush(Output);
end;

function TProgressWriter.GetExitCode: Integer;
begin
  Result := Ord(FFailed > 0) + 2 * Ord(FErrors > 0);
end;

procedure TProgressWriter.AddFailure(ATest: TTest; AFailure: TTestFailure);
begin
  FPassed := False;
  if not AFailure.IsIgnoredTest then
    Inc(FFailed);
  Sign('F');
end;

procedure TProgressWriter.AddError(ATest: TTest; AError: TTestFailure);
begin
  FPassed := False;
  Inc(FErrors);
  Sign('E');
end;

procedure TProgressWriter.StartTest(ATest: TTest);
begin
  FPassed := True;
end;

procedure TProgressWriter.EndTest(ATest: TTest);
begin
  if FPassed then
    Sign('.');
end;

procedure TProgressWriter.StartTestSuite(ATestSuite: TTestSuite);
begin
end;

procedure TProgressWriter.EndTestSuite(ATestSuite: TTestSuite);
begin
end;

{ ---- TTestRunner ---- }

constructor TTestRunner.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  StopOnException := True;
  FLongOpts := TStringList.Create;
  AppendLongOpts;
end;

destructor TTestRunner.Destroy;
begin
  FLongOpts.Free;
  inherited Destroy;
end;

class function TTestRunner.StrToFormat(S: string): TFormat;
begin
  if SameText(S, 'plain') then
    Result := fPlain
  else if SameText(S, 'plainnotiming') then
    Result := fPlainNoTiming
  else if SameText(S, 'latex') then
    Result := fLatex
  else if SameText(S, 'xml') then
    Result := fXML
  else
    raise EConvertError.CreateFmt('Not a valid output format : "%s"', [S]);
end;

function TTestRunner.GetShortOpts: string;
begin
  Result := 'alhp';
end;

procedure TTestRunner.AppendLongOpts;
var
  I: Integer;
begin
  for I := Low(LongNames) to High(LongNames) do
    LongOpts.Add(LongNames[I]);
end;

procedure TTestRunner.WriteCustomHelp;
begin
end;

procedure TTestRunner.Usage;
begin
  WriteLn(Title);
  WriteLn(Version);
  WriteLn;
  WriteLn('Usage:');
  WriteLn('  -a or --all               run all tests');
  WriteLn('  --suite=NAME[,NAME...]    run these suites or tests (Suite, Test, Suite.Test)');
  WriteLn('  -l or --list              list the registered tests');
  WriteLn('  -p or --progress          show the progress');
  WriteLn('  --format=FORMAT           the report''s format:');
  WriteLn('      xml                     XML (default)');
  WriteLn('      plain                   plain text');
  WriteLn('      plainnotiming           plain text without times');
  WriteLn('      latex                   LaTeX');
  WriteLn('  --file=FILE               write the report to a file');
  WriteLn('  --skiptiming              no times in the report (to compare two runs)');
  WriteLn('  --sparse                  only errors and failures');
  WriteLn('  --no-addresses            no addresses');
  WriteLn('  --stylesheet=REFERENCE    the XML report''s style sheet');
  WriteLn('  -h or --help              this text');
  WriteCustomHelp;
  WriteLn;
  WriteLn('The long options'' defaults are read from ', DefaultsFileName);
end;

function TTestRunner.DefaultsFileName: string;
begin
  Result := GetEnvironmentVariable('FPCUNITCONFIG');
  if Result = '' then
    Result := Location + 'testdefaults.ini';
end;

procedure TTestRunner.ReadDefaults;
const
  Section = 'defaults';
var
  Ini: TMemIniFile;
  S: string;
begin
  S := DefaultsFileName;
  if not FileExists(S) then
    Exit;
  Ini := TMemIniFile.Create(S);
  try
    S := Ini.ReadString(Section, 'format', '');
    if S <> '' then
      FormatParam := StrToFormat(S);
    FileName := Ini.ReadString(Section, 'file', FileName);
    StyleSheet := Ini.ReadString(Section, 'stylesheet', StyleSheet);
    ShowProgress := Ini.ReadBool(Section, 'progress', ShowProgress);
    FSkipTiming := Ini.ReadBool(Section, 'skiptiming', FSkipTiming);
    FSparse := Ini.ReadBool(Section, 'sparse', FSparse);
    FSkipAddressInfo := Ini.ReadBool(Section, 'no-addresses', FSkipAddressInfo);
    FSuite := Ini.ReadString(Section, 'suite', '');
    if FSuite <> '' then
      FRunMode := rmSuite
    else if Ini.ReadBool(Section, 'all', False) then
      FRunMode := rmAll
    else if Ini.ReadBool(Section, 'list', False) then
      FRunMode := rmList;
  finally
    Ini.Free;
  end;
end;

function TTestRunner.ParseOptions: Boolean;
var
  Help: Boolean;
begin
  Help := HasOption('h', 'help');
  Result := not Help and ((ParamCount > 0) or (FRunMode = rmAll));
  if not Result then
  begin
    Usage;
    if not Help then
      ExitCode := 1;
    Exit;
  end;
  if HasOption('format') then
    FormatParam := StrToFormat(GetOptionValue('format'));
  if HasOption('file') then
    FileName := GetOptionValue('file');
  if HasOption('stylesheet') then
    StyleSheet := GetOptionValue('stylesheet');
  ShowProgress := ShowProgress or HasOption('p', 'progress');
  FSkipTiming := FSkipTiming or HasOption('skiptiming');
  FSparse := FSparse or HasOption('sparse');
  FSkipAddressInfo := FSkipAddressInfo or HasOption('no-addresses');
  if HasOption('suite') then
  begin
    FSuite := GetOptionValue('suite');
    FRunMode := rmSuite;
  end
  else if HasOption('a', 'all') then
    FRunMode := rmAll
  else if HasOption('l', 'list') then
    FRunMode := rmList;
end;

procedure TTestRunner.ExtendXmlDocument(Doc: TXMLDocument);
var
  N: TDOMElement;
begin
  if StyleSheet <> '' then
  begin
    Doc.StylesheetType := 'text/xsl';
    Doc.StylesheetHRef := StyleSheet;
  end;
  N := Doc.CreateElement('Title');
  N.AppendChild(Doc.CreateTextNode(Title));
  Doc.DocumentElement.AppendChild(N);
end;

function TTestRunner.GetResultsWriter: TCustomResultsWriter;
begin
  case FormatParam of
    fPlain, fPlainNoTiming: Result := TPlainResultsWriter.Create(nil);
    fLatex: Result := TLatexResultsWriter.Create(nil);
  else
    Result := TXMLResultsWriter.Create(nil);
    ExtendXmlDocument(TXMLResultsWriter(Result).Document);
  end;
  Result.SkipTiming := FSkipTiming or (FormatParam = fPlainNoTiming);
  Result.Sparse := FSparse;
  Result.SkipAddressInfo := FSkipAddressInfo;
end;

procedure TTestRunner.DoTestRun(ATest: TTest);
var
  Res: TTestResult;
  Progress: TProgressWriter;
  Writer: TCustomResultsWriter;
begin
  Writer := nil;
  Res := TTestResult.Create;
  Progress := TProgressWriter.Create(ShowProgress);
  try
    Res.AddListener(Progress);
    Writer := GetResultsWriter;
    Writer.FileName := FileName;
    Res.AddListener(Writer);
    ATest.Run(Res);
    Writer.WriteResult(Res);
  finally
    ExitCode := Progress.GetExitCode;
    Res.Free;
    Writer.Free;
    Progress.Free;
  end;
end;

procedure TTestRunner.RunSuite;
var
  Names: string;
  Chosen: TChosenTests;
  Found: TTest;
  I, P: Integer;
begin
  if FSuite = '' then
  begin
    for I := 0 to GetTestRegistry.ChildTestCount - 1 do
      WriteLn(GetTestRegistry[I].TestName);
    Exit;
  end;
  Chosen := TChosenTests.Create('SuiteList');
  try
    Names := FSuite + ',';
    repeat
      P := Pos(',', Names);
      Found := GetTestRegistry.FindTest(Copy(Names, 1, P - 1));
      if Found <> nil then
        Chosen.AddTest(Found);
      Delete(Names, 1, P);
    until Names = '';
    case Chosen.CountTestCases of
      0: WriteLn('No tests selected.');
      1: DoTestRun(Chosen[0]);
    else
      DoTestRun(Chosen);
    end;
  finally
    Chosen.Free;
  end;
end;

procedure TTestRunner.ShowTestList;
begin
  case FormatParam of
    fPlain, fPlainNoTiming: Write(GetSuiteAsPlain(GetTestRegistry));
    fLatex: Write(GetSuiteAsLatex(GetTestRegistry));
  else
    Write(GetSuiteAsXML(GetTestRegistry));
  end;
end;

procedure TTestRunner.DoRun;
var
  Wrong: string;
begin
  { once }
  Terminate;
  FormatParam := DefaultFormat;
  if DefaultRunAllTests then
    FRunMode := rmAll;
  Wrong := CheckOptions(GetShortOpts, LongOpts);
  if Wrong <> '' then
  begin
    WriteLn(Wrong);
    Exit;
  end;
  ReadDefaults;
  if not ParseOptions then
    Exit;
  case FRunMode of
    rmAll: DoTestRun(GetTestRegistry);
    rmSuite: RunSuite;
    rmList: ShowTestList;
  else
    Usage;
  end;
end;

end.
