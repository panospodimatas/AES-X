{
  gxPascal: the TestRegistry unit (Free Pascal's names, our own code): the
  program's tests, registered by the units that have them, in suites named by a
  path ('Files.Reading').
}
unit TestRegistry;

{$MODE DELPHI}{$H+}

interface

uses
  FPCUnit, TestDecorator;

type
  TTestDecoratorClass = class of TTestDecorator;

procedure RegisterTest(ATestClass: TTestCaseClass); overload;
procedure RegisterTest(ASuitePath: string; ATestClass: TTestCaseClass); overload;
procedure RegisterTest(ASuitePath: string; ATest: TTest); overload;
procedure RegisterTests(ATests: array of TTestCaseClass); overload;
procedure RegisterTests(ASuitePath: string; ATests: array of TTestCaseClass); overload;
procedure RegisterTestDecorator(ADecoratorClass: TTestDecoratorClass; ATestClass: TTestCaseClass);
function NumberOfRegisteredTests: LongInt;
function GetTestRegistry: TTestSuite;

implementation

var
  Registry: TTestSuite;

function GetTestRegistry: TTestSuite;
begin
  if Registry = nil then
    Registry := TTestSuite.Create;
  Result := Registry;
end;

{ the suite of this name in Parent, made when it is not there }
function SuiteNamed(Parent: TTestSuite; const Name: string): TTestSuite;
var
  I: Integer;
begin
  for I := 0 to Parent.ChildTestCount - 1 do
    if (Parent.Test[I] is TTestSuite) and (Parent.Test[I].TestName = Name) then
    begin
      Result := TTestSuite(Parent.Test[I]);
      Exit;
    end;
  Result := TTestSuite.Create(Name);
  Parent.AddTest(Result);
end;

{ where a path's first name ends: at a dot, or when it has none at a \, or at a / }
function NameEnd(const Path: string): Integer;
begin
  Result := Pos('.', Path);
  if Result = 0 then
    Result := Pos('\', Path);
  if Result = 0 then
    Result := Pos('/', Path);
end;

procedure RegisterTest(ASuitePath: string; ATest: TTest);
var
  Suite: TTestSuite;
  P: Integer;
begin
  Suite := GetTestRegistry;
  while ASuitePath <> '' do
  begin
    P := NameEnd(ASuitePath);
    if P = 0 then
      P := Length(ASuitePath) + 1;
    Suite := SuiteNamed(Suite, Copy(ASuitePath, 1, P - 1));
    Delete(ASuitePath, 1, P);
  end;
  Suite.AddTest(ATest);
end;

procedure RegisterTest(ASuitePath: string; ATestClass: TTestCaseClass);
begin
  RegisterTest(ASuitePath, TTestSuite.Create(ATestClass));
end;

procedure RegisterTest(ATestClass: TTestCaseClass);
begin
  GetTestRegistry.AddTestSuiteFromClass(ATestClass);
end;

procedure RegisterTests(ATests: array of TTestCaseClass);
var
  I: Integer;
begin
  for I := 0 to High(ATests) do
    if ATests[I] <> nil then
      RegisterTest(ATests[I]);
end;

procedure RegisterTests(ASuitePath: string; ATests: array of TTestCaseClass);
var
  I: Integer;
begin
  for I := 0 to High(ATests) do
    if ATests[I] <> nil then
      RegisterTest(ASuitePath, ATests[I]);
end;

procedure RegisterTestDecorator(ADecoratorClass: TTestDecoratorClass; ATestClass: TTestCaseClass);
begin
  GetTestRegistry.AddTest(ADecoratorClass.Create(TTestSuite.Create(ATestClass)));
end;

function NumberOfRegisteredTests: LongInt;
begin
  Result := GetTestRegistry.CountTestCases;
end;

initialization

finalization
  Registry.Free;
end.
