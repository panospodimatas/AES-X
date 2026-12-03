{ ncgrids_imp.inc - the code of ncgrids.inc's classes; made by ncompgen, do not edit }

{ TCustomStringGrid }

class function TCustomStringGrid.NCWord: string;
begin
  Result := 'stringgrid';
end;

function TCustomStringGrid.GetColCount: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ColCount', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomStringGrid.SetColCount(Value: Integer);
begin
  NCSet(Self, 'ColCount', NCArgI(Value));
end;

function TCustomStringGrid.GetRowCount: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'RowCount', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomStringGrid.SetRowCount(Value: Integer);
begin
  NCSet(Self, 'RowCount', NCArgI(Value));
end;

function TCustomStringGrid.GetFixedCols: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FixedCols', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomStringGrid.SetFixedCols(Value: Integer);
begin
  NCSet(Self, 'FixedCols', NCArgI(Value));
end;

function TCustomStringGrid.GetFixedRows: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FixedRows', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomStringGrid.SetFixedRows(Value: Integer);
begin
  NCSet(Self, 'FixedRows', NCArgI(Value));
end;

function TCustomStringGrid.GetCol: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Col', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomStringGrid.SetCol(Value: Integer);
begin
  NCSet(Self, 'Col', NCArgI(Value));
end;

function TCustomStringGrid.GetRow: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Row', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomStringGrid.SetRow(Value: Integer);
begin
  NCSet(Self, 'Row', NCArgI(Value));
end;

function TCustomStringGrid.GetDefaultColWidth: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'DefaultColWidth', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomStringGrid.SetDefaultColWidth(Value: Integer);
begin
  NCSet(Self, 'DefaultColWidth', NCArgR(Value));
end;

function TCustomStringGrid.GetDefaultRowHeight: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'DefaultRowHeight', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomStringGrid.SetDefaultRowHeight(Value: Integer);
begin
  NCSet(Self, 'DefaultRowHeight', NCArgR(Value));
end;

function TCustomStringGrid.GetCells(ACol: Integer; ARow: Integer): string;
var
  A: array[0..1] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(ACol);
  A[1] := NCArgI(ARow);
  V := NCGet(Self, 'Cells', @A[0], 2);
  Result := NCValStr(V);
end;

procedure TCustomStringGrid.SetCell(ACol: Integer; ARow: Integer; const AValue: string);
var
  A: array[0..2] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(ACol);
  A[1] := NCArgI(ARow);
  A[2] := NCArgS(AValue);
  V := NCCall(Self, 'SetCell', @A[0], 3);
end;

{ TCustomDrawGridCanvasFont }

procedure TCustomDrawGridCanvasFont.SetColor(Value: TColor);
begin
  NCSet(FOwner, FPrefix + '.Color', NCArgI(Value));
end;

{ TCustomDrawGridCanvas }

destructor TCustomDrawGridCanvas.Destroy;
begin
  FNCFont.Free;
  inherited Destroy;
end;

function TCustomDrawGridCanvas.GetFont: TCustomDrawGridCanvasFont;
begin
  if FNCFont = nil then
    FNCFont := TCustomDrawGridCanvasFont.Create(FOwner, FPrefix + '.' + 'Font');
  Result := FNCFont;
end;

{ TCustomDrawGrid }

class function TCustomDrawGrid.NCWord: string;
begin
  Result := 'drawgrid';
end;

destructor TCustomDrawGrid.Destroy;
begin
  FNCCanvas.Free;
  inherited Destroy;
end;

function TCustomDrawGrid.GetCanvas: TCustomDrawGridCanvas;
begin
  if FNCCanvas = nil then
    FNCCanvas := TCustomDrawGridCanvas.Create(Self, 'Canvas');
  Result := FNCCanvas;
end;

function TCustomDrawGrid.GetColCount: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'ColCount', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDrawGrid.SetColCount(Value: Integer);
begin
  NCSet(Self, 'ColCount', NCArgI(Value));
end;

function TCustomDrawGrid.GetRowCount: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'RowCount', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDrawGrid.SetRowCount(Value: Integer);
begin
  NCSet(Self, 'RowCount', NCArgI(Value));
end;

function TCustomDrawGrid.GetFixedCols: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FixedCols', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDrawGrid.SetFixedCols(Value: Integer);
begin
  NCSet(Self, 'FixedCols', NCArgI(Value));
end;

function TCustomDrawGrid.GetFixedRows: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'FixedRows', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDrawGrid.SetFixedRows(Value: Integer);
begin
  NCSet(Self, 'FixedRows', NCArgI(Value));
end;

function TCustomDrawGrid.GetCol: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Col', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDrawGrid.SetCol(Value: Integer);
begin
  NCSet(Self, 'Col', NCArgI(Value));
end;

function TCustomDrawGrid.GetRow: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'Row', @A[0], 0);
  Result := Integer(V.I);
end;

procedure TCustomDrawGrid.SetRow(Value: Integer);
begin
  NCSet(Self, 'Row', NCArgI(Value));
end;

function TCustomDrawGrid.GetDefaultColWidth: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'DefaultColWidth', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomDrawGrid.SetDefaultColWidth(Value: Integer);
begin
  NCSet(Self, 'DefaultColWidth', NCArgR(Value));
end;

function TCustomDrawGrid.GetDefaultRowHeight: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'DefaultRowHeight', @A[0], 0);
  Result := Round(V.R);
end;

procedure TCustomDrawGrid.SetDefaultRowHeight(Value: Integer);
begin
  NCSet(Self, 'DefaultRowHeight', NCArgR(Value));
end;

function TCustomDrawGrid.GetDrawCol: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'DrawCol', @A[0], 0);
  Result := Integer(V.I);
end;

function TCustomDrawGrid.GetDrawRow: Integer;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'DrawRow', @A[0], 0);
  Result := Integer(V.I);
end;

function TCustomDrawGrid.GetCellWidth: Double;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'CellWidth', @A[0], 0);
  Result := V.R;
end;

function TCustomDrawGrid.GetCellHeight: Double;
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  V := NCGet(Self, 'CellHeight', @A[0], 0);
  Result := V.R;
end;

procedure TCustomDrawGrid.FillCell(AColor: TColor);
var
  A: array[0..0] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgI(AColor);
  V := NCCall(Self, 'FillCell', @A[0], 1);
end;

procedure TCustomDrawGrid.TextOut(AX: Single; AY: Single; const AText: string);
var
  A: array[0..2] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgR(AX);
  A[1] := NCArgR(AY);
  A[2] := NCArgS(AText);
  V := NCCall(Self, 'TextOut', @A[0], 3);
end;

procedure TCustomDrawGrid.Line(AX1: Single; AY1: Single; AX2: Single; AY2: Single; AColor: TColor);
var
  A: array[0..4] of TNCVal;
  V: TNCVal;
begin
  A[0] := NCArgR(AX1);
  A[1] := NCArgR(AY1);
  A[2] := NCArgR(AX2);
  A[3] := NCArgR(AY2);
  A[4] := NCArgI(AColor);
  V := NCCall(Self, 'Line', @A[0], 5);
end;

