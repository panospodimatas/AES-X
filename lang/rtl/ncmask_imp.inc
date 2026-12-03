{ ncmask_imp.inc - the code of ncmask.inc's classes; made by ncompgen, do not edit }

{ TCustomMaskEdit }

class function TCustomMaskEdit.NCWord: string;
begin
  Result := 'maskedit';
end;

function TCustomMaskEdit.GetText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Text', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomMaskEdit.SetText(const Value: string);
begin
  NCSet(Self, 'Text', NCArgS(Value));
end;

function TCustomMaskEdit.GetReadOnly: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ReadOnly', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomMaskEdit.SetReadOnly(Value: Boolean);
begin
  NCSet(Self, 'ReadOnly', NCArgB(Value));
end;

function TCustomMaskEdit.GetEditMask: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'EditMask', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomMaskEdit.SetEditMask(const Value: string);
begin
  NCSet(Self, 'EditMask', NCArgS(Value));
end;

function TCustomMaskEdit.GetClipText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ClipText', @A[0], 0);
  Result := NCValStr(V);
end;

function TCustomMaskEdit.GetIsComplete: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'IsComplete', @A[0], 0);
  Result := V.I <> 0;
end;

