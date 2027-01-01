program numhelpers;
{ 5.ToString, Integer.Parse: the helpers of the plain types }
uses SysUtils;
type
  TR = class
  private
    FN: Integer;
  public
    property N: Integer read FN write FN;
    function F: Integer;
  end;
function TR.F: Integer;
begin
  Result := 77;
end;
var
  I: Integer;
  B: Byte;
  Q: QWord;
  X: Double;
  S: Single;
  Ok: Boolean;
  G: TGUID;
  A: array[0..1] of Integer;
  R: TR;
begin
  I := -4;
  A[1] := 31;
  WriteLn(I.ToString, ' ', 5.ToString, ' ', A[1].ToString, ' ', (I * 2).ToString);
  R := TR.Create;
  R.N := 12;
  WriteLn(R.N.ToString, ' ', R.F.ToString, ' ', R.N.ToHexString(4));
  R.Free;
  WriteLn(255.ToHexString, ' ', I.ToHexString, ' ', I.ToHexString(2));
  WriteLn(Integer.Parse('123'), ' ', Integer.TryParse('12x', I), ' ', I, ' ', Integer.MaxValue, ' ', Integer.MinValue, ' ', Integer.Size);
  WriteLn(Integer.ToString(88), ' ', Int64.MaxValue.ToString, ' ', Int64.MinValue);
  Q := UInt64.MaxValue;
  WriteLn(Q.ToString, ' ', UInt64.Parse('18446744073709551615') = Q, ' ', TryStrToQWord('18446744073709551616', Q), ' ', Q);
  B := 200;
  WriteLn(B.ToString, ' ', B.ToBoolean, ' ', B.ToHexString, ' ', Byte.TryParse('256', B), ' ', B, ' ', Word.MaxValue);
  B := 1;
  B.SetBit(3);
  WriteLn(B, ' ', B.TestBit(3), ' ', B.ClearBit(0), ' ', B.ToggleBit(1));
  X := 2.5;
  S := 0.5;
  WriteLn(X.ToString, ' ', S.ToString, ' ', 1.25.ToString, ' ', X.ToString(ffFixed, 15, 3));
  WriteLn(X.IsNan, ' ', Double.NaN.IsNan, ' ', Double.IsInfinity(Double.PositiveInfinity), ' ', Double.NegativeInfinity.IsNegativeInfinity);
  WriteLn(Double.Parse('3.75'), ' ', Double.TryParse('zz', X), ' ', X);
  Ok := True;
  WriteLn(Ok.ToString, ' ', Ok.ToString(TUseBoolStrs.True), ' ', Ok.ToInteger, ' ', Boolean.Parse('true'), ' ', True.ToString);
  G := TGUID.Create('{11111111-2222-3333-4444-555555555555}');
  WriteLn(G.ToString, ' ', G.IsEmpty, ' ', TGUID.Empty.IsEmpty, ' ', TGUID.NewGuid.ToString.Length);
  try
    WriteLn(Byte.Parse('300'));
  except
    on E: EConvertError do WriteLn(E.Message);
  end;
  WriteLn(StrToUInt('4294967295'), ' ', StrToUIntDef('4294967296', 1), ' ', StrToUInt64('0'), ' ', StrToQWord('$FF'));
end.
