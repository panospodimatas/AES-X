program GenRoutines;
{ P6e: generic routines and a class's generic methods, in the program and in a unit }

uses
  SysUtils, UGen2;

type
  TUtil = class
    class function Pick<T>(Cond: Boolean; const A, B: T): T; static;
    class procedure Fill<T>(var A: array of T; const Value: T); static;
  end;

function Max<T>(const A, B: T): T;
begin
  if A > B then
    Result := A
  else
    Result := B;
end;

procedure Swap<T>(var A, B: T);
var
  Tmp: T;
begin
  Tmp := A;
  A := B;
  B := Tmp;
end;

class function TUtil.Pick<T>(Cond: Boolean; const A, B: T): T;
begin
  if Cond then
    Result := A
  else
    Result := B;
end;

class procedure TUtil.Fill<T>(var A: array of T; const Value: T);
var
  I: Integer;
begin
  for I := 0 to High(A) do
    A[I] := Value;
end;

var
  X, Y: Integer;
  S, U: string;
  Arr: array[0..2] of string;
  Nums: array of Integer;
begin
  WriteLn(Max<Integer>(3, 9), ' ', Max<string>('pear', 'apple'), ' ', Max<Double>(1.5, 0.5):0:1);
  X := 1;
  Y := 2;
  Swap<Integer>(X, Y);
  S := 'left';
  U := 'right';
  Swap<string>(S, U);
  WriteLn(X, Y, ' ', S, ' ', U);
  WriteLn(TUtil.Pick<string>(True, 'yes', 'no'), ' ', TUtil.Pick<Integer>(False, 1, 2));
  TUtil.Fill<string>(Arr, 'z');
  WriteLn(Arr[0], Arr[1], Arr[2]);
  Nums := Repeated<Integer>(7, 3);
  WriteLn(Length(Nums), ' ', Nums[2], ' ', Count<string>(['a', 'b', 'a'], 'a'));
end.
