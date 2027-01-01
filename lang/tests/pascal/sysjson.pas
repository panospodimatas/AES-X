program sysjson;
{ System.JSON }
uses System.SysUtils, System.Classes, System.DateUtils, System.JSON;
type TColor3 = (Red, Green, Blue);
const Src = '{"name":"gx \"Pascal\"","n":42,"big":9007199254740993,"pi":3.25,"ok":true,"no":false,"nil":null,' +
  '"list":[1,2,3],"deep":{"a":[{"x y":"caf\u00e9 \ud83d\ude00"}]},"when":"2026-12-31T22:30:00Z","c":"Blue","e":[]}';
var
  V, W: TJSONValue; O: TJSONObject; A: TJSONArray; P: TJSONPair; I: Integer; S: string; D: Double; B: Boolean; L: TArray<Integer>;
  T: TDateTime; C: TColor3; LS: TArray<string>;
begin
  V := TJSONObject.ParseJSONValue(Src);
  WriteLn(V.ToString);
  WriteLn(V.ToJSON = Src.Replace('café', 'caf\u00e9'), ' ', V.ClassName);
  O := V as TJSONObject;
  WriteLn(O.Count, ' ', O.GetValue('name').Value, ' ', O.Values['n'].Value, ' ', O.GetValue('zz') = nil);
  WriteLn(V.GetValue<string>('name'), '|', V.GetValue<Integer>('n'), '|', V.GetValue<Int64>('big'), '|', V.GetValue<Double>('pi'):0:2, '|', V.GetValue<Boolean>('ok'));
  WriteLn(V.GetValue<string>('deep.a[0]["x y"]'), ' ', V.GetValue<Integer>('list[2]'), ' ', V.GetValue<Integer>('nope', 7), ' ', V.GetValue<TJSONArray>('list').Count);
  L := V.GetValue<TArray<Integer>>('list'); for I in L do Write(I, ' '); WriteLn(Length(L));
  LS := V.GetValue<TArray<string>>('list'); for S in LS do Write(S, ','); WriteLn;
  WriteLn(V.TryGetValue<Integer>('name', I), ' ', V.TryGetValue<string>('n', S), ' ', S, ' ', V.TryGetValue<Boolean>('no', B), ' ', B, ' ', V.TryGetValue<Double>('n', D), ' ', D:0:1);
  T := V.GetValue<TDateTime>('when'); WriteLn(FormatDateTime('yyyy-mm-dd hh:nn:ss', T));
  C := V.GetValue<TColor3>('c'); WriteLn(Ord(C), ' ', V.FindValue('nil').Null, ' ', V.FindValue('nil') is TJSONNull, ' ', V.FindValue('ok') is TJSONTrue);
  try WriteLn(V.GetValue<Integer>('name')); except on E: EJSONException do WriteLn(E.ClassName, ': ', E.Message); end;
  try WriteLn(V.GetValue<Integer>('x.y')); except on E: EJSONException do WriteLn(E.ClassName, ': ', E.Message); end;
  for P in O do Write(P.JsonString.Value, '=', P.JsonValue.ClassName, ' '); WriteLn;
  WriteLn(O.Format(2));
  P := O.RemovePair('deep'); WriteLn(P.ToString, ' ', O.Count); P.Free;
  V.Free;

  O := TJSONObject.Create;
  O.AddPair('s', 'a/b'#13#10#1'ü').AddPair('i', 5).AddPair('d', 1.5).AddPair('b', True).AddPair('n', TJSONNull.Create);
  A := TJSONArray.Create;
  A.Add(1).Add('two').Add(3.5).Add(False).Add(TJSONObject.Create(TJSONPair.Create('k', 'v')));
  O.AddPair('a', A);
  WriteLn(O.ToString); WriteLn(O.ToJSON);
  for W in A do Write(W.Value, ';'); WriteLn;
  W := A.Remove(0); WriteLn(W.Value, ' ', A.Count); W.Free;
  O.Get('i').JsonValue := TJSONNumber.Create(6);
  W := O.Clone as TJSONValue; WriteLn(W.ToString); W.Free;
  WriteLn((O.Values['i'] as TJSONNumber).AsInt + 1, ' ', (O.Values['d'] as TJSONNumber).AsDouble:0:2);
  O.Free;
  for S in TArray<string>.Create('', '{', '[1,]', '{"a":}', '[1 2]', '"x', '01', '1.', '-', 'tru', '{"a":1} x', '{a:1}', '"\q"', '[1,2]', ' 5 ', '-0.5e+3', '"\ud800"') do
  begin
    V := TJSONObject.ParseJSONValue(S);
    if V = nil then Write('nil ') else Write(V.ToJSON, ' ');
    V.Free;
  end;
  WriteLn;
  try V := TJSONObject.ParseJSONValue('{"a":'#10' {"b":[1, x]}}', False, True);
  except on E: EJSONParseException do WriteLn(E.Message, ' / ', E.Path, ' ', E.Line, ' ', E.Position, ' ', E.Offset); end;
  V := TJSONObject.ParseJSONValue(TEncoding.UTF8.GetBytes('["é"]'), 0); WriteLn(V.GetValue<string>('[0]')); V.Free;
  V := TJSONObject.ParseJSONValue(StringOfChar('[', 5000)); WriteLn(V = nil);
end.
