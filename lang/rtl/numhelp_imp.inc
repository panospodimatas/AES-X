function TryStrToQWord(const S: string; out Value: QWord): Boolean;
var
  T: string;
  I, First: Integer;
  V: Int64;
  D: QWord;
begin
  Value := 0;
  T := SysUtils.Trim(S);
  First := 1;
  if (T <> '') and (T[1] = '+') then
    First := 2;
  Result := (First <= System.Length(T)) and (T[First] in ['0'..'9']);
  if not Result then
  begin
    { $FF, 0xFF, %101, &17: as Int64's }
    Result := TryStrToInt64(T, V) and (V >= 0);
    if Result then
      Value := QWord(V);
    Exit;
  end;
  for I := First to System.Length(T) do
  begin
    if not (T[I] in ['0'..'9']) then
    begin
      Value := 0;
      Result := TryStrToInt64(T, V) and (V >= 0);
      if Result then
        Value := QWord(V);
      Exit;
    end;
    D := Ord(T[I]) - Ord('0');
    if (Value > QWord(1844674407370955161)) or ((Value = QWord(1844674407370955161)) and (D > 5)) then
    begin
      Value := 0;
      Exit(False);
    end;
    Value := Value * 10 + D;
  end;
end;

function StrToQWord(const S: string): QWord;
begin
  if not TryStrToQWord(S, Result) then
    raise EConvertError.CreateFmt('"%s" is not a valid integer', [S]);
end;

function StrToQWordDef(const S: string; Default: QWord): QWord;
begin
  if not TryStrToQWord(S, Result) then
    Result := Default;
end;

function StrToUInt64(const S: string): UInt64;
begin
  Result := StrToQWord(S);
end;

function StrToUInt64Def(const S: string; const Default: UInt64): UInt64;
begin
  Result := StrToQWordDef(S, Default);
end;

function TryStrToUInt64(const S: string; out Value: UInt64): Boolean;
begin
  Result := TryStrToQWord(S, Value);
end;

function TryStrToUInt(const S: string; out Value: Cardinal): Boolean;
var
  V: QWord;
begin
  Result := TryStrToQWord(S, V) and (V <= QWord($FFFFFFFF));
  if Result then
    Value := Cardinal(V)
  else
    Value := 0;
end;

function StrToUInt(const S: string): Cardinal;
begin
  if not TryStrToUInt(S, Result) then
    raise EConvertError.CreateFmt('"%s" is not a valid integer', [S]);
end;

function StrToUIntDef(const S: string; Default: Cardinal): Cardinal;
begin
  if not TryStrToUInt(S, Result) then
    Result := Default;
end;

{ The number types' helpers (numhelp.inc), and what they share }

function HelperInt(const S: string; AMin, AMax: Int64): Int64;
begin
  Result := StrToInt64(S);
  if (Result < AMin) or (Result > AMax) then
    raise EConvertError.CreateFmt('"%s" is not a valid integer', [S]);
end;

{ V's hexadecimal digits: a negative number of a smaller type has that type's, not Int64's }
function HelperHex(V: Int64; MinDigits, TypeDigits: Integer): string;
begin
  if TypeDigits < 16 then
    V := V and ((Int64(1) shl (TypeDigits * 4)) - 1);
  Result := IntToHex(V, MinDigits);
end;

{ TByteHelper }

class function TByteHelper.Size: Integer;
begin
  Result := 1;
end;

class function TByteHelper.ToString(const AValue: Byte): string;
begin
  Result := IntToStr(AValue);
end;

class function TByteHelper.Parse(const S: string): Byte;
begin
  Result := Byte(HelperInt(S, MinValue, MaxValue));
end;

class function TByteHelper.TryParse(const S: string; out AValue: Byte): Boolean;
var
  V: Int64;
begin
  Result := TryStrToInt64(S, V) and (V >= MinValue) and (V <= MaxValue);
  if Result then
    AValue := Byte(V)
  else
    AValue := 0;
end;

function TByteHelper.ToString: string;
begin
  Result := IntToStr(Self);
end;

function TByteHelper.ToBoolean: Boolean;
begin
  Result := Self <> 0;
end;

function TByteHelper.ToHexString: string;
begin
  Result := HelperHex(Int64(Self), 2, 2);
end;

function TByteHelper.ToHexString(const MinDigits: Integer): string;
begin
  Result := HelperHex(Int64(Self), MinDigits, 2);
end;

function TByteHelper.ToSingle: Single;
begin
  Result := Self;
end;

function TByteHelper.ToDouble: Double;
begin
  Result := Self;
end;

function TByteHelper.ToExtended: Extended;
begin
  Result := Self;
end;

function TByteHelper.SetBit(const Index: Integer): Byte;
begin
  Self := Byte(Self or (Byte(1) shl Index));
  Result := Self;
end;

function TByteHelper.ClearBit(const Index: Integer): Byte;
begin
  Self := Byte(Self and not (Byte(1) shl Index));
  Result := Self;
end;

function TByteHelper.ToggleBit(const Index: Integer): Byte;
begin
  Self := Byte(Self xor (Byte(1) shl Index));
  Result := Self;
end;

function TByteHelper.TestBit(const Index: Integer): Boolean;
begin
  Result := (Self and (Byte(1) shl Index)) <> 0;
end;

{ TShortIntHelper }

class function TShortIntHelper.Size: Integer;
begin
  Result := 1;
end;

class function TShortIntHelper.ToString(const AValue: ShortInt): string;
begin
  Result := IntToStr(AValue);
end;

class function TShortIntHelper.Parse(const S: string): ShortInt;
begin
  Result := ShortInt(HelperInt(S, MinValue, MaxValue));
end;

class function TShortIntHelper.TryParse(const S: string; out AValue: ShortInt): Boolean;
var
  V: Int64;
begin
  Result := TryStrToInt64(S, V) and (V >= MinValue) and (V <= MaxValue);
  if Result then
    AValue := ShortInt(V)
  else
    AValue := 0;
end;

function TShortIntHelper.ToString: string;
begin
  Result := IntToStr(Self);
end;

function TShortIntHelper.ToBoolean: Boolean;
begin
  Result := Self <> 0;
end;

function TShortIntHelper.ToHexString: string;
begin
  Result := HelperHex(Int64(Self), 2, 2);
end;

function TShortIntHelper.ToHexString(const MinDigits: Integer): string;
begin
  Result := HelperHex(Int64(Self), MinDigits, 2);
end;

function TShortIntHelper.ToSingle: Single;
begin
  Result := Self;
end;

function TShortIntHelper.ToDouble: Double;
begin
  Result := Self;
end;

function TShortIntHelper.ToExtended: Extended;
begin
  Result := Self;
end;

function TShortIntHelper.SetBit(const Index: Integer): ShortInt;
begin
  Self := ShortInt(Self or (ShortInt(1) shl Index));
  Result := Self;
end;

function TShortIntHelper.ClearBit(const Index: Integer): ShortInt;
begin
  Self := ShortInt(Self and not (ShortInt(1) shl Index));
  Result := Self;
end;

function TShortIntHelper.ToggleBit(const Index: Integer): ShortInt;
begin
  Self := ShortInt(Self xor (ShortInt(1) shl Index));
  Result := Self;
end;

function TShortIntHelper.TestBit(const Index: Integer): Boolean;
begin
  Result := (Self and (ShortInt(1) shl Index)) <> 0;
end;

{ TSmallIntHelper }

class function TSmallIntHelper.Size: Integer;
begin
  Result := 2;
end;

class function TSmallIntHelper.ToString(const AValue: SmallInt): string;
begin
  Result := IntToStr(AValue);
end;

class function TSmallIntHelper.Parse(const S: string): SmallInt;
begin
  Result := SmallInt(HelperInt(S, MinValue, MaxValue));
end;

class function TSmallIntHelper.TryParse(const S: string; out AValue: SmallInt): Boolean;
var
  V: Int64;
begin
  Result := TryStrToInt64(S, V) and (V >= MinValue) and (V <= MaxValue);
  if Result then
    AValue := SmallInt(V)
  else
    AValue := 0;
end;

function TSmallIntHelper.ToString: string;
begin
  Result := IntToStr(Self);
end;

function TSmallIntHelper.ToBoolean: Boolean;
begin
  Result := Self <> 0;
end;

function TSmallIntHelper.ToHexString: string;
begin
  Result := HelperHex(Int64(Self), 4, 4);
end;

function TSmallIntHelper.ToHexString(const MinDigits: Integer): string;
begin
  Result := HelperHex(Int64(Self), MinDigits, 4);
end;

function TSmallIntHelper.ToSingle: Single;
begin
  Result := Self;
end;

function TSmallIntHelper.ToDouble: Double;
begin
  Result := Self;
end;

function TSmallIntHelper.ToExtended: Extended;
begin
  Result := Self;
end;

function TSmallIntHelper.SetBit(const Index: Integer): SmallInt;
begin
  Self := SmallInt(Self or (SmallInt(1) shl Index));
  Result := Self;
end;

function TSmallIntHelper.ClearBit(const Index: Integer): SmallInt;
begin
  Self := SmallInt(Self and not (SmallInt(1) shl Index));
  Result := Self;
end;

function TSmallIntHelper.ToggleBit(const Index: Integer): SmallInt;
begin
  Self := SmallInt(Self xor (SmallInt(1) shl Index));
  Result := Self;
end;

function TSmallIntHelper.TestBit(const Index: Integer): Boolean;
begin
  Result := (Self and (SmallInt(1) shl Index)) <> 0;
end;

{ TWordHelper }

class function TWordHelper.Size: Integer;
begin
  Result := 2;
end;

class function TWordHelper.ToString(const AValue: Word): string;
begin
  Result := IntToStr(AValue);
end;

class function TWordHelper.Parse(const S: string): Word;
begin
  Result := Word(HelperInt(S, MinValue, MaxValue));
end;

class function TWordHelper.TryParse(const S: string; out AValue: Word): Boolean;
var
  V: Int64;
begin
  Result := TryStrToInt64(S, V) and (V >= MinValue) and (V <= MaxValue);
  if Result then
    AValue := Word(V)
  else
    AValue := 0;
end;

function TWordHelper.ToString: string;
begin
  Result := IntToStr(Self);
end;

function TWordHelper.ToBoolean: Boolean;
begin
  Result := Self <> 0;
end;

function TWordHelper.ToHexString: string;
begin
  Result := HelperHex(Int64(Self), 4, 4);
end;

function TWordHelper.ToHexString(const MinDigits: Integer): string;
begin
  Result := HelperHex(Int64(Self), MinDigits, 4);
end;

function TWordHelper.ToSingle: Single;
begin
  Result := Self;
end;

function TWordHelper.ToDouble: Double;
begin
  Result := Self;
end;

function TWordHelper.ToExtended: Extended;
begin
  Result := Self;
end;

function TWordHelper.SetBit(const Index: Integer): Word;
begin
  Self := Word(Self or (Word(1) shl Index));
  Result := Self;
end;

function TWordHelper.ClearBit(const Index: Integer): Word;
begin
  Self := Word(Self and not (Word(1) shl Index));
  Result := Self;
end;

function TWordHelper.ToggleBit(const Index: Integer): Word;
begin
  Self := Word(Self xor (Word(1) shl Index));
  Result := Self;
end;

function TWordHelper.TestBit(const Index: Integer): Boolean;
begin
  Result := (Self and (Word(1) shl Index)) <> 0;
end;

{ TIntegerHelper }

class function TIntegerHelper.Size: Integer;
begin
  Result := 4;
end;

class function TIntegerHelper.ToString(const AValue: Integer): string;
begin
  Result := IntToStr(AValue);
end;

class function TIntegerHelper.Parse(const S: string): Integer;
begin
  Result := Integer(HelperInt(S, MinValue, MaxValue));
end;

class function TIntegerHelper.TryParse(const S: string; out AValue: Integer): Boolean;
var
  V: Int64;
begin
  Result := TryStrToInt64(S, V) and (V >= MinValue) and (V <= MaxValue);
  if Result then
    AValue := Integer(V)
  else
    AValue := 0;
end;

function TIntegerHelper.ToString: string;
begin
  Result := IntToStr(Self);
end;

function TIntegerHelper.ToBoolean: Boolean;
begin
  Result := Self <> 0;
end;

function TIntegerHelper.ToHexString: string;
begin
  Result := HelperHex(Int64(Self), 8, 8);
end;

function TIntegerHelper.ToHexString(const MinDigits: Integer): string;
begin
  Result := HelperHex(Int64(Self), MinDigits, 8);
end;

function TIntegerHelper.ToSingle: Single;
begin
  Result := Self;
end;

function TIntegerHelper.ToDouble: Double;
begin
  Result := Self;
end;

function TIntegerHelper.ToExtended: Extended;
begin
  Result := Self;
end;

function TIntegerHelper.SetBit(const Index: Integer): Integer;
begin
  Self := Integer(Self or (Integer(1) shl Index));
  Result := Self;
end;

function TIntegerHelper.ClearBit(const Index: Integer): Integer;
begin
  Self := Integer(Self and not (Integer(1) shl Index));
  Result := Self;
end;

function TIntegerHelper.ToggleBit(const Index: Integer): Integer;
begin
  Self := Integer(Self xor (Integer(1) shl Index));
  Result := Self;
end;

function TIntegerHelper.TestBit(const Index: Integer): Boolean;
begin
  Result := (Self and (Integer(1) shl Index)) <> 0;
end;

{ TCardinalHelper }

class function TCardinalHelper.Size: Integer;
begin
  Result := 4;
end;

class function TCardinalHelper.ToString(const AValue: Cardinal): string;
begin
  Result := IntToStr(AValue);
end;

class function TCardinalHelper.Parse(const S: string): Cardinal;
begin
  Result := Cardinal(HelperInt(S, MinValue, MaxValue));
end;

class function TCardinalHelper.TryParse(const S: string; out AValue: Cardinal): Boolean;
var
  V: Int64;
begin
  Result := TryStrToInt64(S, V) and (V >= MinValue) and (V <= MaxValue);
  if Result then
    AValue := Cardinal(V)
  else
    AValue := 0;
end;

function TCardinalHelper.ToString: string;
begin
  Result := IntToStr(Self);
end;

function TCardinalHelper.ToBoolean: Boolean;
begin
  Result := Self <> 0;
end;

function TCardinalHelper.ToHexString: string;
begin
  Result := HelperHex(Int64(Self), 8, 8);
end;

function TCardinalHelper.ToHexString(const MinDigits: Integer): string;
begin
  Result := HelperHex(Int64(Self), MinDigits, 8);
end;

function TCardinalHelper.ToSingle: Single;
begin
  Result := Self;
end;

function TCardinalHelper.ToDouble: Double;
begin
  Result := Self;
end;

function TCardinalHelper.ToExtended: Extended;
begin
  Result := Self;
end;

function TCardinalHelper.SetBit(const Index: Integer): Cardinal;
begin
  Self := Cardinal(Self or (Cardinal(1) shl Index));
  Result := Self;
end;

function TCardinalHelper.ClearBit(const Index: Integer): Cardinal;
begin
  Self := Cardinal(Self and not (Cardinal(1) shl Index));
  Result := Self;
end;

function TCardinalHelper.ToggleBit(const Index: Integer): Cardinal;
begin
  Self := Cardinal(Self xor (Cardinal(1) shl Index));
  Result := Self;
end;

function TCardinalHelper.TestBit(const Index: Integer): Boolean;
begin
  Result := (Self and (Cardinal(1) shl Index)) <> 0;
end;

{ TInt64Helper }

class function TInt64Helper.Size: Integer;
begin
  Result := 8;
end;

class function TInt64Helper.ToString(const AValue: Int64): string;
begin
  Result := IntToStr(AValue);
end;

class function TInt64Helper.Parse(const S: string): Int64;
begin
  Result := StrToInt64(S);
end;

class function TInt64Helper.TryParse(const S: string; out AValue: Int64): Boolean;
begin
  Result := TryStrToInt64(S, AValue);
end;

function TInt64Helper.ToString: string;
begin
  Result := IntToStr(Self);
end;

function TInt64Helper.ToBoolean: Boolean;
begin
  Result := Self <> 0;
end;

function TInt64Helper.ToHexString: string;
begin
  Result := HelperHex(Int64(Self), 16, 16);
end;

function TInt64Helper.ToHexString(const MinDigits: Integer): string;
begin
  Result := HelperHex(Int64(Self), MinDigits, 16);
end;

function TInt64Helper.ToSingle: Single;
begin
  Result := Self;
end;

function TInt64Helper.ToDouble: Double;
begin
  Result := Self;
end;

function TInt64Helper.ToExtended: Extended;
begin
  Result := Self;
end;

function TInt64Helper.SetBit(const Index: Integer): Int64;
begin
  Self := Int64(Self or (Int64(1) shl Index));
  Result := Self;
end;

function TInt64Helper.ClearBit(const Index: Integer): Int64;
begin
  Self := Int64(Self and not (Int64(1) shl Index));
  Result := Self;
end;

function TInt64Helper.ToggleBit(const Index: Integer): Int64;
begin
  Self := Int64(Self xor (Int64(1) shl Index));
  Result := Self;
end;

function TInt64Helper.TestBit(const Index: Integer): Boolean;
begin
  Result := (Self and (Int64(1) shl Index)) <> 0;
end;

{ TQWordHelper }

class function TQWordHelper.Size: Integer;
begin
  Result := 8;
end;

class function TQWordHelper.ToString(const AValue: QWord): string;
begin
  Result := IntToStr(AValue);
end;

class function TQWordHelper.Parse(const S: string): QWord;
begin
  Result := StrToQWord(S);
end;

class function TQWordHelper.TryParse(const S: string; out AValue: QWord): Boolean;
begin
  Result := TryStrToQWord(S, AValue);
end;

function TQWordHelper.ToString: string;
begin
  Result := IntToStr(Self);
end;

function TQWordHelper.ToBoolean: Boolean;
begin
  Result := Self <> 0;
end;

function TQWordHelper.ToHexString: string;
begin
  Result := HelperHex(Int64(Self), 16, 16);
end;

function TQWordHelper.ToHexString(const MinDigits: Integer): string;
begin
  Result := HelperHex(Int64(Self), MinDigits, 16);
end;

function TQWordHelper.ToSingle: Single;
begin
  Result := Self;
end;

function TQWordHelper.ToDouble: Double;
begin
  Result := Self;
end;

function TQWordHelper.ToExtended: Extended;
begin
  Result := Self;
end;

function TQWordHelper.SetBit(const Index: Integer): QWord;
begin
  Self := QWord(Self or (QWord(1) shl Index));
  Result := Self;
end;

function TQWordHelper.ClearBit(const Index: Integer): QWord;
begin
  Self := QWord(Self and not (QWord(1) shl Index));
  Result := Self;
end;

function TQWordHelper.ToggleBit(const Index: Integer): QWord;
begin
  Self := QWord(Self xor (QWord(1) shl Index));
  Result := Self;
end;

function TQWordHelper.TestBit(const Index: Integer): Boolean;
begin
  Result := (Self and (QWord(1) shl Index)) <> 0;
end;

{ TSingleHelper }

class function TSingleHelper.Size: Integer;
begin
  Result := 4;
end;

class function TSingleHelper.ToString(const AValue: Single): string;
begin
  Result := FloatToStr(AValue);
end;

class function TSingleHelper.ToString(const AValue: Single; const AFormatSettings: TFormatSettings): string;
begin
  Result := FloatToStr(AValue, AFormatSettings);
end;

class function TSingleHelper.ToString(const AValue: Single; const AFormat: TFloatFormat; const APrecision, ADigits: Integer): string;
begin
  Result := FloatToStrF(AValue, AFormat, APrecision, ADigits);
end;

class function TSingleHelper.Parse(const S: string): Single;
begin
  Result := StrToFloat(S);
end;

class function TSingleHelper.Parse(const S: string; const AFormatSettings: TFormatSettings): Single;
begin
  Result := StrToFloat(S, AFormatSettings);
end;

class function TSingleHelper.TryParse(const S: string; out AValue: Single): Boolean;
var
  V: Double;
begin
  Result := TryStrToFloat(S, V);
  if Result then
    AValue := V
  else
    AValue := 0;
end;

class function TSingleHelper.TryParse(const S: string; out AValue: Single; const AFormatSettings: TFormatSettings): Boolean;
var
  V: Double;
begin
  Result := TryStrToFloat(S, V, AFormatSettings);
  if Result then
    AValue := V
  else
    AValue := 0;
end;

class function TSingleHelper.IsNan(const AValue: Single): Boolean;
begin
  Result := AValue <> AValue;
end;

class function TSingleHelper.IsInfinity(const AValue: Single): Boolean;
begin
  Result := (AValue > MaxValue) or (AValue < MinValue);
end;

class function TSingleHelper.IsNegativeInfinity(const AValue: Single): Boolean;
begin
  Result := AValue < MinValue;
end;

class function TSingleHelper.IsPositiveInfinity(const AValue: Single): Boolean;
begin
  Result := AValue > MaxValue;
end;

function TSingleHelper.ToString: string;
begin
  Result := FloatToStr(Self);
end;

function TSingleHelper.ToString(const AFormatSettings: TFormatSettings): string;
begin
  Result := FloatToStr(Self, AFormatSettings);
end;

function TSingleHelper.ToString(const AFormat: TFloatFormat; const APrecision, ADigits: Integer): string;
begin
  Result := FloatToStrF(Self, AFormat, APrecision, ADigits);
end;

function TSingleHelper.IsNan: Boolean;
begin
  Result := Self <> Self;
end;

function TSingleHelper.IsInfinity: Boolean;
begin
  Result := (Self > MaxValue) or (Self < MinValue);
end;

function TSingleHelper.IsNegativeInfinity: Boolean;
begin
  Result := Self < MinValue;
end;

function TSingleHelper.IsPositiveInfinity: Boolean;
begin
  Result := Self > MaxValue;
end;

{ TDoubleHelper }

class function TDoubleHelper.Size: Integer;
begin
  Result := 8;
end;

class function TDoubleHelper.ToString(const AValue: Double): string;
begin
  Result := FloatToStr(AValue);
end;

class function TDoubleHelper.ToString(const AValue: Double; const AFormatSettings: TFormatSettings): string;
begin
  Result := FloatToStr(AValue, AFormatSettings);
end;

class function TDoubleHelper.ToString(const AValue: Double; const AFormat: TFloatFormat; const APrecision, ADigits: Integer): string;
begin
  Result := FloatToStrF(AValue, AFormat, APrecision, ADigits);
end;

class function TDoubleHelper.Parse(const S: string): Double;
begin
  Result := StrToFloat(S);
end;

class function TDoubleHelper.Parse(const S: string; const AFormatSettings: TFormatSettings): Double;
begin
  Result := StrToFloat(S, AFormatSettings);
end;

class function TDoubleHelper.TryParse(const S: string; out AValue: Double): Boolean;
var
  V: Double;
begin
  Result := TryStrToFloat(S, V);
  if Result then
    AValue := V
  else
    AValue := 0;
end;

class function TDoubleHelper.TryParse(const S: string; out AValue: Double; const AFormatSettings: TFormatSettings): Boolean;
var
  V: Double;
begin
  Result := TryStrToFloat(S, V, AFormatSettings);
  if Result then
    AValue := V
  else
    AValue := 0;
end;

class function TDoubleHelper.IsNan(const AValue: Double): Boolean;
begin
  Result := AValue <> AValue;
end;

class function TDoubleHelper.IsInfinity(const AValue: Double): Boolean;
begin
  Result := (AValue > MaxValue) or (AValue < MinValue);
end;

class function TDoubleHelper.IsNegativeInfinity(const AValue: Double): Boolean;
begin
  Result := AValue < MinValue;
end;

class function TDoubleHelper.IsPositiveInfinity(const AValue: Double): Boolean;
begin
  Result := AValue > MaxValue;
end;

function TDoubleHelper.ToString: string;
begin
  Result := FloatToStr(Self);
end;

function TDoubleHelper.ToString(const AFormatSettings: TFormatSettings): string;
begin
  Result := FloatToStr(Self, AFormatSettings);
end;

function TDoubleHelper.ToString(const AFormat: TFloatFormat; const APrecision, ADigits: Integer): string;
begin
  Result := FloatToStrF(Self, AFormat, APrecision, ADigits);
end;

function TDoubleHelper.IsNan: Boolean;
begin
  Result := Self <> Self;
end;

function TDoubleHelper.IsInfinity: Boolean;
begin
  Result := (Self > MaxValue) or (Self < MinValue);
end;

function TDoubleHelper.IsNegativeInfinity: Boolean;
begin
  Result := Self < MinValue;
end;

function TDoubleHelper.IsPositiveInfinity: Boolean;
begin
  Result := Self > MaxValue;
end;

{ TBooleanHelper }

class function TBooleanHelper.Size: Integer;
begin
  Result := 1;
end;

class function TBooleanHelper.ToString(const AValue: Boolean; UseBoolStrs: TUseBoolStrs): string;
begin
  Result := BoolToStr(AValue, UseBoolStrs = TUseBoolStrs.True);
end;

class function TBooleanHelper.Parse(const S: string): Boolean;
begin
  Result := StrToBool(S);
end;

class function TBooleanHelper.TryToParse(const S: string; out AValue: Boolean): Boolean;
begin
  Result := TryStrToBool(S, AValue);
end;

function TBooleanHelper.ToString(UseBoolStrs: TUseBoolStrs): string;
begin
  Result := BoolToStr(Self, UseBoolStrs = TUseBoolStrs.True);
end;

function TBooleanHelper.ToInteger: Integer;
begin
  Result := Ord(Self);
end;

{ TGUIDHelper }

class function TGUIDHelper.Create(const S: string): TGUID;
begin
  Result := StringToGUID(S);
end;

class function TGUIDHelper.Create(A: Cardinal; B, C: Word; D, E, F, G, H, I, J, K: Byte): TGUID;
begin
  Result.D1 := A;
  Result.D2 := B;
  Result.D3 := C;
  Result.D4[0] := D;
  Result.D4[1] := E;
  Result.D4[2] := F;
  Result.D4[3] := G;
  Result.D4[4] := H;
  Result.D4[5] := I;
  Result.D4[6] := J;
  Result.D4[7] := K;
end;

class function TGUIDHelper.NewGuid: TGUID;
begin
  if CreateGUID(Result) <> 0 then
    RaiseLastOSError;
end;

class function TGUIDHelper.Empty: TGUID;
begin
  FillChar(Result, SizeOf(Result), 0);
end;

function TGUIDHelper.IsEmpty: Boolean;
begin
  Result := IsEqualGUID(Self, Empty);
end;

function TGUIDHelper.ToString: string;
begin
  Result := GUIDToString(Self);
end;
