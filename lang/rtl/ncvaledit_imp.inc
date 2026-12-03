{ ncvaledit_imp.inc - the code of ncvaledit.inc's classes; made by ncompgen, do not edit }

{ TCustomValueListEditor }

class function TCustomValueListEditor.NCWord: string;
begin
  Result := 'valuelisteditor';
end;

function TCustomValueListEditor.GetCol: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Col', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomValueListEditor.SetCol(Value: Integer);
begin
  NCSet(Self, 'Col', NCArgI(Value));
end;

function TCustomValueListEditor.GetRow: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Row', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomValueListEditor.SetRow(Value: Integer);
begin
  NCSet(Self, 'Row', NCArgI(Value));
end;

function TCustomValueListEditor.GetDefaultColWidth: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'DefaultColWidth', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomValueListEditor.SetDefaultColWidth(Value: Integer);
begin
  NCSet(Self, 'DefaultColWidth', NCArgR(Value));
end;

function TCustomValueListEditor.GetDefaultRowHeight: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'DefaultRowHeight', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomValueListEditor.SetDefaultRowHeight(Value: Integer);
begin
  NCSet(Self, 'DefaultRowHeight', NCArgR(Value));
end;

function TCustomValueListEditor.GetCount: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Count', @A[0], 0);
  Result := Integer(V.I);
end;

function TCustomValueListEditor.GetKeys(AIndex: Integer): string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AIndex);
  V := NCGet(Self, 'Keys', @A[0], 1);
  Result := NCValStr(V);
end;

function TCustomValueListEditor.GetValues(const AKey: string): string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgS(AKey);
  V := NCGet(Self, 'Values', @A[0], 1);
  Result := NCValStr(V);
end;

procedure TCustomValueListEditor.SetValue(const AKey: string; const AValue: string);
var
  A: array[0..1] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgS(AKey);
  A[1] := NCArgS(AValue);
  V := NCCall(Self, 'SetValue', @A[0], 2);
end;

procedure TCustomValueListEditor.InsertRow(const AKey: string; const AValue: string);
var
  A: array[0..1] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgS(AKey);
  A[1] := NCArgS(AValue);
  V := NCCall(Self, 'InsertRow', @A[0], 2);
end;

