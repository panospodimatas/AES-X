{ ncstdctrls_imp.inc - the code of ncstdctrls.inc's classes; made by ncompgen, do not edit }

{ TCustomLabel }

class function TCustomLabel.NCWord: string;
begin
  Result := 'label';
end;

function TCustomLabel.GetCaption: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Caption', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomLabel.SetCaption(const Value: string);
begin
  NCSet(Self, 'Caption', NCArgS(Value));
end;

{ TCustomButton }

class function TCustomButton.NCWord: string;
begin
  Result := 'button';
end;

function TCustomButton.GetCaption: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Caption', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomButton.SetCaption(const Value: string);
begin
  NCSet(Self, 'Caption', NCArgS(Value));
end;

{ TCustomCheckBox }

class function TCustomCheckBox.NCWord: string;
begin
  Result := 'check';
end;

function TCustomCheckBox.GetCaption: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Caption', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomCheckBox.SetCaption(const Value: string);
begin
  NCSet(Self, 'Caption', NCArgS(Value));
end;

function TCustomCheckBox.GetChecked: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Checked', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomCheckBox.SetChecked(Value: Boolean);
begin
  NCSet(Self, 'Checked', NCArgB(Value));
end;

{ TCustomCheckBox3 }

class function TCustomCheckBox3.NCWord: string;
begin
  Result := 'check3';
end;

function TCustomCheckBox3.GetCaption: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Caption', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomCheckBox3.SetCaption(const Value: string);
begin
  NCSet(Self, 'Caption', NCArgS(Value));
end;

function TCustomCheckBox3.GetChecked: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Checked', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomCheckBox3.SetChecked(Value: Boolean);
begin
  NCSet(Self, 'Checked', NCArgB(Value));
end;

{ TCustomRadioButton }

class function TCustomRadioButton.NCWord: string;
begin
  Result := 'radio';
end;

function TCustomRadioButton.GetCaption: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Caption', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomRadioButton.SetCaption(const Value: string);
begin
  NCSet(Self, 'Caption', NCArgS(Value));
end;

function TCustomRadioButton.GetChecked: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Checked', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomRadioButton.SetChecked(Value: Boolean);
begin
  NCSet(Self, 'Checked', NCArgB(Value));
end;

{ TCustomEdit }

class function TCustomEdit.NCWord: string;
begin
  Result := 'edit';
end;

function TCustomEdit.GetText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Text', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomEdit.SetText(const Value: string);
begin
  NCSet(Self, 'Text', NCArgS(Value));
end;

function TCustomEdit.GetReadOnly: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ReadOnly', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomEdit.SetReadOnly(Value: Boolean);
begin
  NCSet(Self, 'ReadOnly', NCArgB(Value));
end;

{ TCustomComboBox }

class function TCustomComboBox.NCWord: string;
begin
  Result := 'combo';
end;

function TCustomComboBox.GetText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Text', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomComboBox.SetText(const Value: string);
begin
  NCSet(Self, 'Text', NCArgS(Value));
end;

function TCustomComboBox.GetItemIndex: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ItemIndex', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomComboBox.SetItemIndex(Value: Integer);
begin
  NCSet(Self, 'ItemIndex', NCArgI(Value));
end;

function TCustomComboBox.GetItems: TStrings;
begin
  Result := NCItems;
end;

procedure TCustomComboBox.SetItems(const Value: TStrings);
begin
  NCItems.Assign(Value);
end;

procedure TCustomComboBox.Clear;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Clear', @A[0], 0);
end;

{ TCustomDropDownList }

class function TCustomDropDownList.NCWord: string;
begin
  Result := 'popup';
end;

function TCustomDropDownList.GetItemIndex: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ItemIndex', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDropDownList.SetItemIndex(Value: Integer);
begin
  NCSet(Self, 'ItemIndex', NCArgI(Value));
end;

function TCustomDropDownList.GetItems: TStrings;
begin
  Result := NCItems;
end;

procedure TCustomDropDownList.SetItems(const Value: TStrings);
begin
  NCItems.Assign(Value);
end;

procedure TCustomDropDownList.Clear;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Clear', @A[0], 0);
end;

function TCustomDropDownList.GetText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Text', @A[0], 0);
  Result := NCValStr(V);
end;

{ TCustomListBox }

class function TCustomListBox.NCWord: string;
begin
  Result := 'listbox';
end;

function TCustomListBox.GetItemIndex: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ItemIndex', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomListBox.SetItemIndex(Value: Integer);
begin
  NCSet(Self, 'ItemIndex', NCArgI(Value));
end;

function TCustomListBox.GetItems: TStrings;
begin
  Result := NCItems;
end;

procedure TCustomListBox.SetItems(const Value: TStrings);
begin
  NCItems.Assign(Value);
end;

procedure TCustomListBox.Clear;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Clear', @A[0], 0);
end;

function TCustomListBox.GetText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Text', @A[0], 0);
  Result := NCValStr(V);
end;

{ TCustomScrollBar }

class function TCustomScrollBar.NCWord: string;
begin
  Result := 'scrollbar';
end;

function TCustomScrollBar.GetMin: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Min', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomScrollBar.SetMin(Value: Integer);
begin
  NCSet(Self, 'Min', NCArgI(Value));
end;

function TCustomScrollBar.GetMax: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Max', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomScrollBar.SetMax(Value: Integer);
begin
  NCSet(Self, 'Max', NCArgI(Value));
end;

function TCustomScrollBar.GetPosition: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Position', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomScrollBar.SetPosition(Value: Integer);
begin
  NCSet(Self, 'Position', NCArgI(Value));
end;

function TCustomScrollBar.GetSmallChange: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'SmallChange', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomScrollBar.SetSmallChange(Value: Integer);
begin
  NCSet(Self, 'SmallChange', NCArgI(Value));
end;

function TCustomScrollBar.GetLargeChange: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'LargeChange', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomScrollBar.SetLargeChange(Value: Integer);
begin
  NCSet(Self, 'LargeChange', NCArgI(Value));
end;

function TCustomScrollBar.GetPageSize: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'PageSize', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomScrollBar.SetPageSize(Value: Integer);
begin
  NCSet(Self, 'PageSize', NCArgI(Value));
end;

{ TCustomMemo }

class function TCustomMemo.NCWord: string;
begin
  Result := 'textview';
end;

function TCustomMemo.GetText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Text', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomMemo.SetText(const Value: string);
begin
  NCSet(Self, 'Text', NCArgS(Value));
end;

{ TCustomGroupBox }

class function TCustomGroupBox.NCWord: string;
begin
  Result := 'groupbox';
end;

function TCustomGroupBox.GetCaption: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Caption', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomGroupBox.SetCaption(const Value: string);
begin
  NCSet(Self, 'Caption', NCArgS(Value));
end;

{ TCustomStaticText }

class function TCustomStaticText.NCWord: string;
begin
  Result := 'statictext';
end;

function TCustomStaticText.GetCaption: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Caption', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomStaticText.SetCaption(const Value: string);
begin
  NCSet(Self, 'Caption', NCArgS(Value));
end;

