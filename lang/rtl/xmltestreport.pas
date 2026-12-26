{
  gxPascal: the XMLTestReport unit (Free Pascal's names and its XML, our own
  code): a test run as an XML document.
}
unit XMLTestReport;

{$MODE DELPHI}{$H+}

interface

uses
  Classes, SysUtils, FPCUnit, FPCUnitReport, DOM, XMLWrite;

type
  { FileName 'null' writes no file: Document has the report }
  TXMLResultsWriter = class(TCustomResultsWriter)
  private
    FDoc: TXMLDocument;
    FListing: TDOMElement;
    FSuites: TFPList;           { the open suites' elements }
    FTest: TDOMElement;         { the test being run }
    function OpenSuite: TDOMElement;
    procedure AddText(AParent: TDOMNode; const AName, AText: string);
    procedure AddProblem(const AResult: string; AProblem: TTestFailure);
  protected
    function GetCurrentElement: TDOMElement;
    procedure WriteTestHeader(ATest: TTest; ALevel: Integer; ACount: Integer); override;
    procedure WriteTestFooter(ATest: TTest; ALevel: Integer; ATiming: TDateTime); override;
    procedure WriteSuiteHeader(ATestSuite: TTestSuite; ALevel: Integer); override;
    procedure WriteSuiteFooter(ATestSuite: TTestSuite; ALevel: Integer; ATiming: TDateTime; ANumRuns: Integer;
      ANumErrors: Integer; ANumFailures: Integer; ANumIgnores: Integer); override;
    procedure WriteHeader; override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure AddFailure(ATest: TTest; AFailure: TTestFailure); override;
    procedure AddError(ATest: TTest; AError: TTestFailure); override;
    procedure WriteResult(AResult: TTestResult); override;
    property Document: TXMLDocument read FDoc;
  end;

{ the suites and tests, not run }
function GetSuiteAsXML(ASuite: TTestSuite): string;
function TestSuiteAsXML(N: TDOMElement; FDoc: TXMLDocument; ASuite: TTest): string;

implementation

const
  Clock = 'hh:nn:ss.zzz';
  DateAndTime = 'yyyy-mm-dd hh:nn:ss';

constructor TXMLResultsWriter.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FDoc := TXMLDocument.Create;
  FSuites := TFPList.Create;
end;

destructor TXMLResultsWriter.Destroy;
begin
  FSuites.Free;
  FDoc.Free;
  inherited Destroy;
end;

procedure TXMLResultsWriter.AddText(AParent: TDOMNode; const AName, AText: string);
begin
  AParent.AppendChild(FDoc.CreateElement(AName)).AppendChild(FDoc.CreateTextNode(AText));
end;

function TXMLResultsWriter.OpenSuite: TDOMElement;
begin
  { outside any suite: the list of them }
  if FSuites.Count > 0 then
    Result := TDOMElement(FSuites.Last)
  else
    Result := FListing;
end;

function TXMLResultsWriter.GetCurrentElement: TDOMElement;
begin
  Result := FTest;
  if Result = nil then
    Result := OpenSuite;
end;

procedure TXMLResultsWriter.WriteHeader;
var
  Root: TDOMElement;
begin
  inherited WriteHeader;
  Root := FDoc.CreateElement('TestResults');
  Root.AppendChild(FDoc.CreateComment(' Generated using FPCUnit on ' + FormatDateTime(DateAndTime, Now)));
  FDoc.AppendChild(Root);
  FListing := FDoc.CreateElement('TestListing');
  Root.AppendChild(FListing);
end;

procedure TXMLResultsWriter.WriteTestHeader(ATest: TTest; ALevel: Integer; ACount: Integer);
begin
  inherited WriteTestHeader(ATest, ALevel, ACount);
  FTest := FDoc.CreateElement('Test');
  FTest['Name'] := ATest.TestName;
  FTest['Result'] := 'OK';
  OpenSuite.AppendChild(FTest);
end;

procedure TXMLResultsWriter.WriteTestFooter(ATest: TTest; ALevel: Integer; ATiming: TDateTime);
begin
  inherited WriteTestFooter(ATest, ALevel, ATiming);
  if not SkipTiming then
    FTest['ElapsedTime'] := FormatDateTime(Clock, ATiming);
  FTest := nil;
end;

procedure TXMLResultsWriter.WriteSuiteHeader(ATestSuite: TTestSuite; ALevel: Integer);
var
  N: TDOMElement;
begin
  inherited WriteSuiteHeader(ATestSuite, ALevel);
  N := FDoc.CreateElement('TestSuite');
  N['Name'] := ATestSuite.TestName;
  OpenSuite.AppendChild(N);
  FSuites.Add(N);
end;

procedure TXMLResultsWriter.WriteSuiteFooter(ATestSuite: TTestSuite; ALevel: Integer; ATiming: TDateTime; ANumRuns: Integer;
  ANumErrors: Integer; ANumFailures: Integer; ANumIgnores: Integer);
var
  N: TDOMElement;
begin
  inherited WriteSuiteFooter(ATestSuite, ALevel, ATiming, ANumRuns, ANumErrors, ANumFailures, ANumIgnores);
  N := OpenSuite;
  if not SkipTiming then
    N['ElapsedTime'] := FormatDateTime(Clock, ATiming);
  N['NumberOfRunTests'] := IntToStr(ANumRuns);
  N['NumberOfErrors'] := IntToStr(ANumErrors);
  N['NumberOfFailures'] := IntToStr(ANumFailures);
  N['NumberOfIgnoredTests'] := IntToStr(ANumIgnores);
  FSuites.Delete(FSuites.Count - 1);
end;

procedure TXMLResultsWriter.AddProblem(const AResult: string; AProblem: TTestFailure);
var
  N: TDOMElement;
begin
  N := GetCurrentElement;
  N['Result'] := AResult;
  AddText(N, 'Message', AProblem.AsString);
  AddText(N, 'ExceptionClass', AProblem.ExceptionClassName);
  AddText(N, 'ExceptionMessage', AProblem.ExceptionMessage);
  if AProblem.IsFailure then
    Exit;
  AddText(N, 'SourceUnitName', AProblem.SourceUnitName);
  AddText(N, 'LineNumber', IntToStr(AProblem.LineNumber));
  AddText(N, 'FailedMethodName', AProblem.FailedMethodName);
end;

procedure TXMLResultsWriter.AddFailure(ATest: TTest; AFailure: TTestFailure);
begin
  inherited AddFailure(ATest, AFailure);
  if AFailure.IsIgnoredTest then
    AddProblem('Ignored', AFailure)
  else
    AddProblem('Failed', AFailure);
end;

procedure TXMLResultsWriter.AddError(ATest: TTest; AError: TTestFailure);
begin
  inherited AddError(ATest, AError);
  AddProblem('Error', AError);
end;

procedure TXMLResultsWriter.WriteResult(AResult: TTestResult);
var
  Root: TDOMNode;
  F: Text;
begin
  Root := FListing.ParentNode;
  AddText(Root, 'NumberOfRunTests', IntToStr(AResult.RunTests));
  AddText(Root, 'NumberOfErrors', IntToStr(AResult.NumberOfErrors));
  AddText(Root, 'NumberOfFailures', IntToStr(AResult.NumberOfFailures));
  AddText(Root, 'NumberOfIgnoredTests', IntToStr(AResult.NumberOfIgnoredTests));
  if not SkipTiming then
    AddText(Root, 'TotalElapsedTime', FormatDateTime(Clock, Now - AResult.StartingTime));
  AddText(Root, 'DateTimeRan', FormatDateTime(DateAndTime, Now));
  if FileName = 'null' then
    Exit;
  System.Assign(F, FileName);
  Rewrite(F);
  WriteXMLFile(FDoc, F);
  Close(F);
end;

{ ---- the tests, not run ---- }

function TestSuiteAsXML(N: TDOMElement; FDoc: TXMLDocument; ASuite: TTest): string;
var
  E: TDOMElement;
  I: Integer;
begin
  Result := '';
  if ASuite.GetChildTestCount = 0 then
  begin
    E := FDoc.CreateElement('Test');
    E['name'] := ASuite.TestName;
    N.AppendChild(E);
    Exit;
  end;
  { a suite without a name (the registry) is not shown itself }
  E := N;
  if ASuite.TestName <> '' then
  begin
    E := FDoc.CreateElement('Suite');
    E['Name'] := ASuite.TestName;
    N.AppendChild(E);
  end;
  for I := 0 to ASuite.GetChildTestCount - 1 do
    TestSuiteAsXML(E, FDoc, ASuite.GetChildTest(I));
end;

function GetSuiteAsXML(ASuite: TTestSuite): string;
var
  Doc: TXMLDocument;
  Root: TDOMElement;
  S: TStringStream;
begin
  Result := '';
  if ASuite = nil then
    Exit;
  Doc := TXMLDocument.Create;
  S := TStringStream.Create('');
  try
    Root := Doc.CreateElement('TestSuites');
    Doc.AppendChild(Root);
    TestSuiteAsXML(Root, Doc, ASuite);
    WriteXMLFile(Doc, S);
    Result := S.DataString;
  finally
    S.Free;
    Doc.Free;
  end;
end;

end.
