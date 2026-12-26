{
  gxPascal: the FPCUnit unit (Free Pascal's names, our own code): unit tests.

  A test case is a class of TTestCase; each published method is a test, run
  between SetUp and TearDown on an object of its own. TAssert's Assert... and
  DUnit's Check... stop a test with EAssertionFailedError: a failure; any
  other exception is an error.

  string and UnicodeString are one type here, and Currency is a Double: one
  overload for both. A failure's address is the raise's (no line numbers).
}
unit FPCUnit;

{$MODE DELPHI}{$H+}

interface

uses
  SysUtils, Classes;

type
  EAssertionFailedError = class(Exception)
    constructor Create; overload;
    constructor Create(const Msg: string); overload;
  end;

  EIgnoredTest = class(EAssertionFailedError);

  TTestStep = (stSetUp, stRunTest, stTearDown, stNothing);

  TRunMethod = procedure of object;

  TTestResult = class;
  TTestSuite = class;

  {$M+}
  TTest = class(TObject)
  protected
    FLastStep: TTestStep;
    function GetTestName: string; virtual;
    function GetTestSuiteName: string; virtual;
    function GetEnableIgnores: Boolean; virtual;
    procedure SetTestSuiteName(const AName: string); virtual; abstract;
    procedure SetEnableIgnores(Value: Boolean); virtual; abstract;
  public
    function CountTestCases: Integer; virtual;
    function GetChildTestCount: Integer; virtual;
    function GetChildTest(AIndex: Integer): TTest; virtual;
    { a test in this one by its name, in any case; FindTest: at any depth, or by a path 'Suite.Test' }
    function FindChildTest(const AName: string): TTest;
    function FindTest(const AName: string): TTest;
    procedure Run(AResult: TTestResult); virtual;
    procedure Ignore(const AMessage: string);
  published
    property TestName: string read GetTestName;
    property TestSuiteName: string read GetTestSuiteName write SetTestSuiteName;
    property LastStep: TTestStep read FLastStep;
    property EnableIgnores: Boolean read GetEnableIgnores write SetEnableIgnores;
  end;
  {$M-}

  TAssert = class(TTest)
  protected
    { the checks made since the test began }
    class var AssertCount: Integer;
  public
    class procedure Fail(const AMessage: string; AErrorAddrs: Pointer = nil); overload;
    class procedure Fail(const AFmt: string; Args: array of const; AErrorAddrs: Pointer = nil); overload;
    class procedure FailEquals(const Expected, Actual: string; const ErrorMsg: string = ''; AErrorAddrs: Pointer = nil);
    class procedure FailNotEquals(const Expected, Actual: string; const ErrorMsg: string = ''; AErrorAddrs: Pointer = nil);

    class procedure AssertTrue(const AMessage: string; ACondition: Boolean; AErrorAddrs: Pointer = nil); overload;
    class procedure AssertTrue(ACondition: Boolean); overload;
    class procedure AssertFalse(const AMessage: string; ACondition: Boolean; AErrorAddrs: Pointer = nil); overload;
    class procedure AssertFalse(ACondition: Boolean); overload;
    class procedure AssertEquals(const AMessage: string; Expected, Actual: string); overload;
    class procedure AssertEquals(Expected, Actual: string); overload;
    class procedure AssertEquals(const AMessage: string; Expected, Actual: Integer); overload;
    class procedure AssertEquals(Expected, Actual: Integer); overload;
    class procedure AssertEquals(const AMessage: string; Expected, Actual: Int64); overload;
    class procedure AssertEquals(Expected, Actual: Int64); overload;
    class procedure AssertEquals(const AMessage: string; Expected, Actual: QWord); overload;
    class procedure AssertEquals(Expected, Actual: QWord); overload;
    class procedure AssertEquals(const AMessage: string; Expected, Actual: Currency); overload;
    class procedure AssertEquals(Expected, Actual: Currency); overload;
    class procedure AssertEquals(const AMessage: string; Expected, Actual, Delta: Double); overload;
    class procedure AssertEquals(Expected, Actual, Delta: Double); overload;
    class procedure AssertEquals(const AMessage: string; Expected, Actual: Boolean); overload;
    class procedure AssertEquals(Expected, Actual: Boolean); overload;
    class procedure AssertEquals(const AMessage: string; Expected, Actual: Char); overload;
    class procedure AssertEquals(Expected, Actual: Char); overload;
    class procedure AssertEquals(const AMessage: string; Expected, Actual: TClass); overload;
    class procedure AssertEquals(Expected, Actual: TClass); overload;
    class procedure AssertSame(const AMessage: string; Expected, Actual: TObject); overload;
    class procedure AssertSame(Expected, Actual: TObject); overload;
    class procedure AssertSame(const AMessage: string; Expected, Actual: Pointer); overload;
    class procedure AssertSame(Expected, Actual: Pointer); overload;
    class procedure AssertNotSame(const AMessage: string; Expected, Actual: TObject); overload;
    class procedure AssertNotSame(Expected, Actual: TObject); overload;
    class procedure AssertNotSame(const AMessage: string; Expected, Actual: Pointer); overload;
    class procedure AssertNotSame(Expected, Actual: Pointer); overload;
    class procedure AssertNotNull(const AMessage: string; AObject: TObject); overload;
    class procedure AssertNotNull(AObject: TObject); overload;
    class procedure AssertNotNull(const AMessage: string; APointer: Pointer); overload;
    class procedure AssertNotNull(APointer: Pointer); overload;
    class procedure AssertNotNull(const AMessage, AString: string); overload;
    class procedure AssertNotNull(const AString: string); overload;
    class procedure AssertNotNullIntf(const AMessage: string; AInterface: IInterface); overload;
    class procedure AssertNotNullIntf(AInterface: IInterface); overload;
    class procedure AssertNull(const AMessage: string; AObject: TObject); overload;
    class procedure AssertNull(AObject: TObject); overload;
    class procedure AssertNull(const AMessage: string; APointer: Pointer); overload;
    class procedure AssertNull(APointer: Pointer); overload;
    class procedure AssertNullIntf(const AMessage: string; AInterface: IInterface); overload;
    class procedure AssertNullIntf(AInterface: IInterface); overload;
    { AMethod raises an exception of just this class (with this message, this help context) }
    class procedure AssertException(const AMessage: string; AExceptionClass: ExceptClass; AMethod: TRunMethod;
      AExceptionMessage: string = ''; AExceptionContext: Integer = 0; AErrorAddr: Pointer = nil); overload;
    class procedure AssertException(AExceptionClass: ExceptClass; AMethod: TRunMethod;
      AExceptionMessage: string = ''; AExceptionContext: Integer = 0); overload;

    { DUnit's names }
    class procedure Check(pValue: Boolean; pMessage: string = '');
    class procedure CheckTrue(Condition: Boolean; Msg: string = '');
    class procedure CheckFalse(Condition: Boolean; Msg: string = '');
    class procedure CheckEquals(Expected, Actual: Extended; Msg: string = ''); overload;
    class procedure CheckEquals(Expected, Actual: Extended; Delta: Extended; Msg: string = ''); overload;
    class procedure CheckEquals(Expected, Actual: string; Msg: string = ''); overload;
    class procedure CheckEquals(Expected, Actual: Integer; Msg: string = ''); overload;
    class procedure CheckEquals(Expected, Actual: Boolean; Msg: string = ''); overload;
    class procedure CheckEquals(Expected, Actual: TClass; Msg: string = ''); overload;
    class procedure CheckEquals(Expected, Actual: Int64; Msg: string = ''); overload;
    class procedure CheckEquals(Expected, Actual: QWord; Msg: string = ''); overload;
    class procedure CheckNotEquals(Expected, Actual: string; Msg: string = ''); overload;
    class procedure CheckNotEquals(Expected, Actual: Integer; Msg: string = ''); overload; virtual;
    class procedure CheckNotEquals(Expected, Actual: Boolean; Msg: string = ''); overload; virtual;
    class procedure CheckNotEquals(Expected: Extended; Actual: Extended; Delta: Extended = 0; Msg: string = ''); overload; virtual;
    class procedure CheckNotEquals(Expected, Actual: Int64; Msg: string = ''); overload; virtual;
    class procedure CheckNotEquals(Expected, Actual: QWord; Msg: string = ''); overload; virtual;
    class procedure CheckNull(Obj: IUnknown; Msg: string = ''); overload;
    class procedure CheckNull(Obj: TObject; Msg: string = ''); overload;
    class procedure CheckNotNull(Obj: TObject; Msg: string = ''); overload;
    class procedure CheckNotNull(Obj: IUnknown; Msg: string = ''); overload; virtual;
    class procedure CheckIs(Obj: TObject; pClass: TClass; Msg: string = ''); overload;
    class procedure CheckSame(Expected, Actual: TObject; Msg: string = ''); overload;
    class procedure CheckException(AMethod: TRunMethod; AExceptionClass: ExceptClass; Msg: string = '');
    class function EqualsErrorMessage(const Expected, Actual: string; const ErrorMsg: string): string;
    class function NotEqualsErrorMessage(const Expected, Actual: string; const ErrorMsg: string): string;
    class function Suite: TTest;
  end;

  { what went wrong in a test: a failure, an error, or a test that was ignored }
  TTestFailure = class(TObject)
  private
    FTestName: string;
    FTestSuiteName: string;
    FLineNumber: LongInt;
    FFailedMethodName: string;
    FRaisedExceptionClass: TClass;
    FRaisedExceptionMessage: string;
    FSourceUnitName: string;
    FThrownExceptionAddress: Pointer;
    FTestLastStep: TTestStep;
    function GetAsString: string;
    function GetExceptionMessage: string;
    function GetIsFailure: Boolean;
    function GetIsIgnoredTest: Boolean;
    function GetExceptionClassName: string;
    function GetLocationInfo: string;
    procedure SetTestLastStep(const Value: TTestStep);
  public
    constructor CreateFailure(ATest: TTest; E: Exception; LastStep: TTestStep; ThrownExceptionAddrs: Pointer = nil);
    property ExceptionClass: TClass read FRaisedExceptionClass;
  published
    property AsString: string read GetAsString;
    property IsFailure: Boolean read GetIsFailure;
    property IsIgnoredTest: Boolean read GetIsIgnoredTest;
    property ExceptionMessage: string read GetExceptionMessage;
    property ExceptionClassName: string read GetExceptionClassName;
    property SourceUnitName: string read FSourceUnitName write FSourceUnitName;
    property LineNumber: LongInt read FLineNumber write FLineNumber;
    property LocationInfo: string read GetLocationInfo;
    property FailedMethodName: string read FFailedMethodName write FFailedMethodName;
    property TestLastStep: TTestStep read FTestLastStep write SetTestLastStep;
  end;

  { who is told how a run goes (a report's writer) }
  ITestListener = interface
    ['{0CE9D3AE-882A-D811-9401-ADEB5E4C7FC1}']
    procedure AddFailure(ATest: TTest; AFailure: TTestFailure);
    procedure AddError(ATest: TTest; AError: TTestFailure);
    procedure StartTest(ATest: TTest);
    procedure EndTest(ATest: TTest);
    procedure StartTestSuite(ATestSuite: TTestSuite);
    procedure EndTestSuite(ATestSuite: TTestSuite);
  end;

  TTestCase = class(TAssert)
  private
    FName: string;
    FTestSuiteName: string;
    FEnableIgnores: Boolean;
    FExpectedExceptionFailMessage: string;
    FExpectedException: TClass;
    FExpectedExceptionMessage: string;
    FExpectedExceptionContext: Integer;
    function ExpectedMissed(Raised: Exception): string;
  protected
    function CreateResult: TTestResult; virtual;
    procedure SetUp; virtual;
    procedure TearDown; virtual;
    procedure RunTest; virtual;
    procedure RunBare; virtual;
    function GetTestName: string; override;
    function GetTestSuiteName: string; override;
    function GetEnableIgnores: Boolean; override;
    procedure SetTestSuiteName(const AName: string); override;
    procedure SetTestName(const Value: string); virtual;
    procedure SetEnableIgnores(Value: Boolean); override;
    { True: one object for all the class's tests in a suite }
    class function SingleInstanceForSuite: Boolean; virtual;
  public
    { True: a test without a check fails }
    class var CheckAssertCalled: Boolean;
    constructor Create; virtual;
    constructor CreateWith(const ATestName: string; const ATestSuiteName: string); virtual;
    constructor CreateWithName(const AName: string); virtual;
    { the test has to end with this exception }
    procedure ExpectException(AExceptionClass: TClass; AExceptionMessage: string = ''; AExceptionHelpContext: Integer = 0); overload;
    procedure ExpectException(const Msg: string; AExceptionClass: TClass; AExceptionMessage: string = ''; AExceptionHelpContext: Integer = 0); overload;
    function CountTestCases: Integer; override;
    function CreateResultAndRun: TTestResult; virtual;
    procedure Run(AResult: TTestResult); override;
    function AsString: string;
    property TestSuiteName: string read GetTestSuiteName write SetTestSuiteName;
    property ExpectedExceptionFailMessage: string read FExpectedExceptionFailMessage;
    property ExpectedException: TClass read FExpectedException;
    property ExpectedExceptionMessage: string read FExpectedExceptionMessage;
    property ExpectedExceptionContext: Integer read FExpectedExceptionContext;
  published
    property TestName: string read GetTestName write SetTestName;
  end;

  TTestCaseClass = class of TTestCase;

  TTestSuite = class(TTest)
  private
    FOwnsTests: Boolean;
    FEntries: TFPList;
    FTests: TFPList;
    FName: string;
    FTestSuiteName: string;
    FEnableIgnores: Boolean;
    procedure SetOwnsTests(AValue: Boolean);
  protected
    procedure SetOwnTestOnTests(AValue: Boolean);
    function DoAddTest(ATest: TTest): Integer;
    function GetTestName: string; override;
    function GetTestSuiteName: string; override;
    function GetEnableIgnores: Boolean; override;
    procedure SetTestSuiteName(const AName: string); override;
    procedure SetTestName(const Value: string); virtual;
    procedure SetEnableIgnores(Value: Boolean); override;
    property OwnsTests: Boolean read FOwnsTests write SetOwnsTests;
  public
    { a class's: a test for each of its published methods }
    constructor Create(AClass: TClass; AName: string); reintroduce; overload; virtual;
    constructor Create(AClass: TClass); reintroduce; overload; virtual;
    constructor Create(AClassArray: array of TClass); reintroduce; overload; virtual;
    constructor Create(AName: string); reintroduce; overload; virtual;
    constructor Create; reintroduce; overload; virtual;
    destructor Destroy; override;
    function CountTestCases: Integer; override;
    function GetChildTestCount: Integer; override;
    function GetChildTest(AIndex: Integer): TTest; override;
    procedure Run(AResult: TTestResult); override;
    procedure RunTest(ATest: TTest; AResult: TTestResult); virtual;
    procedure AddTest(ATest: TTest); overload; virtual;
    procedure AddTestSuiteFromClass(ATestClass: TClass); virtual;
    { a test that fails with the message }
    class function Warning(const AMessage: string): TTestCase;
    property Test[Index: Integer]: TTest read GetChildTest; default;
    property ChildTestCount: Integer read GetChildTestCount;
    property TestSuiteName: string read GetTestSuiteName write SetTestSuiteName;
    property TestName: string read GetTestName write SetTestName;
    { the tests themselves, to read only (Free Pascal's older name) }
    property Tests: TFPList read FTests;
  end;

  TProtect = procedure(ATest: TTest; AResult: TTestResult);

  { a run's counts, failures and listeners }
  TTestResult = class(TObject)
  protected
    FRunTests: Integer;
    FFailures: TFPList;
    FIgnoredTests: TFPList;
    FErrors: TFPList;
    FListeners: TFPList;
    FSkippedTests: TFPList;
    FStartingTime: TDateTime;
    function GetNumErrors: Integer;
    function GetNumFailures: Integer;
    function GetNumIgnoredTests: Integer;
    function GetNumSkipped: Integer;
  public
    constructor Create; virtual;
    destructor Destroy; override;
    procedure ClearErrorLists;
    procedure StartTest(ATest: TTest);
    procedure AddFailure(ATest: TTest; E: EAssertionFailedError; AFailureList: TFPList; AThrownExceptionAdrs: Pointer);
    procedure AddError(ATest: TTest; E: Exception; AThrownExceptionAdrs: Pointer);
    procedure EndTest(ATest: TTest);
    procedure AddListener(AListener: ITestListener);
    procedure RemoveListener(AListener: ITestListener);
    procedure Run(ATestCase: TTestCase);
    procedure RunProtected(ATestCase: TTest; Protect: TProtect);
    function WasSuccessful: Boolean;
    function SkipTest(ATestCase: TTestCase): Boolean;
    procedure AddToSkipList(ATestCase: TTestCase);
    procedure RemoveFromSkipList(ATestCase: TTestCase);
    procedure StartTestSuite(ATestSuite: TTestSuite);
    procedure EndTestSuite(ATestSuite: TTestSuite);
  published
    { the listeners are not counted: whoever adds one keeps it until the run ends }
    property Listeners: TFPList read FListeners;
    property Failures: TFPList read FFailures;
    property IgnoredTests: TFPList read FIgnoredTests;
    property Errors: TFPList read FErrors;
    property RunTests: Integer read FRunTests;
    property NumberOfErrors: Integer read GetNumErrors;
    property NumberOfFailures: Integer read GetNumFailures;
    property NumberOfIgnoredTests: Integer read GetNumIgnoredTests;
    property NumberOfSkippedTests: Integer read GetNumSkipped;
    property StartingTime: TDateTime read FStartingTime;
  end;

function ComparisonMsg(const AExpected: string; const AActual: string; const ACheckEqual: Boolean = True): string; overload;
function ComparisonMsg(const AMsg: string; const AExpected: string; const AActual: string; const ACheckEqual: Boolean = True): string; overload;
{ for AssertXXX methods of one's own: the raise's address is used here (nil) }
function CallerAddr: Pointer;

resourcestring
  SCompare = ' expected: <%s> but was: <%s>';
  SCompareNotEqual = ' expected: not equal to <%s> but was: <%s>';
  SExpectedNotSame = 'expected not same';
  SExceptionCompare = 'Exception %s expected but %s was raised';
  SExceptionMessageCompare = 'Exception raised but exception property Message differs: ';
  SExceptionHelpContextCompare = 'Exception raised but exception property HelpContext differs: ';
  SMethodNotFound = 'Method <%s> not found';
  SNoValidInheritance = ' does not inherit from TTestCase';
  SNoValidTests = 'No valid tests found in ';
  SNoException = 'no exception';
  SAssertNotCalled = 'Assert not called during test.';

implementation

uses
  TestUtils;

type
  { a suite's test; its name too: with one object for a class's tests, that object is renamed for each }
  TSuiteEntry = class
    Test: TTest;
    Name: string;
    Owns: Boolean;
    destructor Destroy; override;
  end;

  TTestWarning = class(TTestCase)
  private
    FMessage: string;
  protected
    procedure RunTest; override;
  end;

destructor TSuiteEntry.Destroy;
begin
  if Owns then
    Test.Free;
  inherited Destroy;
end;

procedure TTestWarning.RunTest;
begin
  Fail(FMessage);
end;

{ ---- messages ---- }

function CallerAddr: Pointer;
begin
  Result := nil;
end;

function ComparisonMsg(const AExpected: string; const AActual: string; const ACheckEqual: Boolean): string;
begin
  if ACheckEqual then
    Result := Format(SCompare, [AExpected, AActual])
  else
    Result := Format(SCompareNotEqual, [AExpected, AActual]);
end;

function ComparisonMsg(const AMsg: string; const AExpected: string; const AActual: string; const ACheckEqual: Boolean): string;
begin
  Result := '"' + AMsg + '"' + ComparisonMsg(AExpected, AActual, ACheckEqual);
end;

function NameOfClass(C: TClass): string;
begin
  Result := '<NIL>';
  if C <> nil then
    Result := C.ClassName;
end;

function PtrText(P: Pointer): string;
begin
  Result := IntToStr(PtrInt(P));
end;

constructor EAssertionFailedError.Create;
begin
  inherited Create('');
end;

constructor EAssertionFailedError.Create(const Msg: string);
begin
  inherited Create(Msg);
end;

{ ---- TTestFailure ---- }

constructor TTestFailure.CreateFailure(ATest: TTest; E: Exception; LastStep: TTestStep; ThrownExceptionAddrs: Pointer);
begin
  inherited Create;
  FTestName := ATest.TestName;
  FTestSuiteName := ATest.TestSuiteName;
  FRaisedExceptionClass := E.ClassType;
  FRaisedExceptionMessage := E.Message;
  FThrownExceptionAddress := ThrownExceptionAddrs;
  FTestLastStep := LastStep;
end;

function TTestFailure.GetAsString: string;
begin
  Result := FTestName + ': ' + FRaisedExceptionMessage;
  if FTestSuiteName <> '' then
    Result := FTestSuiteName + '.' + Result;
end;

function TTestFailure.GetExceptionClassName: string;
begin
  Result := NameOfClass(FRaisedExceptionClass);
end;

function TTestFailure.GetExceptionMessage: string;
begin
  case FTestLastStep of
    stSetUp: Result := '[SETUP] ' + FRaisedExceptionMessage;
    stTearDown: Result := '[TEARDOWN] ' + FRaisedExceptionMessage;
  else
    Result := FRaisedExceptionMessage;
  end;
end;

function TTestFailure.GetIsFailure: Boolean;
begin
  Result := FRaisedExceptionClass.InheritsFrom(EAssertionFailedError);
end;

function TTestFailure.GetIsIgnoredTest: Boolean;
begin
  Result := FRaisedExceptionClass.InheritsFrom(EIgnoredTest);
end;

function TTestFailure.GetLocationInfo: string;
begin
  if FThrownExceptionAddress <> nil then
    Result := BackTraceStrFunc(FThrownExceptionAddress)
  else
    Result := 'n/a';
end;

procedure TTestFailure.SetTestLastStep(const Value: TTestStep);
begin
  FTestLastStep := Value;
end;

{ ---- TTest ---- }

function TTest.GetTestName: string;
begin
  Result := 'TTest';
end;

function TTest.GetTestSuiteName: string;
begin
  Result := 'TTest';
end;

function TTest.GetEnableIgnores: Boolean;
begin
  Result := True;
end;

function TTest.CountTestCases: Integer;
begin
  Result := 0;
end;

function TTest.GetChildTestCount: Integer;
begin
  Result := 0;
end;

function TTest.GetChildTest(AIndex: Integer): TTest;
begin
  Result := nil;
end;

function TTest.FindChildTest(const AName: string): TTest;
var
  I: Integer;
begin
  { the last of that name }
  for I := GetChildTestCount - 1 downto 0 do
  begin
    Result := GetChildTest(I);
    if SameText(Result.TestName, AName) then
      Exit;
  end;
  Result := nil;
end;

function TTest.FindTest(const AName: string): TTest;
var
  Dot, I: Integer;
begin
  Result := nil;
  if AName = '' then
    Exit;
  Dot := Pos('.', AName);
  if Dot = 0 then
    Dot := Length(AName) + 1;
  Result := FindChildTest(Copy(AName, 1, Dot - 1));
  if Result <> nil then
  begin
    if Dot < Length(AName) then
      Result := Result.FindTest(Copy(AName, Dot + 1, Length(AName)));
    Exit;
  end;
  for I := 0 to GetChildTestCount - 1 do
  begin
    Result := GetChildTest(I).FindTest(AName);
    if Result <> nil then
      Exit;
  end;
end;

procedure TTest.Run(AResult: TTestResult);
begin
end;

procedure TTest.Ignore(const AMessage: string);
begin
  if EnableIgnores then
    raise EIgnoredTest.Create(AMessage);
end;

{ ---- TAssert ---- }

class procedure TAssert.Fail(const AMessage: string; AErrorAddrs: Pointer);
begin
  Inc(AssertCount);
  raise EAssertionFailedError.Create(AMessage) at AErrorAddrs;
end;

class procedure TAssert.Fail(const AFmt: string; Args: array of const; AErrorAddrs: Pointer);
begin
  Fail(Format(AFmt, Args), AErrorAddrs);
end;

class procedure TAssert.FailEquals(const Expected, Actual: string; const ErrorMsg: string; AErrorAddrs: Pointer);
begin
  Fail(EqualsErrorMessage(Expected, Actual, ErrorMsg), AErrorAddrs);
end;

class procedure TAssert.FailNotEquals(const Expected, Actual: string; const ErrorMsg: string; AErrorAddrs: Pointer);
begin
  Fail(NotEqualsErrorMessage(Expected, Actual, ErrorMsg), AErrorAddrs);
end;

class procedure TAssert.AssertTrue(const AMessage: string; ACondition: Boolean; AErrorAddrs: Pointer);
begin
  if ACondition then
    Inc(AssertCount)
  else
    Fail(AMessage, AErrorAddrs);
end;

class procedure TAssert.AssertTrue(ACondition: Boolean);
begin
  AssertTrue('', ACondition);
end;

class procedure TAssert.AssertFalse(const AMessage: string; ACondition: Boolean; AErrorAddrs: Pointer);
begin
  AssertTrue(AMessage, not ACondition, AErrorAddrs);
end;

class procedure TAssert.AssertFalse(ACondition: Boolean);
begin
  AssertTrue('', not ACondition);
end;

class procedure TAssert.AssertEquals(const AMessage: string; Expected, Actual: string);
begin
  AssertTrue(ComparisonMsg(AMessage, Expected, Actual), Expected = Actual);
end;

class procedure TAssert.AssertEquals(Expected, Actual: string);
begin
  AssertTrue(ComparisonMsg(Expected, Actual), Expected = Actual);
end;

class procedure TAssert.AssertEquals(const AMessage: string; Expected, Actual: Integer);
begin
  AssertTrue(ComparisonMsg(AMessage, IntToStr(Expected), IntToStr(Actual)), Expected = Actual);
end;

class procedure TAssert.AssertEquals(Expected, Actual: Integer);
begin
  AssertTrue(ComparisonMsg(IntToStr(Expected), IntToStr(Actual)), Expected = Actual);
end;

class procedure TAssert.AssertEquals(const AMessage: string; Expected, Actual: Int64);
begin
  AssertTrue(ComparisonMsg(AMessage, IntToStr(Expected), IntToStr(Actual)), Expected = Actual);
end;

class procedure TAssert.AssertEquals(Expected, Actual: Int64);
begin
  AssertTrue(ComparisonMsg(IntToStr(Expected), IntToStr(Actual)), Expected = Actual);
end;

class procedure TAssert.AssertEquals(const AMessage: string; Expected, Actual: QWord);
begin
  AssertTrue(ComparisonMsg(AMessage, IntToStr(Expected), IntToStr(Actual)), Expected = Actual);
end;

class procedure TAssert.AssertEquals(Expected, Actual: QWord);
begin
  AssertTrue(ComparisonMsg(IntToStr(Expected), IntToStr(Actual)), Expected = Actual);
end;

class procedure TAssert.AssertEquals(const AMessage: string; Expected, Actual: Currency);
begin
  AssertTrue(ComparisonMsg(AMessage, FloatToStr(Expected), FloatToStr(Actual)), Expected = Actual);
end;

class procedure TAssert.AssertEquals(Expected, Actual: Currency);
begin
  AssertTrue(ComparisonMsg(FloatToStr(Expected), FloatToStr(Actual)), Expected = Actual);
end;

class procedure TAssert.AssertEquals(const AMessage: string; Expected, Actual, Delta: Double);
begin
  AssertTrue(ComparisonMsg(AMessage, FloatToStr(Expected), FloatToStr(Actual)), Abs(Expected - Actual) <= Delta);
end;

class procedure TAssert.AssertEquals(Expected, Actual, Delta: Double);
begin
  AssertTrue(ComparisonMsg(FloatToStr(Expected), FloatToStr(Actual)), Abs(Expected - Actual) <= Delta);
end;

class procedure TAssert.AssertEquals(const AMessage: string; Expected, Actual: Boolean);
begin
  AssertTrue(ComparisonMsg(AMessage, BoolToStr(Expected, True), BoolToStr(Actual, True)), Expected = Actual);
end;

class procedure TAssert.AssertEquals(Expected, Actual: Boolean);
begin
  AssertTrue(ComparisonMsg(BoolToStr(Expected, True), BoolToStr(Actual, True)), Expected = Actual);
end;

class procedure TAssert.AssertEquals(const AMessage: string; Expected, Actual: Char);
begin
  AssertTrue(ComparisonMsg(AMessage, Expected, Actual), Expected = Actual);
end;

class procedure TAssert.AssertEquals(Expected, Actual: Char);
begin
  AssertTrue(ComparisonMsg(string(Expected), string(Actual)), Expected = Actual);
end;

class procedure TAssert.AssertEquals(const AMessage: string; Expected, Actual: TClass);
begin
  AssertTrue(ComparisonMsg(AMessage, NameOfClass(Expected), NameOfClass(Actual)), Expected = Actual);
end;

class procedure TAssert.AssertEquals(Expected, Actual: TClass);
begin
  AssertTrue(ComparisonMsg(NameOfClass(Expected), NameOfClass(Actual)), Expected = Actual);
end;

class procedure TAssert.AssertSame(const AMessage: string; Expected, Actual: TObject);
begin
  AssertSame(AMessage, Pointer(Expected), Pointer(Actual));
end;

class procedure TAssert.AssertSame(Expected, Actual: TObject);
begin
  AssertSame(Pointer(Expected), Pointer(Actual));
end;

class procedure TAssert.AssertSame(const AMessage: string; Expected, Actual: Pointer);
begin
  AssertTrue(ComparisonMsg(AMessage, PtrText(Expected), PtrText(Actual)), Expected = Actual);
end;

class procedure TAssert.AssertSame(Expected, Actual: Pointer);
begin
  AssertTrue(ComparisonMsg(PtrText(Expected), PtrText(Actual)), Expected = Actual);
end;

class procedure TAssert.AssertNotSame(const AMessage: string; Expected, Actual: TObject);
begin
  AssertNotSame(AMessage, Pointer(Expected), Pointer(Actual));
end;

class procedure TAssert.AssertNotSame(Expected, Actual: TObject);
begin
  AssertNotSame(Pointer(Expected), Pointer(Actual));
end;

class procedure TAssert.AssertNotSame(const AMessage: string; Expected, Actual: Pointer);
begin
  AssertTrue('"' + AMessage + '"' + SExpectedNotSame, Expected <> Actual);
end;

class procedure TAssert.AssertNotSame(Expected, Actual: Pointer);
begin
  AssertTrue(SExpectedNotSame, Expected <> Actual);
end;

class procedure TAssert.AssertNotNull(const AMessage: string; AObject: TObject);
begin
  AssertTrue(AMessage, AObject <> nil);
end;

class procedure TAssert.AssertNotNull(AObject: TObject);
begin
  AssertTrue('', AObject <> nil);
end;

class procedure TAssert.AssertNotNull(const AMessage: string; APointer: Pointer);
begin
  AssertTrue(AMessage, APointer <> nil);
end;

class procedure TAssert.AssertNotNull(APointer: Pointer);
begin
  AssertTrue('', APointer <> nil);
end;

class procedure TAssert.AssertNotNull(const AMessage, AString: string);
begin
  AssertTrue(AMessage, AString <> '');
end;

class procedure TAssert.AssertNotNull(const AString: string);
begin
  AssertTrue('', AString <> '');
end;

class procedure TAssert.AssertNotNullIntf(const AMessage: string; AInterface: IInterface);
begin
  AssertTrue(AMessage, AInterface <> nil);
end;

class procedure TAssert.AssertNotNullIntf(AInterface: IInterface);
begin
  AssertTrue('', AInterface <> nil);
end;

class procedure TAssert.AssertNull(const AMessage: string; AObject: TObject);
begin
  AssertTrue(AMessage, AObject = nil);
end;

class procedure TAssert.AssertNull(AObject: TObject);
begin
  AssertTrue('', AObject = nil);
end;

class procedure TAssert.AssertNull(const AMessage: string; APointer: Pointer);
begin
  AssertTrue(AMessage, APointer = nil);
end;

class procedure TAssert.AssertNull(APointer: Pointer);
begin
  AssertTrue('', APointer = nil);
end;

class procedure TAssert.AssertNullIntf(const AMessage: string; AInterface: IInterface);
begin
  AssertTrue(AMessage, AInterface = nil);
end;

class procedure TAssert.AssertNullIntf(AInterface: IInterface);
begin
  AssertTrue('', AInterface = nil);
end;

class procedure TAssert.AssertException(const AMessage: string; AExceptionClass: ExceptClass; AMethod: TRunMethod;
  AExceptionMessage: string; AExceptionContext: Integer; AErrorAddr: Pointer);
var
  Wrong: string;
begin
  Wrong := Format(SExceptionCompare, [AExceptionClass.ClassName, SNoException]);
  try
    AMethod;
  except
    on E: Exception do
    begin
      Wrong := '';
      if E.ClassName <> AExceptionClass.ClassName then
        Wrong := Format(SExceptionCompare, [AExceptionClass.ClassName, E.ClassName])
      else if (AExceptionMessage <> '') and (E.Message <> AExceptionMessage) then
        Wrong := ComparisonMsg(SExceptionMessageCompare, AExceptionMessage, E.Message)
      else if (AExceptionContext <> 0) and (E.HelpContext <> AExceptionContext) then
        Wrong := ComparisonMsg(SExceptionHelpContextCompare, IntToStr(AExceptionContext), IntToStr(E.HelpContext));
    end;
  end;
  AssertTrue(AMessage + ': ' + Wrong, Wrong = '', AErrorAddr);
end;

class procedure TAssert.AssertException(AExceptionClass: ExceptClass; AMethod: TRunMethod;
  AExceptionMessage: string; AExceptionContext: Integer);
begin
  AssertException('', AExceptionClass, AMethod, AExceptionMessage, AExceptionContext);
end;

{ ---- DUnit's names ---- }

class procedure TAssert.Check(pValue: Boolean; pMessage: string);
begin
  AssertTrue(pMessage, pValue);
end;

class procedure TAssert.CheckTrue(Condition: Boolean; Msg: string);
begin
  if Condition then
    Inc(AssertCount)
  else
    FailNotEquals(BoolToStr(True, True), BoolToStr(False, True), Msg);
end;

class procedure TAssert.CheckFalse(Condition: Boolean; Msg: string);
begin
  if not Condition then
    Inc(AssertCount)
  else
    FailNotEquals(BoolToStr(False, True), BoolToStr(True, True), Msg);
end;

class procedure TAssert.CheckEquals(Expected, Actual: Extended; Msg: string);
begin
  AssertEquals(Msg, Expected, Actual, 0);
end;

class procedure TAssert.CheckEquals(Expected, Actual: Extended; Delta: Extended; Msg: string);
begin
  AssertEquals(Msg, Expected, Actual, Delta);
end;

class procedure TAssert.CheckEquals(Expected, Actual: string; Msg: string);
begin
  AssertEquals(Msg, Expected, Actual);
end;

class procedure TAssert.CheckEquals(Expected, Actual: Integer; Msg: string);
begin
  AssertEquals(Msg, Expected, Actual);
end;

class procedure TAssert.CheckEquals(Expected, Actual: Boolean; Msg: string);
begin
  AssertEquals(Msg, Expected, Actual);
end;

class procedure TAssert.CheckEquals(Expected, Actual: TClass; Msg: string);
begin
  AssertEquals(Msg, Expected, Actual);
end;

class procedure TAssert.CheckEquals(Expected, Actual: Int64; Msg: string);
begin
  AssertEquals(Msg, Expected, Actual);
end;

class procedure TAssert.CheckEquals(Expected, Actual: QWord; Msg: string);
begin
  AssertEquals(Msg, Expected, Actual);
end;

class procedure TAssert.CheckNotEquals(Expected, Actual: string; Msg: string);
begin
  AssertTrue(ComparisonMsg(Msg, Expected, Actual, False), Expected <> Actual);
end;

class procedure TAssert.CheckNotEquals(Expected, Actual: Integer; Msg: string);
begin
  AssertTrue(ComparisonMsg(Msg, IntToStr(Expected), IntToStr(Actual), False), Expected <> Actual);
end;

class procedure TAssert.CheckNotEquals(Expected, Actual: Boolean; Msg: string);
begin
  AssertTrue(ComparisonMsg(Msg, BoolToStr(Expected), BoolToStr(Actual), False), Expected <> Actual);
end;

class procedure TAssert.CheckNotEquals(Expected: Extended; Actual: Extended; Delta: Extended; Msg: string);
begin
  if Abs(Expected - Actual) > Delta then
    Inc(AssertCount)
  else
    FailNotEquals(FloatToStr(Expected), FloatToStr(Actual), Msg);
end;

class procedure TAssert.CheckNotEquals(Expected, Actual: Int64; Msg: string);
begin
  AssertTrue(ComparisonMsg(Msg, IntToStr(Expected), IntToStr(Actual), False), Expected <> Actual);
end;

class procedure TAssert.CheckNotEquals(Expected, Actual: QWord; Msg: string);
begin
  AssertTrue(ComparisonMsg(Msg, IntToStr(Expected), IntToStr(Actual), False), Expected <> Actual);
end;

class procedure TAssert.CheckNull(Obj: IUnknown; Msg: string);
begin
  AssertNullIntf(Msg, Obj);
end;

class procedure TAssert.CheckNull(Obj: TObject; Msg: string);
begin
  AssertNull(Msg, Obj);
end;

class procedure TAssert.CheckNotNull(Obj: TObject; Msg: string);
begin
  AssertNotNull(Msg, Obj);
end;

class procedure TAssert.CheckNotNull(Obj: IUnknown; Msg: string);
begin
  AssertNotNullIntf(Msg, Obj);
end;

class procedure TAssert.CheckIs(Obj: TObject; pClass: TClass; Msg: string);
begin
  if Obj = nil then
    Fail(ComparisonMsg(Msg, pClass.ClassName, 'nil'))
  else
    AssertTrue(ComparisonMsg(Msg, pClass.ClassName, Obj.ClassName), Obj.InheritsFrom(pClass));
end;

class procedure TAssert.CheckSame(Expected, Actual: TObject; Msg: string);
begin
  AssertSame(Msg, Expected, Actual);
end;

class procedure TAssert.CheckException(AMethod: TRunMethod; AExceptionClass: ExceptClass; Msg: string);
begin
  AssertException(Msg, AExceptionClass, AMethod);
end;

class function TAssert.EqualsErrorMessage(const Expected, Actual: string; const ErrorMsg: string): string;
begin
  if ErrorMsg = '' then
    Result := NotEqualsErrorMessage(Expected, Actual, '')
  else
    Result := NotEqualsErrorMessage(Expected, Actual, ErrorMsg + ', ');
end;

class function TAssert.NotEqualsErrorMessage(const Expected, Actual: string; const ErrorMsg: string): string;
begin
  Result := 'Expected:' + LineEnding + '"' + Expected + '"' + LineEnding + 'But was:' + LineEnding + '"' + Actual + '"';
  if ErrorMsg <> '' then
    Result := ErrorMsg + LineEnding + Result;
end;

class function TAssert.Suite: TTest;
begin
  Result := TTestSuite.Create(Self);
end;

{ ---- TTestCase ---- }

constructor TTestCase.Create;
begin
  inherited Create;
  FEnableIgnores := True;
end;

constructor TTestCase.CreateWith(const ATestName: string; const ATestSuiteName: string);
begin
  Create;
  FName := ATestName;
  FTestSuiteName := ATestSuiteName;
end;

constructor TTestCase.CreateWithName(const AName: string);
begin
  Create;
  FName := AName;
end;

function TTestCase.AsString: string;
begin
  Result := TestName + '(' + ClassName + ')';
end;

function TTestCase.CountTestCases: Integer;
begin
  Result := 1;
end;

function TTestCase.CreateResult: TTestResult;
begin
  Result := TTestResult.Create;
end;

function TTestCase.CreateResultAndRun: TTestResult;
begin
  Result := CreateResult;
  Run(Result);
end;

function TTestCase.GetTestName: string;
begin
  Result := FName;
end;

procedure TTestCase.SetTestName(const Value: string);
begin
  FName := Value;
end;

function TTestCase.GetTestSuiteName: string;
begin
  Result := FTestSuiteName;
end;

procedure TTestCase.SetTestSuiteName(const AName: string);
begin
  FTestSuiteName := AName;
end;

function TTestCase.GetEnableIgnores: Boolean;
begin
  Result := FEnableIgnores;
end;

procedure TTestCase.SetEnableIgnores(Value: Boolean);
begin
  FEnableIgnores := Value;
end;

class function TTestCase.SingleInstanceForSuite: Boolean;
begin
  Result := False;
end;

procedure TTestCase.SetUp;
begin
end;

procedure TTestCase.TearDown;
begin
end;

procedure TTestCase.ExpectException(AExceptionClass: TClass; AExceptionMessage: string; AExceptionHelpContext: Integer);
begin
  ExpectException('', AExceptionClass, AExceptionMessage, AExceptionHelpContext);
end;

procedure TTestCase.ExpectException(const Msg: string; AExceptionClass: TClass; AExceptionMessage: string; AExceptionHelpContext: Integer);
begin
  FExpectedExceptionFailMessage := Msg;
  FExpectedException := AExceptionClass;
  FExpectedExceptionMessage := AExceptionMessage;
  FExpectedExceptionContext := AExceptionHelpContext;
end;

{ what is wrong with the exception the test ended with (nil: none), '' when it is the expected one }
function TTestCase.ExpectedMissed(Raised: Exception): string;
begin
  Result := '';
  if Raised = nil then
  begin
    Result := Format(SExceptionCompare, [FExpectedException.ClassName, SNoException]);
    Exit;
  end;
  if not Raised.InheritsFrom(FExpectedException) then
    Result := Format(SExceptionCompare, [FExpectedException.ClassName, Raised.ClassName]);
  if (FExpectedExceptionMessage <> '') and (Raised.Message <> FExpectedExceptionMessage) then
    Result := SExceptionMessageCompare + ComparisonMsg(FExpectedExceptionMessage, Raised.Message);
  if (FExpectedExceptionContext <> 0) and (Raised.HelpContext <> FExpectedExceptionContext) then
    Result := SExceptionHelpContextCompare + ComparisonMsg(IntToStr(FExpectedExceptionContext), IntToStr(Raised.HelpContext));
end;

procedure TTestCase.RunTest;
var
  M: TMethod;
  Wrong: string;
begin
  AssertNotNull('name of the test not assigned', FName);
  M.Code := MethodAddress(FName);
  M.Data := Self;
  if M.Code = nil then
    Fail(Format(SMethodNotFound, [FName]));
  ExpectException('', nil);
  AssertCount := 0;
  Wrong := '';
  try
    TRunMethod(M)();
    if FExpectedException <> nil then
      Wrong := ExpectedMissed(nil);
    if CheckAssertCalled and (AssertCount = 0) then
      Wrong := SAssertNotCalled;
  except
    on E: Exception do
    begin
      if FExpectedException = nil then
        raise;
      Wrong := ExpectedMissed(E);
    end;
  end;
  if Wrong = '' then
    Exit;
  if FExpectedExceptionFailMessage <> '' then
    Wrong := FExpectedExceptionFailMessage + ' : ' + Wrong;
  Fail(Wrong);
end;

procedure TTestCase.RunBare;
begin
  FLastStep := stSetUp;
  SetUp;
  try
    FLastStep := stRunTest;
    RunTest;
    FLastStep := stTearDown;
  finally
    TearDown;
  end;
  FLastStep := stNothing;
end;

procedure TTestCase.Run(AResult: TTestResult);
begin
  AResult.Run(Self);
end;

{ ---- TTestSuite ---- }

constructor TTestSuite.Create;
begin
  inherited Create;
  FEntries := TFPList.Create;
  FTests := TFPList.Create;
  FOwnsTests := True;
  FEnableIgnores := True;
end;

constructor TTestSuite.Create(AName: string);
begin
  Create();
  FName := AName;
end;

constructor TTestSuite.Create(AClass: TClass; AName: string);
begin
  Create(AClass);
  FName := AName;
end;

constructor TTestSuite.Create(AClassArray: array of TClass);
var
  I: Integer;
begin
  Create();
  for I := 0 to High(AClassArray) do
    if AClassArray[I] <> nil then
      AddTestSuiteFromClass(AClassArray[I]);
end;

constructor TTestSuite.Create(AClass: TClass);
var
  Names: TStringList;
  CaseClass: TTestCaseClass;
  One: TTestCase;
  I: Integer;
begin
  TAssert.AssertNotNull(Pointer(AClass));
  Create(AClass.ClassName);
  if not AClass.InheritsFrom(TTestCase) then
    AddTest(Warning(AClass.ClassName + SNoValidInheritance))
  else
  begin
    CaseClass := TTestCaseClass(AClass);
    Names := TStringList.Create;
    try
      GetMethodList(AClass, Names);
      One := nil;
      for I := 0 to Names.Count - 1 do
      begin
        if One = nil then
          One := CaseClass.CreateWith(Names[I], AClass.ClassName)
        else
          One.TestName := Names[I];
        if CaseClass.SingleInstanceForSuite then
          { the first entry frees the one object }
          TSuiteEntry(FEntries[DoAddTest(One)]).Owns := I = 0
        else
        begin
          AddTest(One);
          One := nil;
        end;
      end;
    finally
      Names.Free;
    end;
  end;
  if FEntries.Count = 0 then
    AddTest(Warning(SNoValidTests + AClass.ClassName));
end;

destructor TTestSuite.Destroy;
begin
  if FEntries <> nil then
    FreeObjects(FEntries);
  FEntries.Free;
  FTests.Free;
  inherited Destroy;
end;

function TTestSuite.DoAddTest(ATest: TTest): Integer;
var
  E: TSuiteEntry;
begin
  E := TSuiteEntry.Create;
  E.Test := ATest;
  E.Name := ATest.TestName;
  E.Owns := FOwnsTests;
  Result := FEntries.Add(E);
  FTests.Add(ATest);
  if ATest.TestSuiteName = '' then
    ATest.TestSuiteName := TestName;
  ATest.EnableIgnores := EnableIgnores;
end;

procedure TTestSuite.AddTest(ATest: TTest);
begin
  DoAddTest(ATest);
end;

procedure TTestSuite.AddTestSuiteFromClass(ATestClass: TClass);
begin
  AddTest(TTestSuite.Create(ATestClass));
end;

class function TTestSuite.Warning(const AMessage: string): TTestCase;
begin
  Result := TTestWarning.Create;
  TTestWarning(Result).FMessage := AMessage;
end;

procedure TTestSuite.SetOwnsTests(AValue: Boolean);
begin
  if FOwnsTests <> AValue then
  begin
    FOwnsTests := AValue;
    SetOwnTestOnTests(AValue);
  end;
end;

procedure TTestSuite.SetOwnTestOnTests(AValue: Boolean);
var
  I: Integer;
begin
  for I := 0 to FEntries.Count - 1 do
    TSuiteEntry(FEntries[I]).Owns := AValue;
end;

function TTestSuite.GetChildTestCount: Integer;
begin
  Result := FEntries.Count;
end;

function TTestSuite.GetChildTest(AIndex: Integer): TTest;
begin
  Result := TSuiteEntry(FEntries[AIndex]).Test;
end;

function TTestSuite.CountTestCases: Integer;
var
  I: Integer;
begin
  Result := 0;
  for I := 0 to FEntries.Count - 1 do
    Inc(Result, Test[I].CountTestCases);
end;

function TTestSuite.GetTestName: string;
begin
  Result := FName;
end;

procedure TTestSuite.SetTestName(const Value: string);
begin
  FName := Value;
end;

function TTestSuite.GetTestSuiteName: string;
begin
  Result := FTestSuiteName;
end;

procedure TTestSuite.SetTestSuiteName(const AName: string);
begin
  FTestSuiteName := AName;
end;

function TTestSuite.GetEnableIgnores: Boolean;
begin
  Result := FEnableIgnores;
end;

procedure TTestSuite.SetEnableIgnores(Value: Boolean);
var
  I: Integer;
begin
  if FEnableIgnores = Value then
    Exit;
  FEnableIgnores := Value;
  for I := 0 to FEntries.Count - 1 do
    Test[I].EnableIgnores := Value;
end;

procedure TTestSuite.Run(AResult: TTestResult);
var
  I: Integer;
  E: TSuiteEntry;
begin
  if FEntries.Count = 0 then
    Exit;
  AResult.StartTestSuite(Self);
  for I := 0 to FEntries.Count - 1 do
  begin
    E := TSuiteEntry(FEntries[I]);
    if (E.Test is TTestCase) and TTestCase(E.Test).SingleInstanceForSuite then
      TTestCase(E.Test).TestName := E.Name;
    RunTest(E.Test, AResult);
  end;
  AResult.EndTestSuite(Self);
end;

procedure TTestSuite.RunTest(ATest: TTest; AResult: TTestResult);
begin
  ATest.Run(AResult);
end;

{ ---- TTestResult ---- }

constructor TTestResult.Create;
begin
  inherited Create;
  FFailures := TFPList.Create;
  FIgnoredTests := TFPList.Create;
  FErrors := TFPList.Create;
  FListeners := TFPList.Create;
  FSkippedTests := TFPList.Create;
  FStartingTime := Now;
end;

destructor TTestResult.Destroy;
begin
  ClearErrorLists;
  FFailures.Free;
  FIgnoredTests.Free;
  FErrors.Free;
  FListeners.Free;
  FSkippedTests.Free;
  inherited Destroy;
end;

procedure TTestResult.ClearErrorLists;
begin
  FreeObjects(FFailures);
  FFailures.Clear;
  FreeObjects(FIgnoredTests);
  FIgnoredTests.Clear;
  FreeObjects(FErrors);
  FErrors.Clear;
end;

function TTestResult.GetNumErrors: Integer;
begin
  Result := FErrors.Count;
end;

function TTestResult.GetNumFailures: Integer;
begin
  Result := FFailures.Count;
end;

function TTestResult.GetNumIgnoredTests: Integer;
begin
  Result := FIgnoredTests.Count;
end;

function TTestResult.GetNumSkipped: Integer;
begin
  Result := FSkippedTests.Count;
end;

function TTestResult.WasSuccessful: Boolean;
begin
  Result := (FErrors.Count = 0) and (FFailures.Count = 0);
end;

procedure TTestResult.AddListener(AListener: ITestListener);
begin
  FListeners.Add(Pointer(AListener));
end;

procedure TTestResult.RemoveListener(AListener: ITestListener);
begin
  FListeners.Remove(Pointer(AListener));
end;

procedure TTestResult.AddFailure(ATest: TTest; E: EAssertionFailedError; AFailureList: TFPList; AThrownExceptionAdrs: Pointer);
var
  F: TTestFailure;
  I: Integer;
begin
  F := TTestFailure.CreateFailure(ATest, E, ATest.LastStep, AThrownExceptionAdrs);
  AFailureList.Add(F);
  for I := 0 to FListeners.Count - 1 do
    ITestListener(FListeners[I]).AddFailure(ATest, F);
end;

procedure TTestResult.AddError(ATest: TTest; E: Exception; AThrownExceptionAdrs: Pointer);
var
  F: TTestFailure;
  I: Integer;
begin
  F := TTestFailure.CreateFailure(ATest, E, ATest.LastStep, AThrownExceptionAdrs);
  FErrors.Add(F);
  for I := 0 to FListeners.Count - 1 do
    ITestListener(FListeners[I]).AddError(ATest, F);
end;

procedure TTestResult.StartTest(ATest: TTest);
var
  I: Integer;
begin
  Inc(FRunTests, ATest.CountTestCases);
  for I := 0 to FListeners.Count - 1 do
    ITestListener(FListeners[I]).StartTest(ATest);
end;

procedure TTestResult.EndTest(ATest: TTest);
var
  I: Integer;
begin
  for I := 0 to FListeners.Count - 1 do
    ITestListener(FListeners[I]).EndTest(ATest);
end;

procedure TTestResult.StartTestSuite(ATestSuite: TTestSuite);
var
  I: Integer;
begin
  for I := 0 to FListeners.Count - 1 do
    ITestListener(FListeners[I]).StartTestSuite(ATestSuite);
end;

procedure TTestResult.EndTestSuite(ATestSuite: TTestSuite);
var
  I: Integer;
begin
  for I := 0 to FListeners.Count - 1 do
    ITestListener(FListeners[I]).EndTestSuite(ATestSuite);
end;

procedure RunBareTest(ATest: TTest; AResult: TTestResult);
begin
  TTestCase(ATest).RunBare;
end;

procedure TTestResult.Run(ATestCase: TTestCase);
begin
  if SkipTest(ATestCase) then
    Exit;
  StartTest(ATestCase);
  RunProtected(ATestCase, @RunBareTest);
  EndTest(ATestCase);
end;

procedure TTestResult.RunProtected(ATestCase: TTest; Protect: TProtect);
begin
  try
    Protect(ATestCase, Self);
  except
    on E: EIgnoredTest do
      AddFailure(ATestCase, E, FIgnoredTests, ExceptAddr);
    on E: EAssertionFailedError do
      AddFailure(ATestCase, E, FFailures, ExceptAddr);
    on E: Exception do
      AddError(ATestCase, E, ExceptAddr);
  end;
end;

function TTestResult.SkipTest(ATestCase: TTestCase): Boolean;
begin
  Result := FSkippedTests.IndexOf(ATestCase) >= 0;
end;

procedure TTestResult.AddToSkipList(ATestCase: TTestCase);
begin
  FSkippedTests.Add(ATestCase);
end;

procedure TTestResult.RemoveFromSkipList(ATestCase: TTestCase);
begin
  FSkippedTests.Remove(ATestCase);
end;

end.
