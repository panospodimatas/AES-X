{ nccomctrls_imp.inc - the code of nccomctrls.inc's classes; made by ncompgen, do not edit }

{ TCustomTrackBar }

class function TCustomTrackBar.NCWord: string;
begin
  Result := 'slider';
end;

function TCustomTrackBar.GetPosition: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Position', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomTrackBar.SetPosition(Value: Integer);
begin
  NCSet(Self, 'Position', NCArgR(Value));
end;

function TCustomTrackBar.GetMin: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Min', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomTrackBar.SetMin(Value: Integer);
begin
  NCSet(Self, 'Min', NCArgR(Value));
end;

function TCustomTrackBar.GetMax: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Max', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomTrackBar.SetMax(Value: Integer);
begin
  NCSet(Self, 'Max', NCArgR(Value));
end;

{ TCustomUpDown }

class function TCustomUpDown.NCWord: string;
begin
  Result := 'updown';
end;

{ TCustomRichEditSelAttributes }

procedure TCustomRichEditSelAttributes.SetName(const Value: string);
begin
  NCSet(FOwner, FPrefix + '.Name', NCArgS(Value));
end;

procedure TCustomRichEditSelAttributes.SetSize(Value: Integer);
begin
  NCSet(FOwner, FPrefix + '.Size', NCArgR(Value));
end;

procedure TCustomRichEditSelAttributes.SetBold(Value: Boolean);
begin
  NCSet(FOwner, FPrefix + '.Bold', NCArgB(Value));
end;

procedure TCustomRichEditSelAttributes.SetItalic(Value: Boolean);
begin
  NCSet(FOwner, FPrefix + '.Italic', NCArgB(Value));
end;

procedure TCustomRichEditSelAttributes.SetColor(Value: TColor);
begin
  NCSet(FOwner, FPrefix + '.Color', NCArgI(Value));
end;

{ TCustomRichEdit }

class function TCustomRichEdit.NCWord: string;
begin
  Result := 'richedit';
end;

destructor TCustomRichEdit.Destroy;
begin
  FNCSelAttributes.Free;
  inherited Destroy;
end;

function TCustomRichEdit.GetSelAttributes: TCustomRichEditSelAttributes;
begin
  if FNCSelAttributes = nil then
    FNCSelAttributes := TCustomRichEditSelAttributes.Create(Self, 'SelAttributes');
  Result := FNCSelAttributes;
end;

function TCustomRichEdit.GetText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Text', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomRichEdit.SetText(const Value: string);
begin
  NCSet(Self, 'Text', NCArgS(Value));
end;

procedure TCustomRichEdit.SetSelText(const Value: string);
begin
  NCSet(Self, 'SelText', NCArgS(Value));
end;

procedure TCustomRichEdit.Append(const AText: string);
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgS(AText);
  V := NCCall(Self, 'Append', @A[0], 1);
end;

procedure TCustomRichEdit.Select(AStart: Integer; ALength: Integer);
var
  A: array[0..1] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AStart);
  A[1] := NCArgI(ALength);
  V := NCCall(Self, 'Select', @A[0], 2);
end;

procedure TCustomRichEdit.ApplyToSelection;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'ApplyToSelection', @A[0], 0);
end;

procedure TCustomRichEdit.Clear;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Clear', @A[0], 0);
end;

{ TCustomProgressBar }

class function TCustomProgressBar.NCWord: string;
begin
  Result := 'progress';
end;

function TCustomProgressBar.GetPosition: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Position', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomProgressBar.SetPosition(Value: Integer);
begin
  NCSet(Self, 'Position', NCArgR(Value));
end;

function TCustomProgressBar.GetMin: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Min', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomProgressBar.SetMin(Value: Integer);
begin
  NCSet(Self, 'Min', NCArgR(Value));
end;

function TCustomProgressBar.GetMax: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Max', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomProgressBar.SetMax(Value: Integer);
begin
  NCSet(Self, 'Max', NCArgR(Value));
end;

{ TCustomListView }

class function TCustomListView.NCWord: string;
begin
  Result := 'tableview';
end;

{ TCustomToolBar }

class function TCustomToolBar.NCWord: string;
begin
  Result := 'toolbar';
end;

function TCustomToolBar.GetColor: TColor;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Color', @A[0], 0);
  Result := TColor(V.I);
end;

procedure TCustomToolBar.SetColor(Value: TColor);
begin
  NCSet(Self, 'Color', NCArgI(Value));
end;

{ TCustomTabControl }

class function TCustomTabControl.NCWord: string;
begin
  Result := 'tabcontrol';
end;

function TCustomTabControl.GetTabIndex: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'TabIndex', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomTabControl.SetTabIndex(Value: Integer);
begin
  NCSet(Self, 'TabIndex', NCArgI(Value));
end;

function TCustomTabControl.GetTabCount: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'TabCount', @A[0], 0);
  Result := Integer(V.I);
end;

function TCustomTabControl.GetTabText(AIndex: Integer): string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AIndex);
  V := NCGet(Self, 'TabText', @A[0], 1);
  Result := NCValStr(V);
end;

{ TCustomPageControl }

class function TCustomPageControl.NCWord: string;
begin
  Result := 'pagecontrol';
end;

function TCustomPageControl.GetActivePageIndex: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ActivePageIndex', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomPageControl.SetActivePageIndex(Value: Integer);
begin
  NCSet(Self, 'ActivePageIndex', NCArgI(Value));
end;

function TCustomPageControl.GetPageCount: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'PageCount', @A[0], 0);
  Result := Integer(V.I);
end;

{ TCustomHeaderControl }

class function TCustomHeaderControl.NCWord: string;
begin
  Result := 'headercontrol';
end;

function TCustomHeaderControl.GetSectionCount: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'SectionCount', @A[0], 0);
  Result := Integer(V.I);
end;

function TCustomHeaderControl.GetSectionText(AIndex: Integer): string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AIndex);
  V := NCGet(Self, 'SectionText', @A[0], 1);
  Result := NCValStr(V);
end;

function TCustomHeaderControl.GetClickedSection: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ClickedSection', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomHeaderControl.AddSection(const AText: string);
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgS(AText);
  V := NCCall(Self, 'AddSection', @A[0], 1);
end;

procedure TCustomHeaderControl.ClearSections;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'ClearSections', @A[0], 0);
end;

{ TCustomTreeView }

class function TCustomTreeView.NCWord: string;
begin
  Result := 'treeview';
end;

function TCustomTreeView.GetCount: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Count', @A[0], 0);
  Result := Integer(V.I);
end;

function TCustomTreeView.GetItemText(AIndex: Integer): string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AIndex);
  V := NCGet(Self, 'ItemText', @A[0], 1);
  Result := NCValStr(V);
end;

function TCustomTreeView.GetParentIndex(AIndex: Integer): Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AIndex);
  V := NCGet(Self, 'ParentIndex', @A[0], 1);
  Result := Integer(V.I);
end;

function TCustomTreeView.GetSelected: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Selected', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomTreeView.SetSelected(Value: Integer);
begin
  NCSet(Self, 'Selected', NCArgI(Value));
end;

function TCustomTreeView.GetSelectedPath: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'SelectedPath', @A[0], 0);
  Result := NCValStr(V);
end;

function TCustomTreeView.AddChild(AParent: Integer; const AText: string): Integer;
var
  A: array[0..1] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AParent);
  A[1] := NCArgS(AText);
  V := NCCall(Self, 'AddChild', @A[0], 2);
  Result := Integer(V.I);
end;

procedure TCustomTreeView.Expand(AIndex: Integer);
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AIndex);
  V := NCCall(Self, 'Expand', @A[0], 1);
end;

procedure TCustomTreeView.Collapse(AIndex: Integer);
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AIndex);
  V := NCCall(Self, 'Collapse', @A[0], 1);
end;

procedure TCustomTreeView.Clear;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Clear', @A[0], 0);
end;

{ TCustomMonthCalendar }

class function TCustomMonthCalendar.NCWord: string;
begin
  Result := 'monthcalendar';
end;

function TCustomMonthCalendar.GetDate: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Date', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomMonthCalendar.SetDate(const Value: string);
begin
  NCSet(Self, 'Date', NCArgS(Value));
end;

function TCustomMonthCalendar.GetFirstDayOfWeek: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FirstDayOfWeek', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomMonthCalendar.SetFirstDayOfWeek(const Value: string);
begin
  NCSet(Self, 'FirstDayOfWeek', NCArgS(Value));
end;

function TCustomMonthCalendar.GetYear: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Year', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomMonthCalendar.SetYear(Value: Integer);
begin
  NCSet(Self, 'Year', NCArgI(Value));
end;

function TCustomMonthCalendar.GetMonth: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Month', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomMonthCalendar.SetMonth(Value: Integer);
begin
  NCSet(Self, 'Month', NCArgI(Value));
end;

function TCustomMonthCalendar.GetDay: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Day', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomMonthCalendar.SetDay(Value: Integer);
begin
  NCSet(Self, 'Day', NCArgI(Value));
end;

function TCustomMonthCalendar.GetDayOfWeek: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'DayOfWeek', @A[0], 0);
  Result := Integer(V.I);
end;

{ TCustomDateTimePicker }

class function TCustomDateTimePicker.NCWord: string;
begin
  Result := 'datetimepicker';
end;

function TCustomDateTimePicker.GetDate: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Date', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomDateTimePicker.SetDate(const Value: string);
begin
  NCSet(Self, 'Date', NCArgS(Value));
end;

function TCustomDateTimePicker.GetTime: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Time', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomDateTimePicker.SetTime(const Value: string);
begin
  NCSet(Self, 'Time', NCArgS(Value));
end;

function TCustomDateTimePicker.GetKind: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Kind', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomDateTimePicker.SetKind(const Value: string);
begin
  NCSet(Self, 'Kind', NCArgS(Value));
end;

function TCustomDateTimePicker.GetYear: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Year', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDateTimePicker.SetYear(Value: Integer);
begin
  NCSet(Self, 'Year', NCArgI(Value));
end;

function TCustomDateTimePicker.GetMonth: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Month', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDateTimePicker.SetMonth(Value: Integer);
begin
  NCSet(Self, 'Month', NCArgI(Value));
end;

function TCustomDateTimePicker.GetDay: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Day', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDateTimePicker.SetDay(Value: Integer);
begin
  NCSet(Self, 'Day', NCArgI(Value));
end;

function TCustomDateTimePicker.GetDayOfWeek: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'DayOfWeek', @A[0], 0);
  Result := Integer(V.I);
end;

function TCustomDateTimePicker.GetHour: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Hour', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDateTimePicker.SetHour(Value: Integer);
begin
  NCSet(Self, 'Hour', NCArgI(Value));
end;

function TCustomDateTimePicker.GetMinute: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Minute', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDateTimePicker.SetMinute(Value: Integer);
begin
  NCSet(Self, 'Minute', NCArgI(Value));
end;

function TCustomDateTimePicker.GetSecond: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Second', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDateTimePicker.SetSecond(Value: Integer);
begin
  NCSet(Self, 'Second', NCArgI(Value));
end;

{ TCustomStatusBar }

class function TCustomStatusBar.NCWord: string;
begin
  Result := 'statusbar';
end;

function TCustomStatusBar.GetSimpleText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'SimpleText', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomStatusBar.SetSimpleText(const Value: string);
begin
  NCSet(Self, 'SimpleText', NCArgS(Value));
end;

