program GenInfer;
{ P14: generics' constraints (class, record, constructor, a class, an interface), and their
  types inferred from a call's arguments (Max(1, 2), Sum([1.5, 2]), TUtil.Swap(A, B)), with a
  plain overload of the same name chosen first; generic overloads of one number of types
  (UGen3's Count); Flush }

uses
  SysUtils, Classes, Generics.Collections, UGen3;

type
  IShape = interface
    function Area: Double;
  end;

  TSquare = class(TInterfacedObject, IShape)
    Side: Double;
    constructor Create; overload;
    constructor Create(ASide: Double); overload;
    function Area: Double;
  end;

  TAnimal = class
    function Name: string; virtual;
  end;

  TDog = class(TAnimal)
    function Name: string; override;
  end;

  TPoint2 = record
    X, Y: Integer;
  end;

  { constraints }
  TFactory<T: class, constructor> = class
    function Make: T;
  end;

  TKennel<T: TAnimal> = class
    Pet: T;
    function Call: string;
  end;

  TBox<T: record> = record
    Value: T;
  end;

  TUtil = class
    class procedure Swap<T>(var A, B: T); static;
    class function First<T>(const A: array of T): T; static;
  end;

constructor TSquare.Create;
begin
  Side := 1;
end;

constructor TSquare.Create(ASide: Double);
begin
  Side := ASide;
end;

function TSquare.Area: Double;
begin
  Result := Side * Side;
end;

function TAnimal.Name: string;
begin
  Result := 'animal';
end;

function TDog.Name: string;
begin
  Result := 'dog';
end;

function TFactory<T>.Make: T;
begin
  Result := T.Create;
end;

function TKennel<T>.Call: string;
begin
  Result := 'here, ' + Pet.Name;
end;

class procedure TUtil.Swap<T>(var A, B: T);
var
  C: T;
begin
  C := A;
  A := B;
  B := C;
end;

class function TUtil.First<T>(const A: array of T): T;
begin
  Result := A[0];
end;

function Max<T>(const A, B: T): T;
begin
  if A > B then
    Result := A
  else
    Result := B;
end;

function Sum<T>(const A: array of T): T;
var
  I: Integer;
begin
  Result := Default(T);
  for I := 0 to High(A) do
    Result := Result + A[I];
end;

function Describe<T: class>(Obj: T): string;
begin
  Result := Obj.ClassName;
end;

function TotalArea<T: IShape>(const A, B: T): Double;
begin
  Result := A.Area + B.Area;
end;

{ a plain overload and a generic one of the same name: the plain one when it fits }
function Show(I: Integer): string; overload;
begin
  Result := 'plain ' + IntToStr(I);
end;

function Show<T>(const V: T; const Tag: string): string; overload;
begin
  Result := 'generic ' + Tag;
end;

var
  F: TFactory<TSquare>;
  K: TKennel<TDog>;
  B: TBox<TPoint2>;
  S1, S2: string;
  I1, I2: Integer;
  L: TList<Integer>;
  A, C: IShape;
  W, R: Text;
  Line: string;
  FName: string;
begin
  F := TFactory<TSquare>.Create;
  WriteLn('factory: ', F.Make.Area:0:1);
  F.Free;
  K := TKennel<TDog>.Create;
  K.Pet := TDog.Create;
  WriteLn('kennel: ', K.Call);
  K.Pet.Free;
  K.Free;
  B.Value.X := 3;
  WriteLn('box: ', B.Value.X);
  { inferred }
  WriteLn('max: ', Max(3, 7), ' ', Max(2.5, 1.0):0:1, ' ', Max('pear', 'apple'), ' ', Max(3, 2.5):0:1);
  WriteLn('sum: ', Sum([1, 2, 3]), ' ', Sum([1.5, 2.25]):0:2);
  S1 := 'left';
  S2 := 'right';
  TUtil.Swap(S1, S2);
  I1 := 1;
  I2 := 2;
  TUtil.Swap(I1, I2);
  WriteLn('swap: ', S1, ' ', S2, ' ', I1, ' ', I2);
  WriteLn('first: ', TUtil.First(['x', 'y']), ' ', TUtil.First([10, 20]));
  L := TList<Integer>.Create;
  WriteLn('describe: ', Describe(L), ' ', Describe(TDog.Create));
  L.Free;
  A := TSquare.Create(2);
  C := TSquare.Create(3);
  WriteLn('area: ', TotalArea(A, C):0:1);
  WriteLn('show: ', Show(5), ', ', Show(5, 'tag'), ', ', Show<Integer>(5, 'explicit'));
  WriteLn('count: ', Count([1, 2, 3]), ' ', Count([1, 2, 2, 3], 2), ' ', Count<string>(['a', 'b', 'a'], 'a'), ' ', Count<Integer>([4, 5]));
  { Flush: what is written is in the file while it is still open }
  FName := ExtractFilePath(ParamStr(0)) + 'flush.txt';
  AssignFile(W, FName);
  Rewrite(W);
  WriteLn(W, 'flushed');
  Flush(W);
  AssignFile(R, FName);
  Reset(R);
  ReadLn(R, Line);
  CloseFile(R);
  CloseFile(W);
  Flush(Output);
  WriteLn('flush: ', Line);
end.
