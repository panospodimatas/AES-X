{ ncactnlist_imp.inc - the code of ncactnlist.inc's classes; made by ncompgen, do not edit }

{ TCustomActionList }

class function TCustomActionList.NCWord: string;
begin
  Result := 'actionlist';
end;

function TCustomActionList.GetCount: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Count', @A[0], 0);
  Result := Integer(V.I);
end;

function TCustomActionList.GetActionNames(AIndex: Integer): string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AIndex);
  V := NCGet(Self, 'ActionNames', @A[0], 1);
  Result := NCValStr(V);
end;

function TCustomActionList.GetActionName: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ActionName', @A[0], 0);
  Result := NCValStr(V);
end;

function TCustomActionList.Execute(const AName: string): Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgS(AName);
  V := NCCall(Self, 'Execute', @A[0], 1);
  Result := V.I <> 0;
end;

procedure TCustomActionList.SetEnabled(const AName: string; AValue: Boolean);
var
  A: array[0..1] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgS(AName);
  A[1] := NCArgB(AValue);
  V := NCCall(Self, 'SetEnabled', @A[0], 2);
end;

function TCustomActionList.IsEnabled(const AName: string): Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgS(AName);
  V := NCCall(Self, 'IsEnabled', @A[0], 1);
  Result := V.I <> 0;
end;

procedure TCustomActionList.Add(const AName: string);
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgS(AName);
  V := NCCall(Self, 'Add', @A[0], 1);
end;

