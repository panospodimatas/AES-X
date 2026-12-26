{
  gxPascal: the LatexTestReport unit (Free Pascal's names, our own code): a
  test run as a LaTeX document.
}
unit LatexTestReport;

{$MODE DELPHI}{$H+}

interface

uses
  Classes, SysUtils, FPCUnit, FPCUnitReport;

type
  TLatexResultsWriter = class(TCustomResultsWriter)
  private
    FLines: TStringList;
    FSummary: Integer;          { the counts' place, after the title }
    FSuiteLines: TFPList;       { the open suites' lines in FLines }
    FProblem: TTestFailure;     { the test's being run }
  protected
    class function EscapeText(const S: string): string; virtual;
    procedure WriteTestFooter(ATest: TTest; ALevel: Integer; ATiming: TDateTime); override;
    procedure WriteSuiteHeader(ATestSuite: TTestSuite; ALevel: Integer); override;
    procedure WriteSuiteFooter(ATestSuite: TTestSuite; ALevel: Integer; ATiming: TDateTime; ANumRuns: Integer;
      ANumErrors: Integer; ANumFailures: Integer; ANumIgnores: Integer); override;
    procedure WriteHeader; override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure WriteResult(AResult: TTestResult); override;
    procedure AddFailure(ATest: TTest; AFailure: TTestFailure); override;
    procedure AddError(ATest: TTest; AError: TTestFailure); override;
  end;

{ the suites and tests, not run }
function TestSuiteAsLatex(ASuite: TTest): string;
function GetSuiteAsLatex(ASuite: TTestSuite): string;

implementation

class function TLatexResultsWriter.EscapeText(const S: string): string;
var
  I: Integer;
begin
  Result := '';
  for I := 1 to Length(S) do
    case S[I] of
      '#', '$', '%', '&', '_', '{', '}': Result := Result + '\' + S[I];
      '^', '~': Result := Result + '\' + S[I] + ' ';
      '\': Result := Result + '$\backslash$';
      '<', '>': Result := Result + '$' + S[I] + '$';
    else
      Result := Result + S[I];
    end;
end;

constructor TLatexResultsWriter.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FLines := TStringList.Create;
  FSuiteLines := TFPList.Create;
end;

destructor TLatexResultsWriter.Destroy;
begin
  FLines.Free;
  FSuiteLines.Free;
  inherited Destroy;
end;

procedure TLatexResultsWriter.WriteHeader;
begin
  inherited WriteHeader;
  FLines.Add('\documentclass[a4paper,12pt]{report}');
  FLines.Add('\usepackage{fullpage}');
  FLines.Add('\usepackage{color}');
  FLines.Add('\definecolor{Blue}{rgb}{0.3,0.3,0.9}');
  FLines.Add('\definecolor{Red}{rgb}{1,0,0}');
  FLines.Add('\definecolor{Pink}{rgb}{1,0,1}');
  FLines.Add('\definecolor{Yellow}{rgb}{1,1,0}');
  FLines.Add('\author{FPCUnit}');
  FLines.Add('\title{Unit tests run by FPCUnit}');
  FLines.Add('\begin{document}');
  FLines.Add('\maketitle');
  FSummary := FLines.Add('\flushleft');
end;

procedure TLatexResultsWriter.AddFailure(ATest: TTest; AFailure: TTestFailure);
begin
  inherited AddFailure(ATest, AFailure);
  FProblem := AFailure;
end;

procedure TLatexResultsWriter.AddError(ATest: TTest; AError: TTestFailure);
begin
  inherited AddError(ATest, AError);
  FProblem := AError;
end;

procedure TLatexResultsWriter.WriteTestFooter(ATest: TTest; ALevel: Integer; ATiming: TDateTime);
var
  Line: string;
begin
  inherited WriteTestFooter(ATest, ALevel, ATiming);
  Line := StringOfChar(' ', ALevel * 2) + '  \item[-] ';
  if not SkipTiming then
    Line := Line + FormatDateTime('nn:ss.zzz', ATiming);
  Line := Line + '  ' + EscapeText(ATest.TestName);
  if FProblem = nil then
    FLines.Add(Line)
  else if FProblem.IsIgnoredTest then
    FLines.Add('{\color{Yellow}' + Line + '  {\bf IGNORED TEST: ' + EscapeText(FProblem.ExceptionMessage) + '}}')
  else if FProblem.IsFailure then
    FLines.Add('{\color{Pink}' + Line + '  {\bf FAILED: ' + EscapeText(FProblem.ExceptionMessage) + '}}')
  else
  begin
    FLines.Add('{\color{Red}' + Line);
    FLines.Add('\begin{description}');
    FLines.Add('\item[Error:] ' + EscapeText(FProblem.ExceptionClassName));
    FLines.Add('\item[Exception:]  ' + EscapeText(FProblem.ExceptionMessage));
    FLines.Add('\item[Source unit:] ' + EscapeText(FProblem.SourceUnitName));
    FLines.Add('\item[Method name:] ' + EscapeText(FProblem.FailedMethodName));
    FLines.Add('\item[Line number:] ' + IntToStr(FProblem.LineNumber));
    FLines.Add('\end{description}}');
  end;
  FProblem := nil;
end;

procedure TLatexResultsWriter.WriteSuiteHeader(ATestSuite: TTestSuite; ALevel: Integer);
var
  Indent: string;
begin
  inherited WriteSuiteHeader(ATestSuite, ALevel);
  Indent := StringOfChar(' ', ALevel * 2);
  FSuiteLines.Add(Pointer(PtrInt(FLines.Add('{\bf {\color{Blue}' + Indent + '\item[-] ' + EscapeText(ATestSuite.TestName) + '}}'))));
  FLines.Add(Indent + '\begin{itemize}');
end;

procedure TLatexResultsWriter.WriteSuiteFooter(ATestSuite: TTestSuite; ALevel: Integer; ATiming: TDateTime; ANumRuns: Integer;
  ANumErrors: Integer; ANumFailures: Integer; ANumIgnores: Integer);
var
  Line: Integer;
  Counts: string;
begin
  inherited WriteSuiteFooter(ATestSuite, ALevel, ATiming, ANumRuns, ANumErrors, ANumFailures, ANumIgnores);
  FLines.Add(StringOfChar(' ', ALevel * 2) + ' \end{itemize}');
  Line := PtrInt(FSuiteLines.Last);
  FSuiteLines.Delete(FSuiteLines.Count - 1);
  Counts := Format(' N:%d E:%d F:%d I:%d', [ANumRuns, ANumErrors, ANumFailures, ANumIgnores]);
  if not SkipTiming then
    Counts := ' Time: ' + FormatDateTime('nn:ss.zzz', ATiming) + Counts;
  FLines[Line] := FLines[Line] + ' {\color{Blue}' + Counts + '}';
end;

procedure TLatexResultsWriter.WriteResult(AResult: TTestResult);
var
  F: Text;
  At: Integer;

  procedure Put(const S: string);
  begin
    FLines.Insert(At, S);
    Inc(At);
  end;

  procedure Count(const What: string; N: Integer);
  begin
    Put('{\bf Number of ' + What + ':} &' + IntToStr(N) + '\\');
  end;

begin
  inherited WriteResult(AResult);
  At := FSummary;
  Put('\begin{tabular}{ll}');
  Count('run tests', AResult.RunTests);
  Count('errors', AResult.NumberOfErrors);
  Count('failures', AResult.NumberOfFailures);
  Count('ignored tests', AResult.NumberOfIgnoredTests);
  Put('\end{tabular}');
  FLines.Add('\end{document}');
  System.Assign(F, FileName);
  Rewrite(F);
  WriteLn(F, FLines.Text);
  Close(F);
end;

{ ---- the tests, not run ---- }

function TestSuiteAsLatex(ASuite: TTest): string;
var
  I: Integer;
begin
  Result := '';
  if ASuite.TestName <> '' then
    Result := '\item[-] ' + TLatexResultsWriter.EscapeText(ASuite.TestName) + LineEnding;
  if ASuite.GetChildTestCount = 0 then
    Exit;
  Result := Result + '\begin{itemize}' + LineEnding;
  for I := 0 to ASuite.GetChildTestCount - 1 do
    Result := Result + TestSuiteAsLatex(ASuite.GetChildTest(I));
  Result := Result + '\end{itemize}' + LineEnding;
end;

function GetSuiteAsLatex(ASuite: TTestSuite): string;
begin
  Result := '';
  if ASuite = nil then
    Exit;
  if ASuite.TestName = '' then
    ASuite.TestName := 'Test Suite';
  Result := '\documentclass[a4paper,12pt]{article}' + LineEnding +
    '\usepackage{array}' + LineEnding +
    '\usepackage{mdwlist}' + LineEnding + LineEnding +
    '\begin{document}' + LineEnding + LineEnding +
    '\begin{itemize}' + LineEnding +
    TestSuiteAsLatex(ASuite) +
    '\end{itemize}' + LineEnding +
    '\end{document}';
end;

end.
