{
  gxPascal: the UbMockObject unit (Free Pascal's names, our own code): a mock
  that notes the calls expected in its set-up and the calls made after it;
  Verify checks that they are the same.
}
unit UbMockObject;

{$MODE DELPHI}{$H+}

interface

uses
  Classes, SysUtils, FPCUnit;

type
  TUbMockObject = class(TObject)
  protected
    FSetUpMode: Boolean;
    FSetUpList: TStringList;
    FCallsList: TStringList;
  public
    constructor Create; virtual;
    destructor Destroy; override;
    { a call: expected while in the set-up, made after it }
    procedure AddExpectation(const ASignatureCall: string);
    procedure Verify;
    procedure StartSetUp;
    procedure EndSetUp;
    function UncoveredExpectations: Integer;
    property SetUpMode: Boolean read FSetUpMode;
  end;

implementation

constructor TUbMockObject.Create;
begin
  inherited Create;
  FSetUpList := TStringList.Create;
  FCallsList := TStringList.Create;
  FSetUpMode := True;
end;

destructor TUbMockObject.Destroy;
begin
  FCallsList.Free;
  FSetUpList.Free;
  inherited Destroy;
end;

procedure TUbMockObject.StartSetUp;
begin
  FSetUpList.Clear;
  FSetUpMode := True;
end;

procedure TUbMockObject.EndSetUp;
begin
  FCallsList.Clear;
  FSetUpMode := False;
end;

procedure TUbMockObject.AddExpectation(const ASignatureCall: string);
begin
  if FSetUpMode then
    FSetUpList.Add(ASignatureCall)
  else
    FCallsList.Add(ASignatureCall);
end;

function TUbMockObject.UncoveredExpectations: Integer;
begin
  Result := FSetUpList.Count - FCallsList.Count;
end;

procedure TUbMockObject.Verify;
var
  I: Integer;
begin
  TAssert.AssertEquals('Wrong number of expectations!', FSetUpList.Count, FCallsList.Count);
  for I := 0 to FSetUpList.Count - 1 do
    TAssert.AssertEquals(FSetUpList[I], FCallsList[I]);
  FSetUpList.Clear;
  FCallsList.Clear;
end;

end.
