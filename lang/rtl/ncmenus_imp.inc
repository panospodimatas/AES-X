{ ncmenus_imp.inc - the code of ncmenus.inc's classes; made by ncompgen, do not edit }

{ TCustomMenuItem }

class function TCustomMenuItem.NCWord: string;
begin
  Result := 'item';
end;

function TCustomMenuItem.GetEnabled: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Enabled', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomMenuItem.SetEnabled(Value: Boolean);
begin
  NCSet(Self, 'Enabled', NCArgB(Value));
end;

function TCustomMenuItem.GetVisible: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Visible', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomMenuItem.SetVisible(Value: Boolean);
begin
  NCSet(Self, 'Visible', NCArgB(Value));
end;

function TCustomMenuItem.GetCaption: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Caption', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomMenuItem.SetCaption(const Value: string);
begin
  NCSet(Self, 'Caption', NCArgS(Value));
end;

function TCustomMenuItem.GetChecked: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Checked', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomMenuItem.SetChecked(Value: Boolean);
begin
  NCSet(Self, 'Checked', NCArgB(Value));
end;

{ TCustomPopupMenu }

class function TCustomPopupMenu.NCWord: string;
begin
  Result := 'popupmenu';
end;

function TCustomPopupMenu.GetCount: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Count', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomPopupMenu.Popup(AX: Integer; AY: Integer);
var
  A: array[0..1] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AX);
  A[1] := NCArgI(AY);
  V := NCCall(Self, 'Popup', @A[0], 2);
end;

procedure TCustomPopupMenu.PopupAtCursor;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'PopupAtCursor', @A[0], 0);
end;

