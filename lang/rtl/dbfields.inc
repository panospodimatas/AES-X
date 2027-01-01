{ DB's fields: TFieldDef, TFieldDefs, TIndexDefs, TFields, TField and its descendants }

{ --- names of definitions --- }

function TNamedItem.GetDisplayName: string;
begin
  Result := FName;
end;

procedure TNamedItem.SetDisplayName(const AValue: string);
var
  Other: Integer;
begin
  if FName = AValue then
    Exit;
  if (AValue <> '') and (Collection is TFieldDefs) then
  begin
    Other := TDefCollection(Collection).IndexOf(AValue);
    if (Other >= 0) and (Other <> Index) then
      DatabaseErrorFmt(SDuplicateName, [AValue, Collection.ClassName]);
  end;
  FName := AValue;
  inherited SetDisplayName(AValue);
end;

constructor TDefCollection.Create(ADataset: TDataSet; AOwner: TPersistent; AClass: TCollectionItemClass);
begin
  inherited Create(AOwner, AClass);
  FDataSet := ADataset;
end;

procedure TDefCollection.SetItemName(AItem: TCollectionItem);
var
  Start: string;
begin
  if (AItem as TNamedItem).Name <> '' then
    inherited SetItemName(AItem)
  else
  begin
    Start := '';
    if FDataSet <> nil then
      Start := FDataSet.Name;
    TNamedItem(AItem).Name := Start + Copy(ClassName, 2, 5) + IntToStr(AItem.ID + 1);
  end;
end;

function TDefCollection.IndexOf(const AName: string): LongInt;
begin
  for Result := 0 to Count - 1 do
    if AnsiSameText(TNamedItem(inherited Items[Result]).Name, AName) then
      Exit;
  Result := -1;
end;

procedure TDefCollection.SetDataSet(ADataSet: TDataSet);
begin
  FDataSet := ADataSet;
end;

function TDefCollection.Find(const AName: string): TNamedItem;
var
  I: Integer;
begin
  Result := nil;
  I := IndexOf(AName);
  if I >= 0 then
    Result := TNamedItem(inherited Items[I]);
end;

procedure TDefCollection.GetItemNames(List: TStrings);
var
  I: Integer;
begin
  for I := 0 to Count - 1 do
    List.Add(TNamedItem(inherited Items[I]).Name);
end;

{ --- field definitions --- }

constructor TFieldDef.Create(ACollection: TCollection);
begin
  inherited Create(ACollection);
  FFieldNo := Index + 1;
end;

constructor TFieldDef.Create(AOwner: TFieldDefs; const AName: string; ADataType: TFieldType; ASize: Integer;
  ARequired: Boolean; AFieldNo: LongInt; ACodePage: TSystemCodePage = CP_ACP);
begin
  inherited Create(AOwner);
  Name := AName;
  FDataType := ADataType;
  FSize := ASize;
  FPrecision := -1;
  FRequired := ARequired;
  FFieldNo := AFieldNo;
  if ADataType in [ftString, ftFixedChar, ftMemo] then
    FCodePage := ACodePage
  else if ADataType in [ftWideString, ftFixedWideChar, ftWideMemo] then
    FCodePage := CP_UTF16;
end;

destructor TFieldDef.Destroy;
begin
  inherited Destroy;
end;

procedure TFieldDef.Assign(APersistent: TPersistent);
var
  Def: TFieldDef;
begin
  if not (APersistent is TFieldDef) then
  begin
    inherited Assign(APersistent);
    Exit;
  end;
  Def := TFieldDef(APersistent);
  Collection.BeginUpdate;
  try
    Name := Def.Name;
    FDataType := Def.FDataType;
    FSize := Def.FSize;
    FPrecision := Def.FPrecision;
    FRequired := Def.FRequired;
    FCodePage := Def.FCodePage;
    Changed(False);
  finally
    Collection.EndUpdate;
  end;
end;

function TFieldDef.GetFieldClass: TFieldClass;
begin
  Result := nil;
  if (Collection is TFieldDefs) and (TFieldDefs(Collection).DataSet <> nil) then
    Result := TFieldDefs(Collection).DataSet.GetFieldClass(FDataType);
end;

function TFieldDef.GetCharSize: Word;
begin
  case FDataType of
    ftGuid: Result := 1;
    ftString, ftFixedChar: Result := 1 + 3 * Ord(FCodePage = CP_UTF8);
    ftWideString, ftFixedWideChar: Result := 2;
  else
    Result := 0;
  end;
end;

function TFieldDef.CreateField(AOwner: TComponent): TField;
var
  AClass: TFieldClass;
begin
  AClass := GetFieldClass;
  if AClass = nil then
    DatabaseErrorFmt(SUnknownFieldType, [FName]);
  Result := AClass.Create(AOwner);
  try
    Result.FFieldDef := Self;
    Result.Size := FSize;
    Result.FRequired := FRequired;
    Result.FFieldName := FName;
    Result.FDisplayLabel := DisplayName;
    Result.FFieldNo := FFieldNo;
    Result.SetFieldType(FDataType);
    Result.FReadOnly := faReadOnly in FAttributes;
    Result.DataSet := TFieldDefs(Collection).DataSet;
    if Result is TStringField then
      TStringField(Result).FCodePage := FCodePage
    else if Result is TMemoField then
      TMemoField(Result).FCodePage := FCodePage
    else if Result is TFloatField then
      TFloatField(Result).Precision := FPrecision
    else if Result is TBCDField then
      TBCDField(Result).Precision := FPrecision
    else if Result is TFMTBCDField then
      TFMTBCDField(Result).Precision := FPrecision;
  except
    Result.Free;
    raise;
  end;
end;

procedure TFieldDef.SetAttributes(AValue: TFieldAttributes);
begin
  FAttributes := AValue;
  Changed(False);
end;

procedure TFieldDef.SetDataType(AValue: TFieldType);
begin
  FDataType := AValue;
  Changed(False);
end;

procedure TFieldDef.SetPrecision(const AValue: LongInt);
begin
  FPrecision := AValue;
  Changed(False);
end;

procedure TFieldDef.SetRequired(const AValue: Boolean);
begin
  FRequired := AValue;
  Changed(False);
end;

procedure TFieldDef.SetSize(const AValue: Integer);
begin
  FSize := AValue;
  Changed(False);
end;

constructor TFieldDefs.Create(ADataSet: TDataSet);
begin
  inherited Create(ADataSet, nil, FieldDefClass);
end;

class function TFieldDefs.FieldDefClass: TFieldDefClass;
begin
  Result := TFieldDef;
end;

function TFieldDefs.GetItem(Index: LongInt): TFieldDef;
begin
  Result := TFieldDef(inherited Items[Index]);
end;

procedure TFieldDefs.SetItem(Index: LongInt; const AValue: TFieldDef);
begin
  inherited Items[Index] := AValue;
end;

function TFieldDefs.Add(const AName: string; ADataType: TFieldType; ASize, APrecision: Integer; ARequired,
  AReadOnly: Boolean; AFieldNo: Integer; ACodePage: TSystemCodePage): TFieldDef;
begin
  Result := FieldDefClass.Create(Self, MakeNameUnique(AName), ADataType, ASize, ARequired, AFieldNo, ACodePage);
  if ADataType in [ftBCD, ftFMTBcd] then
    Result.FPrecision := APrecision;
  if AReadOnly then
    Include(Result.FAttributes, faReadOnly);
end;

function TFieldDefs.Add(const AName: string; ADataType: TFieldType; ASize: Word; ARequired: Boolean;
  AFieldNo: Integer): TFieldDef;
begin
  Result := FieldDefClass.Create(Self, AName, ADataType, ASize, ARequired, AFieldNo);
end;

procedure TFieldDefs.Add(const AName: string; ADataType: TFieldType; ASize: Word; ARequired: Boolean);
begin
  if AName = '' then
    DatabaseError(SNeedFieldName);
  BeginUpdate;
  try
    Add(AName, ADataType, ASize, ARequired, Count + 1);
  finally
    EndUpdate;
  end;
end;

procedure TFieldDefs.Add(const AName: string; ADataType: TFieldType; ASize: Word);
begin
  Add(AName, ADataType, ASize, False);
end;

procedure TFieldDefs.Add(const AName: string; ADataType: TFieldType);
begin
  Add(AName, ADataType, 0, False);
end;

function TFieldDefs.AddFieldDef: TFieldDef;
begin
  Result := FieldDefClass.Create(Self, '', ftUnknown, 0, False, Count + 1);
end;

procedure TFieldDefs.Assign(FieldDefs: TFieldDefs);
var
  I: Integer;
  Def: TFieldDef;
begin
  Clear;
  for I := 0 to FieldDefs.Count - 1 do
  begin
    Def := FieldDefs[I];
    Add(Def.Name, Def.DataType, Def.Size, Def.Required);
  end;
end;

function TFieldDefs.Find(const AName: string): TFieldDef;
begin
  Result := TFieldDef(inherited Find(AName));
  if Result = nil then
    DatabaseErrorFmt(SFieldNotFound, [AName], FDataSet);
end;

procedure TFieldDefs.Update;
begin
  if Updated then
    Exit;
  if FDataSet <> nil then
    FDataSet.InitFieldDefs;
  Updated := True;
end;

function TFieldDefs.MakeNameUnique(const AName: string): string;
var
  N: Integer;
begin
  Result := AName;
  N := 0;
  while IndexOf(Result) >= 0 do
  begin
    Inc(N);
    Result := AName + '_' + IntToStr(N);
  end;
end;

{ --- index definitions and constraints --- }

constructor TIndexDef.Create(Owner: TIndexDefs; const AName, TheFields: string; TheOptions: TIndexOptions);
begin
  FName := AName;
  inherited Create(Owner);
  FFields := TheFields;
  FOptions := TheOptions;
end;

procedure TIndexDef.Assign(Source: TPersistent);
var
  Def: TIndexDef;
begin
  if not (Source is TIndexDef) then
  begin
    inherited Assign(Source);
    Exit;
  end;
  Def := TIndexDef(Source);
  FName := Def.FName;
  FFields := Def.FFields;
  FOptions := Def.FOptions;
  FCaseInsFields := Def.FCaseInsFields;
  FDescFields := Def.FDescFields;
  FSource := Def.FSource;
  FExpression := Def.FExpression;
end;

function TIndexDef.GetExpression: string;
begin
  Result := FExpression;
end;

procedure TIndexDef.SetExpression(const AValue: string);
begin
  FExpression := AValue;
end;

procedure TIndexDef.SetCaseInsFields(const AValue: string);
begin
  if (AValue <> '') and (AValue <> FCaseInsFields) then
    Include(FOptions, ixCaseInsensitive);
  FCaseInsFields := AValue;
end;

procedure TIndexDef.SetDescFields(const AValue: string);
begin
  if (AValue <> '') and (AValue <> FDescFields) then
    Include(FOptions, ixDescending);
  FDescFields := AValue;
end;

constructor TIndexDefs.Create(ADataSet: TDataSet);
begin
  inherited Create(ADataSet, nil, TIndexDef);
end;

function TIndexDefs.GetItem(Index: Integer): TIndexDef;
begin
  Result := (inherited GetItem(Index)) as TIndexDef;
end;

procedure TIndexDefs.SetItem(Index: Integer; Value: TIndexDef);
begin
  inherited SetItem(Index, Value);
end;

function TIndexDefs.AddIndexDef: TIndexDef;
begin
  Result := (inherited Add) as TIndexDef;
end;

procedure TIndexDefs.Add(const Name, Fields: string; Options: TIndexOptions);
var
  Def: TIndexDef;
begin
  Def := AddIndexDef;
  Def.Name := Name;
  Def.Fields := Fields;
  Def.Options := Options;
end;

function TIndexDefs.Find(const IndexName: string): TIndexDef;
begin
  Result := TIndexDef(inherited Find(IndexName));
  if Result = nil then
    DatabaseErrorFmt(SIndexNotFound, [IndexName], FDataSet);
end;

function TIndexDefs.FindIndexForFields(const Fields: string): TIndexDef;
begin
  Result := GetIndexForFields(Fields, False);
end;

{ The index of just these fields or, else, the shortest that starts with them }
function TIndexDefs.GetIndexForFields(const Fields: string; CaseInsensitive: Boolean): TIndexDef;
var
  I: Integer;
  Def: TIndexDef;
begin
  Result := nil;
  for I := 0 to Count - 1 do
  begin
    Def := Items[I];
    if AnsiSameText(Fields, Def.FFields) and (Def.FOptions * [ixDescending, ixExpression] = []) and
      (not CaseInsensitive or (ixCaseInsensitive in Def.FOptions)) then
      Exit(Def);
    if AnsiSameText(Fields + ';', Copy(Def.FFields + ';', 1, Length(Fields) + 1)) and
      ((Result = nil) or (Length(Result.FFields) > Length(Def.FFields))) then
      Result := Def;
  end;
end;

procedure TIndexDefs.Update;
begin
  if Updated or (FDataSet = nil) then
    Exit;
  FDataSet.UpdateIndexDefs;
  Updated := True;
end;

procedure TCheckConstraint.Assign(Source: TPersistent);
begin
  if Source is TCheckConstraint then
  begin
    FCustomConstraint := TCheckConstraint(Source).FCustomConstraint;
    FErrorMessage := TCheckConstraint(Source).FErrorMessage;
    FFromDictionary := TCheckConstraint(Source).FFromDictionary;
    FImportedConstraint := TCheckConstraint(Source).FImportedConstraint;
  end
  else
    inherited Assign(Source);
end;

constructor TCheckConstraints.Create(AOwner: TPersistent);
begin
  inherited Create(TCheckConstraint);
  FOwner := AOwner;
end;

function TCheckConstraints.GetOwner: TPersistent;
begin
  Result := FOwner;
end;

function TCheckConstraints.GetItem(Index: LongInt): TCheckConstraint;
begin
  Result := TCheckConstraint(inherited GetItem(Index));
end;

procedure TCheckConstraints.SetItem(Index: LongInt; Value: TCheckConstraint);
begin
  inherited SetItem(Index, Value);
end;

function TCheckConstraints.Add: TCheckConstraint;
begin
  Result := TCheckConstraint(inherited Add);
end;

{ --- a lookup field's list --- }

constructor TLookupList.Create;
begin
  inherited Create;
  FList := TFPList.Create;
end;

destructor TLookupList.Destroy;
begin
  Clear;
  FList.Free;
  inherited Destroy;
end;

procedure TLookupList.Add(const AKey, AValue: Variant);
var
  Rec: PLookupListRec;
begin
  New(Rec);
  Rec^.Key := AKey;
  Rec^.Value := AValue;
  FList.Add(Rec);
end;

procedure TLookupList.Clear;
var
  I: Integer;
begin
  for I := 0 to FList.Count - 1 do
    Dispose(PLookupListRec(FList[I]));
  FList.Clear;
end;

function TLookupList.FirstKeyByValue(const AValue: Variant): Variant;
var
  I: Integer;
begin
  for I := 0 to FList.Count - 1 do
    if VarSameValue(PLookupListRec(FList[I])^.Value, AValue) then
      Exit(PLookupListRec(FList[I])^.Key);
  Result := Null;
end;

{ Two keys of one field or, as arrays, of more }
function SameKey(const A, B: Variant): Boolean;
var
  I: Integer;
begin
  if VarIsArray(A) <> VarIsArray(B) then
    Exit(False);
  if not VarIsArray(A) then
    Exit(VarSameValue(A, B));
  Result := VarArrayHighBound(A, 1) = VarArrayHighBound(B, 1);
  if Result then
    for I := 0 to VarArrayHighBound(A, 1) do
      if not VarSameValue(A[I], B[I]) then
        Exit(False);
end;

function TLookupList.ValueOfKey(const AKey: Variant): Variant;
var
  I: Integer;
begin
  if not VarIsNull(AKey) then
    for I := FList.Count - 1 downto 0 do
      if SameKey(PLookupListRec(FList[I])^.Key, AKey) then
        Exit(PLookupListRec(FList[I])^.Value);
  Result := Null;
end;

procedure TLookupList.ValuesToStrings(AStrings: TStrings);
var
  I: Integer;
begin
  AStrings.Clear;
  for I := 0 to FList.Count - 1 do
    AStrings.AddObject(VarToStr(PLookupListRec(FList[I])^.Value), TObject(FList[I]));
end;

{ --- a dataset's fields --- }

constructor TFieldsEnumerator.Create(AFields: TFields);
begin
  inherited Create;
  FFields := AFields;
  FPosition := -1;
end;

function TFieldsEnumerator.GetCurrent: TField;
begin
  Result := FFields[FPosition];
end;

function TFieldsEnumerator.MoveNext: Boolean;
begin
  Inc(FPosition);
  Result := FPosition < FFields.Count;
end;

constructor TFields.Create(ADataset: TDataSet);
begin
  inherited Create;
  FDataSet := ADataset;
  FFieldList := TFPList.Create;
  FValidFieldKinds := [fkData, fkCalculated, fkLookup, fkInternalCalc];
end;

destructor TFields.Destroy;
begin
  Clear;
  FreeAndNil(FFieldList);
  inherited Destroy;
end;

procedure TFields.Changed;
begin
  if (FDataSet <> nil) and not (csDestroying in FDataSet.ComponentState) then
    FDataSet.DataEvent(deFieldListChange, 0);
  if Assigned(FOnChange) then
    FOnChange(Self);
end;

procedure TFields.ClearFieldDefs;
var
  I: Integer;
begin
  for I := 0 to Count - 1 do
    Fields[I].FFieldDef := nil;
end;

procedure TFields.CheckFieldKind(FieldKind: TFieldKind; Field: TField);
begin
  if not (FieldKind in FValidFieldKinds) then
    DatabaseErrorFmt(SInvalidFieldKind, [Field.DisplayName]);
end;

function TFields.GetCount: LongInt;
begin
  Result := FFieldList.Count;
end;

function TFields.GetField(Index: Integer): TField;
begin
  Result := TField(FFieldList[Index]);
end;

procedure TFields.SetField(Index: Integer; Value: TField);
begin
  Fields[Index].Assign(Value);
end;

procedure TFields.SetFieldIndex(Field: TField; Value: Integer);
var
  Old: Integer;
begin
  Old := FFieldList.IndexOf(Field);
  if Old < 0 then
    Exit;
  if Value >= Count then
    Value := Count - 1;
  if Value < 0 then
    Value := 0;
  if Value = Old then
    Exit;
  FFieldList.Delete(Old);
  FFieldList.Insert(Value, Field);
  Field.PropertyChanged(True);
  Changed;
end;

procedure TFields.Add(Field: TField);
begin
  CheckFieldName(Field.FieldName);
  FFieldList.Add(Field);
  Field.FFields := Self;
  Changed;
end;

procedure TFields.Remove(Value: TField);
begin
  FFieldList.Remove(Value);
  Value.FFields := nil;
  Changed;
end;

procedure TFields.Clear;
var
  Field: TField;
begin
  while FFieldList.Count > 0 do
  begin
    Field := TField(FFieldList.Last);
    FFieldList.Delete(FFieldList.Count - 1);
    { it has nothing to leave }
    Field.FDataSet := nil;
    Field.FFields := nil;
    Field.Free;
  end;
  Changed;
end;

procedure TFields.CheckFieldName(const Value: string);
begin
  if FindField(Value) <> nil then
    DatabaseErrorFmt(SDuplicateFieldName, [Value], FDataSet);
end;

procedure TFields.CheckFieldNames(const Value: string);
var
  P: Integer;
begin
  P := 1;
  while P <= Length(Value) do
    FieldByName(ExtractFieldName(Value, P));
end;

function TFields.FindField(const Value: string): TField;
var
  I: Integer;
begin
  for I := 0 to FFieldList.Count - 1 do
  begin
    Result := TField(FFieldList[I]);
    if SameText(Value, Result.FFieldName) then
      Exit;
  end;
  Result := nil;
end;

function TFields.FieldByName(const Value: string): TField;
begin
  Result := FindField(Value);
  if Result = nil then
    DatabaseErrorFmt(SFieldNotFound, [Value], FDataSet);
end;

function TFields.FieldByNumber(FieldNo: Integer): TField;
var
  I: Integer;
begin
  for I := 0 to FFieldList.Count - 1 do
  begin
    Result := TField(FFieldList[I]);
    if Result.FFieldNo = FieldNo then
      Exit;
  end;
  Result := nil;
end;

function TFields.GetEnumerator: TFieldsEnumerator;
begin
  Result := TFieldsEnumerator.Create(Self);
end;

procedure TFields.GetFieldNames(Values: TStrings);
var
  I: Integer;
begin
  Values.Clear;
  for I := 0 to Count - 1 do
    Values.Add(Fields[I].FFieldName);
end;

function TFields.IndexOf(Field: TField): LongInt;
begin
  Result := FFieldList.IndexOf(Field);
end;

{ --- a field --- }

constructor TField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FVisible := True;
  FValidChars := [#0..#255];
  FProviderFlags := [pfInUpdate, pfInWhere];
end;

destructor TField.Destroy;
begin
  if FDataSet <> nil then
  begin
    FDataSet.Active := False;
    if FFields <> nil then
      FFields.Remove(Self);
  end;
  FLookupList.Free;
  inherited Destroy;
end;

function TField.AccessError(const TypeName: string): EDatabaseError;
begin
  Result := EDatabaseError.CreateFmt(SInvalidTypeConversion, [TypeName, FFieldName]);
end;

procedure TField.Assign(Source: TPersistent);
begin
  if Source = nil then
    Clear
  else if Source is TField then
    Value := TField(Source).Value
  else
    inherited Assign(Source);
end;

procedure TField.AssignValue(const AValue: TVarRec);
var
  Bad: Boolean;
begin
  Bad := False;
  case AValue.VType of
    vtInteger: AsInteger := AValue.VInteger;
    vtInt64: AsLargeInt := AValue.VInt64^;
    vtQWord: AsLargeInt := Int64(AValue.VQWord^);
    vtBoolean: AsBoolean := AValue.VBoolean;
    vtExtended: AsFloat := AValue.VExtended^;
    vtCurrency: AsCurrency := AValue.VCurrency^;
    vtChar: AsString := AValue.VChar;
    vtString: AsString := AValue.VString^;
    vtPChar: AsString := AValue.VPChar;
    vtAnsiString: AsAnsiString := AnsiString(AValue.VAnsiString);
    vtUnicodeString: AsUnicodeString := UnicodeString(AValue.VUnicodeString);
    vtWideString: AsWideString := WideString(AValue.VWideString);
    vtVariant:
      if not VarIsClear(AValue.VVariant^) then
        Value := AValue.VVariant^;
    { nil: the value stays what it is }
    vtPointer: Bad := AValue.VPointer <> nil;
    vtObject:
      begin
        Bad := (AValue.VObject <> nil) and not (TObject(AValue.VObject) is TPersistent);
        if not Bad then
          Assign(TPersistent(AValue.VObject));
      end;
  else
    Bad := True;
  end;
  if Bad then
    DatabaseErrorFmt(SFieldValueError, [DisplayName]);
end;

procedure TField.Bind(Binding: Boolean);
begin
  if not Binding or (FFieldKind <> fkLookup) then
    Exit;
  if (FLookupDataSet = nil) or (FLookupKeyFields = '') or (FLookupResultField = '') or (FKeyFields = '') then
    DatabaseErrorFmt(SLookupInfoError, [DisplayName]);
  FFields.CheckFieldNames(FKeyFields);
  FLookupDataSet.Open;
  FLookupDataSet.Fields.CheckFieldNames(FLookupKeyFields);
  FLookupDataSet.FieldByName(FLookupResultField);
  if FLookupCache then
    RefreshLookupList;
end;

procedure TField.Change;
begin
  if Assigned(FOnChange) then
    FOnChange(Self);
end;

procedure TField.CheckInactive;
begin
  if FDataSet <> nil then
    FDataSet.CheckInactive;
end;

class procedure TField.CheckTypeSize(AValue: LongInt);
begin
  if (AValue <> 0) and not IsBlob then
    DatabaseErrorFmt(SInvalidFieldSize, [AValue]);
end;

class function TField.IsBlob: Boolean;
begin
  Result := False;
end;

procedure TField.Clear;
begin
  SetData(nil);
end;

procedure TField.DataChanged;
begin
  FDataSet.DataEvent(deFieldChange, PtrInt(Self));
end;

procedure TField.FocusControl;
var
  Field: TField;
begin
  Field := Self;
  FDataSet.DataEvent(deFocusControl, PtrInt(@Field));
end;

procedure TField.FreeBuffers;
begin
end;

procedure TField.PropertyChanged(LayoutAffected: Boolean);
begin
  if (FDataSet = nil) or not FDataSet.Active then
    Exit;
  if LayoutAffected then
    FDataSet.DataEvent(deLayoutChange, 0)
  else
    FDataSet.DataEvent(deDataSetChange, 0);
end;

{ values as the different types: only those of a descendant's kind }

function TField.GetAsBCD: TBCD;
begin
  raise AccessError('BCD');
end;

function TField.GetAsBoolean: Boolean;
begin
  raise AccessError('Boolean');
end;

function TField.GetAsBytes: TBytes;
begin
  SetLength(Result, DataSize);
  if (Length(Result) > 0) and not GetData(@Result[0], False) then
    Result := nil;
end;

function TField.GetAsCurrency: Currency;
begin
  Result := GetAsFloat;
end;

function TField.GetAsDateTime: TDateTime;
begin
  raise AccessError('TDateTime');
end;

function TField.GetAsFloat: Double;
begin
  raise AccessError('TDateTime');
end;

function TField.GetAsLargeInt: LargeInt;
begin
  raise AccessError('LargeInt');
end;

function TField.GetAsLongInt: LongInt;
begin
  Result := GetAsInteger;
end;

function TField.GetAsInteger: LongInt;
begin
  raise AccessError('Integer');
end;

function TField.GetAsVariant: Variant;
begin
  raise AccessError('Variant');
end;

function TField.GetAsString: string;
begin
  Result := GetClassDesc;
end;

function TField.GetAsAnsiString: AnsiString;
begin
  Result := GetAsString;
end;

function TField.GetAsUnicodeString: UnicodeString;
begin
  Result := GetAsString;
end;

function TField.GetAsUTF8String: UTF8String;
begin
  Result := GetAsString;
end;

function TField.GetAsWideString: WideString;
begin
  Result := GetAsUnicodeString;
end;

procedure TField.SetAsBCD(const AValue: TBCD);
begin
  raise AccessError('BCD');
end;

procedure TField.SetAsBoolean(AValue: Boolean);
begin
  raise AccessError('Boolean');
end;

procedure TField.SetAsBytes(const AValue: TBytes);
begin
  raise AccessError('Bytes');
end;

procedure TField.SetAsCurrency(AValue: Currency);
begin
  SetAsFloat(AValue);
end;

procedure TField.SetAsDateTime(AValue: TDateTime);
begin
  raise AccessError('TDateTime');
end;

procedure TField.SetAsFloat(AValue: Double);
begin
  raise AccessError('Float');
end;

procedure TField.SetAsLongInt(AValue: LongInt);
begin
  SetAsInteger(AValue);
end;

procedure TField.SetAsInteger(AValue: LongInt);
begin
  raise AccessError('Integer');
end;

procedure TField.SetAsLargeInt(AValue: LargeInt);
begin
  raise AccessError('LargeInt');
end;

procedure TField.SetAsString(const AValue: string);
begin
  raise AccessError('String');
end;

procedure TField.SetAsAnsiString(const AValue: AnsiString);
begin
  SetAsString(AValue);
end;

procedure TField.SetAsUnicodeString(const AValue: UnicodeString);
begin
  SetAsString(AValue);
end;

procedure TField.SetAsUTF8String(const AValue: UTF8String);
begin
  SetAsString(AValue);
end;

procedure TField.SetAsWideString(const AValue: WideString);
begin
  SetAsUnicodeString(AValue);
end;

procedure TField.SetVarValue(const AValue: Variant);
begin
  raise AccessError('Variant');
end;

procedure TField.SetAsVariant(const AValue: Variant);
begin
  if VarIsNull(AValue) then
    Clear
  else
    try
      SetVarValue(AValue);
    except
      on EVariantError do
        DatabaseErrorFmt(SFieldError + SInvalidVariant, [DisplayName]);
    end;
end;

{ the value in another state: the old one, the one in the database }
function TField.ValueInState(AState: TDataSetState): Variant;
var
  Saved: TDataSetState;
begin
  Saved := FDataSet.SetTempState(AState);
  try
    Result := GetAsVariant;
  finally
    FDataSet.RestoreState(Saved);
  end;
end;

function TField.GetOldValue: Variant;
begin
  Result := ValueInState(dsOldValue);
end;

function TField.GetNewValue: Variant;
begin
  Result := ValueInState(dsNewValue);
end;

function TField.GetCurValue: Variant;
begin
  Result := ValueInState(dsCurValue);
end;

procedure TField.SetNewValue(const AValue: Variant);
var
  Saved: TDataSetState;
begin
  Saved := FDataSet.SetTempState(dsNewValue);
  try
    SetAsVariant(AValue);
  finally
    FDataSet.RestoreState(Saved);
  end;
end;

function TField.GetCanModify: Boolean;
begin
  Result := not FReadOnly and (FFieldKind in [fkData, fkInternalCalc]) and (FDataSet <> nil) and
    FDataSet.Active and FDataSet.CanModify;
end;

{ what a field without text of its own shows: (MEMO), or (memo) without a value }
function TField.GetClassDesc: string;
begin
  Result := '(' + Copy(ClassName, 2, Pos('Field', ClassName) - 2) + ')';
  if IsNull then
    Result := LowerCase(Result)
  else
    Result := UpperCase(Result);
end;

function TField.GetData(Buffer: Pointer): Boolean;
begin
  Result := GetData(Buffer, True);
end;

function TField.GetData(Buffer: Pointer; NativeFormat: Boolean): Boolean;
begin
  if FDataSet = nil then
    DatabaseErrorFmt(SNoDataset, [FFieldName]);
  if not FValidating then
    Exit(FDataSet.GetFieldData(Self, Buffer, NativeFormat));
  Result := FValueBuffer <> nil;
  if Result and (Buffer <> nil) then
    Move(FValueBuffer^, Buffer^, DataSize);
end;

procedure TField.SetData(Buffer: Pointer);
begin
  SetData(Buffer, True);
end;

procedure TField.SetData(Buffer: Pointer; NativeFormat: Boolean);
begin
  if FDataSet = nil then
    DatabaseErrorFmt(SNoDataset, [DisplayName]);
  FDataSet.SetFieldData(Self, Buffer, NativeFormat);
end;

procedure TField.Validate(Buffer: Pointer);
begin
  if not Assigned(FOnValidate) then
    Exit;
  FValueBuffer := Buffer;
  FValidating := True;
  try
    FOnValidate(Self);
  finally
    FValidating := False;
  end;
end;

function TField.GetDataSize: Integer;
begin
  Result := 0;
end;

function TField.GetDefaultWidth: LongInt;
begin
  Result := 10;
end;

function TField.GetIsNull: Boolean;
begin
  Result := not GetData(nil);
end;

function TField.IsValidChar(InputChar: Char): Boolean;
begin
  Result := InputChar in FValidChars;
end;

{ text }

procedure TField.GetText(var AText: string; ADisplayText: Boolean);
begin
  AText := GetAsString;
end;

procedure TField.SetText(const AValue: string);
begin
  SetAsString(AValue);
end;

function TField.GetDisplayText: string;
begin
  Result := '';
  if Assigned(FOnGetText) then
    FOnGetText(Self, Result, True)
  else
    GetText(Result, True);
end;

function TField.GetEditText: string;
begin
  Result := '';
  if Assigned(FOnGetText) then
    FOnGetText(Self, Result, False)
  else
    GetText(Result, False);
end;

procedure TField.SetEditText(const AValue: string);
begin
  if Assigned(FOnSetText) then
    FOnSetText(Self, AValue)
  else
    SetText(AValue);
end;

function TField.GetDisplayName: string;
begin
  Result := FDisplayLabel;
  if Result = '' then
    Result := FFieldName;
end;

function TField.IsDisplayLabelStored: Boolean;
begin
  Result := DisplayLabel <> FFieldName;
end;

function TField.IsDisplayWidthStored: Boolean;
begin
  Result := FDisplayWidth <> 0;
end;

function TField.GetDisplayWidth: Integer;
begin
  Result := FDisplayWidth;
  if Result = 0 then
    Result := GetDefaultWidth;
end;

procedure TField.SetDisplayLabel(const AValue: string);
begin
  if FDisplayLabel = AValue then
    Exit;
  FDisplayLabel := AValue;
  PropertyChanged(True);
end;

procedure TField.SetDisplayWidth(const AValue: LongInt);
begin
  if FDisplayWidth = AValue then
    Exit;
  FDisplayWidth := AValue;
  PropertyChanged(True);
end;

procedure TField.SetAlignment(const AValue: TAlignment);
begin
  if FAlignment = AValue then
    Exit;
  FAlignment := AValue;
  PropertyChanged(False);
end;

procedure TField.SetReadOnly(const AValue: Boolean);
begin
  if FReadOnly = AValue then
    Exit;
  FReadOnly := AValue;
  PropertyChanged(True);
end;

procedure TField.SetVisible(const AValue: Boolean);
begin
  if FVisible = AValue then
    Exit;
  FVisible := AValue;
  PropertyChanged(True);
end;

function TField.GetIndex: LongInt;
begin
  Result := -1;
  if FDataSet <> nil then
    Result := FDataSet.FFieldList.IndexOf(Self);
end;

procedure TField.SetIndex(const AValue: LongInt);
begin
  if FFields <> nil then
    FFields.SetFieldIndex(Self, AValue);
end;

procedure TField.SetDataType(AValue: TFieldType);
begin
  FDataType := AValue;
end;

procedure TField.SetFieldType(AValue: TFieldType);
begin
end;

procedure TField.SetSize(AValue: Integer);
begin
  CheckInactive;
  CheckTypeSize(AValue);
  FSize := AValue;
end;

{ lookup }

function TField.GetLookup: Boolean;
begin
  Result := FFieldKind = fkLookup;
end;

procedure TField.SetLookup(const AValue: Boolean);
begin
  if AValue then
    FFieldKind := fkLookup
  else
    FFieldKind := fkData;
end;

function TField.GetLookupList: TLookupList;
begin
  if FLookupList = nil then
    FLookupList := TLookupList.Create;
  Result := FLookupList;
end;

procedure TField.CalcLookupValue;
begin
  if FLookupCache then
    Value := LookupList.ValueOfKey(FDataSet.FieldValues[FKeyFields])
  else if (FLookupDataSet <> nil) and FDataSet.Active then
    Value := FLookupDataSet.Lookup(FLookupKeyFields, FDataSet.FieldValues[FKeyFields], FLookupResultField);
end;

procedure TField.RefreshLookupList;
var
  WasActive: Boolean;
begin
  if (FLookupDataSet = nil) or (FLookupKeyFields = '') or (FLookupResultField = '') or (FKeyFields = '') then
    Exit;
  WasActive := FLookupDataSet.Active;
  try
    FLookupDataSet.Active := True;
    FFields.CheckFieldNames(FKeyFields);
    FLookupDataSet.Fields.CheckFieldNames(FLookupKeyFields);
    FLookupDataSet.FieldByName(FLookupResultField);
    LookupList.Clear;
    FLookupDataSet.DisableControls;
    try
      FLookupDataSet.First;
      while not FLookupDataSet.EOF do
      begin
        FLookupList.Add(FLookupDataSet.FieldValues[FLookupKeyFields],
          FLookupDataSet.FieldValues[FLookupResultField]);
        FLookupDataSet.Next;
      end;
    finally
      FLookupDataSet.EnableControls;
    end;
  finally
    FLookupDataSet.Active := WasActive;
  end;
end;

{ as a component }

procedure TField.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if (Operation = opRemove) and (AComponent = FLookupDataSet) then
    FLookupDataSet := nil;
end;

function TField.GetParentComponent: TComponent;
begin
  Result := FDataSet;
end;

function TField.HasParent: Boolean;
begin
  Result := True;
end;

procedure TField.SetParentComponent(AParent: TComponent);
begin
  if not (csLoading in ComponentState) then
    DataSet := AParent as TDataSet;
end;

procedure TField.ReadState(Reader: TReader);
begin
  inherited ReadState(Reader);
  if Reader.Parent is TDataSet then
    DataSet := TDataSet(Reader.Parent);
end;

procedure TField.SetDataset(AValue: TDataSet);
begin
  if AValue = FDataSet then
    Exit;
  if FDataSet <> nil then
  begin
    FDataSet.CheckInactive;
    if FFieldKind = fkAggregate then
      FDataSet.AggFields.Remove(Self)
    else
      FDataSet.FFieldList.Remove(Self);
  end;
  if AValue <> nil then
  begin
    AValue.CheckInactive;
    if FFieldKind = fkAggregate then
      AValue.AggFields.Add(Self)
    else
      AValue.FFieldList.Add(Self);
  end;
  FDataSet := AValue;
end;

{ --- strings --- }

constructor TStringField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftString);
  FSize := 20;
end;

procedure TStringField.SetFieldType(AValue: TFieldType);
begin
  if AValue in [ftString, ftFixedChar] then
    SetDataType(AValue);
end;

class procedure TStringField.CheckTypeSize(AValue: LongInt);
begin
  if AValue < 0 then
    DatabaseErrorFmt(SInvalidFieldSize, [AValue]);
end;

function TStringField.GetDataSize: Integer;
begin
  if FCodePage = CP_UTF8 then
    Result := 4 * FSize + 1
  else
    Result := FSize + 1;
end;

function TStringField.GetDefaultWidth: LongInt;
begin
  Result := FSize;
end;

function TStringField.GetValue(out AValue: RawByteString): Boolean;
var
  Buf, Changed: string;
begin
  AValue := '';
  Buf := StringOfChar(#0, DataSize);
  Result := GetData(Pointer(Buf));
  if not Result then
    Exit;
  Buf[Length(Buf)] := #0;
  if FTransliterate then
  begin
    Changed := StringOfChar(#0, Length(Buf));
    FDataSet.Translate(PChar(Buf), PChar(Changed), False);
    Buf := Changed;
  end;
  AValue := Copy(Buf, 1, StrLen(PChar(Buf)));
end;

procedure TStringField.SetValue(AValue: RawByteString);
var
  Buf: string;
  L: Integer;
begin
  Buf := StringOfChar(#0, DataSize);
  if FTransliterate and (AValue <> '') then
  begin
    if Length(AValue) >= Length(Buf) then
      SetLength(Buf, Length(AValue) + 1);
    FDataSet.Translate(PChar(AValue), PChar(Buf), True);
    Buf[DataSize] := #0;
  end
  else
  begin
    L := Length(AValue);
    if L >= DataSize then
    begin
      { no part of a character at the end }
      L := DataSize - 1;
      while (L > 0) and (Ord(AValue[L + 1]) and $C0 = $80) do
        Dec(L);
    end;
    if L > 0 then
      Move(AValue[1], Buf[1], L);
  end;
  SetData(Pointer(Buf));
end;

function TStringField.GetAsString: string;
begin
  GetValue(Result);
end;

function TStringField.GetAsAnsiString: AnsiString;
begin
  GetValue(Result);
end;

function TStringField.GetAsUTF8String: UTF8String;
begin
  GetValue(Result);
end;

function TStringField.GetAsVariant: Variant;
var
  S: string;
begin
  if GetValue(S) then
    Result := S
  else
    Result := Null;
end;

procedure TStringField.GetText(var AText: string; ADisplayText: Boolean);
begin
  AText := GetAsString;
end;

function TStringField.GetAsBoolean: Boolean;
var
  S: string;
begin
  S := GetAsString;
  Result := (S <> '') and (UpCase(S[1]) in ['T', YesNoChars[True]]);
end;

function TStringField.GetAsDateTime: TDateTime;
begin
  Result := StrToDateTime(GetAsString);
end;

function TStringField.GetAsFloat: Double;
begin
  Result := StrToFloat(GetAsString);
end;

function TStringField.GetAsInteger: LongInt;
begin
  Result := StrToInt(GetAsString);
end;

function TStringField.GetAsLargeInt: LargeInt;
begin
  Result := StrToInt64(GetAsString);
end;

procedure TStringField.SetAsString(const AValue: string);
begin
  SetValue(AValue);
end;

procedure TStringField.SetAsAnsiString(const AValue: AnsiString);
begin
  SetValue(AValue);
end;

procedure TStringField.SetAsUTF8String(const AValue: UTF8String);
begin
  SetValue(AValue);
end;

procedure TStringField.SetVarValue(const AValue: Variant);
begin
  SetAsString(AValue);
end;

procedure TStringField.SetAsBoolean(AValue: Boolean);
begin
  if AValue then
    SetAsString('T')
  else
    SetAsString('F');
end;

procedure TStringField.SetAsDateTime(AValue: TDateTime);
begin
  SetAsString(DateTimeToStr(AValue));
end;

procedure TStringField.SetAsFloat(AValue: Double);
begin
  SetAsString(FloatToStr(AValue));
end;

procedure TStringField.SetAsInteger(AValue: LongInt);
begin
  SetAsString(IntToStr(AValue));
end;

procedure TStringField.SetAsLargeInt(AValue: LargeInt);
begin
  SetAsString(IntToStr(AValue));
end;

{ A wide string's field has UTF-16 in the record, as Free Pascal's; its strings here are UTF-8 as all are }

constructor TWideStringField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftWideString);
  FCodePage := CP_UTF16;
end;

procedure TWideStringField.SetFieldType(AValue: TFieldType);
begin
  if AValue in [ftWideString, ftFixedWideChar] then
    SetDataType(AValue);
end;

class procedure TWideStringField.CheckTypeSize(AValue: Integer);
begin
  if AValue < 0 then
    DatabaseErrorFmt(SInvalidFieldSize, [AValue]);
end;

function TWideStringField.GetDataSize: Integer;
begin
  Result := (FSize + 1) * SizeOf(WideChar);
end;

function TWideStringField.GetValue(out AValue: UnicodeString): Boolean;
var
  Buf: array of WideChar;
begin
  AValue := '';
  SetLength(Buf, FSize + 1);
  Result := GetData(@Buf[0], False);
  Buf[FSize] := WideChar(0);
  if Result then
    AValue := string(PWideChar(@Buf[0]));
end;

function TWideStringField.GetAsUnicodeString: UnicodeString;
begin
  GetValue(Result);
end;

procedure TWideStringField.SetAsUnicodeString(const AValue: UnicodeString);
var
  Buf: array of WideChar;
  P: PWideChar;
  I: Integer;
begin
  SetLength(Buf, FSize + 1);
  P := PWideChar(AValue);
  I := 0;
  while (I < FSize) and (Ord(P[I]) <> 0) do
  begin
    Buf[I] := P[I];
    Inc(I);
  end;
  Buf[I] := WideChar(0);
  SetData(@Buf[0], False);
end;

function TWideStringField.GetAsString: string;
begin
  Result := GetAsUnicodeString;
end;

procedure TWideStringField.SetAsString(const AValue: string);
begin
  SetAsUnicodeString(AValue);
end;

function TWideStringField.GetAsWideString: WideString;
begin
  Result := GetAsUnicodeString;
end;

procedure TWideStringField.SetAsWideString(const AValue: WideString);
begin
  SetAsUnicodeString(AValue);
end;

function TWideStringField.GetAsUTF8String: UTF8String;
begin
  Result := GetAsUnicodeString;
end;

procedure TWideStringField.SetAsUTF8String(const AValue: UTF8String);
begin
  SetAsUnicodeString(AValue);
end;

function TWideStringField.GetAsVariant: Variant;
var
  S: UnicodeString;
begin
  if GetValue(S) then
    Result := S
  else
    Result := Null;
end;

procedure TWideStringField.SetVarValue(const AValue: Variant);
begin
  SetAsUnicodeString(AValue);
end;

{ a GUID's text }

constructor TGuidField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FSize := 38;
  SetDataType(ftGuid);
end;

class procedure TGuidField.CheckTypeSize(AValue: LongInt);
begin
  if AValue <> 38 then
    DatabaseErrorFmt(SInvalidFieldSize, [AValue]);
end;

function TGuidField.GetDefaultWidth: LongInt;
begin
  Result := 38;
end;

function TGuidField.GetAsGuid: TGUID;
var
  S: string;
begin
  S := GetAsString;
  if S = '' then
    FillChar(Result, SizeOf(Result), 0)
  else
    Result := StringToGUID(S);
end;

procedure TGuidField.SetAsGuid(const AValue: TGUID);
begin
  SetAsString(GUIDToString(AValue));
end;

{ --- numbers --- }

constructor TNumericField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  Alignment := taRightJustify;
end;

class procedure TNumericField.CheckTypeSize(AValue: LongInt);
begin
  if AValue > 16 then
    DatabaseErrorFmt(SInvalidFieldSize, [AValue]);
end;

procedure TNumericField.RangeError(AValue, Min, Max: Double);
begin
  DatabaseErrorFmt(SFieldError + SRangeError2, [DisplayName, AValue, Min, Max]);
end;

procedure TNumericField.SetDisplayFormat(const AValue: string);
begin
  if FDisplayFormat = AValue then
    Exit;
  FDisplayFormat := AValue;
  PropertyChanged(True);
end;

procedure TNumericField.SetEditFormat(const AValue: string);
begin
  if FEditFormat = AValue then
    Exit;
  FEditFormat := AValue;
  PropertyChanged(True);
end;

function TNumericField.FormatFor(ADisplayText: Boolean): string;
begin
  if ADisplayText or (FEditFormat = '') then
    Result := FDisplayFormat
  else
    Result := FEditFormat;
end;

function TNumericField.GetAsBoolean: Boolean;
begin
  Result := GetAsInteger <> 0;
end;

procedure TNumericField.SetAsBoolean(AValue: Boolean);
begin
  SetAsInteger(Ord(AValue));
end;

constructor TLongintField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftInteger);
  FMinRange := Low(LongInt);
  FMaxRange := High(LongInt);
  FValidChars := ['+', '-', '0'..'9'];
end;

function TLongintField.GetDataSize: Integer;
begin
  Result := SizeOf(LongInt);
end;

function TLongintField.GetValue(var AValue: LongInt): Boolean;
var
  Buf: LongInt;
begin
  Buf := 0;
  Result := GetData(@Buf);
  if Result then
    case DataType of
      ftWord: AValue := PWord(@Buf)^;
      ftSmallint: AValue := PSmallInt(@Buf)^;
    else
      AValue := Buf;
    end;
end;

function TLongintField.CheckRange(AValue: LongInt): Boolean;
begin
  if (FMinValue <> 0) or (FMaxValue <> 0) then
    Result := (AValue >= FMinValue) and (AValue <= FMaxValue)
  else
    Result := (AValue >= FMinRange) and (AValue <= FMaxRange);
end;

procedure TLongintField.CheckLimit(AValue: LongInt);
begin
  if (AValue < FMinRange) or (AValue > FMaxRange) then
    RangeError(AValue, FMinRange, FMaxRange);
end;

procedure TLongintField.SetMinValue(AValue: LongInt);
begin
  CheckLimit(AValue);
  FMinValue := AValue;
end;

procedure TLongintField.SetMaxValue(AValue: LongInt);
begin
  CheckLimit(AValue);
  FMaxValue := AValue;
end;

function TLongintField.GetAsInteger: LongInt;
begin
  Result := 0;
  GetValue(Result);
end;

function TLongintField.GetAsFloat: Double;
begin
  Result := GetAsInteger;
end;

function TLongintField.GetAsLargeInt: LargeInt;
begin
  Result := GetAsInteger;
end;

function TLongintField.GetAsVariant: Variant;
var
  L: LongInt;
begin
  if GetValue(L) then
    Result := L
  else
    Result := Null;
end;

function TLongintField.GetAsString: string;
var
  L: LongInt;
begin
  Result := '';
  if GetValue(L) then
    Result := IntToStr(L);
end;

procedure TLongintField.GetText(var AText: string; ADisplayText: Boolean);
var
  L: LongInt;
  F: string;
begin
  AText := '';
  if not GetValue(L) then
    Exit;
  F := FormatFor(ADisplayText);
  if F = '' then
    AText := IntToStr(L)
  else
    AText := FormatFloat(F, L);
end;

procedure TLongintField.SetAsInteger(AValue: LongInt);
begin
  if CheckRange(AValue) then
    SetData(@AValue)
  else if (FMinValue <> 0) or (FMaxValue <> 0) then
    RangeError(AValue, FMinValue, FMaxValue)
  else
    RangeError(AValue, FMinRange, FMaxRange);
end;

procedure TLongintField.SetAsLargeInt(AValue: LargeInt);
begin
  if (AValue < FMinRange) or (AValue > FMaxRange) then
    RangeError(AValue, FMinRange, FMaxRange);
  SetAsInteger(AValue);
end;

procedure TLongintField.SetAsFloat(AValue: Double);
begin
  SetAsInteger(Round(AValue));
end;

procedure TLongintField.SetVarValue(const AValue: Variant);
begin
  SetAsInteger(AValue);
end;

procedure TLongintField.SetAsString(const AValue: string);
var
  L: LongInt;
  Code: Integer;
begin
  if AValue = '' then
  begin
    Clear;
    Exit;
  end;
  Val(AValue, L, Code);
  if Code <> 0 then
    DatabaseErrorFmt(SFieldError + SNotAnInteger, [DisplayName, AValue]);
  SetAsInteger(L);
end;

constructor TSmallintField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftSmallint);
  FMinRange := Low(SmallInt);
  FMaxRange := High(SmallInt);
end;

function TSmallintField.GetDataSize: Integer;
begin
  Result := SizeOf(SmallInt);
end;

constructor TWordField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftWord);
  FMinRange := 0;
  FMaxRange := High(Word);
  FValidChars := ['+', '0'..'9'];
end;

function TWordField.GetDataSize: Integer;
begin
  Result := SizeOf(Word);
end;

constructor TAutoIncField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftAutoInc);
end;

procedure TAutoIncField.SetAsInteger(AValue: LongInt);
begin
  inherited SetAsInteger(AValue);
end;

constructor TLargeintField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftLargeint);
  FValidChars := ['+', '-', '0'..'9'];
end;

function TLargeintField.GetDataSize: Integer;
begin
  Result := SizeOf(LargeInt);
end;

function TLargeintField.GetValue(var AValue: LargeInt): Boolean;
begin
  Result := GetData(@AValue);
end;

function TLargeintField.CheckRange(AValue: LargeInt): Boolean;
begin
  Result := (FMinValue = 0) and (FMaxValue = 0) or (AValue >= FMinValue) and (AValue <= FMaxValue);
end;

procedure TLargeintField.SetMinValue(AValue: LargeInt);
begin
  FMinValue := AValue;
end;

procedure TLargeintField.SetMaxValue(AValue: LargeInt);
begin
  FMaxValue := AValue;
end;

function TLargeintField.GetAsLargeInt: LargeInt;
begin
  if not GetValue(Result) then
    Result := 0;
end;

function TLargeintField.GetAsInteger: LongInt;
begin
  Result := GetAsLargeInt;
end;

function TLargeintField.GetAsFloat: Double;
begin
  Result := GetAsLargeInt;
end;

function TLargeintField.GetAsVariant: Variant;
var
  L: LargeInt;
begin
  if GetValue(L) then
    Result := L
  else
    Result := Null;
end;

function TLargeintField.GetAsString: string;
var
  L: LargeInt;
begin
  Result := '';
  if GetValue(L) then
    Result := IntToStr(L);
end;

procedure TLargeintField.GetText(var AText: string; ADisplayText: Boolean);
var
  L: LargeInt;
  F: string;
begin
  AText := '';
  if not GetValue(L) then
    Exit;
  F := FormatFor(ADisplayText);
  if F = '' then
    AText := IntToStr(L)
  else
    AText := FormatFloat(F, L);
end;

procedure TLargeintField.SetAsLargeInt(AValue: LargeInt);
begin
  if not CheckRange(AValue) then
    RangeError(AValue, FMinValue, FMaxValue);
  SetData(@AValue);
end;

procedure TLargeintField.SetAsInteger(AValue: LongInt);
begin
  SetAsLargeInt(AValue);
end;

procedure TLargeintField.SetAsFloat(AValue: Double);
begin
  SetAsLargeInt(Round(AValue));
end;

procedure TLargeintField.SetVarValue(const AValue: Variant);
begin
  SetAsLargeInt(AValue);
end;

procedure TLargeintField.SetAsString(const AValue: string);
var
  L: LargeInt;
  Code: Integer;
begin
  if AValue = '' then
  begin
    Clear;
    Exit;
  end;
  Val(AValue, L, Code);
  if Code <> 0 then
    DatabaseErrorFmt(SFieldError + SNotAnInteger, [DisplayName, AValue]);
  SetAsLargeInt(L);
end;

constructor TFloatField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftFloat);
  FPrecision := 15;
  FValidChars := [DefaultFormatSettings.DecimalSeparator, '+', '-', '0'..'9', 'E', 'e'];
end;

procedure TFloatField.SetCurrency(const AValue: Boolean);
begin
  FCurrency := AValue;
end;

procedure TFloatField.SetPrecision(const AValue: LongInt);
begin
  FPrecision := AValue;
  if (AValue <> -1) and (AValue < 2) then
    FPrecision := 2;
end;

function TFloatField.GetDataSize: Integer;
begin
  Result := SizeOf(Double);
end;

function TFloatField.CheckRange(AValue: Double): Boolean;
begin
  Result := (FMinValue = 0) and (FMaxValue = 0) or (AValue >= FMinValue) and (AValue <= FMaxValue);
end;

function TFloatField.GetAsFloat: Double;
begin
  if not GetData(@Result) then
    Result := 0;
end;

function TFloatField.GetAsBCD: TBCD;
var
  D: Double;
begin
  if GetData(@D) then
    Result := DoubleToBCD(D)
  else
    Result := NullBCD;
end;

function TFloatField.GetAsLargeInt: LargeInt;
begin
  Result := Round(GetAsFloat);
end;

function TFloatField.GetAsInteger: LongInt;
begin
  Result := Round(GetAsFloat);
end;

function TFloatField.GetAsVariant: Variant;
var
  D: Double;
begin
  if GetData(@D) then
    Result := D
  else
    Result := Null;
end;

function TFloatField.GetAsString: string;
var
  D: Double;
begin
  Result := '';
  if GetData(@D) then
    Result := FloatToStr(D);
end;

procedure TFloatField.GetText(var AText: string; ADisplayText: Boolean);
var
  D: Double;
  F: string;
begin
  AText := '';
  if not GetData(@D) then
    Exit;
  F := FormatFor(ADisplayText);
  if F <> '' then
    AText := FormatFloat(F, D)
  else if not FCurrency then
    AText := FloatToStrF(D, ffGeneral, FPrecision, 0)
  else if ADisplayText then
    AText := FloatToStrF(D, ffCurrency, FPrecision, DefaultFormatSettings.CurrencyDecimals)
  else
    AText := FloatToStrF(D, ffFixed, FPrecision, DefaultFormatSettings.CurrencyDecimals);
end;

procedure TFloatField.SetAsFloat(AValue: Double);
begin
  if not CheckRange(AValue) then
    RangeError(AValue, FMinValue, FMaxValue);
  SetData(@AValue);
end;

procedure TFloatField.SetAsBCD(const AValue: TBCD);
begin
  SetAsFloat(BCDToDouble(AValue));
end;

procedure TFloatField.SetAsLargeInt(AValue: LargeInt);
begin
  SetAsFloat(AValue);
end;

procedure TFloatField.SetAsInteger(AValue: LongInt);
begin
  SetAsFloat(AValue);
end;

procedure TFloatField.SetVarValue(const AValue: Variant);
begin
  SetAsFloat(AValue);
end;

procedure TFloatField.SetAsString(const AValue: string);
var
  D: Double;
begin
  if AValue = '' then
  begin
    Clear;
    Exit;
  end;
  if not TryStrToFloat(AValue, D) then
    DatabaseErrorFmt(SNotAFloat, [AValue]);
  SetAsFloat(D);
end;

constructor TCurrencyField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftCurrency);
  FCurrency := True;
end;

{ TBCDField: up to 4 places, in the record as the type Currency, here a Double }

constructor TBCDField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftBCD);
  FValidChars := [DefaultFormatSettings.DecimalSeparator, '+', '-', '0'..'9'];
  FPrecision := 18;
  FSize := 4;
end;

class procedure TBCDField.CheckTypeSize(AValue: LongInt);
begin
  if (AValue < 0) or (AValue > 4) then
    DatabaseErrorFmt(SInvalidFieldSize, [AValue]);
end;

function TBCDField.GetDataSize: Integer;
begin
  Result := SizeOf(Double);
end;

function TBCDField.GetDefaultWidth: LongInt;
begin
  Result := 10;
  if FPrecision > 0 then
    Result := FPrecision + 1;
end;

function TBCDField.GetValue(var AValue: Double): Boolean;
begin
  Result := GetData(@AValue);
end;

function TBCDField.CheckRange(AValue: Double): Boolean;
begin
  Result := (FMinValue = 0) and (FMaxValue = 0) or (AValue >= FMinValue) and (AValue <= FMaxValue);
end;

function TBCDField.GetAsCurrency: Double;
begin
  if not GetData(@Result) then
    Result := 0;
end;

function TBCDField.GetAsBCD: TBCD;
var
  C: Double;
begin
  if GetData(@C) then
    Result := CurrToBCD(C)
  else
    Result := NullBCD;
end;

function TBCDField.GetAsFloat: Double;
begin
  Result := GetAsCurrency;
end;

function TBCDField.GetAsInteger: LongInt;
begin
  Result := Round(GetAsCurrency);
end;

function TBCDField.GetAsVariant: Variant;
var
  C: Double;
begin
  if GetData(@C) then
    Result := VarAsType(C, varCurrency)
  else
    Result := Null;
end;

function TBCDField.GetAsString: string;
var
  C: Double;
begin
  Result := '';
  if GetData(@C) then
    Result := CurrToStr(C);
end;

procedure TBCDField.GetText(var AText: string; ADisplayText: Boolean);
var
  C: Double;
  F: string;
begin
  AText := '';
  if not GetData(@C) then
    Exit;
  F := FormatFor(ADisplayText);
  if F <> '' then
    AText := FormatFloat(F, C)
  else if not FCurrency then
    AText := FloatToStrF(C, ffGeneral, FPrecision, 0)
  else if ADisplayText then
    AText := FloatToStrF(C, ffCurrency, FPrecision, 2)
  else
    AText := FloatToStrF(C, ffFixed, FPrecision, 2);
end;

procedure TBCDField.SetAsCurrency(AValue: Double);
begin
  { the type's four places }
  AValue := Round(AValue * 10000) / 10000;
  if not CheckRange(AValue) then
    RangeError(AValue, FMinValue, FMaxValue);
  SetData(@AValue);
end;

procedure TBCDField.SetAsBCD(const AValue: TBCD);
var
  C: Double;
begin
  if BCDToCurr(AValue, C) then
    SetAsCurrency(C);
end;

procedure TBCDField.SetAsFloat(AValue: Double);
begin
  SetAsCurrency(AValue);
end;

procedure TBCDField.SetAsInteger(AValue: LongInt);
begin
  SetAsCurrency(AValue);
end;

procedure TBCDField.SetVarValue(const AValue: Variant);
begin
  SetAsCurrency(AValue);
end;

procedure TBCDField.SetAsString(const AValue: string);
begin
  if AValue = '' then
    Clear
  else
    SetAsCurrency(StrToCurr(AValue));
end;

constructor TFMTBCDField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftFMTBcd);
  FValidChars := [DefaultFormatSettings.DecimalSeparator, '+', '-', '0'..'9'];
  FPrecision := 18;
  FSize := 4;
end;

class procedure TFMTBCDField.CheckTypeSize(AValue: LongInt);
begin
  if AValue > MaxFmtBCDFractionSize then
    DatabaseErrorFmt(SInvalidFieldSize, [AValue]);
end;

function TFMTBCDField.GetDataSize: Integer;
begin
  Result := SizeOf(TBCD);
end;

function TFMTBCDField.GetDefaultWidth: LongInt;
begin
  Result := 10;
  if FPrecision > 0 then
    Result := FPrecision + 1;
end;

function TFMTBCDField.CheckRange(AValue: TBCD): Boolean;
var
  Zero: TBCD;
begin
  Zero := NullBCD;
  Result := (BCDCompare(FMinValue, Zero) = 0) and (BCDCompare(FMaxValue, Zero) = 0) or
    (BCDCompare(AValue, FMinValue) >= 0) and (BCDCompare(AValue, FMaxValue) <= 0);
end;

function TFMTBCDField.GetMaxValue: string;
begin
  Result := BCDToStr(FMaxValue);
end;

function TFMTBCDField.GetMinValue: string;
begin
  Result := BCDToStr(FMinValue);
end;

procedure TFMTBCDField.SetMaxValue(const AValue: string);
begin
  FMaxValue := StrToBCD(AValue);
end;

procedure TFMTBCDField.SetMinValue(const AValue: string);
begin
  FMinValue := StrToBCD(AValue);
end;

function TFMTBCDField.GetAsBCD: TBCD;
begin
  if not GetData(@Result) then
    Result := NullBCD;
end;

function TFMTBCDField.GetAsCurrency: Double;
begin
  Result := 0;
  BCDToCurr(GetAsBCD, Result);
end;

function TFMTBCDField.GetAsFloat: Double;
begin
  Result := BCDToDouble(GetAsBCD);
end;

function TFMTBCDField.GetAsLargeInt: LargeInt;
begin
  Result := BCDToInteger(GetAsBCD);
end;

function TFMTBCDField.GetAsInteger: LongInt;
begin
  Result := Round(GetAsFloat);
end;

function TFMTBCDField.GetAsVariant: Variant;
var
  B: TBCD;
begin
  if GetData(@B) then
    Result := VarFmtBCDCreate(B)
  else
    Result := Null;
end;

function TFMTBCDField.GetAsString: string;
var
  B: TBCD;
begin
  Result := '';
  if GetData(@B) then
    Result := BCDToStr(B);
end;

procedure TFMTBCDField.GetText(var AText: string; ADisplayText: Boolean);
var
  B: TBCD;
  F: string;
begin
  AText := '';
  if not GetData(@B) then
    Exit;
  F := FormatFor(ADisplayText);
  if F <> '' then
    AText := FormatBCD(F, B)
  else if not FCurrency then
    AText := BCDToStr(B)
  else if ADisplayText then
    AText := BCDToStrF(B, ffCurrency, FPrecision, 2)
  else
    AText := BCDToStrF(B, ffFixed, FPrecision, 2);
end;

procedure TFMTBCDField.SetAsBCD(const AValue: TBCD);
begin
  if not CheckRange(AValue) then
    RangeError(BCDToDouble(AValue), BCDToDouble(FMinValue), BCDToDouble(FMaxValue));
  SetData(@AValue);
end;

procedure TFMTBCDField.SetAsCurrency(AValue: Double);
var
  B: TBCD;
begin
  if CurrToBCD(AValue, B, 32, FSize) then
    SetAsBCD(B);
end;

procedure TFMTBCDField.SetAsFloat(AValue: Double);
begin
  SetAsBCD(DoubleToBCD(AValue));
end;

procedure TFMTBCDField.SetAsLargeInt(AValue: LargeInt);
begin
  SetAsBCD(IntegerToBCD(AValue));
end;

procedure TFMTBCDField.SetAsInteger(AValue: LongInt);
begin
  SetAsBCD(IntegerToBCD(AValue));
end;

procedure TFMTBCDField.SetVarValue(const AValue: Variant);
begin
  SetAsBCD(VarToBCD(AValue));
end;

procedure TFMTBCDField.SetAsString(const AValue: string);
begin
  if AValue = '' then
    Clear
  else
    SetAsBCD(StrToBCD(AValue));
end;

{ --- booleans --- }

constructor TBooleanField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftBoolean);
  DisplayValues := 'True;False';
end;

procedure TBooleanField.SetDisplayValues(const AValue: string);
var
  P: Integer;
begin
  if FDisplayValues = AValue then
    Exit;
  P := Pos(';', AValue);
  if (P < 2) or (P = Length(AValue)) then
    DatabaseErrorFmt(SFieldError + SInvalidDisplayValues, [DisplayName, AValue]);
  FDisplayValues := AValue;
  FText[True] := Copy(AValue, 1, P - 1);
  FText[False] := Copy(AValue, P + 1, MaxInt);
  PropertyChanged(True);
end;

function TBooleanField.GetDataSize: Integer;
begin
  Result := SizeOf(WordBool);
end;

function TBooleanField.GetDefaultWidth: LongInt;
begin
  Result := Length(FText[True]);
  if Length(FText[False]) > Result then
    Result := Length(FText[False]);
end;

function TBooleanField.GetAsBoolean: Boolean;
var
  B: WordBool;
begin
  Result := GetData(@B) and B;
end;

function TBooleanField.GetAsInteger: LongInt;
begin
  Result := Ord(GetAsBoolean);
end;

function TBooleanField.GetAsVariant: Variant;
var
  B: WordBool;
begin
  if GetData(@B) then
    Result := Boolean(B)
  else
    Result := Null;
end;

function TBooleanField.GetAsString: string;
var
  B: WordBool;
begin
  Result := '';
  if GetData(@B) then
    Result := FText[Boolean(B)];
end;

procedure TBooleanField.SetAsBoolean(AValue: Boolean);
var
  B: WordBool;
begin
  B := AValue;
  SetData(@B);
end;

procedure TBooleanField.SetAsInteger(AValue: LongInt);
begin
  SetAsBoolean(AValue <> 0);
end;

procedure TBooleanField.SetVarValue(const AValue: Variant);
begin
  SetAsBoolean(AValue);
end;

{ the start of one of its texts is enough }
procedure TBooleanField.SetAsString(const AValue: string);
var
  B: Boolean;
begin
  if AValue = '' then
  begin
    Clear;
    Exit;
  end;
  for B := True downto False do
    if SameText(AValue, Copy(FText[B], 1, Length(AValue))) then
    begin
      SetAsBoolean(B);
      Exit;
    end;
  DatabaseErrorFmt(SNotABoolean, [AValue]);
end;

{ --- dates and times --- }

constructor TDateTimeField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftDateTime);
end;

procedure TDateTimeField.SetDisplayFormat(const AValue: string);
begin
  if FDisplayFormat = AValue then
    Exit;
  FDisplayFormat := AValue;
  PropertyChanged(True);
end;

function TDateTimeField.GetDataSize: Integer;
begin
  Result := SizeOf(TDateTime);
end;

function TDateTimeField.GetAsDateTime: TDateTime;
begin
  if not GetData(@Result, False) then
    Result := 0;
end;

function TDateTimeField.GetAsFloat: Double;
begin
  Result := GetAsDateTime;
end;

function TDateTimeField.GetAsVariant: Variant;
var
  D: TDateTime;
begin
  if GetData(@D, False) then
    Result := VarFromDateTime(D)
  else
    Result := Null;
end;

function TDateTimeField.GetAsString: string;
begin
  GetText(Result, False);
end;

procedure TDateTimeField.GetText(var AText: string; ADisplayText: Boolean);
var
  D: TDateTime;
  F: string;
begin
  AText := '';
  if not GetData(@D, False) then
    Exit;
  if ADisplayText and (FDisplayFormat <> '') then
    F := FDisplayFormat
  else if DataType = ftTime then
    F := DefaultFormatSettings.LongTimeFormat
  else if DataType = ftDate then
    F := DefaultFormatSettings.ShortDateFormat
  else
    F := 'c';
  AText := FormatDateTime(F, D);
end;

procedure TDateTimeField.SetAsDateTime(AValue: TDateTime);
begin
  SetData(@AValue, False);
end;

procedure TDateTimeField.SetAsFloat(AValue: Double);
begin
  SetAsDateTime(AValue);
end;

procedure TDateTimeField.SetVarValue(const AValue: Variant);
begin
  SetAsDateTime(VarToDateTime(AValue));
end;

procedure TDateTimeField.SetAsString(const AValue: string);
begin
  if AValue = '' then
    Clear
  else
    SetAsDateTime(StrToDateTime(AValue));
end;

constructor TDateField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftDate);
end;

constructor TTimeField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftTime);
end;

procedure TTimeField.SetAsString(const AValue: string);
begin
  if AValue = '' then
    Clear
  else
    SetAsDateTime(StrToTime(AValue));
end;

{ --- bytes --- }

constructor TBinaryField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
end;

class procedure TBinaryField.CheckTypeSize(AValue: LongInt);
begin
  if AValue < 0 then
    DatabaseErrorFmt(SInvalidFieldSize, [AValue]);
end;

{ an ftVarBytes field's first two bytes say how many it has }
function TBinaryField.GetValue(var AValue: TBytes): Boolean;
begin
  SetLength(AValue, DataSize);
  Result := (Length(AValue) > 0) and GetData(@AValue[0], True);
  if Result and (DataType = ftVarBytes) then
    AValue := Copy(AValue, SizeOf(Word), PWord(@AValue[0])^);
end;

function TBinaryField.GetAsBytes: TBytes;
begin
  if not GetValue(Result) then
    Result := nil;
end;

function TBinaryField.GetAsString: string;
begin
  Result := StringOf(GetAsBytes);
end;

function TBinaryField.GetAsVariant: Variant;
var
  B: TBytes;
begin
  if GetValue(B) then
    Result := B
  else
    Result := Null;
end;

procedure TBinaryField.SetAsBytes(const AValue: TBytes);
var
  Buf: TBytes;
  Start, Len: Integer;
begin
  SetLength(Buf, DataSize);
  Start := 0;
  if DataType = ftVarBytes then
    Start := SizeOf(Word);
  Len := Length(AValue);
  if Len > DataSize - Start then
    Len := DataSize - Start;
  if Start > 0 then
    PWord(@Buf[0])^ := Len;
  if Len > 0 then
    Move(AValue[0], Buf[Start], Len);
  SetData(Pointer(Buf), True);
end;

procedure TBinaryField.SetAsString(const AValue: string);
begin
  SetAsBytes(BytesOf(AValue));
end;

procedure TBinaryField.SetVarValue(const AValue: Variant);
var
  B: TBytes;
begin
  if VarIsArray(AValue) then
  begin
    B := AValue;
    SetAsBytes(B);
  end
  else
    SetAsString(AValue);
end;

constructor TBytesField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftBytes);
  FSize := 16;
end;

function TBytesField.GetDataSize: Integer;
begin
  Result := FSize;
end;

constructor TVarBytesField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftVarBytes);
end;

function TVarBytesField.GetDataSize: Integer;
begin
  Result := FSize + SizeOf(Word);
end;

{ --- blobs --- }

constructor TBlobField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftBlob);
end;

class function TBlobField.IsBlob: Boolean;
begin
  Result := True;
end;

function TBlobField.GetBlobStream(Mode: TBlobStreamMode): TStream;
begin
  Result := FDataSet.CreateBlobStream(Self, Mode);
end;

function TBlobField.GetBlobType: TBlobType;
begin
  Result := TBlobType(DataType);
end;

procedure TBlobField.SetBlobType(AValue: TBlobType);
begin
  SetFieldType(TFieldType(AValue));
end;

procedure TBlobField.SetFieldType(AValue: TFieldType);
begin
  if AValue in ftBlobTypes then
    SetDataType(AValue);
end;

procedure TBlobField.FreeBuffers;
begin
end;

function TBlobField.GetIsNull: Boolean;
var
  S: TStream;
begin
  if not FModified then
    Exit(inherited GetIsNull);
  S := GetBlobStream(bmRead);
  Result := (S = nil) or (S.Size = 0);
  S.Free;
end;

function TBlobField.GetBlobSize: LongInt;
var
  S: TStream;
begin
  Result := 0;
  S := GetBlobStream(bmRead);
  if S <> nil then
    Result := S.Size;
  S.Free;
end;

function TBlobField.GetAsBytes: TBytes;
var
  S: TStream;
begin
  Result := nil;
  S := GetBlobStream(bmRead);
  if S <> nil then
    try
      SetLength(Result, S.Size);
      if Length(Result) > 0 then
        S.ReadBuffer(Result[0], Length(Result));
    finally
      S.Free;
    end;
end;

procedure TBlobField.WriteBlob(Data: Pointer; Len: Integer);
var
  S: TStream;
begin
  S := GetBlobStream(bmWrite);
  try
    if Len > 0 then
      S.WriteBuffer(Data^, Len);
  finally
    S.Free;
  end;
end;

procedure TBlobField.SetAsBytes(const AValue: TBytes);
begin
  WriteBlob(Pointer(AValue), Length(AValue));
end;

procedure TBlobField.Clear;
begin
  GetBlobStream(bmWrite).Free;
end;

function TBlobField.GetAsAnsiString: AnsiString;
var
  Changed: string;
begin
  Result := StringOf(GetAsBytes);
  if FTransliterate and (Result <> '') then
  begin
    Changed := StringOfChar(#0, Length(Result) + 1);
    SetLength(Changed, FDataSet.Translate(PChar(Result), PChar(Changed), False));
    Result := Changed;
  end;
end;

procedure TBlobField.SetAsAnsiString(const AValue: AnsiString);
var
  Changed: string;
begin
  Changed := AValue;
  if FTransliterate and (AValue <> '') then
  begin
    Changed := StringOfChar(#0, Length(AValue) + 1);
    SetLength(Changed, FDataSet.Translate(PChar(AValue), PChar(Changed), True));
  end;
  WriteBlob(Pointer(Changed), Length(Changed));
end;

function TBlobField.GetAsString: string;
begin
  Result := GetAsAnsiString;
end;

procedure TBlobField.SetAsString(const AValue: string);
begin
  SetAsAnsiString(AValue);
end;

{ UTF-16 in the blob }
function TBlobField.GetAsUnicodeString: UnicodeString;
var
  B: TBytes;
  L: Integer;
begin
  B := GetAsBytes;
  L := Length(B);
  SetLength(B, L + 2);
  B[L] := 0;
  B[L + 1] := 0;
  Result := string(PWideChar(@B[0]));
end;

procedure TBlobField.SetAsUnicodeString(const AValue: UnicodeString);
var
  P: PWideChar;
  L: Integer;
begin
  P := PWideChar(AValue);
  L := 0;
  while Ord(P[L]) <> 0 do
    Inc(L);
  WriteBlob(P, L * SizeOf(WideChar));
end;

function TBlobField.GetAsVariant: Variant;
begin
  if IsNull then
    Result := Null
  else
    Result := GetAsString;
end;

procedure TBlobField.SetVarValue(const AValue: Variant);
begin
  if VarIsArray(AValue) then
    SetAsBytes(TBytes(AValue))
  else
    SetAsString(AValue);
end;

procedure TBlobField.GetText(var AText: string; ADisplayText: Boolean);
begin
  AText := GetClassDesc;
end;

procedure TBlobField.LoadFromStream(Stream: TStream);
var
  S: TStream;
begin
  S := GetBlobStream(bmWrite);
  try
    S.CopyFrom(Stream, 0);
  finally
    S.Free;
  end;
end;

procedure TBlobField.SaveToStream(Stream: TStream);
var
  S: TStream;
begin
  S := GetBlobStream(bmRead);
  try
    if S <> nil then
      Stream.CopyFrom(S, 0);
  finally
    S.Free;
  end;
end;

procedure TBlobField.LoadFromFile(const FileName: string);
var
  S: TFileStream;
begin
  S := TFileStream.Create(FileName, fmOpenRead or fmShareDenyWrite);
  try
    LoadFromStream(S);
  finally
    S.Free;
  end;
end;

procedure TBlobField.SaveToFile(const FileName: string);
var
  S: TFileStream;
begin
  S := TFileStream.Create(FileName, fmCreate);
  try
    SaveToStream(S);
  finally
    S.Free;
  end;
end;

constructor TMemoField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftMemo);
end;

function TMemoField.GetAsAnsiString: AnsiString;
begin
  Result := inherited GetAsAnsiString;
end;

procedure TMemoField.SetAsAnsiString(const AValue: AnsiString);
begin
  inherited SetAsAnsiString(AValue);
end;

function TMemoField.GetAsUnicodeString: UnicodeString;
begin
  Result := GetAsAnsiString;
end;

procedure TMemoField.SetAsUnicodeString(const AValue: UnicodeString);
begin
  SetAsAnsiString(AValue);
end;

function TMemoField.GetAsUTF8String: UTF8String;
begin
  Result := GetAsAnsiString;
end;

procedure TMemoField.SetAsUTF8String(const AValue: UTF8String);
begin
  SetAsAnsiString(AValue);
end;

constructor TWideMemoField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftWideMemo);
end;

function TWideMemoField.GetAsString: string;
begin
  Result := GetAsUnicodeString;
end;

procedure TWideMemoField.SetAsString(const AValue: string);
begin
  SetAsUnicodeString(AValue);
end;

function TWideMemoField.GetAsAnsiString: AnsiString;
begin
  Result := GetAsUnicodeString;
end;

procedure TWideMemoField.SetAsAnsiString(const AValue: AnsiString);
begin
  SetAsUnicodeString(AValue);
end;

function TWideMemoField.GetAsUTF8String: UTF8String;
begin
  Result := GetAsUnicodeString;
end;

procedure TWideMemoField.SetAsUTF8String(const AValue: UTF8String);
begin
  SetAsUnicodeString(AValue);
end;

function TWideMemoField.GetAsVariant: Variant;
begin
  if IsNull then
    Result := Null
  else
    Result := GetAsUnicodeString;
end;

procedure TWideMemoField.SetVarValue(const AValue: Variant);
begin
  SetAsUnicodeString(AValue);
end;

constructor TGraphicField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftGraphic);
end;

{ --- Variants: a pointer to one is what the dataset gets and gives --- }

constructor TAggregateField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FFieldKind := fkAggregate;
  FVisible := False;
  FPrecision := 15;
  FAlignment := taRightJustify;
end;

procedure TAggregateField.SetActive(AValue: Boolean);
begin
  FActive := AValue;
  PropertyChanged(False);
end;

procedure TAggregateField.SetCurrency(AValue: Boolean);
begin
  FCurrency := AValue;
  PropertyChanged(False);
end;

procedure TAggregateField.SetDisplayFormat(const AValue: string);
begin
  FDisplayFormat := AValue;
  PropertyChanged(False);
end;

procedure TAggregateField.SetExpression(const AValue: string);
begin
  FExpression := AValue;
  PropertyChanged(False);
end;

function TAggregateField.GetAsVariant: Variant;
begin
  Result := Null;
  if FActive and (FDataSet <> nil) and FDataSet.Active then
    Result := FDataSet.GetAggregateValue(Self);
end;

function TAggregateField.GetIsNull: Boolean;
begin
  Result := VarIsNull(GetAsVariant);
end;

function TAggregateField.GetCanModify: Boolean;
begin
  Result := False;
end;

function TAggregateField.GetAsBoolean: Boolean;
begin
  Result := GetAsFloat <> 0;
end;

function TAggregateField.GetAsDateTime: TDateTime;
begin
  Result := GetAsFloat;
end;

function TAggregateField.GetAsFloat: Double;
var
  V: Variant;
begin
  Result := 0;
  V := GetAsVariant;
  if not VarIsNull(V) then
    Result := V;
end;

function TAggregateField.GetAsInteger: LongInt;
begin
  Result := Round(GetAsFloat);
end;

function TAggregateField.GetAsString: string;
begin
  GetText(Result, False);
end;

procedure TAggregateField.GetText(var AText: string; ADisplayText: Boolean);
var
  V: Variant;
begin
  AText := '';
  V := GetAsVariant;
  if VarIsNull(V) then
    Exit;
  if VarType(V) = varDate then
  begin
    if ADisplayText and (FDisplayFormat <> '') then
      AText := FormatDateTime(FDisplayFormat, V)
    else
      AText := DateTimeToStr(V);
  end
  else if VarIsStr(V) then
    AText := V
  else if ADisplayText and (FDisplayFormat <> '') then
    AText := FormatFloat(FDisplayFormat, V)
  else if FCurrency and ADisplayText then
    AText := FloatToStrF(V, ffCurrency, FPrecision, FormatSettings.CurrencyDecimals)
  else if FCurrency then
    AText := FloatToStrF(V, ffFixed, FPrecision, FormatSettings.CurrencyDecimals)
  else
    AText := FloatToStrF(V, ffGeneral, FPrecision, 0);
end;

constructor TVariantField.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  SetDataType(ftVariant);
end;

class procedure TVariantField.CheckTypeSize(AValue: Integer);
begin
end;

function TVariantField.GetDefaultWidth: Integer;
begin
  Result := 15;
end;

function TVariantField.GetAsVariant: Variant;
begin
  if not GetData(@Result) then
    Result := Null;
end;

procedure TVariantField.SetVarValue(const AValue: Variant);
begin
  SetData(@AValue);
end;

function TVariantField.GetAsBoolean: Boolean;
begin
  Result := GetAsVariant;
end;

function TVariantField.GetAsDateTime: TDateTime;
begin
  Result := VarToDateTime(GetAsVariant);
end;

function TVariantField.GetAsFloat: Double;
begin
  Result := GetAsVariant;
end;

function TVariantField.GetAsInteger: LongInt;
begin
  Result := GetAsVariant;
end;

function TVariantField.GetAsString: string;
begin
  Result := VarToStr(GetAsVariant);
end;

function TVariantField.GetAsWideString: WideString;
begin
  Result := VarToWideStr(GetAsVariant);
end;

procedure TVariantField.SetAsBoolean(AValue: Boolean);
begin
  SetVarValue(AValue);
end;

procedure TVariantField.SetAsDateTime(AValue: TDateTime);
begin
  SetVarValue(VarFromDateTime(AValue));
end;

procedure TVariantField.SetAsFloat(AValue: Double);
begin
  SetVarValue(AValue);
end;

procedure TVariantField.SetAsInteger(AValue: LongInt);
begin
  SetVarValue(AValue);
end;

procedure TVariantField.SetAsString(const AValue: string);
begin
  SetVarValue(AValue);
end;

procedure TVariantField.SetAsWideString(const AValue: WideString);
begin
  SetVarValue(AValue);
end;
