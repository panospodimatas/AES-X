program fpcunit1;
{ FPCUnit: every kind of check, passed and failed; a run's results; suites, the registry, decorators, a mock }
{$IFDEF FPC}{$MODE OBJFPC}{$H+}{$ENDIF}
uses SysUtils, Classes, FPCUnit, TestUtils, TestRegistry, TestDecorator, UbMockObject;
type
  IThing = interface
    ['{0A0A0A0A-0001-0002-0003-000000000004}']
    procedure Work;
  end;
  TThing = class(TInterfacedObject, IThing)
    procedure Work;
  end;
  { each published method fails, but for the last ones }
  TChecks = class(TTestCase)
  private
    FThing: TObject;
    procedure Raises;
    procedure RaisesNothing;
  protected
    procedure SetUp; override;
    procedure TearDown; override;
  published
    procedure Strings;
    procedure Integers;
    procedure Int64s;
    procedure QWords;
    procedure Doubles;
    procedure Booleans;
    procedure Chars;
    procedure Classes_;
    procedure NotSame;
    procedure NotNull;
    procedure NullIntf;
    procedure WrongClass;
    procedure WrongMessage;
    procedure NoException;
    procedure Formatted;
    procedure DUnitEquals;
    procedure DUnitNotEquals;
    procedure DUnitFalse;
    procedure DUnitIs;
    procedure DUnitFail;
    procedure Passes;
    procedure PassesDUnit;
    procedure Expected;
    procedure ExpectedMissing;
    procedure ExpectedOther;
  end;
  TShared = class(TTestCase)
  private
    FRuns: Integer;
  protected
    class function SingleInstanceForSuite: Boolean; override;
  published
    procedure First;
    procedure Second;
  end;
  TStages = class(TTestCase)
  protected
    procedure SetUp; override;
    procedure TearDown; override;
  published
    procedure InSetUp;
    procedure InTest;
    procedure InTearDown;
    procedure Ignored;
    procedure Nothing;
  end;
  TOnce = class(TTestSetup)
  protected
    procedure OneTimeSetup; override;
    procedure OneTimeTearDown; override;
  end;
  TPlain = class(TObject)
  end;
  TWatcher = class(TNoRefCountObject, ITestListener)
    procedure AddFailure(ATest: TTest; AFailure: TTestFailure);
    procedure AddError(ATest: TTest; AError: TTestFailure);
    procedure StartTest(ATest: TTest);
    procedure EndTest(ATest: TTest);
    procedure StartTestSuite(ATestSuite: TTestSuite);
    procedure EndTestSuite(ATestSuite: TTestSuite);
  end;

procedure TThing.Work;
begin
end;

procedure TChecks.SetUp; begin FThing := TPlain.Create; end;
procedure TChecks.TearDown; begin FreeAndNil(FThing); end;
procedure TChecks.Raises; begin raise EConvertError.CreateHelp('raised', 12); end;
procedure TChecks.RaisesNothing; begin end;

procedure TChecks.Strings; begin AssertEquals('text', 'one', 'two'); end;
procedure TChecks.Integers; begin AssertEquals('number', 1, 2); end;
procedure TChecks.Int64s; begin AssertEquals(Int64(1) shl 40, Int64(1) shl 41); end;
procedure TChecks.QWords; begin AssertEquals('big', High(QWord), QWord(0)); end;
procedure TChecks.Doubles; begin AssertEquals('near', 1.5, 1.6, 0.2); AssertEquals('far', 1.5, 2.25, 0.5); end;
procedure TChecks.Booleans; begin AssertEquals(True, False); end;
procedure TChecks.Chars; begin AssertEquals('letter', 'a', 'b'); end;
procedure TChecks.Classes_; begin AssertEquals('class', TPlain, FThing.ClassType); AssertEquals('class', TThing, nil); end;
procedure TChecks.NotSame; begin AssertSame(FThing, FThing); AssertNotSame('one object', FThing, FThing); end;
procedure TChecks.NotNull; begin AssertNotNull('there', FThing); AssertNull('not there', FThing); end;
procedure TChecks.NullIntf; begin AssertNullIntf(nil); AssertNotNullIntf('no interface', nil); end;
procedure TChecks.WrongClass; begin AssertException(EConvertError, @Raises); AssertException('class', EListError, @Raises); end;
procedure TChecks.WrongMessage; begin AssertException(EConvertError, @Raises, 'raised', 12); AssertException('msg', EConvertError, @Raises, 'other'); end;
procedure TChecks.NoException; begin AssertException('none', EConvertError, @RaisesNothing); end;
procedure TChecks.Formatted; begin Fail('%d of %s', [3, 'four']); end;
procedure TChecks.DUnitEquals; begin CheckEquals(3, 3); CheckEquals('a', 'b', 'letters'); end;
procedure TChecks.DUnitNotEquals; begin CheckNotEquals(3, 4); CheckNotEquals('a', 'a', 'letters'); end;
procedure TChecks.DUnitFalse; begin CheckFalse(False); CheckFalse(True, 'it is'); end;
procedure TChecks.DUnitIs; begin CheckIs(FThing, TPlain); CheckIs(FThing, TStringList, 'kind'); end;
procedure TChecks.DUnitFail; begin FailNotEquals('1', '2', 'sum'); end;
procedure TChecks.Passes;
var
  I: IThing;
begin
  I := TThing.Create;
  AssertTrue(True); AssertFalse('no', False); AssertEquals('a', 'a'); AssertEquals(Int64(5), Int64(5));
  AssertNull(nil); AssertNotNull(I); AssertNotNullIntf(I); AssertNotNull('x'); AssertSame(Pointer(Self), Pointer(Self));
  I := nil;
  AssertNull(I);
  AssertEquals('checks', 11, AssertCount + 1);
end;
procedure TChecks.PassesDUnit;
begin
  Check(True); CheckTrue(True, 'x'); CheckNull(TObject(nil)); CheckNotNull(FThing); CheckSame(FThing, FThing);
  CheckEquals(1.5, 1.5); CheckEquals(True, True); CheckEquals(TPlain, FThing.ClassType); CheckException(@Raises, EConvertError);
end;
procedure TChecks.Expected; begin ExpectException(EConvertError, 'raised', 12); Raises; end;
procedure TChecks.ExpectedMissing; begin ExpectException('it should', EConvertError); end;
procedure TChecks.ExpectedOther; begin ExpectException(EConvertError, 'lowered'); Raises; end;

class function TShared.SingleInstanceForSuite: Boolean; begin Result := True; end;
procedure TShared.First; begin Inc(FRuns); AssertEquals('first', 1, FRuns); end;
procedure TShared.Second; begin Inc(FRuns); AssertEquals('second', 2, FRuns); end;

procedure TStages.SetUp; begin if TestName = 'InSetUp' then raise Exception.Create('up'); end;
procedure TStages.TearDown; begin if TestName = 'InTearDown' then Fail('down'); end;
procedure TStages.InSetUp; begin WriteLn('never'); end;
procedure TStages.InTest; begin raise EAbort.Create('test'); end;
procedure TStages.InTearDown; begin end;
procedure TStages.Ignored; begin Ignore('not now'); AssertTrue('went on', True); end;
procedure TStages.Nothing; begin end;

procedure TOnce.OneTimeSetup; begin WriteLn('once, before ', CountTestCases, ' tests of ', TestName); end;
procedure TOnce.OneTimeTearDown; begin WriteLn('once, after'); end;

procedure TWatcher.AddFailure(ATest: TTest; AFailure: TTestFailure);
begin
  WriteLn('    ', AFailure.IsFailure, ' ', AFailure.IsIgnoredTest, ' ', Ord(AFailure.TestLastStep), ' ', AFailure.ExceptionMessage);
end;
procedure TWatcher.AddError(ATest: TTest; AError: TTestFailure); begin WriteLn('    error ', AError.ExceptionClassName, ' ', AError.ExceptionMessage); end;
procedure TWatcher.StartTest(ATest: TTest); begin WriteLn('  ', ATest.TestSuiteName, '.', ATest.TestName); end;
procedure TWatcher.EndTest(ATest: TTest); begin WriteLn('  end ', ATest.TestName); end;
procedure TWatcher.StartTestSuite(ATestSuite: TTestSuite); begin WriteLn('suite "', ATestSuite.TestName, '" ', ATestSuite.CountTestCases); end;
procedure TWatcher.EndTestSuite(ATestSuite: TTestSuite); begin WriteLn('end suite "', ATestSuite.TestName, '"'); end;

procedure Summary(R: TTestResult);
begin
  WriteLn(R.RunTests, ' run, ', R.NumberOfErrors, ' errors, ', R.NumberOfFailures, ' failures, ', R.NumberOfIgnoredTests, ' ignored, ', R.WasSuccessful);
end;

procedure RunChecks;
var
  S: TTestSuite;
  R: TTestResult;
  I: Integer;
begin
  S := TTestSuite.Create(TChecks);
  R := TTestResult.Create;
  S.Run(R);
  Summary(R);
  for I := 0 to R.Failures.Count - 1 do
    WriteLn(TTestFailure(R.Failures[I]).AsString);
  for I := 0 to R.Errors.Count - 1 do
    WriteLn(TTestFailure(R.Errors[I]).AsString);
  R.Free;
  S.Free;
end;

procedure RunRegistry;
var
  R: TTestResult;
  W: TWatcher;
  T: TTest;
  C: TTestCase;
begin
  RegisterTest('Parts.Shared', TShared);
  RegisterTest('Parts/Stages', TStages);
  RegisterTests('Parts', [TShared]);
  RegisterTestDecorator(TOnce, TShared);
  GetTestRegistry.AddTest(TTestSuite.Create(TPlain));
  WriteLn(NumberOfRegisteredTests, ' ', GetTestRegistry.ChildTestCount, ' ', GetTestRegistry[0].TestName);
  R := TTestResult.Create;
  W := TWatcher.Create;
  R.AddListener(W);
  GetTestRegistry.Run(R);
  R.RemoveListener(W);
  Summary(R);
  R.ClearErrorLists;
  T := GetTestRegistry.FindTest('parts.stages.TStages.nothing');
  WriteLn(T <> nil, ' ', T.TestName, ' ', GetTestRegistry.FindTest('InTest').TestName, ' ', GetTestRegistry.FindTest('Parts.InTest') <> nil,
    ' ', GetTestRegistry.FindTest('none') = nil, ' ', GetTestRegistry.FindTest('Parts').GetChildTestCount);
  R.AddToSkipList(TTestCase(T));
  T.Run(R);
  Summary(R);
  R.RemoveFromSkipList(TTestCase(T));
  TTestCase.CheckAssertCalled := True;
  T.Run(R);
  TTestCase.CheckAssertCalled := False;
  WriteLn(TTestFailure(R.Failures[0]).AsString);
  R.Free;
  W.Free;
  C := TStages.CreateWith('NotThere', 'ByHand');
  R := C.CreateResultAndRun;
  WriteLn(C.AsString, ': ', TTestFailure(R.Failures[0]).AsString);
  R.Free;
  C.Free;
end;

procedure Mock;
var
  M: TUbMockObject;
begin
  M := TUbMockObject.Create;
  M.AddExpectation('Open(1)');
  M.AddExpectation('Close');
  M.EndSetUp;
  M.AddExpectation('Open(1)');
  WriteLn(M.UncoveredExpectations, ' ', M.SetUpMode);
  M.AddExpectation('Read');
  try
    M.Verify;
  except
    on E: EAssertionFailedError do
      WriteLn(E.Message);
  end;
  M.Free;
end;

begin
  DefaultFormatSettings.DecimalSeparator := '.';
  RunChecks;
  RunRegistry;
  Mock;
end.
