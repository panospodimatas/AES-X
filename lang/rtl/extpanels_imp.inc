{ ExtCtrls's panels that place what is in them (extpanels.inc) }

procedure ax_set_flow(Panel: Pointer; Style, Wrap: Integer); cdecl; external;
procedure ax_set_grid_panel(Panel: Pointer; Cols, Rows: Integer); cdecl; external;
procedure ax_set_grid_panel_expand(Panel: Pointer; Style: Integer); cdecl; external;
function ax_grid_panel_count(Panel: Pointer; Row: Integer): Integer; cdecl; external;
procedure ax_grid_panel_line(Panel: Pointer; Row, I, Style: Integer; Value: Double); cdecl; external;
procedure ax_grid_panel_put(Panel, C: Pointer; Col, Row, ColSpan, RowSpan: Integer); cdecl; external;
function ax_grid_panel_where(Panel, C: Pointer; Col, Row, ColSpan, RowSpan: PInteger): Integer; cdecl; external;
function ax_grid_panel_cell(Panel: Pointer; Col, Row: Integer; X1, Y1, X2, Y2: PInteger): Integer; cdecl; external;
function ax_child_index(C: Pointer): Integer; cdecl; external;
procedure ax_set_child_index(C: Pointer; Index: Integer); cdecl; external;

{ TCustomFlowPanel }

procedure TCustomFlowPanel.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  ax_set_flow(npg_bind_control(ABind), Ord(FFlowStyle), Ord(not FNotWrap));
end;

procedure TCustomFlowPanel.SetFlowStyle(Value: TFlowStyle);
begin
  FFlowStyle := Value;
  ax_set_flow(Handle, Ord(FFlowStyle), Ord(not FNotWrap));
end;

function TCustomFlowPanel.GetAutoWrap: Boolean;
begin
  Result := not FNotWrap;
end;

procedure TCustomFlowPanel.SetAutoWrap(Value: Boolean);
begin
  FNotWrap := not Value;
  ax_set_flow(Handle, Ord(FFlowStyle), Ord(Value));
end;

function TCustomFlowPanel.GetControlIndex(AControl: TControl): Integer;
begin
  Result := -1;
  if (AControl <> nil) and (AControl.Parent = Self) then
    Result := ax_child_index(AControl.NPHandle);
end;

procedure TCustomFlowPanel.SetControlIndex(AControl: TControl; Index: Integer);
begin
  if GetControlIndex(AControl) >= 0 then
    ax_set_child_index(AControl.NPHandle, Index);
end;

{ TCellItem }

constructor TCellItem.Create(ACollection: TCollection);
begin
  FSizeStyle := ssPercent;
  FValue := 50;
  inherited Create(ACollection);
end;

procedure TCellItem.Assign(Source: TPersistent);
begin
  if Source is TCellItem then
  begin
    FSizeStyle := TCellItem(Source).FSizeStyle;
    FValue := TCellItem(Source).FValue;
    Changed(False);
  end
  else
    inherited Assign(Source);
end;

procedure TCellItem.SetSizeStyle(Value: TSizeStyle);
begin
  FSizeStyle := Value;
  Changed(False);
end;

procedure TCellItem.SetValue(Value: Double);
begin
  FValue := Value;
  Changed(False);
end;

function TCellItem.GetSize: Integer;
var
  R: TRect;
begin
  Result := 0;
  if Collection = nil then
    Exit;
  if TCellCollection(Collection).FRows then
  begin
    R := TCellCollection(Collection).Owner.CellRect[0, Index];
    Result := R.Bottom - R.Top;
  end
  else
  begin
    R := TCellCollection(Collection).Owner.CellRect[Index, 0];
    Result := R.Right - R.Left;
  end;
end;

{ TCellCollection }

function TCellCollection.Owner: TCustomGridPanel;
begin
  Result := TCustomGridPanel(GetOwner);
end;

procedure TCellCollection.Update(Item: TCollectionItem);
var
  P: Pointer;
  I, First, Last: Integer;
  C: TCellItem;
begin
  if FReading or (Owner = nil) then
    Exit;
  P := Owner.Handle;
  if FRows then
    ax_set_grid_panel(P, ax_grid_panel_count(P, 0), Count)
  else
    ax_set_grid_panel(P, Count, ax_grid_panel_count(P, 1));
  First := 0;
  Last := Count - 1;
  if Item <> nil then
  begin
    First := Item.Index;
    Last := First;
  end;
  for I := First to Last do
  begin
    C := TCellItem(inherited Items[I]);
    ax_grid_panel_line(P, Ord(FRows), I, Ord(C.FSizeStyle), C.FValue);
  end;
end;

{ the rows, the columns the panel made itself for its controls }
procedure TCellCollection.Sync;
var
  N: Integer;
  C: TCellItem;
begin
  N := ax_grid_panel_count(Owner.Handle, Ord(FRows));
  if (Count >= N) or FReading or (UpdateCount > 0) then
    Exit;
  FReading := True;
  try
    while Count < N do
    begin
      C := TCellItem(inherited Add);
      C.FSizeStyle := ssAuto;
      C.FValue := 0;
    end;
  finally
    FReading := False;
  end;
end;

constructor TColumnCollection.Create(AOwner: TPersistent);
begin
  inherited Create(AOwner, TColumnItem);
end;

function TColumnCollection.Add: TColumnItem;
begin
  Result := TColumnItem(inherited Add);
end;

function TColumnCollection.GetCell(Index: Integer): TColumnItem;
begin
  Result := TColumnItem(inherited Items[Index]);
end;

procedure TColumnCollection.SetCell(Index: Integer; Value: TColumnItem);
begin
  Items[Index].Assign(Value);
end;

constructor TRowCollection.Create(AOwner: TPersistent);
begin
  inherited Create(AOwner, TRowItem);
  FRows := True;
end;

function TRowCollection.Add: TRowItem;
begin
  Result := TRowItem(inherited Add);
end;

function TRowCollection.GetCell(Index: Integer): TRowItem;
begin
  Result := TRowItem(inherited Items[Index]);
end;

procedure TRowCollection.SetCell(Index: Integer; Value: TRowItem);
begin
  Items[Index].Assign(Value);
end;

{ TControlItem }

constructor TControlItem.Create(ACollection: TCollection);
begin
  FColumnSpan := 1;
  FRowSpan := 1;
  inherited Create(ACollection);
end;

destructor TControlItem.Destroy;
var
  P: TCustomGridPanel;
begin
  if (FControl <> nil) and (Collection <> nil) then
  begin
    P := TControlCollection(Collection).Owner;
    if (P <> nil) and not (csDestroying in P.ComponentState) then
      ax_grid_panel_put(P.Handle, FControl.NPHandle, -1, -1, 1, 1);
  end;
  FControl := nil;
  inherited Destroy;
end;

procedure TControlItem.Assign(Source: TPersistent);
var
  C: TControlItem;
begin
  if Source is TControlItem then
  begin
    C := TControlItem(Source);
    FColumn := C.FColumn;
    FRow := C.FRow;
    FColumnSpan := C.FColumnSpan;
    FRowSpan := C.FRowSpan;
    SetControl(C.FControl);
  end
  else
    inherited Assign(Source);
end;

procedure TControlItem.Place;
begin
  if (FControl <> nil) and (Collection <> nil) then
    ax_grid_panel_put(TControlCollection(Collection).Owner.Handle, FControl.NPHandle, FColumn, FRow, FColumnSpan, FRowSpan);
end;

procedure TControlItem.SetControl(Value: TControl);
var
  P: TCustomGridPanel;
begin
  if Value = FControl then
  begin
    Place;
    Exit;
  end;
  P := TControlCollection(Collection).Owner;
  if (Value <> nil) and (Value = TControl(P)) then
    raise EGridPanelException.Create('A grid panel cannot be in a cell of its own');
  if FControl <> nil then
    ax_grid_panel_put(P.Handle, FControl.NPHandle, -1, -1, 1, 1);
  FControl := Value;
  if Value <> nil then
    Value.FreeNotification(P);
  Place;
end;

procedure TControlItem.SetLocation(AColumn, ARow: Integer; APushed: Boolean = False);
var
  Other: TControlItem;
begin
  Other := TControlCollection(Collection).ControlItems[AColumn, ARow];
  if (Other <> nil) and (Other <> Self) then
  begin
    Other.FColumn := FColumn;
    Other.FRow := FRow;
    Other.Place;
  end;
  FColumn := AColumn;
  FRow := ARow;
  Place;
end;

procedure TControlItem.SetColumn(Value: Integer);
begin
  FColumn := Value;
  Place;
end;

procedure TControlItem.SetRow(Value: Integer);
begin
  FRow := Value;
  Place;
end;

function TControlItem.GetColumnSpan: TCellSpan;
begin
  Result := FColumnSpan;
end;

procedure TControlItem.SetColumnSpan(Value: TCellSpan);
begin
  FColumnSpan := Value;
  Place;
end;

function TControlItem.GetRowSpan: TCellSpan;
begin
  Result := FRowSpan;
end;

procedure TControlItem.SetRowSpan(Value: TCellSpan);
begin
  FRowSpan := Value;
  Place;
end;

{ TControlCollection }

constructor TControlCollection.Create(AOwner: TPersistent);
begin
  inherited Create(AOwner, TControlItem);
end;

function TControlCollection.Owner: TCustomGridPanel;
begin
  Result := TCustomGridPanel(GetOwner);
end;

function TControlCollection.GetAt(Index: Integer): TControlItem;
begin
  Result := TControlItem(inherited Items[Index]);
end;

procedure TControlCollection.SetAt(Index: Integer; Value: TControlItem);
begin
  Items[Index].Assign(Value);
end;

function TControlCollection.Add: TControlItem;
begin
  Result := TControlItem(inherited Add);
end;

{ the cells the panel gave its controls itself; those of controls that are its no more }
procedure TControlCollection.Sync;
var
  I, C, R, CS, RS: Integer;
  K: TControl;
  T: TControlItem;
begin
  if FReading or (UpdateCount > 0) then
    Exit;
  FReading := True;
  try
    for I := 0 to Owner.ControlCount - 1 do
    begin
      K := Owner.Controls[I];
      if (ax_grid_panel_where(Owner.Handle, K.NPHandle, @C, @R, @CS, @RS) <> 0) and (IndexOf(K) < 0) then
      begin
        T := Add;
        T.FControl := K;
        T.FColumn := C;
        T.FRow := R;
        T.FColumnSpan := CS;
        T.FRowSpan := RS;
        K.FreeNotification(Owner);
      end;
    end;
    for I := Count - 1 downto 0 do
      if (Items[I].FControl <> nil) and
         (ax_grid_panel_where(Owner.Handle, Items[I].FControl.NPHandle, @C, @R, @CS, @RS) = 0) then
      begin
        Items[I].FControl := nil;
        Delete(I);
      end;
  finally
    FReading := False;
  end;
end;

function TControlCollection.IndexOf(AControl: TControl): Integer;
begin
  for Result := 0 to Count - 1 do
    if Items[Result].FControl = AControl then
      Exit;
  Result := -1;
end;

function TControlCollection.GetControlItem(AColumn, ARow: Integer): TControlItem;
var
  I: Integer;
begin
  for I := 0 to Count - 1 do
  begin
    Result := Items[I];
    if (Result.FControl <> nil) and (AColumn >= Result.FColumn) and (AColumn < Result.FColumn + Result.FColumnSpan) and
       (ARow >= Result.FRow) and (ARow < Result.FRow + Result.FRowSpan) then
      Exit;
  end;
  Result := nil;
end;

function TControlCollection.GetControl(AColumn, ARow: Integer): TControl;
var
  T: TControlItem;
begin
  T := GetControlItem(AColumn, ARow);
  Result := nil;
  if T <> nil then
    Result := T.FControl;
end;

procedure TControlCollection.SetControl(AColumn, ARow: Integer; Value: TControl);
var
  T: TControlItem;
begin
  T := GetControlItem(AColumn, ARow);
  if T <> nil then
    T.Control := Value
  else if Value <> nil then
    AddControl(Value, AColumn, ARow);
end;

procedure TControlCollection.AddControl(AControl: TControl; AColumn: Integer = -1; ARow: Integer = -1);
var
  T: TControlItem;
  C, R, I: Integer;

  function Free(AC, AR: Integer): Boolean;
  var
    K: TControlItem;
  begin
    K := GetControlItem(AC, AR);
    Result := (K = nil) or (K.FControl = AControl);
  end;

begin
  if AControl = nil then
    Exit;
  if AControl = TControl(Owner) then
    raise EGridPanelException.Create('A grid panel cannot be in a cell of its own');
  C := AColumn;
  R := ARow;
  if (C < 0) or (R < 0) then
  begin
    for I := 0 to Owner.CellCount - 1 do
    begin
      C := I mod Owner.ColumnCollection.Count;
      R := I div Owner.ColumnCollection.Count;
      if ((AColumn < 0) or (C = AColumn)) and ((ARow < 0) or (R = ARow)) and Free(C, R) then
        Break;
      C := -1;
    end;
    if C < 0 then
    begin
      if Owner.ExpandStyle = emFixedSize then
        raise EGridPanelException.Create('The grid panel has no free cell');
      if (ARow >= 0) or ((AColumn < 0) and (Owner.ExpandStyle = emAddColumns)) then
      begin
        Owner.ColumnCollection.Add.SizeStyle := ssAuto;
        C := Owner.ColumnCollection.Count - 1;
        R := ARow;
        if R < 0 then
          R := 0;
      end
      else
      begin
        Owner.RowCollection.Add.SizeStyle := ssAuto;
        R := Owner.RowCollection.Count - 1;
        C := AColumn;
        if C < 0 then
          C := 0;
      end;
    end;
  end;
  I := IndexOf(AControl);
  if I >= 0 then
    T := Items[I]
  else
    T := Add;
  T.FColumn := C;
  T.FRow := R;
  T.Control := AControl;
end;

procedure TControlCollection.RemoveControl(AControl: TControl);
var
  I: Integer;
begin
  I := IndexOf(AControl);
  if I >= 0 then
    Delete(I);
end;

{ TCustomGridPanel }

destructor TCustomGridPanel.Destroy;
begin
  inherited Destroy;
  FControls.Free;
  FColumns.Free;
  FRows.Free;
end;

procedure TCustomGridPanel.NPAttach(ABind: Pointer);
var
  P: Pointer;
  I: Integer;
begin
  inherited NPAttach(ABind);
  P := npg_bind_control(ABind);
  ax_set_grid_panel(P, 2, 2);
  for I := 0 to 1 do
  begin
    ax_grid_panel_line(P, 0, I, Ord(ssPercent), 50);
    ax_grid_panel_line(P, 1, I, Ord(ssPercent), 50);
  end;
end;

procedure TCustomGridPanel.Notification(AComponent: TComponent; Operation: TOperation);
var
  I: Integer;
begin
  inherited Notification(AComponent, Operation);
  if (Operation <> opRemove) or (FControls = nil) or (csDestroying in ComponentState) then
    Exit;
  for I := FControls.Count - 1 downto 0 do
    if TComponent(FControls[I].FControl) = AComponent then
    begin
      FControls[I].FControl := nil;
      FControls.Delete(I);
    end;
end;

function TCustomGridPanel.GetColumns: TColumnCollection;
begin
  if FColumns = nil then
  begin
    FColumns := TColumnCollection.Create(Self);
    FColumns.FReading := True;
    FColumns.Add;
    FColumns.Add;
    FColumns.FReading := False;
  end;
  FColumns.Sync;
  Result := FColumns;
end;

procedure TCustomGridPanel.SetColumns(Value: TColumnCollection);
begin
  ColumnCollection.Assign(Value);
end;

function TCustomGridPanel.GetRows: TRowCollection;
begin
  if FRows = nil then
  begin
    FRows := TRowCollection.Create(Self);
    FRows.FReading := True;
    FRows.Add;
    FRows.Add;
    FRows.FReading := False;
  end;
  FRows.Sync;
  Result := FRows;
end;

procedure TCustomGridPanel.SetRows(Value: TRowCollection);
begin
  RowCollection.Assign(Value);
end;

function TCustomGridPanel.GetControls: TControlCollection;
begin
  if FControls = nil then
    FControls := TControlCollection.Create(Self);
  FControls.Sync;
  Result := FControls;
end;

procedure TCustomGridPanel.SetControls(Value: TControlCollection);
begin
  ControlCollection.Assign(Value);
end;

procedure TCustomGridPanel.SetExpandStyle(Value: TGridPanelExpandStyle);
begin
  FExpandStyle := Value;
  ax_set_grid_panel_expand(Handle, Ord(Value));
end;

function TCustomGridPanel.GetCellCount: Integer;
begin
  Result := ax_grid_panel_count(Handle, 0) * ax_grid_panel_count(Handle, 1);
end;

function TCustomGridPanel.GetCellRect(AColumn, ARow: Integer): TRect;
begin
  ax_grid_panel_cell(Handle, AColumn, ARow, @Result.Left, @Result.Top, @Result.Right, @Result.Bottom);
end;

function TCustomGridPanel.GetCellSize(AColumn, ARow: Integer): TPoint;
var
  R: TRect;
begin
  R := GetCellRect(AColumn, ARow);
  Result.X := R.Right - R.Left;
  Result.Y := R.Bottom - R.Top;
end;

function TCustomGridPanel.IsColumnEmpty(AColumn: Integer): Boolean;
var
  I: Integer;
begin
  Result := False;
  for I := 0 to RowCollection.Count - 1 do
    if ControlCollection.ControlItems[AColumn, I] <> nil then
      Exit;
  Result := True;
end;

function TCustomGridPanel.IsRowEmpty(ARow: Integer): Boolean;
var
  I: Integer;
begin
  Result := False;
  for I := 0 to ColumnCollection.Count - 1 do
    if ControlCollection.ControlItems[I, ARow] <> nil then
      Exit;
  Result := True;
end;
