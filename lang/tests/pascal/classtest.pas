program ClassTest;
{ classes: inheritance, virtual and abstract methods, constructors, destructors, properties, class methods, is/as }

type
  TShape = class
  private
    FName: string;
  public
    constructor Create(const AName: string);
    destructor Destroy; override;
    function Area: Double; virtual; abstract;
    function Describe: string; virtual;
    class function Kind: string; virtual;
    property Name: string read FName write FName;
  end;

  TCircle = class(TShape)
  private
    FRadius: Double;
    procedure SetRadius(Value: Double);
  public
    constructor Create(R: Double);
    function Area: Double; override;
    class function Kind: string; override;
    property Radius: Double read FRadius write SetRadius;
  end;

  TRect = class(TShape)
    W, H: Double;
    constructor Create(AW, AH: Double);
    function Area: Double; override;
    function Describe: string; override;
  end;

  TShapeClass = class of TShape;

  TList = class
  private
    FItems: array of TShape;
    function GetItem(I: Integer): TShape;
    function GetCount: Integer;
  public
    destructor Destroy; override;
    procedure Add(S: TShape);
    property Count: Integer read GetCount;
    property Items[I: Integer]: TShape read GetItem; default;
  end;

var
  Destroyed: Integer = 0;

constructor TShape.Create(const AName: string);
begin
  inherited Create;
  FName := AName;
end;

destructor TShape.Destroy;
begin
  Inc(Destroyed);
  inherited Destroy;
end;

function TShape.Describe: string;
var
  S: string;
begin
  Str(Area:0:2, S);
  Result := Name + ' with area ' + S;
end;

class function TShape.Kind: string;
begin
  Result := 'shape';
end;

constructor TCircle.Create(R: Double);
begin
  inherited Create('circle');
  Radius := R;
end;

procedure TCircle.SetRadius(Value: Double);
begin
  if Value < 0 then
    Value := -Value;
  FRadius := Value;
end;

function TCircle.Area: Double;
begin
  Result := 3.0 * Radius * Radius;
end;

class function TCircle.Kind: string;
begin
  Result := 'round ' + inherited Kind;
end;

constructor TRect.Create(AW, AH: Double);
begin
  inherited Create('rect');
  W := AW;
  H := AH;
end;

function TRect.Area: Double;
begin
  Area := W * H;
end;

function TRect.Describe: string;
begin
  Result := '[' + inherited Describe + ']';
end;

destructor TList.Destroy;
var
  I: Integer;
begin
  for I := 0 to High(FItems) do
    FItems[I].Free;
  inherited;
end;

procedure TList.Add(S: TShape);
begin
  SetLength(FItems, Length(FItems) + 1);
  FItems[High(FItems)] := S;
end;

function TList.GetItem(I: Integer): TShape;
begin
  Result := FItems[I];
end;

function TList.GetCount: Integer;
begin
  Result := Length(FItems);
end;

function Make(C: TShapeClass): TShape;
begin
  Result := C.Create('made');
end;

var
  L: TList;
  I: Integer;
  S: TShape;
  C: TShapeClass;
begin
  L := TList.Create;
  L.Add(TCircle.Create(-2));
  L.Add(TRect.Create(3, 4));
  for I := 0 to L.Count - 1 do
    WriteLn(L[I].Describe);
  S := L.Items[0];
  WriteLn(S.ClassName, ' ', S.Kind, ' ', TRect.Kind, ' ', TCircle(S).Radius:0:1);
  WriteLn(S is TCircle, ' ', S is TRect, ' ', S is TShape, ' ', S is TObject);
  WriteLn((L[1] as TRect).W:0:1);
  C := TCircle;
  WriteLn(C.ClassName, ' ', C.Kind, ' ', C.InheritsFrom(TShape), ' ', TShape.InheritsFrom(TCircle));
  S := Make(TRect);
  WriteLn(S.ClassName, ' ', S.Name);
  S.Free;
  S := nil;
  S.Free;
  with L[0] as TCircle do
    WriteLn(Name, ' ', Radius:0:1);
  L.Free;
  WriteLn('destroyed ', Destroyed);
end.
