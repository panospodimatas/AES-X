program Objects;
{$MODE TP}
{ Turbo Pascal's objects: static and virtual methods, constructors, New and Dispose with Init and Done, TParent.Method }

type
  PLocation = ^TLocation;
  TLocation = object
    X, Y: Integer;
    procedure Init(AX, AY: Integer);
    function Where: string;
  end;

  PPoint = ^TPoint;
  TPoint = object(TLocation)
    Visible: Boolean;
    constructor Init(AX, AY: Integer);
    destructor Done; virtual;
    procedure Show; virtual;
    procedure MoveTo(NX, NY: Integer);
  end;

  PCircle = ^TCircle;
  TCircle = object(TPoint)
    Radius: Integer;
    constructor Init(AX, AY, R: Integer);
    destructor Done; virtual;
    procedure Show; virtual;
  end;

procedure TLocation.Init(AX, AY: Integer);
begin
  X := AX;
  Y := AY;
end;

function TLocation.Where: string;
var
  SX, SY: string;
begin
  Str(X, SX);
  Str(Y, SY);
  Where := '(' + SX + ',' + SY + ')';
end;

constructor TPoint.Init(AX, AY: Integer);
begin
  TLocation.Init(AX, AY);
  Visible := False;
end;

destructor TPoint.Done;
begin
  WriteLn('point done');
end;

procedure TPoint.Show;
begin
  Visible := True;
  WriteLn('point at ', Where);
end;

procedure TPoint.MoveTo(NX, NY: Integer);
begin
  X := NX;
  Y := NY;
  Show;
end;

constructor TCircle.Init(AX, AY, R: Integer);
begin
  inherited Init(AX, AY);
  Radius := R;
end;

destructor TCircle.Done;
begin
  WriteLn('circle done');
  inherited Done;
end;

procedure TCircle.Show;
begin
  Visible := True;
  WriteLn('circle at ', Where, ' radius ', Radius);
end;

var
  P: TPoint;
  C: TCircle;
  PP: PPoint;
begin
  P.Init(1, 2);
  P.Show;
  C.Init(3, 4, 5);
  C.MoveTo(6, 7);
  PP := New(PCircle, Init(10, 20, 30));
  PP^.Show;
  PP^.MoveTo(11, 21);
  WriteLn(PP^.Visible, ' ', SizeOf(TLocation));
  Dispose(PP, Done);
  New(PP, Init(0, 0));
  PP^.Show;
  Dispose(PP, Done);
end.
