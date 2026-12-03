{ locale: el-GR }
program VariantsTest;
{ P17: Variants -- each simple type in and out, VarType, conversions between them (strings
  read as numbers), arithmetic and comparisons with their result types, Null and Unassigned,
  Booleans in conditions, VarToStr, VarAsType, variant arrays, TVarData. Its .out is what Free
  Pascal 3.2.2 prints. }

{$mode objfpc}{$H+}

uses
  SysUtils, Variants;

procedure Show(const What: string; const V: Variant);
begin
  WriteLn(What, ': ', VarTypeAsText(VarType(V)), ' ', VarToStr(V));
end;

function Twice(L: LongInt): LongInt;
begin
  Result := L * 2;
end;

var
  V, W, A: Variant;
  I: LongInt;
  B: Byte;
  S: SmallInt;
  L: Int64;
  Q: QWord;
  D: Double;
  Str: string;
  Bool: Boolean;
  K: Integer;
begin
  { in }
  Show('empty', V);
  V := LongInt(5);
  Show('longint', V);
  V := SmallInt(-3);
  Show('smallint', V);
  V := Byte(200);
  Show('byte', V);
  V := Int64(10000000000);
  Show('int64', V);
  V := QWord(18000000000000000000);
  Show('qword', V);
  V := 2.5;
  Show('double', V);
  V := 'text';
  Show('string', V);
  V := True;
  Show('boolean', V);
  V := Null;
  Show('null', V);
  WriteLn('null and empty: ', VarIsNull(V), ' ', VarIsEmpty(V), ' ', VarIsEmpty(Unassigned), ' ', VarIsClear(Unassigned));
  { out }
  V := '42';
  I := V;
  B := V;
  S := V;
  L := V;
  D := V;
  WriteLn('from a string: ', I, ' ', B, ' ', S, ' ', L, ' ', D:0:1, ' ', Twice(V));
  V := 7.6;
  I := V;
  Str := V;
  WriteLn('from a double: ', I, ' ', Str);
  V := 0;
  Bool := V;
  W := 3;
  WriteLn('to Boolean: ', Bool, ' ', Boolean(W));
  V := 'False';
  if not V then
    WriteLn('a string as a Boolean');
  V := 18000000000000000000;
  Q := V;
  WriteLn('qword: ', Q);
  { arithmetic }
  V := LongInt(5);
  W := LongInt(7);
  Show('int + int', V + W);
  Show('int * double', V * 1.5);
  Show('int / int', V / W);
  Show('int div int', W div V);
  Show('int mod int', W mod V);
  Show('int - int64', V - Int64(3));
  Show('string + string', VarAsType('ab', varString) + 'cd');
  Show('string + int', '10' + V);
  Show('negative', -V);
  Show('and', V and 3);
  Show('Boolean and', (V > 3) and (W > 3));
  Show('null + int', Null + V);
  { comparisons }
  WriteLn('compare: ', V = 5, ' ', V < W, ' ', V >= W, ' ', VarAsType('abc', varString) < 'abd', ' ', V = '5');
  { conversions }
  Show('as integer', VarAsType('12', varInteger));
  Show('as double', VarAsType(3, varDouble));
  Show('as string', VarAsType(3, varString));
  { errors }
  try
    I := Null;
    WriteLn('no error');
  except
    on E: EVariantError do
      WriteLn('null to integer: ', E.ClassName);
  end;
  try
    V := 'abc';
    I := V;
    WriteLn('no error');
  except
    on E: EVariantError do
      WriteLn('text to integer: ', E.ClassName);
  end;
  { arrays }
  A := VarArrayCreate([1, 3], varVariant);
  A[1] := 'one';
  A[2] := 2;
  A[3] := 3.5;
  WriteLn('array: ', VarIsArray(A), ' ', VarArrayDimCount(A), ' ', VarArrayLowBound(A, 1), '..', VarArrayHighBound(A, 1));
  for K := VarArrayLowBound(A, 1) to VarArrayHighBound(A, 1) do
    WriteLn('  element: ', VarToStr(A[K]));
  A := VarArrayOf([10, 'x', True]);
  WriteLn('array of: ', VarArrayHighBound(A, 1), ' ', VarToStr(A[0]), ' ', VarToStr(A[1]), ' ', VarToStr(A[2]));
  { TVarData }
  V := LongInt(99);
  WriteLn('TVarData: ', TVarData(V).VType, ' ', TVarData(V).VInteger);
end.
