unit Grids;
{ gxPascal's Grids: TDrawGrid, whose cells the program draws, and TStringGrid, whose cells hold text: the components'
  classes (ncgrids.inc, ncompgen's from the descriptors in src/ncomp/ncdesc.c) and what Delphi's have more: Options,
  ColWidths, Cells, Objects, Cols, Rows, the editor, OnSelectCell. OnDrawCell is Delphi's: the cell, its rectangle in
  the grid, and Canvas draws in it while it runs; a string grid has drawn the cell by then.
  Columns may be dragged by their fixed cells (goColMoving), and a cell's editor may have a list to drop down or a
  "..." button (GetEditStyle: a descendant's, as the data grid's).
  All rows are as high (DefaultRowHeight), and the selection is one cell, or one row (goRowSelect). }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Classes, Types, Graphics, Controls;

type
  TGridDrawStates = (gdSelected, gdFocused, gdFixed);
  TGridDrawState = set of TGridDrawStates;
  { AX_GO...'s bits; those the grid does not have are kept, and do nothing }
  TGridOption = (goFixedVertLine, goFixedHorzLine, goVertLine, goHorzLine, goRangeSelect, goDrawFocusSelected,
    goRowSizing, goColSizing, goRowMoving, goEditing, goTabs, goRowSelect, goAlwaysShowEditor, goThumbTracking,
    goColMoving);
  TGridOptions = set of TGridOption;
  TGridCoord = record
    X, Y: Longint;
  end;
  TGridRect = record
    Left, Top, Right, Bottom: Longint;
  end;
  TDrawCellEvent = procedure(Sender: TObject; ACol, ARow: Longint; Rect: TRect; State: TGridDrawState) of object;
  TSelectCellEvent = procedure(Sender: TObject; ACol, ARow: Longint; var CanSelect: Boolean) of object;
  TGetEditEvent = procedure(Sender: TObject; ACol, ARow: Longint; var Value: string) of object;
  TSetEditEvent = procedure(Sender: TObject; ACol, ARow: Longint; const Value: string) of object;
  TFixedCellClickEvent = procedure(Sender: TObject; ACol, ARow: Longint) of object;
  TMovedEvent = procedure(Sender: TObject; FromIndex, ToIndex: Longint) of object;
  { what a cell's editor has at its right }
  TEditStyle = (esSimple, esEllipsis, esPickList);

{$DEFINE NC_OWN_TDrawGrid}
{$DEFINE NC_OWN_TStringGrid}
{$I ncgrids.inc}

const
  { AX_GQ...: what the grid asks }
  gqSelect = 0;
  gqEdit = 1;
  gqTitle = 2;
  gqScroll = 3;
  gqPress = 4;
  gqMove = 5;
  gqMoved = 6;
  gqButton = 7;
  gqDrop = 8;
  gqPicked = 9;
  gqEllipsis = 10;

type
  TCustomGrid = class(TCustomDrawGrid)
  private
    FCanvas: TCanvas;
    FDefaultDrawing: Boolean;
    FOnSelectCell: TSelectCellEvent;
    FOnFixedCellClick: TFixedCellClickEvent;
    FOnTopLeftChanged: TNotifyEvent;
    FOnColumnMoved: TMovedEvent;
    function GetScrollBars: TScrollStyle;
    procedure SetScrollBars(Value: TScrollStyle);
    function GetBorderStyle: TBorderStyle;
    procedure SetBorderStyle(Value: TBorderStyle);
    function GetFixedColor: TColor;
    procedure SetFixedColor(Value: TColor);
    function GetOptions: TGridOptions;
    procedure SetOptions(Value: TGridOptions);
    function GetColWidth(ACol: Longint): Integer;
    procedure SetColWidth(ACol: Longint; Value: Integer);
    function GetRowHeight(ARow: Longint): Integer;
    function GetLeftCol: Longint;
    procedure SetLeftCol(Value: Longint);
    function GetTopRow: Longint;
    procedure SetTopRow(Value: Longint);
    function GetVisibleCols: Integer;
    function GetVisibleRows: Integer;
    function GetEditorMode: Boolean;
    procedure SetEditorMode(Value: Boolean);
    function GetSelection: TGridRect;
    procedure SetSelection(Value: TGridRect);
    function GetGridCol: Longint;
    procedure SetGridCol(Value: Longint);
    function GetGridRow: Longint;
    procedure SetGridRow(Value: Longint);
  protected
    procedure DoOther(Event: Integer); override;
    { may this cell be the current one }
    function SelectCell(ACol, ARow: Longint): Boolean; virtual;
    function CanEditShow: Boolean; virtual;
    procedure FixedCellClick(ACol, ARow: Longint); virtual;
    { the bar of a grid that shows some of many rows was moved (ax_set_grid_scroll's) }
    procedure ScrollTo(APos: Integer); virtual;
    { a cell was pressed with the mouse; False: nothing more happens }
    function CellPress(ACol, ARow: Longint): Boolean; virtual;
    { the user drags a column: False keeps it where it is }
    function CanMoveColumn(FromIndex, ToIndex: Longint): Boolean; virtual;
    procedure ColumnMoved(FromIndex, ToIndex: Longint); virtual;
    procedure MoveColumn(FromIndex, ToIndex: Longint);
    { the current cell's editor: its button; the list's rows, the one chosen (-1 none), how many show at once; whether
      only the list's may be chosen, nothing typed }
    function GetEditStyle(ACol, ARow: Longint): TEditStyle; virtual;
    function ListOnly(ACol, ARow: Longint): Boolean; virtual;
    procedure GetPickList(ACol, ARow: Longint; Items: TStrings; var ItemIndex, DropDownRows: Integer); virtual;
    { a row of the list was chosen; True: it is in the cell already }
    function PickListChosen(ItemIndex: Integer): Boolean; virtual;
    procedure EditButtonClick; virtual;
    { Shift, Ctrl and Alt of the key or press the cell is chosen by; False: the program chooses it }
    function UserKeys(var Shift: TShiftState): Boolean;
    { rows drawn as chosen, besides the current one }
    procedure MarkRow(ARow: Longint; AOn: Boolean);
    { the user has sized a column }
    procedure ColWidthsChanged; virtual;
    procedure DrawCell(ACol, ARow: Longint; ARect: TRect; AState: TGridDrawState); virtual;
    property OnSelectCell: TSelectCellEvent read FOnSelectCell write FOnSelectCell;
    property OnFixedCellClick: TFixedCellClickEvent read FOnFixedCellClick write FOnFixedCellClick;
    property OnTopLeftChanged: TNotifyEvent read FOnTopLeftChanged write FOnTopLeftChanged;
    property OnColumnMoved: TMovedEvent read FOnColumnMoved write FOnColumnMoved;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
    { a cell's place in the grid; an empty one when it is out of sight }
    function CellRect(ACol, ARow: Longint): TRect;
    procedure MouseToCell(X, Y: Integer; var ACol, ARow: Longint);
    function MouseCoord(X, Y: Integer): TGridCoord;
    { its text again as it was: Escape's }
    procedure HideEditor(Keep: Boolean = True);
    property Canvas: TCanvas read FCanvas;
    { the current cell: OnSelectCell may refuse another, OnClick runs when it is another }
    property Col: Longint read GetGridCol write SetGridCol;
    property Row: Longint read GetGridRow write SetGridRow;
    property Options: TGridOptions read GetOptions write SetOptions;
    property ColWidths[Index: Longint]: Integer read GetColWidth write SetColWidth;
    property RowHeights[Index: Longint]: Integer read GetRowHeight;
    property LeftCol: Longint read GetLeftCol write SetLeftCol;
    property TopRow: Longint read GetTopRow write SetTopRow;
    property VisibleColCount: Integer read GetVisibleCols;
    property VisibleRowCount: Integer read GetVisibleRows;
    property EditorMode: Boolean read GetEditorMode write SetEditorMode;
    property Selection: TGridRect read GetSelection write SetSelection;
    property GridLineWidth: Integer index nmGridLineWidth read NPInt write NPSetInt;
    property ScrollBars: TScrollStyle read GetScrollBars write SetScrollBars;
    property BorderStyle: TBorderStyle read GetBorderStyle write SetBorderStyle;
    { clBtnFace: the system's own }
    property FixedColor: TColor read GetFixedColor write SetFixedColor;
    property DefaultDrawing: Boolean read FDefaultDrawing write FDefaultDrawing default True;
  end;

  TDrawGrid = class(TCustomGrid)
  private
    FOnDrawCellEv: TDrawCellEvent;
    procedure SetOnDrawCell(const Value: TDrawCellEvent);
  protected
    procedure DrawCell(ACol, ARow: Longint; ARect: TRect; AState: TGridDrawState); override;
  public
    procedure NPAttach(ABind: Pointer); override;
    property OnColumnMoved;
    property OnDrawCell: TDrawCellEvent read FOnDrawCellEv write SetOnDrawCell;
    property OnSelectCell;
    property OnFixedCellClick;
    property OnTopLeftChanged;
  end;

  TStringGrid = class(TDrawGrid)
  private
    FObjects: TList;
    FLines: TList;
    FOnGetEditText: TGetEditEvent;
    FOnSetEditText: TSetEditEvent;
    function GetCells(ACol, ARow: Longint): string;
    procedure SetCells(ACol, ARow: Longint; const Value: string);
    function GetObjects(ACol, ARow: Longint): TObject;
    procedure SetObjects(ACol, ARow: Longint; Value: TObject);
    function GetCols(Index: Longint): TStrings;
    procedure SetCols(Index: Longint; Value: TStrings);
    function GetRows(Index: Longint): TStrings;
    procedure SetRows(Index: Longint; Value: TStrings);
    function Line(AKind, AIndex: Longint): TStrings;
  protected
    function CanEditShow: Boolean; override;
    function GetEditText(ACol, ARow: Longint): string; virtual;
    procedure SetEditText(ACol, ARow: Longint; const Value: string); virtual;
    procedure ColumnMoved(FromIndex, ToIndex: Longint); override;
  public
    class function NCWord: string; override;
    destructor Destroy; override;
    procedure Change; override;
    procedure SetCell(ACol, ARow: Longint; const AValue: string);
    property Cells[ACol, ARow: Longint]: string read GetCells write SetCells; default;
    property Objects[ACol, ARow: Longint]: TObject read GetObjects write SetObjects;
    property Cols[Index: Longint]: TStrings read GetCols write SetCols;
    property Rows[Index: Longint]: TStrings read GetRows write SetRows;
    property OnGetEditText: TGetEditEvent read FOnGetEditText write FOnGetEditText;
    { a cell's text was typed in: once, as the editor closes }
    property OnSetEditText: TSetEditEvent read FOnSetEditText write FOnSetEditText;
  end;

implementation

{$I ncgrids_imp.inc}

procedure ax_set_grid_options(C: Pointer; Options: Integer); cdecl; external;
function ax_grid_options(C: Pointer): Integer; cdecl; external;
procedure ax_set_col_width(C: Pointer; Col, W: Integer); cdecl; external;
function ax_col_width(C: Pointer; Col: Integer): Integer; cdecl; external;
function ax_grid_left(C: Pointer): Integer; cdecl; external;
function ax_grid_top(C: Pointer): Integer; cdecl; external;
procedure ax_set_grid_corner(C: Pointer; Left, Top: Integer); cdecl; external;
procedure ax_grid_visible(C: Pointer; var Cols, Rows: Integer); cdecl; external;
function ax_grid_cell_rect(C: Pointer; Col, Row: Integer; var X, Y, W, H: Integer): Integer; cdecl; external;
function ax_grid_cell_at(C: Pointer; X, Y: Integer; var Col, Row: Integer): Integer; cdecl; external;
procedure ax_grid_edit(C: Pointer; How: Integer); cdecl; external;
procedure ax_grid_move_col(C: Pointer; AFrom, ATo: Integer); cdecl; external;
procedure ax_set_grid_pick(C: Pointer; Lines: PAnsiChar; Index, Rows: Integer); cdecl; external;
procedure ax_set_grid_row_selected(C: Pointer; Row, AOn: Integer); cdecl; external;
function ax_grid_row_selected(C: Pointer; Row: Integer): Integer; cdecl; external;
function ax_grid_keys(C: Pointer): Integer; cdecl; external;
function ax_grid_editing(C: Pointer): Integer; cdecl; external;
procedure ax_set_cell(C: Pointer; Col, Row: Integer; Text: PAnsiChar); cdecl; external;
function ax_cell(C: Pointer; Col, Row: Integer): PAnsiChar; cdecl; external;
procedure ax_set_col(C: Pointer; Col: Integer); cdecl; external;
procedure ax_set_row(C: Pointer; Row: Integer); cdecl; external;
function ax_col(C: Pointer): Integer; cdecl; external;
function ax_row(C: Pointer): Integer; cdecl; external;
function npg_cstr(Text: PAnsiChar): string; external;
procedure npg_grid_draws(Bind: Pointer; AOn: Integer); external;

const
  geOpen = 0;
  geKeep = 1;
  geDrop = 2;
  neGridQuery = 112;
  neColumnSized = 108;
  neSelect = 105;

{ TCustomGrid }

function TCustomGrid.GetScrollBars: TScrollStyle;
begin
  Result := TScrollStyle(NPInt(nmScrollBars));
end;

procedure TCustomGrid.SetScrollBars(Value: TScrollStyle);
begin
  NPSetInt(nmScrollBars, Ord(Value));
end;

function TCustomGrid.GetBorderStyle: TBorderStyle;
begin
  Result := TBorderStyle(NPInt(nmBorderStyle));
end;

procedure TCustomGrid.SetBorderStyle(Value: TBorderStyle);
begin
  NPSetInt(nmBorderStyle, Ord(Value));
end;

function TCustomGrid.GetFixedColor: TColor;
begin
  Result := TColor(NPInt(nmFixedColor));
  if Result < 0 then                        { (Windows's number of a system colour) }
    Result := TColor($FF000000 or (LongWord(Result) and $FF));
end;

procedure TCustomGrid.SetFixedColor(Value: TColor);
begin
  NPSetInt(nmFixedColor, Integer(Value));
end;

constructor TCustomGrid.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FCanvas := TCanvas.Create;
  FDefaultDrawing := True;
end;

destructor TCustomGrid.Destroy;
begin
  inherited Destroy;
  FCanvas.Free;
end;

procedure TCustomGrid.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  npg_canvas_attach(ABind, FCanvas.Handle);
end;

function TCustomGrid.GetOptions: TGridOptions;
var
  O: TGridOption;
  B: Integer;
begin
  Result := [];
  B := ax_grid_options(Handle);
  for O := Low(TGridOption) to High(TGridOption) do
    if B and (1 shl Ord(O)) <> 0 then
      Include(Result, O);
end;

procedure TCustomGrid.SetOptions(Value: TGridOptions);
var
  O: TGridOption;
  B: Integer;
begin
  B := 0;
  for O := Low(TGridOption) to High(TGridOption) do
    if O in Value then
      B := B or (1 shl Ord(O));
  ax_set_grid_options(Handle, B);
end;

function TCustomGrid.GetColWidth(ACol: Longint): Integer;
begin
  Result := ax_col_width(Handle, ACol);
end;

procedure TCustomGrid.SetColWidth(ACol: Longint; Value: Integer);
begin
  ax_set_col_width(Handle, ACol, Value);
end;

function TCustomGrid.GetGridCol: Longint;
begin
  Result := ax_col(Handle);
end;

procedure TCustomGrid.SetGridCol(Value: Longint);
begin
  ax_set_col(Handle, Value);
end;

function TCustomGrid.GetGridRow: Longint;
begin
  Result := ax_row(Handle);
end;

procedure TCustomGrid.SetGridRow(Value: Longint);
begin
  ax_set_row(Handle, Value);
end;

function TCustomGrid.GetRowHeight(ARow: Longint): Integer;
begin
  Result := DefaultRowHeight;
end;

function TCustomGrid.GetLeftCol: Longint;
begin
  Result := ax_grid_left(Handle);
end;

procedure TCustomGrid.SetLeftCol(Value: Longint);
begin
  ax_set_grid_corner(Handle, Value, TopRow);
end;

function TCustomGrid.GetTopRow: Longint;
begin
  Result := ax_grid_top(Handle);
end;

procedure TCustomGrid.SetTopRow(Value: Longint);
begin
  ax_set_grid_corner(Handle, LeftCol, Value);
end;

function TCustomGrid.GetVisibleCols: Integer;
var
  R: Integer;
begin
  ax_grid_visible(Handle, Result, R);
end;

function TCustomGrid.GetVisibleRows: Integer;
var
  C: Integer;
begin
  ax_grid_visible(Handle, C, Result);
end;

function TCustomGrid.GetEditorMode: Boolean;
begin
  Result := ax_grid_editing(Handle) <> 0;
end;

procedure TCustomGrid.SetEditorMode(Value: Boolean);
begin
  if Value then
    ax_grid_edit(Handle, geOpen)
  else
    ax_grid_edit(Handle, geKeep);
end;

procedure TCustomGrid.HideEditor(Keep: Boolean = True);
begin
  if Keep then
    ax_grid_edit(Handle, geKeep)
  else
    ax_grid_edit(Handle, geDrop);
end;

function TCustomGrid.GetSelection: TGridRect;
begin
  Result.Left := Col;
  Result.Right := Col;
  Result.Top := Row;
  Result.Bottom := Row;
  if goRowSelect in Options then
  begin
    Result.Left := FixedCols;
    Result.Right := ColCount - 1;
  end;
end;

procedure TCustomGrid.SetSelection(Value: TGridRect);
begin
  Row := Value.Top;
  if not (goRowSelect in Options) then
    Col := Value.Left;
end;

function TCustomGrid.CellRect(ACol, ARow: Longint): TRect;
var
  X, Y, W, H: Integer;
begin
  if ax_grid_cell_rect(Handle, ACol, ARow, X, Y, W, H) <> 0 then
    Result := Rect(X, Y, X + W, Y + H)
  else
    Result := Rect(0, 0, 0, 0);
end;

procedure TCustomGrid.MouseToCell(X, Y: Integer; var ACol, ARow: Longint);
var
  C, R: Integer;
begin
  ax_grid_cell_at(Handle, X, Y, C, R);
  ACol := C;
  ARow := R;
end;

function TCustomGrid.MouseCoord(X, Y: Integer): TGridCoord;
begin
  MouseToCell(X, Y, Result.X, Result.Y);
end;

function TCustomGrid.SelectCell(ACol, ARow: Longint): Boolean;
begin
  Result := True;
  if Assigned(FOnSelectCell) then
    FOnSelectCell(Self, ACol, ARow, Result);
end;

function TCustomGrid.CanEditShow: Boolean;
begin
  Result := True;
end;

procedure TCustomGrid.FixedCellClick(ACol, ARow: Longint);
begin
  if Assigned(FOnFixedCellClick) then
    FOnFixedCellClick(Self, ACol, ARow);
end;

procedure TCustomGrid.ScrollTo(APos: Integer);
begin
end;

procedure TCustomGrid.ColWidthsChanged;
begin
end;

function TCustomGrid.CellPress(ACol, ARow: Longint): Boolean;
begin
  Result := True;
end;

function TCustomGrid.CanMoveColumn(FromIndex, ToIndex: Longint): Boolean;
begin
  Result := True;
end;

procedure TCustomGrid.ColumnMoved(FromIndex, ToIndex: Longint);
begin
  if Assigned(FOnColumnMoved) then
    FOnColumnMoved(Self, FromIndex, ToIndex);
end;

procedure TCustomGrid.MoveColumn(FromIndex, ToIndex: Longint);
begin
  if FromIndex = ToIndex then
    Exit;
  ax_grid_move_col(Handle, FromIndex, ToIndex);
  ColumnMoved(FromIndex, ToIndex);
end;

function TCustomGrid.GetEditStyle(ACol, ARow: Longint): TEditStyle;
begin
  Result := esSimple;
end;

function TCustomGrid.ListOnly(ACol, ARow: Longint): Boolean;
begin
  Result := False;
end;

procedure TCustomGrid.GetPickList(ACol, ARow: Longint; Items: TStrings; var ItemIndex, DropDownRows: Integer);
begin
end;

function TCustomGrid.PickListChosen(ItemIndex: Integer): Boolean;
begin
  Result := False;
end;

procedure TCustomGrid.EditButtonClick;
begin
end;

function TCustomGrid.UserKeys(var Shift: TShiftState): Boolean;
var
  K: Integer;
begin
  K := ax_grid_keys(Handle);
  Shift := [];
  Result := K >= 0;
  if not Result then
    Exit;
  { AX_SS... }
  if K and 3 <> 0 then
    Include(Shift, ssShift);
  if K and 4 <> 0 then
    Include(Shift, ssCtrl);
  if K and 8 <> 0 then
    Include(Shift, ssAlt);
end;

procedure TCustomGrid.MarkRow(ARow: Longint; AOn: Boolean);
begin
  ax_set_grid_row_selected(Handle, ARow, Ord(AOn));
end;

procedure TCustomGrid.DrawCell(ACol, ARow: Longint; ARect: TRect; AState: TGridDrawState);
begin
end;

function TCustomGrid.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
var
  Q: ^Integer;
  What, C, R, Rows: Integer;
  May: Boolean;
  L: TStringList;
begin
  Result := 1;
  if Event = neColumnSized then
    ColWidthsChanged
  else if Event = neSelect then
    Click
  else if (Event = neGridQuery) and (Key <> nil) then
  begin
    { gxpgui.c's: what is asked, the column, the row, the answer }
    Q := Key;
    What := Q^;
    Inc(Q);
    C := Q^;
    Inc(Q);
    R := Q^;
    Inc(Q);
    May := False;
    Q^ := 0;
    case What of
      gqSelect: May := SelectCell(C, R);
      gqEdit: May := CanEditShow;
      gqTitle: FixedCellClick(C, R);
      gqScroll: ScrollTo(R);
      gqPress: May := CellPress(C, R);
      gqMove: May := CanMoveColumn(C, R);
      gqMoved: ColumnMoved(C, R);
      gqButton:
        begin
          { AX_GB... }
          case GetEditStyle(C, R) of
            esPickList: Q^ := 1 + 2 * Ord(ListOnly(C, R));
            esEllipsis: Q^ := 2;
          end;
          Exit;
        end;
      gqDrop:
        begin
          L := TStringList.Create;
          try
            C := -1;
            Rows := 8;
            GetPickList(Col, R, L, C, Rows);
            May := L.Count > 0;
            ax_set_grid_pick(Handle, PAnsiChar(AnsiString(L.Text)), C, Rows);
          finally
            L.Free;
          end;
        end;
      gqPicked: May := PickListChosen(C);
      gqEllipsis: EditButtonClick;
    end;
    Q^ := Ord(May);
  end
  else
    Result := inherited NPEvent(Event, Key);
end;

procedure TCustomGrid.DoOther(Event: Integer);
var
  C, R: Integer;
  Box: array[0..3] of Integer;
  State: TGridDrawState;
begin
  if Event <> neDrawCell then
  begin
    inherited DoOther(Event);
    Exit;
  end;
  if npg_canvas_begin(NCBind, @C, @R, @Box[0]) = 0 then
    Exit;
  try
    { without the lines round it }
    if (C < FixedCols) or (R < FixedRows) then
    begin
      Dec(Box[2], Ord(goFixedVertLine in Options));
      Dec(Box[3], Ord(goFixedHorzLine in Options));
    end
    else
    begin
      Dec(Box[2], Ord(goVertLine in Options));
      Dec(Box[3], Ord(goHorzLine in Options));
    end;
    State := [];
    if (C < FixedCols) or (R < FixedRows) then
      Include(State, gdFixed);
    if (R = Row) and ((C = Col) or (goRowSelect in Options) and not (gdFixed in State)) then
    begin
      Include(State, gdSelected);
      if (C = Col) and Focused then
        Include(State, gdFocused);
    end
    else if not (gdFixed in State) and (ax_grid_row_selected(Handle, R) <> 0) then
      Include(State, gdSelected);
    FCanvas.NPSetClip(Rect(Box[0], Box[1], Box[2], Box[3]), True);
    DrawCell(C, R, Rect(Box[0], Box[1], Box[2], Box[3]), State);
  finally
    FCanvas.NPSetClip(Rect(0, 0, 0, 0), False);
    npg_canvas_end(NCBind);
  end;
end;

{ TDrawGrid }

procedure TDrawGrid.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  if Assigned(FOnDrawCellEv) then
    npg_grid_draws(ABind, 1);
end;

procedure TDrawGrid.SetOnDrawCell(const Value: TDrawCellEvent);
begin
  FOnDrawCellEv := Value;
  npg_grid_draws(NCBind, Ord(Assigned(Value)));
end;

procedure TDrawGrid.DrawCell(ACol, ARow: Longint; ARect: TRect; AState: TGridDrawState);
begin
  if Assigned(FOnDrawCellEv) then
    FOnDrawCellEv(Self, ACol, ARow, ARect, AState);
end;

{ A column (Kind 0) or a row (1) of a string grid as TStrings: as many as the grid has rows or columns }

type
  TGridLine = class(TStrings)
  private
    FGrid: TStringGrid;
    FKind, FIndex: Longint;
  protected
    function Get(Index: Integer): string; override;
    function GetCount: Integer; override;
    procedure Put(Index: Integer; const S: string); override;
    function GetObject(Index: Integer): TObject; override;
    procedure PutObject(Index: Integer; AObject: TObject); override;
  public
    procedure Assign(Source: TPersistent); override;
    function Add(const S: string): Integer; override;
    procedure Clear; override;
    procedure Delete(Index: Integer); override;
    procedure Insert(Index: Integer; const S: string); override;
  end;

function TGridLine.GetCount: Integer;
begin
  if FKind = 0 then
    Result := FGrid.RowCount
  else
    Result := FGrid.ColCount;
end;

function TGridLine.Get(Index: Integer): string;
begin
  if FKind = 0 then
    Result := FGrid.Cells[FIndex, Index]
  else
    Result := FGrid.Cells[Index, FIndex];
end;

procedure TGridLine.Put(Index: Integer; const S: string);
begin
  if FKind = 0 then
    FGrid.Cells[FIndex, Index] := S
  else
    FGrid.Cells[Index, FIndex] := S;
end;

function TGridLine.GetObject(Index: Integer): TObject;
begin
  if FKind = 0 then
    Result := FGrid.Objects[FIndex, Index]
  else
    Result := FGrid.Objects[Index, FIndex];
end;

procedure TGridLine.PutObject(Index: Integer; AObject: TObject);
begin
  if FKind = 0 then
    FGrid.Objects[FIndex, Index] := AObject
  else
    FGrid.Objects[Index, FIndex] := AObject;
end;

procedure TGridLine.Assign(Source: TPersistent);
var
  S: TStrings;
  I: Integer;
begin
  if not (Source is TStrings) then
  begin
    inherited Assign(Source);
    Exit;
  end;
  S := TStrings(Source);
  for I := 0 to Count - 1 do
    if I < S.Count then
    begin
      Put(I, S[I]);
      PutObject(I, S.Objects[I]);
    end
    else
    begin
      Put(I, '');
      PutObject(I, nil);
    end;
end;

{ into the first empty cell; -1 there is none }
function TGridLine.Add(const S: string): Integer;
begin
  for Result := 0 to Count - 1 do
    if Get(Result) = '' then
    begin
      Put(Result, S);
      Exit;
    end;
  Result := -1;
end;

procedure TGridLine.Clear;
var
  I: Integer;
begin
  for I := 0 to Count - 1 do
  begin
    Put(I, '');
    PutObject(I, nil);
  end;
end;

procedure TGridLine.Delete(Index: Integer);
begin
  raise EStringListError.Create('Cannot insert or delete rows from grid');
end;

procedure TGridLine.Insert(Index: Integer; const S: string);
begin
  raise EStringListError.Create('Cannot insert or delete rows from grid');
end;

{ TStringGrid }

type
  { a cell's object: only those there are }
  TCellObject = class
    Col, Row: Longint;
    Obj: TObject;
  end;

class function TStringGrid.NCWord: string;
begin
  Result := 'stringgrid';
end;

destructor TStringGrid.Destroy;
var
  I: Integer;
begin
  if FObjects <> nil then
    for I := 0 to FObjects.Count - 1 do
      TObject(FObjects[I]).Free;
  if FLines <> nil then
    for I := 0 to FLines.Count - 1 do
      TObject(FLines[I]).Free;
  FObjects.Free;
  FLines.Free;
  inherited Destroy;
end;

function TStringGrid.GetCells(ACol, ARow: Longint): string;
begin
  Result := npg_cstr(ax_cell(Handle, ACol, ARow));
end;

procedure TStringGrid.SetCells(ACol, ARow: Longint; const Value: string);
begin
  ax_set_cell(Handle, ACol, ARow, PAnsiChar(AnsiString(Value)));
end;

procedure TStringGrid.SetCell(ACol, ARow: Longint; const AValue: string);
begin
  SetCells(ACol, ARow, AValue);
end;

function TStringGrid.GetObjects(ACol, ARow: Longint): TObject;
var
  I: Integer;
begin
  Result := nil;
  if FObjects <> nil then
    for I := 0 to FObjects.Count - 1 do
      with TCellObject(FObjects[I]) do
        if (Col = ACol) and (Row = ARow) then
          Exit(Obj);
end;

procedure TStringGrid.SetObjects(ACol, ARow: Longint; Value: TObject);
var
  I: Integer;
  O: TCellObject;
begin
  if FObjects = nil then
    FObjects := TList.Create;
  for I := 0 to FObjects.Count - 1 do
  begin
    O := TCellObject(FObjects[I]);
    if (O.Col = ACol) and (O.Row = ARow) then
    begin
      O.Obj := Value;
      if Value = nil then
      begin
        FObjects.Delete(I);
        O.Free;
      end;
      Exit;
    end;
  end;
  if Value = nil then
    Exit;
  O := TCellObject.Create;
  O.Col := ACol;
  O.Row := ARow;
  O.Obj := Value;
  FObjects.Add(O);
end;

{ the cells' objects go with their column }
procedure TStringGrid.ColumnMoved(FromIndex, ToIndex: Longint);
var
  I: Integer;
begin
  if FObjects <> nil then
    for I := 0 to FObjects.Count - 1 do
      with TCellObject(FObjects[I]) do
        if Col = FromIndex then
          Col := ToIndex
        else if (Col > FromIndex) and (Col <= ToIndex) then
          Dec(Col)
        else if (Col < FromIndex) and (Col >= ToIndex) then
          Inc(Col);
  inherited ColumnMoved(FromIndex, ToIndex);
end;

function TStringGrid.Line(AKind, AIndex: Longint): TStrings;
var
  I: Integer;
  L: TGridLine;
begin
  if FLines = nil then
    FLines := TList.Create;
  for I := 0 to FLines.Count - 1 do
  begin
    L := TGridLine(FLines[I]);
    if (L.FKind = AKind) and (L.FIndex = AIndex) then
      Exit(L);
  end;
  L := TGridLine.Create;
  L.FGrid := Self;
  L.FKind := AKind;
  L.FIndex := AIndex;
  FLines.Add(L);
  Result := L;
end;

function TStringGrid.GetCols(Index: Longint): TStrings;
begin
  Result := Line(0, Index);
end;

procedure TStringGrid.SetCols(Index: Longint; Value: TStrings);
begin
  Line(0, Index).Assign(Value);
end;

function TStringGrid.GetRows(Index: Longint): TStrings;
begin
  Result := Line(1, Index);
end;

procedure TStringGrid.SetRows(Index: Longint; Value: TStrings);
begin
  Line(1, Index).Assign(Value);
end;

function TStringGrid.GetEditText(ACol, ARow: Longint): string;
begin
  Result := Cells[ACol, ARow];
  if Assigned(FOnGetEditText) then
    FOnGetEditText(Self, ACol, ARow, Result);
end;

procedure TStringGrid.SetEditText(ACol, ARow: Longint; const Value: string);
begin
  if Assigned(FOnSetEditText) then
    FOnSetEditText(Self, ACol, ARow, Value);
end;

function TStringGrid.CanEditShow: Boolean;
var
  S: string;
begin
  Result := inherited CanEditShow;
  if Result then
  begin
    S := GetEditText(Col, Row);
    if S <> Cells[Col, Row] then
      Cells[Col, Row] := S;
  end;
end;

procedure TStringGrid.Change;
begin
  SetEditText(Col, Row, Cells[Col, Row]);
end;

end.
