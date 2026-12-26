{
  gxPascal: the SimpleTestRunner unit (Free Pascal's names, our own code): all
  the registered tests run, a plain report; exit code 1 when one did not pass.
}
unit SimpleTestRunner;

{$MODE DELPHI}{$H+}

interface

uses
  CustApp, Classes, SysUtils, FPCUnit;

const
  Version = '0.1';

type
  TTestRunner = class(TCustomApplication)
  protected
    procedure DoRun; override;
    function DoTestRun(ATest: TTest): Boolean;
  end;

implementation

uses
  TestRegistry, PlainTestReport;

function TTestRunner.DoTestRun(ATest: TTest): Boolean;
var
  Writer: TPlainResultsWriter;
  Res: TTestResult;
begin
  Writer := TPlainResultsWriter.Create(nil);
  Res := TTestResult.Create;
  try
    Res.AddListener(Writer);
    ATest.Run(Res);
    Writer.WriteResult(Res);
    Result := Res.WasSuccessful;
  finally
    Res.Free;
    Writer.Free;
  end;
end;

procedure TTestRunner.DoRun;
begin
  if not DoTestRun(GetTestRegistry) then
    ExitCode := 1;
  Terminate;
end;

end.
