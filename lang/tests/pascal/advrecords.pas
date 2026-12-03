program AdvRecords;
{ P6b: records with methods, properties, constants, class methods, constructors and operators }

uses
  SysUtils;

type
  TVec = record
  private
    FX, FY: Double;
    function GetLength: Double;
  public
    const Origin = 0;
    class var Count: Integer;
    constructor Create(AX, AY: Double);
    procedure Scale(F: Double);
    function ToString: string;
    class function Zero: TVec; static;
    class operator Add(const A, B: TVec): TVec;
    class operator Subtract(const A, B: TVec): TVec;
    class operator Multiply(const A: TVec; F: Double): TVec;
    class operator Negative(const A: TVec): TVec;
    class operator Equal(const A, B: TVec): Boolean;
    class operator NotEqual(const A, B: TVec): Boolean;
    class operator Implicit(F: Double): TVec;
    class operator Explicit(const A: TVec): Integer;
    property X: Double read FX write FX;
    property Y: Double read FY;
    property Length: Double read GetLength;
  end;

  TPerson = record
    Name: string;
    Age: Integer;
    function Describe: string;
    procedure Birthday;
  end;

constructor TVec.Create(AX, AY: Double);
begin
  FX := AX;
  FY := AY;
  Inc(Count);
end;

function TVec.GetLength: Double;
begin
  Result := Sqrt(FX * FX + FY * FY);
end;

procedure TVec.Scale(F: Double);
begin
  FX := FX * F;
  FY := FY * F;
end;

function TVec.ToString: string;
begin
  Result := Format('(%g, %g)', [FX, FY]);
end;

class function TVec.Zero: TVec;
begin
  Result := TVec.Create(Origin, Origin);
end;

class operator TVec.Add(const A, B: TVec): TVec;
begin
  Result := TVec.Create(A.FX + B.FX, A.FY + B.FY);
end;

class operator TVec.Subtract(const A, B: TVec): TVec;
begin
  Result := TVec.Create(A.FX - B.FX, A.FY - B.FY);
end;

class operator TVec.Multiply(const A: TVec; F: Double): TVec;
begin
  Result := TVec.Create(A.FX * F, A.FY * F);
end;

class operator TVec.Negative(const A: TVec): TVec;
begin
  Result := TVec.Create(-A.FX, -A.FY);
end;

class operator TVec.Equal(const A, B: TVec): Boolean;
begin
  Result := (A.FX = B.FX) and (A.FY = B.FY);
end;

class operator TVec.NotEqual(const A, B: TVec): Boolean;
begin
  Result := not (A = B);
end;

class operator TVec.Implicit(F: Double): TVec;
begin
  Result := TVec.Create(F, F);
end;

class operator TVec.Explicit(const A: TVec): Integer;
begin
  Result := Round(A.Length);
end;

function TPerson.Describe: string;
begin
  Result := Name + ' (' + IntToStr(Age) + ')';
end;

procedure TPerson.Birthday;
begin
  Inc(Age);
end;

function MakePerson(const N: string): TPerson;
begin
  Result.Name := N;
  Result.Age := 30;
end;

var
  A, B, C: TVec;
  P: TPerson;
  People: array of TPerson;
  Say: function: string of object;
begin
  A := TVec.Create(3, 4);
  WriteLn(A.ToString, ' ', A.Length:0:1, ' ', A.X:0:0);
  A.X := 6;
  A.Scale(0.5);
  WriteLn(A.ToString);
  B := TVec.Create(1, 2);
  C := A + B;
  WriteLn(C.ToString);
  C := C - B * 2;
  WriteLn(C.ToString);
  C := -C;
  WriteLn(C.ToString);
  WriteLn(A = B, ' ', A <> B, ' ', A = TVec.Create(3, 2));
  C := 7.5;
  WriteLn(C.ToString, ' ', Integer(TVec.Create(6, 8)));
  WriteLn(TVec.Zero.ToString, ' ', TVec.Origin, ' ', TVec.Count);
  with B do
    WriteLn(X:0:0, ' ', Y:0:0, ' ', ToString);
  P.Name := 'Ada';
  P.Age := 36;
  P.Birthday;
  WriteLn(P.Describe);
  WriteLn(MakePerson('Bob').Describe);
  SetLength(People, 2);
  People[0] := MakePerson('Cy');
  People[1] := P;
  People[1].Birthday;
  for var Q in People do
    WriteLn(Q.Describe);
  WriteLn(P.Describe);
  { a method pointer to a record's method holds the variable, not a copy }
  Say := P.Describe;
  P.Birthday;
  WriteLn(Say());
end.
