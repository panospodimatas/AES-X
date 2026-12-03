{ ncbuttons_imp.inc - the code of ncbuttons.inc's classes; made by ncompgen, do not edit }

{ TCustomBitBtn }

class function TCustomBitBtn.NCWord: string;
begin
  Result := 'bitbtn';
end;

function TCustomBitBtn.GetCaption: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Caption', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomBitBtn.SetCaption(const Value: string);
begin
  NCSet(Self, 'Caption', NCArgS(Value));
end;

{ TCustomSpeedButton }

class function TCustomSpeedButton.NCWord: string;
begin
  Result := 'speedbutton';
end;

