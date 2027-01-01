{ ComCtrls's small controls (comctrlsy.inc) on AESXCL's functions }

procedure ax_set_section_click(C: Pointer; I, AOn: Integer); cdecl; external;
procedure ax_set_section_image(C: Pointer; I, Image: Integer); cdecl; external;
procedure ax_hot_key_field(C: Pointer); cdecl; external;
function ax_hot_key(C: Pointer): Integer; cdecl; external;
procedure ax_set_hot_key(C: Pointer; Key: Integer); cdecl; external;
procedure ax_set_hot_key_rules(C: Pointer; Bad, Instead: Integer); cdecl; external;
procedure npg_draws_items(Bind: Pointer; Draw, Measure: Integer); external;
procedure ax_set_items_own(C: Pointer; AOn: Integer); cdecl; external;

{ THeaderSection }

constructor THeaderSection.Create(ACollection: TCollection);
begin
  FWidth := 50;
  FMaxWidth := 10000;
  FImageIndex := -1;
  inherited Create(ACollection);
end;

procedure THeaderSection.Assign(Source: TPersistent);
var
  S: THeaderSection;
begin
  if Source is THeaderSection then
  begin
    S := THeaderSection(Source);
    FText := S.FText;
    FWidth := S.Width;
    FMinWidth := S.FMinWidth;
    FMaxWidth := S.FMaxWidth;
    FAlignment := S.FAlignment;
    FNoClick := S.FNoClick;
    FImageIndex := S.FImageIndex;
    FStyle := S.FStyle;
    Changed(False);
  end
  else
    inherited Assign(Source);
end;

function THeaderSection.GetDisplayName: string;
begin
  Result := FText;
  if Result = '' then
    Result := inherited GetDisplayName;
end;

procedure THeaderSection.SetText(const Value: string);
begin
  FText := Value;
  Changed(False);
end;

function THeaderSection.GetWidth: Integer;
begin
  Result := FWidth;
end;

{ within MinWidth and MaxWidth }
procedure THeaderSection.SetWidth(Value: Integer);
begin
  if Value > FMaxWidth then
    Value := FMaxWidth;
  if Value < FMinWidth then
    Value := FMinWidth;
  FWidth := Value;
  Changed(False);
end;

procedure THeaderSection.SetMinWidth(Value: Integer);
begin
  FMinWidth := Value;
  SetWidth(FWidth);
end;

procedure THeaderSection.SetMaxWidth(Value: Integer);
begin
  FMaxWidth := Value;
  SetWidth(FWidth);
end;

procedure THeaderSection.SetAlignment(Value: TAlignment);
begin
  FAlignment := Value;
  Changed(False);
end;

procedure THeaderSection.SetImageIndex(Value: Integer);
begin
  FImageIndex := Value;
  Changed(False);
end;

function THeaderSection.GetAllowClick: Boolean;
begin
  Result := not FNoClick;
end;

procedure THeaderSection.SetAllowClick(Value: Boolean);
begin
  FNoClick := not Value;
  Changed(False);
end;

function THeaderSection.GetLeft: Integer;
var
  I: Integer;
begin
  Result := 0;
  for I := 0 to Index - 1 do
    Inc(Result, THeaderSections(Collection)[I].FWidth);
end;

function THeaderSection.GetRight: Integer;
begin
  Result := GetLeft + FWidth;
end;

{ THeaderSections }

constructor THeaderSections.Create(AHeader: THeaderControl);
var
  I: Integer;
  S: THeaderSection;
  H: Pointer;
begin
  inherited Create(THeaderSection);
  FHeader := AHeader;
  { an .xfm's, AddSection's }
  FReading := True;
  H := FHeader.Handle;
  for I := 0 to ax_sections_count(H) - 1 do
  begin
    S := THeaderSection.Create(Self);
    S.FText := npg_cstr(ax_section_text(H, I));
    S.FWidth := ax_section_width(H, I);
    S.FAlignment := TAlignment(ax_section_alignment(H, I));
    S.FMinWidth := ax_section_has(H, I, 0);
    if ax_section_has(H, I, 1) > 0 then
      S.FMaxWidth := ax_section_has(H, I, 1);
    S.FImageIndex := ax_section_has(H, I, 2);
    S.FNoClick := ax_section_has(H, I, 3) = 0;
  end;
  FReading := False;
end;

function THeaderSections.GetOwner: TPersistent;
begin
  Result := FHeader;
end;

function THeaderSections.GetSection(Index: Integer): THeaderSection;
begin
  Result := THeaderSection(inherited Items[Index]);
end;

procedure THeaderSections.SetSection(Index: Integer; Value: THeaderSection);
begin
  Items[Index].Assign(Value);
end;

function THeaderSections.Add: THeaderSection;
begin
  Result := THeaderSection(inherited Add);
end;

function THeaderSections.Insert(Index: Integer): THeaderSection;
begin
  Result := THeaderSection(inherited Insert(Index));
end;

procedure THeaderSections.Update(Item: TCollectionItem);
var
  I, First, Last: Integer;
  H: Pointer;
  S: THeaderSection;
begin
  if FReading or (FHeader = nil) then
    Exit;
  H := FHeader.Handle;
  First := 0;
  Last := Count - 1;
  if (Item <> nil) and (ax_sections_count(H) = Count) then
  begin
    First := Item.Index;
    Last := First;
  end
  else
  begin
    ax_sections_clear(H);
    for I := 0 to Count - 1 do
      ax_sections_add(H, '', Items[I].FWidth);
  end;
  for I := First to Last do
  begin
    S := Items[I];
    ax_set_section_limits(H, I, S.FMinWidth, S.FMaxWidth);
    ax_set_section_text(H, I, PAnsiChar(S.FText));
    ax_set_section_width(H, I, S.FWidth);
    ax_set_section_alignment(H, I, Ord(S.FAlignment));
    ax_set_section_click(H, I, Ord(not S.FNoClick));
    ax_set_section_image(H, I, S.FImageIndex);
  end;
end;

{ THeaderControl }

destructor THeaderControl.Destroy;
begin
  inherited Destroy;
  FSections.Free;
end;

function THeaderControl.GetSections: THeaderSections;
begin
  if FSections = nil then
    FSections := THeaderSections.Create(Self);
  Result := FSections;
end;

procedure THeaderControl.SetSections(Value: THeaderSections);
begin
  Sections.Assign(Value);
end;

procedure THeaderControl.SetImages(Value: TImageList);
begin
  FImages := Value;
  if Value <> nil then
  begin
    Value.FreeNotification(Self);
    ax_set_images(Handle, Value.NPHandle);
  end
  else
    ax_set_images(Handle, nil);
end;

procedure THeaderControl.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if (Operation = opRemove) and (AComponent = FImages) then
    SetImages(nil);
end;

procedure THeaderControl.Click;
var
  I: Integer;
begin
  inherited Click;
  I := ax_clicked_section(Handle);
  if (I >= 0) and (I < Sections.Count) then
    SectionClick(Sections[I]);
end;

procedure THeaderControl.DoOther(Event: Integer);
var
  I: Integer;
begin
  if Event = leColumn then
  begin
    Click;
    Exit;
  end;
  if Event <> leColumnSized then
  begin
    inherited DoOther(Event);
    Exit;
  end;
  for I := 0 to Sections.Count - 1 do
    Sections[I].FWidth := ax_section_width(Handle, I);
  I := ax_clicked_section(Handle);
  if (I >= 0) and (I < Sections.Count) then
    SectionResize(Sections[I]);
end;

procedure THeaderControl.SectionClick(Section: THeaderSection);
begin
  if Assigned(FOnSectionClick) then
    FOnSectionClick(Self, Section);
end;

procedure THeaderControl.SectionResize(Section: THeaderSection);
begin
  if Assigned(FOnSectionResize) then
    FOnSectionResize(Self, Section);
end;

{ TCustomHotKey }

constructor TCustomHotKey.Create(AOwner: TComponent);
begin
  FModifiers := [hkAlt];
  FInvalidKeys := [hcNone, hcShift];
  inherited Create(AOwner);
end;

procedure TCustomHotKey.NPAttach(ABind: Pointer);
var
  H: Pointer;
begin
  inherited NPAttach(ABind);
  H := npg_bind_control(ABind);
  ax_hot_key_field(H);
  { Alt+A, as Delphi's }
  ax_set_hot_key(H, $8041);
end;

function TCustomHotKey.GetHotKey: TShortCut;
begin
  Result := TShortCut(ax_hot_key(Handle));
end;

procedure TCustomHotKey.SetHotKey(Value: TShortCut);
begin
  ax_set_hot_key(Handle, Value);
end;

procedure TCustomHotKey.Rules;
const
  Bits: array[THKInvalidKey] of Integer = (1, 2, 4, 16, 8, 32, 64, 128);
var
  Bad, Instead: Integer;
  K: THKInvalidKey;
begin
  Bad := 0;
  for K := hcNone to hcShiftCtrlAlt do
    if K in FInvalidKeys then
      Bad := Bad or Bits[K];
  Instead := 0;
  if hkShift in FModifiers then
    Instead := Instead or $2000;
  if hkCtrl in FModifiers then
    Instead := Instead or $4000;
  if hkAlt in FModifiers then
    Instead := Instead or $8000;
  ax_set_hot_key_rules(Handle, Bad, Instead);
end;

procedure TCustomHotKey.SetModifiers(Value: THKModifiers);
begin
  FModifiers := Value;
  Rules;
end;

procedure TCustomHotKey.SetInvalidKeys(Value: THKInvalidKeys);
begin
  FInvalidKeys := Value;
  Rules;
end;

function TCustomHotKey.GetAutoSize: Boolean;
begin
  Result := not FNotAuto;
end;

procedure TCustomHotKey.SetAutoSize(Value: Boolean);
begin
  FNotAuto := not Value;
end;

{ TComboExItem }

constructor TComboExItem.Create(ACollection: TCollection);
begin
  FImageIndex := -1;
  FSelectedImageIndex := -1;
  FOverlayImageIndex := -1;
  inherited Create(ACollection);
end;

procedure TComboExItem.Assign(Source: TPersistent);
var
  I: TComboExItem;
begin
  if Source is TComboExItem then
  begin
    I := TComboExItem(Source);
    FCaption := I.FCaption;
    FImageIndex := I.FImageIndex;
    FSelectedImageIndex := I.FSelectedImageIndex;
    FOverlayImageIndex := I.FOverlayImageIndex;
    FIndent := I.FIndent;
    FData := I.FData;
    Changed(False);
  end
  else
    inherited Assign(Source);
end;

function TComboExItem.GetDisplayName: string;
begin
  Result := FCaption;
  if Result = '' then
    Result := inherited GetDisplayName;
end;

procedure TComboExItem.SetCaption(const Value: string);
begin
  FCaption := Value;
  Changed(False);
end;

procedure TComboExItem.SetImageIndex(Value: Integer);
begin
  FImageIndex := Value;
  Changed(False);
end;

procedure TComboExItem.SetSelectedImageIndex(Value: Integer);
begin
  FSelectedImageIndex := Value;
  Changed(False);
end;

procedure TComboExItem.SetOverlayImageIndex(Value: Integer);
begin
  FOverlayImageIndex := Value;
  Changed(False);
end;

procedure TComboExItem.SetIndent(Value: Integer);
begin
  FIndent := Value;
  Changed(False);
end;

{ TComboExItems }

constructor TComboExItems.Create(ABox: TCustomComboBoxEx);
begin
  inherited Create(TComboExItem);
  FBox := ABox;
end;

function TComboExItems.GetOwner: TPersistent;
begin
  Result := FBox;
end;

function TComboExItems.GetItem(Index: Integer): TComboExItem;
begin
  Result := TComboExItem(inherited Items[Index]);
end;

procedure TComboExItems.SetItem(Index: Integer; Value: TComboExItem);
begin
  Items[Index].Assign(Value);
end;

function TComboExItems.Add: TComboExItem;
begin
  Result := TComboExItem(inherited Add);
end;

function TComboExItems.Insert(Index: Integer): TComboExItem;
begin
  Result := TComboExItem(inherited Insert(Index));
end;

function TComboExItems.AddItem(const Caption: string; const ImageIndex, SelectedImageIndex, OverlayImageIndex,
  Indent: Integer; Data: Pointer): TComboExItem;
begin
  BeginUpdate;
  try
    Result := Add;
    Result.FCaption := Caption;
    Result.FImageIndex := ImageIndex;
    Result.FSelectedImageIndex := SelectedImageIndex;
    Result.FOverlayImageIndex := OverlayImageIndex;
    Result.FIndent := Indent;
    Result.FData := Data;
  finally
    EndUpdate;
  end;
end;

{ those the program put in Items itself }
procedure TComboExItems.Sync;
var
  I: Integer;
begin
  if FReading or (UpdateCount > 0) or (FBox.Items.Count = Count) then
    Exit;
  FReading := True;
  try
    while Count > FBox.Items.Count do
      Delete(Count - 1);
    for I := 0 to FBox.Items.Count - 1 do
    begin
      if I >= Count then
        Add;
      Items[I].FCaption := FBox.Items[I];
    end;
  finally
    FReading := False;
  end;
end;

procedure TComboExItems.Update(Item: TCollectionItem);
var
  I, At: Integer;
  L: TStrings;
begin
  if FReading or (FBox = nil) then
    Exit;
  L := FBox.Items;
  if (Item <> nil) and (L.Count = Count) then
  begin
    I := Item.Index;
    if L[I] <> TComboExItem(Item).FCaption then
    begin
      At := FBox.ItemIndex;
      L[I] := TComboExItem(Item).FCaption;
      if At <> FBox.ItemIndex then
        FBox.ItemIndex := At;
    end
    else
      FBox.Invalidate;
    Exit;
  end;
  At := FBox.ItemIndex;
  L.BeginUpdate;
  try
    L.Clear;
    for I := 0 to Count - 1 do
      L.Add(Items[I].FCaption);
  finally
    L.EndUpdate;
  end;
  if (At >= 0) and (At < Count) then
    FBox.ItemIndex := At;
end;

{ TCustomComboBoxEx }

destructor TCustomComboBoxEx.Destroy;
begin
  inherited Destroy;
  FItemsEx.Free;
end;

procedure TCustomComboBoxEx.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  npg_draws_items(ABind, 1, 0);
  ax_set_items_own(npg_bind_control(ABind), 1);
end;

function TCustomComboBoxEx.GetItemsEx: TComboExItems;
begin
  if FItemsEx = nil then
    FItemsEx := TComboExItems.Create(Self);
  FItemsEx.Sync;
  Result := FItemsEx;
end;

procedure TCustomComboBoxEx.SetItemsEx(Value: TComboExItems);
begin
  ItemsEx.Assign(Value);
end;

procedure TCustomComboBoxEx.SetImages(Value: TImageList);
begin
  FImages := Value;
  if Value <> nil then
  begin
    Value.FreeNotification(Self);
    if ItemHeight < Value.Height + 2 then
      ItemHeight := Value.Height + 2;
  end;
  Invalidate;
end;

procedure TCustomComboBoxEx.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if (Operation = opRemove) and (AComponent = FImages) then
    FImages := nil;
end;

function TCustomComboBoxEx.GetExStyle: TComboBoxExStyle;
begin
  Result := csExDropDown;
  case inherited Style of
    csSimple: Result := csExSimple;
    csDropDown: Result := csExDropDown;
  else
    Result := csExDropDownList;
  end;
end;

procedure TCustomComboBoxEx.SetExStyle(Value: TComboBoxExStyle);
begin
  case Value of
    csExDropDown: inherited Style := csDropDown;
    csExSimple: inherited Style := csSimple;
  else
    inherited Style := csDropDownList;
  end;
  ax_set_items_own(Handle, 1);
end;

procedure TCustomComboBoxEx.DrawItem(Index: Integer; Rect: TRect; State: TOwnerDrawState);
var
  I: TComboExItem;
  X, N: Integer;
  InField: Boolean;
begin
  if Assigned(OnDrawItem) then
  begin
    inherited DrawItem(Index, Rect, State);
    Exit;
  end;
  Canvas.FillRect(Rect);
  if (Index < 0) or (Index >= Items.Count) then
    Exit;
  X := Rect.Left + 2;
  InField := odComboBoxEdit in State;
  if Index < ItemsEx.Count then
  begin
    I := ItemsEx[Index];
    if not InField then
      Inc(X, I.FIndent * 10);
    if FImages <> nil then
    begin
      N := I.FImageIndex;
      if InField and (I.FSelectedImageIndex >= 0) then
        N := I.FSelectedImageIndex;
      if N >= 0 then
        FImages.Draw(Canvas, X, (Rect.Top + Rect.Bottom - FImages.Height) div 2, N, Enabled);
      if I.FOverlayImageIndex >= 0 then
        FImages.Draw(Canvas, X, (Rect.Top + Rect.Bottom - FImages.Height) div 2, I.FOverlayImageIndex, Enabled);
      Inc(X, FImages.Width + 4);
    end;
  end;
  Canvas.TextOut(X, (Rect.Top + Rect.Bottom - Canvas.TextHeight('Ag')) div 2, Items[Index]);
end;
