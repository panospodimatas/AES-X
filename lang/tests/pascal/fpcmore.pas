program FpcMore;
{ Free Pascal parity, round 2: global operators, complete Boolean evaluation, case over string ranges, helpers
  before the helped class's members, @Obj.Method, TObject's AfterConstruction and
  BeforeDestruction, QWord literals, enumerations with :=, a class's typed constants and
  static fields, Boolean16, 1., Write's rounding and Free Pascal's real format; WriteStr,
  ReadStr, PUSH and POP, High(QWord), a QWord's Swap, Lo and Hi, real errors as exceptions,
  range checks, a Single's typed constant }

{$mode objfpc}

uses
  SysUtils;

type
  TVec = record
    X, Y: Integer;
  end;

  TColor = (cRed, cGreen := 5, cBlue);

  TBase = class
    function Test: Integer;
    procedure AfterConstruction; override;
    procedure BeforeDestruction; override;
  end;

  TSub = class(TBase)
    function Own: Integer;
  end;

  TBaseHelper = class helper for TBase
    function Test: Integer;
  end;

  TCounter = class
    Count: Integer; static;
    const Step: Integer = 2;
    procedure Bump;
  end;

  TNotify = procedure of object;

{$MINENUMSIZE 1}
  TSmall = (sA, sB);
{$PUSH}
{$MINENUMSIZE 4}
  TWide = (wA, wB);
{$POP}
  TSmallAgain = (aA, aB);
  TDigit = 0..9;

const
  Third: Single = 1.0 / 3.0;

operator + (const A, B: TVec) R: TVec;
begin
  R.X := A.X + B.X;
  R.Y := A.Y + B.Y;
end;

operator - (const A: TVec) R: TVec;
begin
  R.X := -A.X;
  R.Y := -A.Y;
end;

operator = (const A, B: TVec) R: Boolean;
begin
  R := (A.X = B.X) and (A.Y = B.Y);
end;

operator := (I: Integer) R: TVec;
begin
  R.X := I;
  R.Y := I;
end;

function TBase.Test: Integer;
begin
  Result := 1;
end;

procedure TBase.AfterConstruction;
begin
  WriteLn('after construction of ', ClassName);
end;

procedure TBase.BeforeDestruction;
begin
  WriteLn('before destruction of ', ClassName);
end;

function TSub.Own: Integer;
begin
  { the helper's Test hides TBase's, inside a descendant's method too }
  Result := Test;
end;

function TBaseHelper.Test: Integer;
begin
  Result := 2;
end;

procedure TCounter.Bump;
begin
  Count := Count + Step;
end;

var
  Calls: Integer;

function Side(V: Boolean): Boolean;
begin
  Inc(Calls);
  Side := V;
end;

function Grade(const S: string): string;
begin
  case S of
    '': Result := 'empty';
    'a'..'c': Result := 'early';
    'cab', 'zz': Result := 'listed';
    'd'..'m': Result := 'middle';
  else
    Result := 'late';
  end;
end;

var
  A, B, C: TVec;
  S: TSub;
  K1, K2: TCounter;
  N: TNotify;
  Q: QWord;
  Card: Cardinal;
  B16: Boolean16;
  R: Double;
  Txt: string;
  I1, I2: Integer;
  Arr: array[1..3] of Integer;
  Dyn: array of Integer;
  Dig: TDigit;
  Big: Integer;
begin
  A.X := 1;
  A.Y := 2;
  B := 10;
  C := A + B;
  WriteLn('operators: ', C.X, ' ', C.Y, ' ', (-C).X, ' ', C = A + B, ' ', C = A);
  Calls := 0;
  {$B+}
  if Side(False) and Side(True) then;
  {$B-}
  if Side(False) and Side(True) then;
  WriteLn('complete evaluation: ', Calls);
  WriteLn('case: ', Grade(''), ' ', Grade('b'), ' ', Grade('cab'), ' ', Grade('dog'), ' ', Grade('x'));
  S := TSub.Create;
  WriteLn('helpers: ', S.Test, ' ', S.Own);
  N := @S.Free;
  N();
  K1 := TCounter.Create;
  K2 := TCounter.Create;
  K1.Bump;
  K2.Bump;
  WriteLn('static field: ', TCounter.Count, ' ', TCounter.Step);
  K1.Free;
  K2.Free;
  Q := 10000000000000000000;
  Card := 1000000;
  WriteLn('qword: ', Q div Card, ' ', 10000000000000000000 div Card);
  WriteLn('enum: ', Ord(cRed), ' ', Ord(cGreen), ' ', Ord(cBlue));
  B16 := True;
  WriteLn('boolean16: ', SizeOf(B16), ' ', B16, ' ', SizeOf(Boolean32), SizeOf(Boolean64));
  R := 1.;
  WriteLn('reals: ', R:3:1, ' ', 6.25:4:1, ' ', 0.125:5:2, ' ', 9.96:3:1, ' ', -2.5:4:0);
  WriteLn(1210.0);
  WriteLn(R / 3:12);
  WriteStr(Txt, 'n=', 42:4, ' ', 2.5:4:1, ' ', True);
  WriteLn('writestr: [', Txt, ']');
  ReadStr('17 25', I1, I2);
  WriteLn('readstr: ', I1 + I2);
  WriteLn('push/pop: ', SizeOf(TSmall), SizeOf(TWide), SizeOf(TSmallAgain));
  Q := $0000000100000002;
  WriteLn('qword: ', High(QWord), ' ', Swap(Q) = $0000000200000001, ' ', Lo(Q), ' ', Hi(Q));
  WriteLn('single constant: ', Third:12:10);
  try
    R := 0;
    R := 1 / R;
    WriteLn('no exception: ', R);
  except
    on E: EZeroDivide do
      WriteLn('real division: ', E.ClassName);
  end;
  try
    R := Sqrt(R - 1);
    WriteLn('no exception: ', R);
  except
    on E: EInvalidOp do
      WriteLn('sqrt: ', E.ClassName);
  end;
  {$R+}
  I1 := 4;
  SetLength(Dyn, 2);
  try
    Arr[I1] := 1;
    WriteLn('no range error');
  except
    on E: ERangeError do
      WriteLn('index: ', E.ClassName);
  end;
  try
    Dyn[I1 - 2] := 1;
    WriteLn('no range error');
  except
    on E: ERangeError do
      WriteLn('dynamic index: ', E.ClassName);
  end;
  Big := 12;
  try
    Dig := Big;
    WriteLn('no range error ', Dig);
  except
    on E: ERangeError do
      WriteLn('subrange: ', E.ClassName);
  end;
  {$R-}
  RandSeed := 42;
  I1 := Random(1000);
  I2 := Random(1000);
  WriteLn('random: ', I1, ' ', I2, ' ', Random(100000), ' ', Random:0:6);
  RandSeed := 42;
  WriteLn('random again: ', Random(1000) = I1);
end.
