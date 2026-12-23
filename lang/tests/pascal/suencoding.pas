program suencoding;
{ SysUtils' TEncoding, BytesOf/StringOf, UTF8Encode, TStringBuilder, CompareMem, GUIDs }
uses SysUtils;

function Hex(const B: TBytes): string;
var
  I: Integer;
begin
  Result := '';
  for I := 0 to High(B) do
    Result := Result + IntToHex(B[I], 2);
end;

var
  B, B2: TBytes;
  S: string;
  E: TEncoding;
  N: Integer;
  SB, SB2: TStringBuilder;
  G, G2: TGUID;
  X, Y: array[0..3] of Byte;
  C: TCharArray;
begin
{$IFDEF FPC}
  DefaultSystemCodePage := CP_UTF8; { strings as UTF-8, as gxPascal's }
{$ENDIF}
  S := 'A' + #$C3#$A9 + #$E2#$82#$AC + #$F0#$9F#$98#$80; { A, e-acute, euro, an emoji: UTF-8 }
  B := TEncoding.UTF8.GetBytes(S);
  WriteLn('utf8 ', Hex(B), ' ', TEncoding.UTF8.GetByteCount(S));
  B := TEncoding.Unicode.GetBytes(S);
  WriteLn('utf16le ', Hex(B), ' ', TEncoding.Unicode.GetCharCount(B));
  WriteLn('back ', TEncoding.Unicode.GetString(B) = S);
  B := TEncoding.BigEndianUnicode.GetBytes(S);
  WriteLn('utf16be ', Hex(B));
  WriteLn('back ', TEncoding.BigEndianUnicode.GetString(B) = S);
  B := TEncoding.ASCII.GetBytes('ab~');
  WriteLn('ascii ', Hex(B));
  B := TEncoding.Convert(TEncoding.UTF8, TEncoding.Unicode, BytesOf('hi'));
  WriteLn('convert ', Hex(B));
  WriteLn('preamble ', Hex(TEncoding.UTF8.GetPreamble), ' ', Hex(TEncoding.Unicode.GetPreamble), ' ',
    Hex(TEncoding.BigEndianUnicode.GetPreamble));
  WriteLn('codepage ', TEncoding.UTF8.CodePage, ' ', TEncoding.Unicode.CodePage, ' ', TEncoding.BigEndianUnicode.CodePage);
  B := TEncoding.Unicode.GetPreamble;
  SetLength(B, 4);
  B[2] := Ord('x');
  B[3] := 0;
  E := nil;
  N := TEncoding.GetBufferEncoding(B, E);
  WriteLn('bom ', N, ' ', E = TEncoding.Unicode);
  E := nil;
  N := TEncoding.GetBufferEncoding(BytesOf('plain'), E);
  WriteLn('nobom ', N, ' ', E = TEncoding.Default);
  WriteLn('standard ', TEncoding.IsStandardEncoding(TEncoding.UTF8));
  WriteLn('part ', TEncoding.UTF8.GetString(BytesOf('abcdef'), 2, 3));

  B := BytesOf('xyz');
  WriteLn('bytesof ', Length(B), ' ', B[0], ' ', StringOf(B));
  WriteLn('utf8encode ', UTF8Encode(S) = S, ' ', UTF8Decode(UTF8Encode(S)) = S, ' ', Length(UTF8Encode('ab')));
  WriteLn('widebytes ', Hex(WideBytesOf('ok')), ' ', WideStringOf(WideBytesOf('ok')));

  X[0] := 1; X[1] := 2; X[2] := 3; X[3] := 4;
  Y[0] := 1; Y[1] := 2; Y[2] := 3; Y[3] := 5;
  WriteLn('comparemem ', CompareMem(@X, @Y, 3), ' ', CompareMem(@X, @Y, 4), ' ', CompareMem(@X, @Y, 0));

  SB := TStringBuilder.Create;
  SB.Append('abc').Append(42).Append(' ').Append(True).Append('-').Append('x', 3);
  WriteLn('sb ', SB.ToString, ' ', SB.Length);
  SB.Insert(0, '[').Append(']');
  SB.Replace('x', 'y');
  WriteLn('sb ', SB.ToString);
  SB.Remove(1, 3);
  WriteLn('sb ', SB.ToString, ' ', SB[0], SB.Chars[1]);
  SB.Clear;
  SB.AppendFormat('%d-%s', [7, 'z']).AppendLine('!');
  WriteLn('sb ', Trim(SB.ToString), ' ', SB.ToString(0, 3));
  SB.Replace('7-', 'seven ');
  SB.Length := 7;
  WriteLn('sb ', SB.ToString, ' ', SB.Capacity >= SB.Length);
  SB[0] := 'S';
  SetLength(C, 3);
  SB.CopyTo(0, C, 0, 3);
  WriteLn('sb ', C[0], C[1], C[2]);
  SB2 := TStringBuilder.Create('Seven z');
  WriteLn('sb equals ', SB.Equals(SB2));
  try
    SB.Remove(5, 10);
  except
    on Ex: ERangeError do
      WriteLn('sb range');
  end;
  SB.Free;
  SB2.Free;

  G := StringToGUID('{01234567-89AB-CDEF-0123-456789ABCDEF}');
  WriteLn('guid ', IntToHex(G.D1, 8), ' ', IntToHex(G.D2, 4), ' ', IntToHex(G.D4[7], 2), ' ', GUIDToString(G));
  WriteLn('guid try ', TryStringToGUID('{bad}', G2), ' ', TryStringToGUID('{01234567-89ab-cdef-0123-456789abcdef}', G2),
    ' ', IsEqualGUID(G, G2));
  CreateGUID(G);
  CreateGUID(G2);
  S := GUIDToString(G);
  WriteLn('guid new ', Length(S), ' ', S[1], S[38], ' ', S[15], ' ', IsEqualGUID(G, G2), ' ', IsEqualGUID(StringToGUID(S), G));
  try
    StringToGUID('nope');
  except
    on Ex: EConvertError do
      WriteLn('guid bad: ', Ex.ClassName);
  end;
end.
