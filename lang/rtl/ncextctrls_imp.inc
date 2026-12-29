{ ncextctrls_imp.inc - the code of ncextctrls.inc's classes; made by ncompgen, do not edit }

{ TCustomImage }

class function TCustomImage.NCWord: string;
begin
  Result := 'imageview';
end;

function TCustomImage.GetPicture: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Picture', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomImage.SetPicture(const Value: string);
begin
  NCSet(Self, 'Picture', NCArgS(Value));
end;

function TCustomImage.GetStretch: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Stretch', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomImage.SetStretch(Value: Boolean);
begin
  NCSet(Self, 'Stretch', NCArgB(Value));
end;

{ TCustomPictureBoxFont }

function TCustomPictureBoxFont.GetColor: TColor;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.Color', @A[0], 0);
  Result := TColor(V.I);
end;

procedure TCustomPictureBoxFont.SetColor(Value: TColor);
begin
  NCSet(FOwner, FPrefix + '.Color', NCArgI(Value));
end;

{ TCustomPictureBox }

class function TCustomPictureBox.NCWord: string;
begin
  Result := 'picture';
end;

destructor TCustomPictureBox.Destroy;
begin
  FNCFont.Free;
  inherited Destroy;
end;

function TCustomPictureBox.GetFont: TCustomPictureBoxFont;
begin
  if FNCFont = nil then
    FNCFont := TCustomPictureBoxFont.Create(Self, 'Font');
  Result := FNCFont;
end;

function TCustomPictureBox.GetPicture: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Picture', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomPictureBox.SetPicture(const Value: string);
begin
  NCSet(Self, 'Picture', NCArgS(Value));
end;

function TCustomPictureBox.GetColor: TColor;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Color', @A[0], 0);
  Result := TColor(V.I);
end;

procedure TCustomPictureBox.SetColor(Value: TColor);
begin
  NCSet(Self, 'Color', NCArgI(Value));
end;

procedure TCustomPictureBox.Refresh;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCCall(Self, 'Refresh', @A[0], 0);
end;

{ TCustomShapePen }

function TCustomShapePen.GetColor: TColor;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.Color', @A[0], 0);
  Result := TColor(V.I);
end;

procedure TCustomShapePen.SetColor(Value: TColor);
begin
  NCSet(FOwner, FPrefix + '.Color', NCArgI(Value));
end;

function TCustomShapePen.GetWidth: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.Width', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomShapePen.SetWidth(Value: Integer);
begin
  NCSet(FOwner, FPrefix + '.Width', NCArgR(Value));
end;

{ TCustomShapeBrush }

function TCustomShapeBrush.GetColor: TColor;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.Color', @A[0], 0);
  Result := TColor(V.I);
end;

procedure TCustomShapeBrush.SetColor(Value: TColor);
begin
  NCSet(FOwner, FPrefix + '.Color', NCArgI(Value));
end;

{ TCustomShape }

class function TCustomShape.NCWord: string;
begin
  Result := 'shape';
end;

destructor TCustomShape.Destroy;
begin
  FNCPen.Free;
  FNCBrush.Free;
  inherited Destroy;
end;

function TCustomShape.GetPen: TCustomShapePen;
begin
  if FNCPen = nil then
    FNCPen := TCustomShapePen.Create(Self, 'Pen');
  Result := FNCPen;
end;

function TCustomShape.GetBrush: TCustomShapeBrush;
begin
  if FNCBrush = nil then
    FNCBrush := TCustomShapeBrush.Create(Self, 'Brush');
  Result := FNCBrush;
end;

function TCustomShape.GetShape: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Shape', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomShape.SetShape(const Value: string);
begin
  NCSet(Self, 'Shape', NCArgS(Value));
end;

{ TCustomPaintBox }

class function TCustomPaintBox.NCWord: string;
begin
  Result := 'view';
end;

{ TCustomHLine }

class function TCustomHLine.NCWord: string;
begin
  Result := 'hline';
end;

{ TCustomVLine }

class function TCustomVLine.NCWord: string;
begin
  Result := 'vline';
end;

{ TCustomLinePen }

function TCustomLinePen.GetColor: TColor;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.Color', @A[0], 0);
  Result := TColor(V.I);
end;

procedure TCustomLinePen.SetColor(Value: TColor);
begin
  NCSet(FOwner, FPrefix + '.Color', NCArgI(Value));
end;

function TCustomLinePen.GetWidth: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.Width', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomLinePen.SetWidth(Value: Integer);
begin
  NCSet(FOwner, FPrefix + '.Width', NCArgR(Value));
end;

{ TCustomLine }

class function TCustomLine.NCWord: string;
begin
  Result := 'line';
end;

destructor TCustomLine.Destroy;
begin
  FNCPen.Free;
  inherited Destroy;
end;

function TCustomLine.GetPen: TCustomLinePen;
begin
  if FNCPen = nil then
    FNCPen := TCustomLinePen.Create(Self, 'Pen');
  Result := FNCPen;
end;

function TCustomLine.GetX1: Double;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'X1', @A[0], 0);
  Result := V.R;
end;

procedure TCustomLine.SetX1(Value: Double);
begin
  NCSet(Self, 'X1', NCArgR(Value));
end;

function TCustomLine.GetY1: Double;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Y1', @A[0], 0);
  Result := V.R;
end;

procedure TCustomLine.SetY1(Value: Double);
begin
  NCSet(Self, 'Y1', NCArgR(Value));
end;

function TCustomLine.GetX2: Double;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'X2', @A[0], 0);
  Result := V.R;
end;

procedure TCustomLine.SetX2(Value: Double);
begin
  NCSet(Self, 'X2', NCArgR(Value));
end;

function TCustomLine.GetY2: Double;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Y2', @A[0], 0);
  Result := V.R;
end;

procedure TCustomLine.SetY2(Value: Double);
begin
  NCSet(Self, 'Y2', NCArgR(Value));
end;

function TCustomLine.GetBorderStyle: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'BorderStyle', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomLine.SetBorderStyle(Value: Integer);
begin
  NCSet(Self, 'BorderStyle', NCArgI(Value));
end;

{ TCustomDataControl }

class function TCustomDataControl.NCWord: string;
begin
  Result := 'data';
end;

function TCustomDataControl.GetCaption: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Caption', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomDataControl.SetCaption(const Value: string);
begin
  NCSet(Self, 'Caption', NCArgS(Value));
end;

function TCustomDataControl.GetButton: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Button', @A[0], 0);
  Result := Integer(V.I);
end;

{ TCustomTimer }

class function TCustomTimer.NCWord: string;
begin
  Result := 'timer';
end;

function TCustomTimer.GetEnabled: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Enabled', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomTimer.SetEnabled(Value: Boolean);
begin
  NCSet(Self, 'Enabled', NCArgB(Value));
end;

function TCustomTimer.GetInterval: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Interval', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomTimer.SetInterval(Value: Integer);
begin
  NCSet(Self, 'Interval', NCArgI(Value));
end;

{ TCustomPanel }

class function TCustomPanel.NCWord: string;
begin
  Result := 'panel';
end;

function TCustomPanel.GetColor: TColor;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Color', @A[0], 0);
  Result := TColor(V.I);
end;

procedure TCustomPanel.SetColor(Value: TColor);
begin
  NCSet(Self, 'Color', NCArgI(Value));
end;

{ TCustomRadioGroup }

class function TCustomRadioGroup.NCWord: string;
begin
  Result := 'radiogroup';
end;

function TCustomRadioGroup.GetCaption: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Caption', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomRadioGroup.SetCaption(const Value: string);
begin
  NCSet(Self, 'Caption', NCArgS(Value));
end;

function TCustomRadioGroup.GetItemIndex: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ItemIndex', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomRadioGroup.SetItemIndex(Value: Integer);
begin
  NCSet(Self, 'ItemIndex', NCArgI(Value));
end;

{ TCustomSplitter }

class function TCustomSplitter.NCWord: string;
begin
  Result := 'splitter';
end;

function TCustomSplitter.GetPosition: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Position', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomSplitter.SetPosition(Value: Integer);
begin
  NCSet(Self, 'Position', NCArgI(Value));
end;

{ TCustomBevel }

class function TCustomBevel.NCWord: string;
begin
  Result := 'bevel';
end;

function TCustomBevel.GetShape: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Shape', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomBevel.SetShape(const Value: string);
begin
  NCSet(Self, 'Shape', NCArgS(Value));
end;

function TCustomBevel.GetStyle: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Style', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomBevel.SetStyle(const Value: string);
begin
  NCSet(Self, 'Style', NCArgS(Value));
end;

{ TCustomColorBox }

class function TCustomColorBox.NCWord: string;
begin
  Result := 'colorbox';
end;

function TCustomColorBox.GetStyle: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Style', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomColorBox.SetStyle(const Value: string);
begin
  NCSet(Self, 'Style', NCArgS(Value));
end;

function TCustomColorBox.GetSelected: TColor;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Selected', @A[0], 0);
  Result := TColor(V.I);
end;

procedure TCustomColorBox.SetSelected(Value: TColor);
begin
  NCSet(Self, 'Selected', NCArgI(Value));
end;

function TCustomColorBox.GetItemIndex: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ItemIndex', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomColorBox.SetItemIndex(Value: Integer);
begin
  NCSet(Self, 'ItemIndex', NCArgI(Value));
end;

function TCustomColorBox.GetCount: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Count', @A[0], 0);
  Result := Integer(V.I);
end;

function TCustomColorBox.GetColors(AIndex: Integer): TColor;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AIndex);
  V := NCGet(Self, 'Colors', @A[0], 1);
  Result := TColor(V.I);
end;

function TCustomColorBox.GetColorNames(AIndex: Integer): string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AIndex);
  V := NCGet(Self, 'ColorNames', @A[0], 1);
  Result := NCValStr(V);
end;

procedure TCustomColorBox.AddColor(AColor: TColor; const AName: string);
var
  A: array[0..1] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AColor);
  A[1] := NCArgS(AName);
  V := NCCall(Self, 'AddColor', @A[0], 2);
end;

{ TCustomLabeledEditEditLabel }

function TCustomLabeledEditEditLabel.GetCaption: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(FOwner, FPrefix + '.Caption', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomLabeledEditEditLabel.SetCaption(const Value: string);
begin
  NCSet(FOwner, FPrefix + '.Caption', NCArgS(Value));
end;

{ TCustomLabeledEdit }

class function TCustomLabeledEdit.NCWord: string;
begin
  Result := 'labelededit';
end;

destructor TCustomLabeledEdit.Destroy;
begin
  FNCEditLabel.Free;
  inherited Destroy;
end;

function TCustomLabeledEdit.GetEditLabel: TCustomLabeledEditEditLabel;
begin
  if FNCEditLabel = nil then
    FNCEditLabel := TCustomLabeledEditEditLabel.Create(Self, 'EditLabel');
  Result := FNCEditLabel;
end;

function TCustomLabeledEdit.GetText: string;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Text', @A[0], 0);
  Result := NCValStr(V);
end;

procedure TCustomLabeledEdit.SetText(const Value: string);
begin
  NCSet(Self, 'Text', NCArgS(Value));
end;

function TCustomLabeledEdit.GetReadOnly: Boolean;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ReadOnly', @A[0], 0);
  Result := V.I <> 0;
end;

procedure TCustomLabeledEdit.SetReadOnly(Value: Boolean);
begin
  NCSet(Self, 'ReadOnly', NCArgB(Value));
end;

