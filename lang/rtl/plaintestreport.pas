{
  gxPascal: the PlainTestReport unit (Free Pascal's names, our own code): a
  test run as plain text: the suites and their tests, a line each, then the
  counts and a list of what went wrong.
}
unit PlainTestReport;

{$MODE DELPHI}{$H+}

interface

uses
  Classes, SysUtils, FPCUnit, FPCUnitReport;

type
  TTestResultOption = (ttoSkipAddress, ttoSkipExceptionMessage, ttoErrorsOnly);
  TTestResultOptions = set of TTestResultOption;

  TPlainResultsWriter = class(TCustomResultsWriter)
  private
    FOptions: TTestResultOptions;
    FLines: TStringList;
    FSuiteLines: TFPList;       { the open suites' lines in FLines }
    FProblem: TTestFailure;     { the test's being run }
  protected
    procedure SetSkipAddressInfo(AValue: Boolean); override;
    procedure SetSparse(AValue: Boolean); override;
    procedure WriteTestFooter(ATest: TTest; ALevel: Integer; ATiming: TDateTime); override;
    procedure WriteSuiteHeader(ATestSuite: TTestSuite; ALevel: Integer); override;
    procedure WriteSuiteFooter(ATestSuite: TTestSuite; ALevel: Integer; ATiming: TDateTime; ANumRuns: Integer;
      ANumErrors: Integer; ANumFailures: Integer; ANumIgnores: Integer); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure WriteResult(AResult: TTestResult); override;
    procedure AddFailure(ATest: TTest; AFailure: TTestFailure); override;
    procedure AddError(ATest: TTest; AError: TTestFailure); override;
  end;

{ a suite's tests, a line each with the suites they are in }
function TestSuiteAsPlain(ASuite: TTestSuite; Options: TTestResultOptions = []): string;
function GetSuiteAsPlain(ASuite: TTestSuite; Options: TTestResultOptions = []): string;
function TestResultAsPlain(ATestResult: TTestResult; Options: TTestResultOptions = []): string;

implementation

{ 01.234, with the minutes and hours when there are any }
function TimeText(T: TDateTime): string;
begin
  if T >= 1 / 24 then
    Result := FormatDateTime('hh:nn:ss.zzz', T)
  else if T >= 1 / (24 * 60) then
    Result := FormatDateTime('nn:ss.zzz', T)
  else
    Result := FormatDateTime('ss.zzz', T);
end;

constructor TPlainResultsWriter.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FLines := TStringList.Create;
  FSuiteLines := TFPList.Create;
end;

destructor TPlainResultsWriter.Destroy;
begin
  FLines.Free;
  FSuiteLines.Free;
  inherited Destroy;
end;

procedure TPlainResultsWriter.SetSkipAddressInfo(AValue: Boolean);
begin
  inherited SetSkipAddressInfo(AValue);
  if AValue then
    Include(FOptions, ttoSkipAddress)
  else
    Exclude(FOptions, ttoSkipAddress);
end;

procedure TPlainResultsWriter.SetSparse(AValue: Boolean);
begin
  inherited SetSparse(AValue);
  if AValue then
    FOptions := FOptions + [ttoSkipExceptionMessage, ttoErrorsOnly]
  else
    FOptions := FOptions - [ttoSkipExceptionMessage, ttoErrorsOnly];
end;

procedure TPlainResultsWriter.AddFailure(ATest: TTest; AFailure: TTestFailure);
begin
  inherited AddFailure(ATest, AFailure);
  FProblem := AFailure;
end;

procedure TPlainResultsWriter.AddError(ATest: TTest; AError: TTestFailure);
begin
  inherited AddError(ATest, AError);
  FProblem := AError;
end;

procedure TPlainResultsWriter.WriteTestFooter(ATest: TTest; ALevel: Integer; ATiming: TDateTime);
var
  Indent, Line: string;
begin
  inherited WriteTestFooter(ATest, ALevel, ATiming);
  Indent := StringOfChar(' ', ALevel * 2);
  Line := Indent + '  ';
  if not SkipTiming then
    Line := Line + TimeText(ATiming) + '  ';
  Line := Line + ATest.TestName;
  if FProblem = nil then
  begin
    if not Sparse then
      FLines.Add(Line);
    Exit;
  end;
  if FProblem.IsIgnoredTest then
    FLines.Add(Line + '  Ignored test: ' + FProblem.ExceptionMessage)
  else
  begin
    if FProblem.IsFailure then
      FLines.Add(Line + '  Failed: ' + FProblem.ExceptionMessage)
    else
      FLines.Add(Line + '  Error: ' + FProblem.ExceptionClassName);
    FLines.Add(Indent + '    Exception:   ' + FProblem.ExceptionMessage);
    FLines.Add(Indent + '    at ' + FProblem.LocationInfo);
  end;
  FProblem := nil;
end;

procedure TPlainResultsWriter.WriteSuiteHeader(ATestSuite: TTestSuite; ALevel: Integer);
begin
  inherited WriteSuiteHeader(ATestSuite, ALevel);
  FSuiteLines.Add(Pointer(PtrInt(FLines.Add(StringOfChar(' ', ALevel * 2) + ATestSuite.TestName))));
end;

procedure TPlainResultsWriter.WriteSuiteFooter(ATestSuite: TTestSuite; ALevel: Integer; ATiming: TDateTime; ANumRuns: Integer;
  ANumErrors: Integer; ANumFailures: Integer; ANumIgnores: Integer);
var
  Line: Integer;
  Counts: string;
begin
  inherited WriteSuiteFooter(ATestSuite, ALevel, ATiming, ANumRuns, ANumErrors, ANumFailures, ANumIgnores);
  { the counts belong on the suite's own line, above its tests }
  Line := PtrInt(FSuiteLines.Last);
  FSuiteLines.Delete(FSuiteLines.Count - 1);
  Counts := Format(' N:%d E:%d F:%d I:%d', [ANumRuns, ANumErrors, ANumFailures, ANumIgnores]);
  if not SkipTiming then
    Counts := ' Time:' + TimeText(ATiming) + Counts;
  FLines[Line] := FLines[Line] + Counts;
end;

procedure TPlainResultsWriter.WriteResult(AResult: TTestResult);
var
  F: Text;
begin
  FLines.Add('');
  FLines.Add(TestResultAsPlain(AResult, FOptions));
  System.Assign(F, FileName);
  Rewrite(F);
  WriteLn(F, FLines.Text);
  Close(F);
end;

{ ---- as text ---- }

procedure ListTests(ATest: TTest; Prefix: string; Lines: TStrings);
var
  I: Integer;
begin
  if ATest.TestSuiteName <> '' then
    Prefix := '  ' + Prefix + ATest.TestSuiteName + '.';
  if ATest.TestName <> '' then
    Lines.Add(Prefix + ATest.TestName);
  for I := 0 to ATest.GetChildTestCount - 1 do
    ListTests(ATest.GetChildTest(I), Prefix, Lines);
end;

function TestSuiteAsPlain(ASuite: TTestSuite; Options: TTestResultOptions): string;
var
  Lines: TStringList;
begin
  Lines := TStringList.Create;
  try
    ListTests(ASuite, '', Lines);
    Result := Lines.Text;
  finally
    Lines.Free;
  end;
end;

function GetSuiteAsPlain(ASuite: TTestSuite; Options: TTestResultOptions): string;
begin
  Result := '';
  if ASuite <> nil then
    Result := 'TestSuites: ' + LineEnding + TestSuiteAsPlain(ASuite, Options);
end;

function TestResultAsPlain(ATestResult: TTestResult; Options: TTestResultOptions): string;

  procedure Line(const S: string);
  begin
    Result := Result + S + LineEnding;
  end;

  procedure ListProblems(List: TFPList; const Heading, Each: string; Address: Boolean);
  var
    I: Integer;
    F: TTestFailure;
  begin
    if List.Count = 0 then
      Exit;
    Line('');
    Line('');
    Line(Heading);
    for I := 0 to List.Count - 1 do
    begin
      F := TTestFailure(List[I]);
      if (List = ATestResult.Errors) and (I > 0) then
        Line('');
      Line(Each);
      Line('    Message:           ' + F.AsString);
      Line('    Exception class:   ' + F.ExceptionClassName);
      if not (ttoSkipExceptionMessage in Options) then
        Line('    Exception message: ' + F.ExceptionMessage);
      if Address and not (ttoSkipAddress in Options) then
        Line('        at ' + F.LocationInfo);
    end;
  end;

begin
  Result := 'Number of run tests: ' + IntToStr(ATestResult.RunTests) + LineEnding +
    'Number of errors:    ' + IntToStr(ATestResult.NumberOfErrors) + LineEnding +
    'Number of failures:  ' + IntToStr(ATestResult.NumberOfFailures);
  ListProblems(ATestResult.Errors, 'List of errors:', '  Error: ', True);
  ListProblems(ATestResult.Failures, 'List of failures:', '  Failure: ', True);
  ListProblems(ATestResult.IgnoredTests, 'List of ignored tests:', '  Ignored test: ', False);
  Line('');
end;

end.
