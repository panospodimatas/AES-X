{ DB's parameters: TParam, TParams and the reading of SQL for :names }

{ --- a parameter --- }

constructor TParam.Create(ACollection: TCollection);
begin
  inherited Create(ACollection);
  FDataType := ftUnknown;
  FParamType := ptUnknown;
end;

constructor TParam.Create(AParams: TParams; AParamType: TParamType);
begin
  Create(AParams);
  FParamType := AParamType;
end;

function TParam.GetDataSet: TDataSet;
begin
  Result := nil;
  if Collection is TParams then
    Result := TParams(Collection).GetDataSet;
end;

function TParam.IsParamStored: Boolean;
begin
  Result := FBound;
end;

function TParam.GetDisplayName: string;
begin
  Result := FName;
  if Result = '' then
    Result := inherited GetDisplayName;
end;

function TParam.GetIsNull: Boolean;
begin
  Result := VarIsNull(FValue) or VarIsClear(FValue);
end;

procedure TParam.Clear;
begin
  FValue := Unassigned;
end;

function TParam.IsEqual(AValue: TParam): Boolean;
begin
  Result := (Name = AValue.Name) and (IsNull = AValue.IsNull) and (Bound = AValue.Bound) and
    (DataType = AValue.DataType) and (ParamType = AValue.ParamType) and
    (VarType(FValue) = VarType(AValue.FValue));
  if Result and not IsNull then
    if VarIsArray(FValue) then
      Result := StringOf(GetAsBytes) = StringOf(AValue.GetAsBytes)
    else
      Result := VarSameValue(FValue, AValue.FValue);
end;

{ values }

function TParam.GetAsBoolean: Boolean;
begin
  Result := not IsNull and Boolean(FValue);
end;

function TParam.GetAsBytes: TBytes;
begin
  if IsNull then
    Result := nil
  else if VarIsArray(FValue) then
    Result := FValue
  else
    Result := BytesOf(VarToStr(FValue));
end;

function TParam.GetAsCurrency: Currency;
begin
  Result := GetAsFloat;
end;

function TParam.GetAsDateTime: TDateTime;
begin
  Result := 0;
  if not IsNull then
    Result := VarToDateTime(FValue);
end;

function TParam.GetAsFloat: Double;
begin
  Result := 0;
  if not IsNull then
    Result := FValue;
end;

function TParam.GetAsInteger: LongInt;
begin
  Result := 0;
  if not IsNull then
    Result := FValue;
end;

function TParam.GetAsLargeInt: LargeInt;
begin
  Result := 0;
  if not IsNull then
    Result := FValue;
end;

function TParam.GetAsMemo: string;
begin
  Result := GetAsString;
end;

function TParam.GetAsString: string;
begin
  if IsNull then
    Result := ''
  else if VarIsArray(FValue) then
    Result := StringOf(GetAsBytes)
  else
    Result := FValue;
end;

function TParam.GetAsAnsiString: AnsiString;
begin
  Result := GetAsString;
end;

function TParam.GetAsUnicodeString: UnicodeString;
begin
  Result := GetAsString;
end;

function TParam.GetAsUTF8String: UTF8String;
begin
  Result := GetAsString;
end;

function TParam.GetAsWideString: WideString;
begin
  Result := GetAsString;
end;

function TParam.GetAsVariant: Variant;
begin
  if IsNull then
    Result := Null
  else
    Result := FValue;
end;

function TParam.GetAsFMTBCD: TBCD;
begin
  if IsNull then
    Result := NullBCD
  else
    Result := VarToBCD(FValue);
end;

procedure TParam.SetTyped(AType: TFieldType; const AValue: Variant);
begin
  FDataType := AType;
  FValue := AValue;
  FBound := True;
end;

procedure TParam.SetAsBCD(const AValue: Currency);
begin
  SetTyped(ftBCD, VarAsType(AValue, varCurrency));
end;

procedure TParam.SetAsBlob(const AValue: TBlobData);
begin
  SetTyped(ftBlob, AValue);
end;

procedure TParam.SetAsBoolean(AValue: Boolean);
begin
  SetTyped(ftBoolean, AValue);
end;

procedure TParam.SetAsBytes(const AValue: TBytes);
begin
  SetTyped(ftVarBytes, AValue);
end;

procedure TParam.SetAsCurrency(const AValue: Currency);
begin
  SetTyped(ftCurrency, VarAsType(AValue, varCurrency));
end;

procedure TParam.SetAsDate(const AValue: TDateTime);
begin
  SetTyped(ftDate, VarFromDateTime(AValue));
end;

procedure TParam.SetAsDateTime(const AValue: TDateTime);
begin
  SetTyped(ftDateTime, VarFromDateTime(AValue));
end;

procedure TParam.SetAsTime(const AValue: TDateTime);
begin
  SetTyped(ftTime, VarFromDateTime(AValue));
end;

procedure TParam.SetAsFloat(const AValue: Double);
begin
  SetTyped(ftFloat, AValue);
end;

procedure TParam.SetAsInteger(AValue: LongInt);
begin
  SetTyped(ftInteger, AValue);
end;

procedure TParam.SetAsLargeInt(AValue: LargeInt);
begin
  SetTyped(ftLargeint, AValue);
end;

procedure TParam.SetAsSmallInt(AValue: LongInt);
begin
  SetTyped(ftSmallint, AValue);
end;

procedure TParam.SetAsWord(AValue: LongInt);
begin
  SetTyped(ftWord, AValue);
end;

procedure TParam.SetAsMemo(const AValue: string);
begin
  SetTyped(ftMemo, AValue);
end;

procedure TParam.SetAsString(const AValue: string);
begin
  if FDataType = ftFixedChar then
    SetTyped(ftFixedChar, AValue)
  else
    SetTyped(ftString, AValue);
end;

procedure TParam.SetAsAnsiString(const AValue: AnsiString);
begin
  SetAsString(AValue);
end;

procedure TParam.SetAsUTF8String(const AValue: UTF8String);
begin
  SetAsString(AValue);
end;

procedure TParam.SetAsUnicodeString(const AValue: UnicodeString);
begin
  if FDataType = ftFixedWideChar then
    SetTyped(ftFixedWideChar, AValue)
  else
    SetTyped(ftWideString, AValue);
end;

procedure TParam.SetAsWideString(const AValue: WideString);
begin
  SetAsUnicodeString(AValue);
end;

procedure TParam.SetAsFMTBCD(const AValue: TBCD);
begin
  { as Free Pascal: not Bound by it }
  FDataType := ftFMTBcd;
  FValue := VarFmtBCDCreate(AValue);
end;

{ a parameter without a type gets the value's }
procedure TParam.SetAsVariant(const AValue: Variant);
begin
  FValue := AValue;
  FBound := not VarIsClear(AValue);
  if (FDataType <> ftUnknown) or IsNull then
    Exit;
  if VarIsFmtBCD(AValue) then
    FDataType := ftFMTBcd
  else if VarIsArray(AValue) then
  begin
    if VarType(AValue) and varTypeMask = varByte then
      FDataType := ftVarBytes;
  end
  else
    case VarType(AValue) of
      varBoolean: FDataType := ftBoolean;
      varSmallint, varShortInt, varByte: FDataType := ftSmallint;
      varWord, varInteger: FDataType := ftInteger;
      varInt64: FDataType := ftLargeint;
      varCurrency: FDataType := ftCurrency;
      varLongWord, varSingle, varDouble: FDataType := ftFloat;
      varDate: FDataType := ftDateTime;
      varString, varOleStr, varUString: FDataType := ftString;
    end;
end;

procedure TParam.SetText(const AValue: string);
begin
  Value := AValue;
end;

procedure TParam.SetDataType(AValue: TFieldType);
var
  Kind: Integer;
begin
  if FDataType = AValue then
    Exit;
  FDataType := AValue;
  Kind := FieldTypetoVariantMap[AValue];
  if Kind = varError then
    Clear
  else if not VarIsEmpty(FValue) then
    try
      FValue := VarAsType(FValue, Kind);
    except
      Clear;
    end;
end;

{ to and from others }

procedure TParam.AssignParam(Param: TParam);
begin
  if Param = nil then
  begin
    Clear;
    FDataType := ftUnknown;
    FParamType := ptUnknown;
    FName := '';
    FSize := 0;
    FPrecision := 0;
    FNumericScale := 0;
    Exit;
  end;
  FDataType := Param.FDataType;
  if Param.IsNull then
    Clear
  else
    FValue := Param.FValue;
  FBound := Param.FBound;
  FName := Param.FName;
  if FParamType = ptUnknown then
    FParamType := Param.FParamType;
  FSize := Param.FSize;
  FPrecision := Param.FPrecision;
  FNumericScale := Param.FNumericScale;
end;

procedure TParam.Assign(Source: TPersistent);
begin
  if Source is TParam then
    AssignParam(TParam(Source))
  else if Source is TField then
    AssignField(TField(Source))
  else if Source is TStrings then
    AsMemo := TStrings(Source).Text
  else
    inherited Assign(Source);
end;

procedure TParam.AssignTo(Dest: TPersistent);
begin
  if Dest is TField then
    AssignToField(TField(Dest))
  else
    inherited AssignTo(Dest);
end;

procedure TParam.AssignField(Field: TField);
begin
  if Field = nil then
  begin
    Clear;
    FName := '';
  end
  else
  begin
    AssignFieldValue(Field, Field.Value);
    FName := Field.FieldName;
  end;
end;

procedure TParam.AssignFieldValue(Field: TField; const AValue: Variant);
begin
  if Field = nil then
    Exit;
  FDataType := Field.DataType;
  if (FDataType = ftString) and TStringField(Field).FixedChar then
    FDataType := ftFixedChar
  else if (FDataType = ftWideString) and TStringField(Field).FixedChar then
    FDataType := ftFixedWideChar
  else if (FDataType = ftMemo) and (Field.Size > 255) then
    FDataType := ftString
  else if (FDataType = ftWideMemo) and (Field.Size > 255) then
    FDataType := ftWideString;
  if VarIsNull(AValue) then
    Clear
  else
    Value := AValue;
  FSize := Field.DataSize;
  FBound := True;
end;

procedure TParam.AssignToField(Field: TField);
begin
  if Field = nil then
    Exit;
  case FDataType of
    ftUnknown: DatabaseErrorFmt(SUnknownParamFieldType, [Name], DataSet);
    ftSmallint, ftWord, ftInteger, ftAutoInc: Field.AsInteger := AsInteger;
    ftCurrency: Field.AsCurrency := AsCurrency;
    ftFloat: Field.AsFloat := AsFloat;
    ftBoolean: Field.AsBoolean := AsBoolean;
    ftTime, ftDate, ftDateTime: Field.AsDateTime := AsDateTime;
    ftBytes, ftVarBytes: Field.AsVariant := Value;
    ftFMTBcd: Field.AsBCD := AsFMTBCD;
    ftWideString, ftFixedWideChar: Field.AsWideString := AsWideString;
    ftString, ftFixedChar, ftMemo, ftADT, ftBlob, ftGraphic..ftTypedBinary, ftOraBlob, ftOraClob:
      Field.AsString := AsString;
    ftCursor, ftArray, ftDataSet, ftReference: ;
  else
    DatabaseErrorFmt(SBadParamFieldType, [Name], DataSet);
  end;
end;

procedure TParam.AssignFromField(Field: TField);
begin
  if Field = nil then
    Exit;
  FDataType := Field.DataType;
  case FDataType of
    ftUnknown: DatabaseErrorFmt(SUnknownParamFieldType, [Name], DataSet);
    ftSmallint: AsSmallInt := Field.AsInteger;
    ftWord: AsWord := Field.AsInteger;
    ftInteger, ftAutoInc: AsInteger := Field.AsInteger;
    ftBCD, ftCurrency: AsCurrency := Field.AsCurrency;
    ftFloat: AsFloat := Field.AsFloat;
    ftBoolean: AsBoolean := Field.AsBoolean;
    ftTime, ftDate, ftDateTime: AsDateTime := Field.AsDateTime;
    ftBytes, ftVarBytes: Value := Field.AsVariant;
    ftFMTBcd: AsFMTBCD := Field.AsBCD;
    ftWideString, ftFixedWideChar: AsWideString := Field.AsWideString;
    ftString, ftFixedChar, ftMemo, ftADT, ftBlob, ftGraphic..ftTypedBinary, ftOraBlob, ftOraClob:
      AsString := Field.AsString;
    ftCursor, ftArray, ftDataSet, ftReference: ;
  else
    DatabaseErrorFmt(SBadParamFieldType, [Name], DataSet);
  end;
end;

{ in a buffer, as a record has them: dates and times are numbers }

function TParam.GetDataSize: Integer;
begin
  Result := 0;
  case FDataType of
    ftUnknown: DatabaseErrorFmt(SUnknownParamFieldType, [Name], DataSet);
    ftBoolean: Result := SizeOf(WordBool);
    ftInteger, ftAutoInc, ftTime, ftDate: Result := SizeOf(Integer);
    ftSmallint, ftWord: Result := SizeOf(Word);
    ftDateTime, ftCurrency, ftFloat: Result := SizeOf(Double);
    ftString, ftFixedChar, ftMemo, ftADT: Result := Length(AsString) + 1;
    ftBytes, ftVarBytes: Result := Length(AsBytes);
    ftBlob, ftGraphic..ftTypedBinary, ftOraClob, ftOraBlob: Result := Length(AsString);
    ftFMTBcd: Result := SizeOf(TBCD);
    ftCursor, ftArray, ftDataSet, ftReference: ;
  else
    DatabaseErrorFmt(SBadParamFieldType, [Name], DataSet);
  end;
end;

procedure TParam.GetData(Buffer: Pointer);
var
  S: string;
  W: PWideChar;
  L: Integer;
begin
  case FDataType of
    ftUnknown: DatabaseErrorFmt(SUnknownParamFieldType, [Name], DataSet);
    ftSmallint: PSmallInt(Buffer)^ := AsSmallInt;
    ftWord: PWord(Buffer)^ := AsWord;
    ftInteger, ftAutoInc: PInteger(Buffer)^ := AsInteger;
    ftCurrency, ftFloat: PDouble(Buffer)^ := AsFloat;
    ftBoolean: PWordBool(Buffer)^ := AsBoolean;
    ftTime: PInteger(Buffer)^ := DateTimeToTimeStamp(AsTime).Time;
    ftDate: PInteger(Buffer)^ := DateTimeToTimeStamp(AsTime).Date;
    ftDateTime: PDouble(Buffer)^ := TimeStampToMSecs(DateTimeToTimeStamp(AsDateTime));
    ftFMTBcd: PBCD(Buffer)^ := AsFMTBCD;
    ftString, ftFixedChar, ftMemo, ftADT:
      begin
        S := AsString;
        Move(PChar(S)^, Buffer^, Length(S) + 1);
      end;
    ftWideString, ftWideMemo:
      begin
        W := PWideChar(AsWideString);
        L := 0;
        while Ord(W[L]) <> 0 do
          Inc(L);
        Move(W^, Buffer^, (L + 1) * SizeOf(WideChar));
      end;
    ftBytes, ftVarBytes, ftBlob, ftGraphic..ftTypedBinary, ftOraBlob, ftOraClob:
      begin
        S := AsString;
        Move(PChar(S)^, Buffer^, Length(S));
      end;
    ftCursor, ftArray, ftDataSet, ftReference: ;
  else
    DatabaseErrorFmt(SBadParamFieldType, [Name], DataSet);
  end;
end;

procedure TParam.SetData(Buffer: Pointer);
var
  Stamp: TTimeStamp;
begin
  case FDataType of
    ftUnknown: DatabaseErrorFmt(SUnknownParamFieldType, [Name], DataSet);
    ftSmallint: AsSmallInt := PSmallInt(Buffer)^;
    ftWord: AsWord := PWord(Buffer)^;
    ftInteger, ftAutoInc: AsInteger := PInteger(Buffer)^;
    ftCurrency: AsCurrency := PDouble(Buffer)^;
    ftFloat: AsFloat := PDouble(Buffer)^;
    ftBoolean: AsBoolean := PWordBool(Buffer)^;
    ftString, ftFixedChar: AsString := string(PChar(Buffer));
    ftMemo: AsMemo := string(PChar(Buffer));
    ftTime:
      begin
        Stamp.Time := PInteger(Buffer)^;
        Stamp.Date := DateDelta;
        AsTime := TimeStampToDateTime(Stamp);
      end;
    ftDate:
      begin
        Stamp.Time := 0;
        Stamp.Date := PInteger(Buffer)^;
        AsDate := TimeStampToDateTime(Stamp);
      end;
    ftDateTime: AsDateTime := TimeStampToDateTime(MSecsToTimeStamp(Trunc(PDouble(Buffer)^)));
    ftCursor: FValue := 0;
    ftBlob, ftGraphic..ftTypedBinary, ftOraBlob, ftOraClob: SetBlobData(Buffer, StrLen(PChar(Buffer)));
    ftFMTBcd: AsFMTBCD := PBCD(Buffer)^;
  else
    DatabaseErrorFmt(SBadParamFieldType, [Name], DataSet);
  end;
end;

procedure TParam.SetBlobData(Buffer: Pointer; ASize: Integer);
var
  Data: TBlobData;
begin
  SetLength(Data, ASize);
  if ASize > 0 then
    Move(Buffer^, Data[0], ASize);
  AsBlob := Data;
end;

procedure TParam.LoadFromStream(Stream: TStream; BlobType: TBlobType);
var
  Data: string;
begin
  Stream.Position := 0;
  SetLength(Data, Stream.Size);
  if Data <> '' then
    Stream.ReadBuffer(Data[1], Length(Data));
  SetTyped(TFieldType(BlobType), Data);
end;

procedure TParam.LoadFromFile(const FileName: string; BlobType: TBlobType);
var
  S: TFileStream;
begin
  S := TFileStream.Create(FileName, fmOpenRead or fmShareDenyWrite);
  try
    LoadFromStream(S, BlobType);
  finally
    S.Free;
  end;
end;

{ --- the parameters --- }

constructor TParamsEnumerator.Create(AParams: TParams);
begin
  inherited Create;
  FParams := AParams;
  FPosition := -1;
end;

function TParamsEnumerator.GetCurrent: TParam;
begin
  Result := FParams[FPosition];
end;

function TParamsEnumerator.MoveNext: Boolean;
begin
  Inc(FPosition);
  Result := FPosition < FParams.Count;
end;

constructor TParams.Create(AOwner: TPersistent; AItemClass: TCollectionItemClass);
begin
  inherited Create(AItemClass);
  FOwner := AOwner;
end;

constructor TParams.Create(AOwner: TPersistent);
begin
  Create(AOwner, ParamClass);
end;

constructor TParams.Create;
begin
  Create(nil, ParamClass);
end;

class function TParams.ParamClass: TParamClass;
begin
  Result := TParam;
end;

function TParams.GetOwner: TPersistent;
begin
  Result := FOwner;
end;

function TParams.GetDataSet: TDataSet;
begin
  Result := nil;
  if FOwner is TDataSet then
    Result := TDataSet(FOwner);
end;

procedure TParams.AssignTo(Dest: TPersistent);
begin
  if Dest is TParams then
    TParams(Dest).Assign(Self)
  else
    inherited AssignTo(Dest);
end;

function TParams.GetItem(Index: Integer): TParam;
begin
  Result := TParam(inherited GetItem(Index));
end;

procedure TParams.SetItem(Index: Integer; Value: TParam);
begin
  inherited SetItem(Index, Value);
end;

function TParams.GetParamValue(const ParamName: string): Variant;
begin
  Result := ParamByName(ParamName).Value;
end;

procedure TParams.SetParamValue(const ParamName: string; const Value: Variant);
begin
  ParamByName(ParamName).Value := Value;
end;

procedure TParams.AddParam(Value: TParam);
begin
  Value.Collection := Self;
end;

procedure TParams.RemoveParam(Value: TParam);
begin
  Value.Collection := nil;
end;

function TParams.CreateParam(FldType: TFieldType; const ParamName: string; ParamType: TParamType): TParam;
begin
  Result := TParam(Add);
  Result.FName := ParamName;
  Result.DataType := FldType;
  Result.FParamType := ParamType;
end;

function TParams.FindParam(const Value: string): TParam;
var
  I: Integer;
begin
  for I := Count - 1 downto 0 do
  begin
    Result := Items[I];
    if SameText(Value, Result.FName) then
      Exit;
  end;
  Result := nil;
end;

function TParams.ParamByName(const Value: string): TParam;
begin
  Result := FindParam(Value);
  if Result = nil then
    DatabaseErrorFmt(SParameterNotFound, [Value], DataSet);
end;

procedure TParams.GetParamList(List: TList; const ParamNames: string);
var
  P: Integer;
begin
  if List = nil then
    Exit;
  P := 1;
  while P <= Length(ParamNames) do
    List.Add(ParamByName(ExtractFieldName(ParamNames, P)));
end;

procedure TParams.AssignValues(Value: TParams);
var
  I: Integer;
  P: TParam;
begin
  for I := 0 to Value.Count - 1 do
  begin
    P := FindParam(Value[I].FName);
    if P <> nil then
      P.Assign(Value[I]);
  end;
end;

procedure TParams.CopyParamValuesFromDataset(ADataset: TDataSet; CopyBound: Boolean);
var
  I: Integer;
begin
  if ADataset = nil then
    Exit;
  for I := 0 to Count - 1 do
    if CopyBound or not Items[I].FBound then
    begin
      Items[I].AssignField(ADataset.FieldByName(Items[I].FName));
      Items[I].FBound := CopyBound;
    end;
end;

function TParams.IsEqual(Value: TParams): Boolean;
var
  I: Integer;
begin
  Result := Count = Value.Count;
  if Result then
    for I := 0 to Count - 1 do
      if not Items[I].IsEqual(Value[I]) then
        Exit(False);
end;

function TParams.GetEnumerator: TParamsEnumerator;
begin
  Result := TParamsEnumerator.Create(Self);
end;

{ --- reading SQL --- }

{ P after a quoted text that it is at }
procedure SkipQuoted(var P: PChar; EscapeSlash, EscapeRepeat: Boolean);
var
  Quote: Char;
begin
  Quote := P^;
  Inc(P);
  while P^ <> #0 do
  begin
    if EscapeSlash and (P^ = '\') and (P[1] <> #0) then
      Inc(P)
    else if P^ = Quote then
    begin
      if not EscapeRepeat or (P[1] <> Quote) then
      begin
        Inc(P);
        Exit;
      end;
      Inc(P);
    end;
    Inc(P);
  end;
end;

{ Past the quoted text or the comment at P; False when there is neither, P then past a - or / }
function SkipComments(var P: PChar; EscapeSlash, EscapeRepeat: Boolean): Boolean;
begin
  Result := False;
  case P^ of
    '''', '"', '`':
      begin
        SkipQuoted(P, EscapeSlash, EscapeRepeat);
        Result := True;
      end;
    '-':
      begin
        Inc(P);
        if P^ <> '-' then
          Exit;
        while not (P^ in [#0, #10, #13]) do
          Inc(P);
        while P^ in [#10, #13] do
          Inc(P);
        Result := True;
      end;
    '/':
      begin
        Inc(P);
        if P^ <> '*' then
          Exit;
        Inc(P);
        while (P^ <> #0) and not ((P^ = '*') and (P[1] = '/')) do
          Inc(P);
        if P^ <> #0 then
          Inc(P, 2);
        Result := True;
      end;
  end;
end;

{ At a parameter's sign: its name, P past it; False for ::, := and a sign before a space }
function ReadParamName(var P: PChar; Options: TSQLParseOptions; out ParamName: string): Boolean;
const
  Ends = SQLDelimiterCharacters + [#0, '=', '+', '-', '*', '\', '/', '[', ']', '|', '<', '>'];
var
  Start: PChar;
  Sign: Char;
begin
  Result := True;
  ParamName := '';
  Sign := P^;
  Inc(P);
  if Sign = '?' then
    Exit;
  if P^ in [':', '=', ' '] then
  begin
    Inc(P);
    Exit(False);
  end;
  Start := P;
  if P^ = '"' then
  begin
    SkipQuoted(P, spoEscapeSlash in Options, spoEscapeRepeat in Options);
    ParamName := Copy(string(Start), 2, P - Start - 2);
  end
  else
  begin
    { (:n::int is a parameter and PostgreSQL's cast) }
    while not (P^ in Ends) and not ((P^ = ':') and (P[1] = ':')) do
      Inc(P);
    ParamName := Copy(string(Start), 1, P - Start);
  end;
end;

{ PostgreSQL's text between $$ and $$, or $name$ and $name$: P past it. Not one: False, and P is where it was }
function SkipDollars(var P: PChar): Boolean;
var
  Q: PChar;
  Tag: string;
begin
  Result := False;
  Q := P + 1;
  while (Q^ in ['A'..'Z', 'a'..'z', '_', #128..#255]) or ((Q > P + 1) and (Q^ in ['0'..'9'])) do
    Inc(Q);
  if Q^ <> '$' then
    Exit;
  Tag := Copy(string(P), 1, Q - P + 1);
  Q := StrPos(Q + 1, PChar(Tag));
  if Q = nil then
    Exit;
  P := Q + Length(Tag);
  Result := True;
end;

function TParams.CreateParseOpts(DoCreate, EscapeSlash, EscapeRepeat: Boolean): TSQLParseOptions;
begin
  Result := [];
  if DoCreate then
    Include(Result, spoCreate);
  if EscapeSlash then
    Include(Result, spoEscapeSlash);
  if EscapeRepeat then
    Include(Result, spoEscapeRepeat);
end;

function TParams.DoParseSQL(SQL: string; Options: TSQLParseOptions; ParameterStyle: TParamStyle;
  out ParamBinding: TParamBinding; MacroChar: Char; out ReplaceString: string): string;
var
  P, Copied, Sign: PChar;
  ParamName: string;
  Signs: TSysCharSet;
  Param: TParam;
  Found, Unnamed, ParamIndex: Integer;
begin
  if spoCreate in Options then
    Clear;
  ParamBinding := nil;
  Result := '';
  Found := 0;
  Unnamed := 0;
  { $1, or $$1 and longer where SQL has that already }
  ReplaceString := '$';
  if ParameterStyle = psSimulated then
    while Pos(ReplaceString, SQL) > 0 do
      ReplaceString := ReplaceString + '$';
  Signs := [':', '?'];
  if spoUseMacro in Options then
    Signs := [MacroChar];
  P := PChar(SQL);
  Copied := P;
  repeat
    while SkipComments(P, spoEscapeSlash in Options, spoEscapeRepeat in Options) do
      ;
    if P^ = #0 then
      Break;
    { (within a name, as RDB$DATABASE, it is a letter) }
    if (P^ = '$') and ((P = PChar(SQL)) or not ((P - 1)^ in ['A'..'Z', 'a'..'z', '0'..'9', '_', '$', #128..#255]))
      and SkipDollars(P) then
      Continue;
    if not (P^ in Signs) then
    begin
      Inc(P);
      Continue;
    end;
    Sign := P;
    if not ReadParamName(P, Options, ParamName) then
      Continue;
    if spoCreate in Options then
    begin
      Param := FindParam(ParamName);
      if Param = nil then
        Param := CreateParam(ftUnknown, ParamName, ptInput);
      ParamIndex := Param.Index;
    end
    else if ParamName <> '' then
      ParamIndex := ParamByName(ParamName).Index
    else
    begin
      ParamIndex := Unnamed;
      Inc(Unnamed);
    end;
    Inc(Found);
    SetLength(ParamBinding, Found);
    ParamBinding[Found - 1] := ParamIndex;
    Result := Result + Copy(SQL, Copied - PChar(SQL) + 1, Sign - Copied);
    if ParameterStyle = psInterbase then
      Result := Result + '?'
    else
      Result := Result + ReplaceString + IntToStr(ParamIndex + 1);
    Copied := P;
  until False;
  Result := Result + string(Copied);
end;

function TParams.ParseSQL(SQL: string; DoCreate: Boolean): string;
var
  Binding: TParamBinding;
  S: string;
begin
  Result := DoParseSQL(SQL, CreateParseOpts(DoCreate, True, True), psInterbase, Binding, ' ', S);
end;

function TParams.ParseSQL(SQL: string; DoCreate, EscapeSlash, EscapeRepeat: Boolean;
  ParameterStyle: TParamStyle): string;
var
  Binding: TParamBinding;
  S: string;
begin
  Result := DoParseSQL(SQL, CreateParseOpts(DoCreate, EscapeSlash, EscapeRepeat), ParameterStyle, Binding,
    ' ', S);
end;

function TParams.ParseSQL(SQL: string; DoCreate, EscapeSlash, EscapeRepeat: Boolean;
  ParameterStyle: TParamStyle; out ParamBinding: TParamBinding): string;
var
  S: string;
begin
  Result := DoParseSQL(SQL, CreateParseOpts(DoCreate, EscapeSlash, EscapeRepeat), ParameterStyle,
    ParamBinding, ' ', S);
end;

function TParams.ParseSQL(SQL: string; DoCreate, EscapeSlash, EscapeRepeat: Boolean;
  ParameterStyle: TParamStyle; out ParamBinding: TParamBinding; out ReplaceString: string): string;
begin
  Result := DoParseSQL(SQL, CreateParseOpts(DoCreate, EscapeSlash, EscapeRepeat), ParameterStyle,
    ParamBinding, ' ', ReplaceString);
end;

function TParams.ParseSQL(SQL: string; Options: TSQLParseOptions; ParameterStyle: TParamStyle;
  out ParamBinding: TParamBinding; MacroChar: Char; out ReplaceString: string): string;
begin
  Result := DoParseSQL(SQL, Options, ParameterStyle, ParamBinding, MacroChar, ReplaceString);
end;
