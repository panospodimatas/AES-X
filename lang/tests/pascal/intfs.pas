program Intfs;
{ interfaces: declaring, implementing, calling through them, reference counting, as, Supports, descent }

type
  IGreeter = interface
    function Greet(const Who: string): string;
  end;

  ICounter = interface
    procedure Bump;
    function GetCount: Integer;
    property Count: Integer read GetCount;
  end;

  ILoudGreeter = interface(IGreeter)
    function Shout: string;
  end;

  TGreeter = class(TInterfacedObject, ILoudGreeter, ICounter)
  private
    FName: string;
    FCount: Integer;
  public
    constructor Create(const AName: string);
    destructor Destroy; override;
    function Greet(const Who: string): string; virtual;
    function Shout: string;
    procedure Bump;
    function GetCount: Integer;
  end;

  TPolite = class(TGreeter)
    function Greet(const Who: string): string; override;
  end;

  TPlain = class(TInterfacedObject);

constructor TGreeter.Create(const AName: string);
begin
  inherited Create;
  FName := AName;
end;

destructor TGreeter.Destroy;
begin
  WriteLn(FName, ' destroyed');
  inherited Destroy;
end;

function TGreeter.Greet(const Who: string): string;
begin
  Result := FName + ' says hi to ' + Who;
end;

function TGreeter.Shout: string;
begin
  Result := UpperCase(Greet('everyone'));
end;

procedure TGreeter.Bump;
begin
  Inc(FCount);
end;

function TGreeter.GetCount: Integer;
begin
  Result := FCount;
end;

function TPolite.Greet(const Who: string): string;
begin
  Result := FName + ' kindly greets ' + Who;
end;

procedure UseGreeter(G: IGreeter);
begin
  WriteLn(G.Greet('you'));
end;

function MakeCounter: ICounter;
begin
  Result := TGreeter.Create('counter');
end;

var
  G: IGreeter;
  L: ILoudGreeter;
  C: ICounter;
  Obj: TObject;
  I: Integer;
  Arr: array of IGreeter;
begin
  G := TGreeter.Create('Ann');
  WriteLn(G.Greet('Bob'));
  UseGreeter(G);
  L := TPolite.Create('Cy');
  WriteLn(L.Shout);
  G := L;
  WriteLn(G.Greet('Dee'));
  L := nil;
  WriteLn('L released, G still holds Cy: ', G <> nil);
  G := nil;
  C := MakeCounter;
  for I := 1 to 3 do
    C.Bump;
  WriteLn('count ', C.Count);
  if Supports(C, IGreeter, G) then
    WriteLn('counter greets: ', G.Greet('Eve'));
  C := nil;
  WriteLn('counter still held by G');
  G := nil;
  Obj := TPlain.Create;
  WriteLn(Supports(Obj, IGreeter), ' ', Supports(Obj, IInterface));
  Obj.Free;
  L := TGreeter.Create('Fay') as ILoudGreeter;
  WriteLn(L.Shout);
  SetLength(Arr, 2);
  Arr[0] := TGreeter.Create('Gus');
  Arr[1] := Arr[0];
  SetLength(Arr, 1);
  WriteLn('one Gus left');
  Arr := nil;
  WriteLn('end');
end.
