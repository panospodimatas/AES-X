program dbparams1;
{ TParams: parameters read from SQL, their types and values }
{$MODE DELPHI}{$H+}
uses SysUtils, Classes, DB, Variants;
var P: TParams; B: TParamBinding; R: string; I: Integer; T: TParam;
procedure Show(const S: string; C, E1, E2: Boolean; Sty: TParamStyle);
var I: Integer;
begin
  try
    WriteLn('[', P.ParseSQL(S, C, E1, E2, Sty, B, R), '] ', R, ' ', P.Count);
    for I := 0 to High(B) do Write(' ', B[I]);
    for I := 0 to P.Count - 1 do Write(' <', P[I].Name, '>', Ord(P[I].ParamType));
    WriteLn;
  except on E: Exception do WriteLn(E.ClassName, ': ', E.Message); end;
end;
begin
  P := TParams.Create(nil);
  Show('select * from t where a=:a and b=:b or c=:A', True, True, True, psInterbase);
  Show('select '':x'' , ":y", a::int, b /* :c */ -- :d'#10' where z=:z', True, True, True, psPostgreSQL);
  Show('select '':x'' , ":y", a::int, b /* :c */ -- :d'#10' where z=:z', True, True, True, psSimulated);
  Show('cost $1 $$ :a :b', True, True, True, psSimulated);
  Show('a ? b ? c :q', True, True, True, psInterbase);
  Show(':"a b" :c;:d,:e)(', True, True, True, psPostgreSQL);
  Show('x := 1, y : z, :w', True, True, True, psInterbase);
  Show('x = ''it''''s :a'' :b ''c\'' :d'' :e', True, True, True, psInterbase);
  Show('x = ''it''''s :a'' :b ''c\'' :d'' :e', True, False, True, psInterbase);
  Show(':e :zz', False, True, True, psInterbase);
  Show(':', True, True, True, psInterbase);
  Show('', True, True, True, psInterbase);
  Show('a-b/c :p', True, True, True, psInterbase);
  WriteLn(P.ParseSQL('update t set a=:a,b=:b where c=:c', True));
  P.ParamByName('a').AsInteger := 5;
  P.ParamByName('b').AsString := 'text';
  P.ParamByName('c').AsDateTime := EncodeDate(2026, 12, 26);
  for I := 0 to P.Count - 1 do
    WriteLn(P[I].Name, ' ', Ord(P[I].DataType), ' ', P[I].Bound, ' ', P[I].IsNull, ' ', P[I].GetDataSize);
  T := P[0];
  T.Value := Null; WriteLn(T.IsNull, T.Bound, Ord(T.DataType));
  T.Clear; WriteLn(T.IsNull, T.Bound, Ord(T.DataType));
  T.DataType := ftUnknown;
  T.Value := 1.5; WriteLn(Ord(T.DataType), ' ', T.AsFloat:0:2, ' ', T.AsInteger);
  T.DataType := ftUnknown;
  T.Value := 'abc'; WriteLn(Ord(T.DataType), ' ', T.AsString);
  T.DataType := ftInteger; WriteLn(T.IsNull);
  T.Value := 7; T.DataType := ftString; WriteLn(T.AsString, ' ', VarType(T.Value) = varOleStr);
  T.AsBoolean := True; WriteLn(Ord(T.DataType), T.AsInteger);
  T.AsLargeInt := 12345678901; WriteLn(Ord(T.DataType), ' ', T.AsLargeInt);
  T.AsSmallInt := 12; WriteLn(Ord(T.DataType), ' ', T.AsSmallInt);
  T.AsWord := 12; WriteLn(Ord(T.DataType), ' ', T.AsWord);
  T.AsMemo := 'm'; WriteLn(Ord(T.DataType), ' ', T.AsMemo);
  T.AsCurrency := 1.25; WriteLn(Ord(T.DataType), ' ', T.AsCurrency:0:4);
  try P.ParamByName('no'); except on E: Exception do WriteLn(E.ClassName, ': ', E.Message); end;
  I := 1; Write(ExtractFieldName('a; b ;c', I), '|', I); WriteLn(ExtractFieldName('a; b ;c', I), '|', I);
  { PostgreSQL's cast, and its $$ texts; a $ within a name }
  WriteLn(P.ParseSQL('select :n::int, $$a:b$$, $f$ :c $$ $f$, rdb$x, :m from RDB$DATABASE', True, True, True, psPostgreSQL), ' ', P.Count, ' ', P[0].Name, P[1].Name);
  P.Free;
end.
