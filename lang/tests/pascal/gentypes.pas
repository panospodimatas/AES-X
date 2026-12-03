program GenTypes;
{ P6e: generic types: instances with the program's types, across units, nested, inherited }

uses
  SysUtils, UGen;

type
  TPoint = record
    X, Y: Integer;
  end;

  TBox<T> = class
    Value: T;
    constructor Create(const AValue: T);
    function Get: T;
  end;

constructor TBox<T>.Create(const AValue: T);
begin
  Value := AValue;
end;

function TBox<T>.Get: T;
begin
  Result := Value;
end;

var
  S: TStack<string>;
  C, D: TStack<Integer>;
  P: TStack<TPoint>;
  Pt: TPoint;
  Pr: TPair<string, Integer>;
  Rp: TPair<Integer, string>;
  PS: TStack<TPair<string, Integer>>;
  N: TNamedStack<Double>;
  B: TBox<string>;
  BI: TBox<Integer>;
  A: TArr<string>;
  I: Integer;
begin
  S := TStack<string>.Create;
  S.Push('one');
  S.Push('two');
  S.Push('three');
  WriteLn(S.Count, ' ', S.Peek, ' ', S[0]);
  WriteLn(S.Pop, ' ', S.Pop, ' ', S.Count);
  S.Free;

  C := Countdown(3);
  D := C.Clone;
  while C.Count > 0 do
    Write(C.Pop, ' ');
  WriteLn('| ', D.Count);
  C.Free;
  D.Free;

  P := TStack<TPoint>.Create;
  Pt.X := 1;
  Pt.Y := 2;
  P.Push(Pt);
  Pt.X := 10;
  P.Push(Pt);
  WriteLn(P.Pop.X, ' ', P.Peek.X, ' ', P.Peek.Y);
  P.Free;

  Pr := TPair<string, Integer>.Create('answer', 42);
  Rp := Pr.Swap;
  WriteLn(Pr.Key, '=', Pr.Value, ' ', Rp.Key, '=', Rp.Value);
  PS := TStack<TPair<string, Integer>>.Create;
  PS.Push(Pr);
  PS.Push(TPair<string, Integer>.Create('b', 2));
  WriteLn(PS.Pop.Key, ' ', PS.Peek.Value);
  PS.Free;

  N := TNamedStack<Double>.Create;
  N.Name := 'reals';
  N.Push(1.5);
  N.Push(2.5);
  WriteLn(N.Describe, ' ', N.Peek:0:1, ' ', N is TStack<Double>);
  N.Free;

  B := TBox<string>.Create('boxed');
  BI := TBox<Integer>.Create(7);
  WriteLn(B.Get, ' ', BI.Get + 1, ' ', B.ClassName);
  B.Free;
  BI.Free;

  SetLength(A, 2);
  A[0] := 'x';
  A[1] := 'y';
  for I := 0 to High(A) do
    Write(A[I]);
  WriteLn;
end.
