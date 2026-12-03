{ ncchecklst_imp.inc - the code of ncchecklst.inc's classes; made by ncompgen, do not edit }

{ TCustomCheckListBox }

class function TCustomCheckListBox.NCWord: string;
begin
  Result := 'checklistbox';
end;

function TCustomCheckListBox.GetItemIndex: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ItemIndex', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomCheckListBox.SetItemIndex(Value: Integer);
begin
  NCSet(Self, 'ItemIndex', NCArgI(Value));
end;

function TCustomCheckListBox.GetItems: TStrings;
begin
  Result := NCItems;
end;

procedure TCustomCheckListBox.SetItems(const Value: TStrings);
begin
  NCItems.Assign(Value);
end;

procedure TCustomCheckListBox.Clear;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Clear', @A[0], 0);
end;

function TCustomCheckListBox.GetText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Text', @A[0], 0);
  Result := NCValStr(V);
end;

