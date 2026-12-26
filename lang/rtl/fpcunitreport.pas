{
  gxPascal: the FPCUnitReport unit (Free Pascal's names, our own code): what
  the reports of a test run have in common. A report listens to the run, keeps
  the counts of the suites being run, and calls its Write... methods.
}
unit FPCUnitReport;

{$MODE DELPHI}{$H+}

interface

uses
  Classes, SysUtils, FPCUnit;

type
  TWriteTestHeaderEvent = procedure(Sender: TObject; ATest: TTest; ALevel: Integer; ACount: Integer) of object;
  TWriteTestFooterEvent = procedure(Sender: TObject; ATest: TTest; ALevel: Integer; ATiming: TDateTime) of object;
  TTestNameEvent = procedure(Sender: TObject; const AName: string) of object;
  TFailureEvent = procedure(Sender: TObject; ATest: TTest; AFailure: TTestFailure) of object;
  TTestEvent = procedure(Sender: TObject; ATest: TTest) of object;
  TWriteTestSuiteHeaderEvent = procedure(Sender: TObject; ATestSuite: TTestSuite; ALevel: Integer) of object;
  TWriteTestSuiteFooterEvent = procedure(Sender: TObject; ATestSuite: TTestSuite; ALevel: Integer; ATiming: TDateTime;
    ANumRuns: Integer; ANumErrors: Integer; ANumFailures: Integer; ANumIgnores: Integer) of object;

  { a suite's counts, those of the suites in it too }
  TSuiteResults = class(TObject)
  private
    FStartTime: TDateTime;
  public
    Runs: Integer;
    Failures: Integer;
    Errors: Integer;
    Ignores: Integer;
    property StartTime: TDateTime read FStartTime write FStartTime;
  end;

  TSuiteResultsStack = class(TObject)
  private
    FResults: TFPList;
    function Item(I: Integer): TSuiteResults;
  public
    constructor Create;
    destructor Destroy; override;
    function Last: TSuiteResults;
    procedure RemoveLast;
    procedure Add;
    procedure IncrementRuns;
    procedure IncrementFailures;
    procedure IncrementErrors;
    procedure IncrementIgnores;
  end;

  TCustomResultsWriter = class(TComponent, ITestListener)
  private
    FLevel: Integer;
    FCount: Integer;
    FSkipAddressInfo: Boolean;
    FSkipTiming: Boolean;
    FSparse: Boolean;
    FTestStart: TDateTime;
    FFileName: string;
    FSuites: TSuiteResultsStack;
    FOnWriteSuiteHeader: TWriteTestSuiteHeaderEvent;
    FOnWriteSuiteFooter: TWriteTestSuiteFooterEvent;
    FOnWriteTestHeader: TWriteTestHeaderEvent;
    FOnWriteTestFooter: TWriteTestFooterEvent;
    FOnAddFailure: TFailureEvent;
    FOnAddError: TFailureEvent;
    FOnStartTest: TTestEvent;
    FOnEndTest: TTestEvent;
    FOnStartTestSuite: TTestEvent;
    FOnEndTestSuite: TTestEvent;
  protected
    procedure SetSkipAddressInfo(AValue: Boolean); virtual;
    procedure SetSparse(AValue: Boolean); virtual;
    procedure WriteTestHeader(ATest: TTest; ALevel: Integer; ACount: Integer); virtual;
    procedure WriteTestFooter(ATest: TTest; ALevel: Integer; ATiming: TDateTime); virtual;
    procedure WriteSuiteHeader(ATestSuite: TTestSuite; ALevel: Integer); virtual;
    procedure WriteSuiteFooter(ATestSuite: TTestSuite; ALevel: Integer; ATiming: TDateTime; ANumRuns: Integer;
      ANumErrors: Integer; ANumFailures: Integer; ANumIgnores: Integer); virtual;
    procedure WriteHeader; virtual;
    procedure WriteFooter; virtual;
  public
    procedure AddFailure(ATest: TTest; AFailure: TTestFailure); virtual;
    procedure AddError(ATest: TTest; AError: TTestFailure); virtual;
    procedure StartTest(ATest: TTest); virtual;
    procedure EndTest(ATest: TTest); virtual;
    procedure StartTestSuite(ATestSuite: TTestSuite); virtual;
    procedure EndTestSuite(ATestSuite: TTestSuite); virtual;
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure AfterConstruction; override;
    procedure BeforeDestruction; override;
    { after the run: the report into FileName ('': the output) }
    procedure WriteResult(AResult: TTestResult); virtual;
  published
    property FileName: string read FFileName write FFileName;
    property OnWriteSuiteHeader: TWriteTestSuiteHeaderEvent read FOnWriteSuiteHeader write FOnWriteSuiteHeader;
    property OnWriteSuiteFooter: TWriteTestSuiteFooterEvent read FOnWriteSuiteFooter write FOnWriteSuiteFooter;
    property OnWriteTestHeader: TWriteTestHeaderEvent read FOnWriteTestHeader write FOnWriteTestHeader;
    property OnWriteTestFooter: TWriteTestFooterEvent read FOnWriteTestFooter write FOnWriteTestFooter;
    property OnAddFailure: TFailureEvent read FOnAddFailure write FOnAddFailure;
    property OnAddError: TFailureEvent read FOnAddError write FOnAddError;
    property OnStartTest: TTestEvent read FOnStartTest write FOnStartTest;
    property OnEndTest: TTestEvent read FOnEndTest write FOnEndTest;
    property OnStartTestSuite: TTestEvent read FOnStartTestSuite write FOnStartTestSuite;
    property OnEndTestSuite: TTestEvent read FOnEndTestSuite write FOnEndTestSuite;
    { no times in it; only what went wrong; no addresses }
    property SkipTiming: Boolean read FSkipTiming write FSkipTiming;
    property Sparse: Boolean read FSparse write SetSparse;
    property SkipAddressInfo: Boolean read FSkipAddressInfo write SetSkipAddressInfo;
  end;

implementation

uses
  TestUtils;

{ ---- TSuiteResultsStack ---- }

constructor TSuiteResultsStack.Create;
begin
  inherited Create;
  FResults := TFPList.Create;
end;

destructor TSuiteResultsStack.Destroy;
begin
  FreeObjects(FResults);
  FResults.Free;
  inherited Destroy;
end;

function TSuiteResultsStack.Item(I: Integer): TSuiteResults;
begin
  Result := TSuiteResults(FResults[I]);
end;

function TSuiteResultsStack.Last: TSuiteResults;
begin
  Result := Item(FResults.Count - 1);
end;

procedure TSuiteResultsStack.Add;
begin
  FResults.Add(TSuiteResults.Create);
end;

procedure TSuiteResultsStack.RemoveLast;
begin
  Last.Free;
  FResults.Delete(FResults.Count - 1);
end;

procedure TSuiteResultsStack.IncrementRuns;
var
  I: Integer;
begin
  for I := 0 to FResults.Count - 1 do
    Inc(Item(I).Runs);
end;

procedure TSuiteResultsStack.IncrementFailures;
var
  I: Integer;
begin
  for I := 0 to FResults.Count - 1 do
    Inc(Item(I).Failures);
end;

procedure TSuiteResultsStack.IncrementErrors;
var
  I: Integer;
begin
  for I := 0 to FResults.Count - 1 do
    Inc(Item(I).Errors);
end;

procedure TSuiteResultsStack.IncrementIgnores;
var
  I: Integer;
begin
  for I := 0 to FResults.Count - 1 do
    Inc(Item(I).Ignores);
end;

{ ---- TCustomResultsWriter ---- }

constructor TCustomResultsWriter.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FSuites := TSuiteResultsStack.Create;
  FLevel := -1;
  FCount := 1;
end;

destructor TCustomResultsWriter.Destroy;
begin
  FSuites.Free;
  inherited Destroy;
end;

procedure TCustomResultsWriter.AfterConstruction;
begin
  inherited AfterConstruction;
  WriteHeader;
end;

procedure TCustomResultsWriter.BeforeDestruction;
begin
  WriteFooter;
  inherited BeforeDestruction;
end;

procedure TCustomResultsWriter.SetSkipAddressInfo(AValue: Boolean);
begin
  FSkipAddressInfo := AValue;
end;

procedure TCustomResultsWriter.SetSparse(AValue: Boolean);
begin
  FSparse := AValue;
end;

procedure TCustomResultsWriter.StartTest(ATest: TTest);
begin
  WriteTestHeader(ATest, FLevel, FCount);
  if Assigned(FOnStartTest) then
    FOnStartTest(Self, ATest);
  FTestStart := Now;
end;

procedure TCustomResultsWriter.EndTest(ATest: TTest);
var
  Took: TDateTime;
begin
  Took := Now - FTestStart;
  Inc(FCount);
  FSuites.IncrementRuns;
  WriteTestFooter(ATest, FLevel, Took);
  if Assigned(FOnEndTest) then
    FOnEndTest(Self, ATest);
end;

procedure TCustomResultsWriter.StartTestSuite(ATestSuite: TTestSuite);
begin
  Inc(FLevel);
  WriteSuiteHeader(ATestSuite, FLevel);
  if Assigned(FOnStartTestSuite) then
    FOnStartTestSuite(Self, ATestSuite);
  FSuites.Add;
  FSuites.Last.StartTime := Now;
end;

procedure TCustomResultsWriter.EndTestSuite(ATestSuite: TTestSuite);
var
  R: TSuiteResults;
begin
  R := FSuites.Last;
  WriteSuiteFooter(ATestSuite, FLevel, Now - R.StartTime, R.Runs, R.Errors, R.Failures, R.Ignores);
  FSuites.RemoveLast;
  Dec(FLevel);
  if Assigned(FOnEndTestSuite) then
    FOnEndTestSuite(Self, ATestSuite);
end;

procedure TCustomResultsWriter.AddFailure(ATest: TTest; AFailure: TTestFailure);
begin
  if AFailure.IsIgnoredTest then
    FSuites.IncrementIgnores
  else
    FSuites.IncrementFailures;
  if Assigned(FOnAddFailure) then
    FOnAddFailure(Self, ATest, AFailure);
end;

procedure TCustomResultsWriter.AddError(ATest: TTest; AError: TTestFailure);
begin
  FSuites.IncrementErrors;
  if Assigned(FOnAddError) then
    FOnAddError(Self, ATest, AError);
end;

procedure TCustomResultsWriter.WriteTestHeader(ATest: TTest; ALevel: Integer; ACount: Integer);
begin
  if Assigned(FOnWriteTestHeader) then
    FOnWriteTestHeader(Self, ATest, ALevel, ACount);
end;

procedure TCustomResultsWriter.WriteTestFooter(ATest: TTest; ALevel: Integer; ATiming: TDateTime);
begin
  if Assigned(FOnWriteTestFooter) then
    FOnWriteTestFooter(Self, ATest, ALevel, ATiming);
end;

procedure TCustomResultsWriter.WriteSuiteHeader(ATestSuite: TTestSuite; ALevel: Integer);
begin
  if Assigned(FOnWriteSuiteHeader) then
    FOnWriteSuiteHeader(Self, ATestSuite, ALevel);
end;

procedure TCustomResultsWriter.WriteSuiteFooter(ATestSuite: TTestSuite; ALevel: Integer; ATiming: TDateTime; ANumRuns: Integer;
  ANumErrors: Integer; ANumFailures: Integer; ANumIgnores: Integer);
begin
  if Assigned(FOnWriteSuiteFooter) then
    FOnWriteSuiteFooter(Self, ATestSuite, ALevel, ATiming, ANumRuns, ANumErrors, ANumFailures, ANumIgnores);
end;

procedure TCustomResultsWriter.WriteHeader;
begin
end;

procedure TCustomResultsWriter.WriteFooter;
begin
end;

procedure TCustomResultsWriter.WriteResult(AResult: TTestResult);
begin
end;

end.
