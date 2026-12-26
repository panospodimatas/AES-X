{
  gxPascal: the TestDecorator unit (Free Pascal's names, our own code): a test
  around another one; TTestSetup prepares once for all the tests in it.
}
unit TestDecorator;

{$MODE DELPHI}{$H+}

interface

uses
  Classes, SysUtils, FPCUnit;

type
  TTestDecorator = class(TTest)
  private
    FTest: TTest;
  protected
    function GetTestName: string; override;
    function GetTestSuiteName: string; override;
    procedure SetTestSuiteName(const AName: string); override;
    function GetEnableIgnores: Boolean; override;
    procedure SetEnableIgnores(Value: Boolean); override;
  public
    constructor Create(ATest: TTest); reintroduce; overload;
    destructor Destroy; override;
    function CountTestCases: Integer; override;
    function GetChildTestCount: Integer; override;
    function GetChildTest(AIndex: Integer): TTest; override;
    procedure BasicRun(AResult: TTestResult); virtual;
    procedure Run(AResult: TTestResult); override;
    property Test: TTest read FTest;
  end;

  TTestSetup = class(TTestDecorator)
  protected
    procedure OneTimeSetup; virtual; abstract;
    procedure OneTimeTearDown; virtual; abstract;
  public
    procedure Run(AResult: TTestResult); override;
  end;

implementation

constructor TTestDecorator.Create(ATest: TTest);
begin
  inherited Create;
  FTest := ATest;
end;

destructor TTestDecorator.Destroy;
begin
  FTest.Free;
  inherited Destroy;
end;

{ all it is asked goes to the test in it }

function TTestDecorator.GetTestName: string;
begin
  Result := FTest.TestName;
end;

function TTestDecorator.GetTestSuiteName: string;
begin
  Result := FTest.TestSuiteName;
end;

procedure TTestDecorator.SetTestSuiteName(const AName: string);
begin
  FTest.TestSuiteName := AName;
end;

function TTestDecorator.GetEnableIgnores: Boolean;
begin
  Result := FTest.EnableIgnores;
end;

procedure TTestDecorator.SetEnableIgnores(Value: Boolean);
begin
  FTest.EnableIgnores := Value;
end;

function TTestDecorator.CountTestCases: Integer;
begin
  Result := FTest.CountTestCases;
end;

function TTestDecorator.GetChildTestCount: Integer;
begin
  Result := FTest.GetChildTestCount;
end;

function TTestDecorator.GetChildTest(AIndex: Integer): TTest;
begin
  Result := FTest.GetChildTest(AIndex);
end;

procedure TTestDecorator.BasicRun(AResult: TTestResult);
begin
  FTest.Run(AResult);
end;

procedure TTestDecorator.Run(AResult: TTestResult);
begin
  BasicRun(AResult);
end;

{ ---- TTestSetup ---- }

procedure SetupRunTearDown(ATest: TTest; AResult: TTestResult);
var
  S: TTestSetup;
begin
  S := TTestSetup(ATest);
  S.OneTimeSetup;
  S.BasicRun(AResult);
  S.OneTimeTearDown;
end;

procedure TTestSetup.Run(AResult: TTestResult);
begin
  AResult.RunProtected(Self, @SetupRunTearDown);
end;

end.
