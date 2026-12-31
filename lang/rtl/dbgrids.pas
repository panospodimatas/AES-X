unit DBGrids;
{ gxPascal's DBGrids: Delphi's TDBGrid, a dataset's records in rows and its fields in columns. The dataset holds the
  records; the grid shows as many as it has room for, and its bar and keys move the dataset. Without columns of the
  program's (Columns) there is one for each visible field, made anew as the dataset opens.
  dgMultiSelect: records chosen with Ctrl or Shift and the mouse, or Shift and the arrow keys (SelectedRows).
  dgColumnResize lets the user size the columns, and move them by their titles. A column's PickList, and a lookup
  field's values, drop down in the cell; cbsEllipsis gives it a button (OnEditButtonClick). }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Types, Graphics, Controls, StdCtrls, Grids, DB;

type
  TCustomDBGrid = class;
  TColumn = class;

  TDBGridOption = (dgEditing, dgAlwaysShowEditor, dgTitles, dgIndicator, dgColumnResize, dgColLines, dgRowLines,
    dgTabs, dgRowSelect, dgAlwaysShowSelection, dgConfirmDelete, dgCancelOnExit, dgMultiSelect, dgTitleClick,
    dgTitleHotTrack);
  TDBGridOptions = set of TDBGridOption;

  TColumnTitle = class(TPersistent)
  private
    FColumn: TColumn;
    FCaption: string;
    FHasCaption: Boolean;
    FAlignment: TAlignment;
    FColor: TColor;
    FFont: TFont;
    function GetCaption: string;
    procedure SetCaption(const Value: string);
    procedure SetAlignment(Value: TAlignment);
    procedure SetFont(Value: TFont);
  public
    constructor Create(AColumn: TColumn);
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    property Column: TColumn read FColumn;
  published
    property Alignment: TAlignment read FAlignment write SetAlignment default taLeftJustify;
    property Caption: string read GetCaption write SetCaption;
    { kept; titles are drawn as the theme draws a list's }
    property Color: TColor read FColor write FColor default clBtnFace;
    property Font: TFont read FFont write SetFont;
  end;

  TColumnButtonStyle = (cbsAuto, cbsEllipsis, cbsNone);

  TColumn = class(TCollectionItem)
  private
    FField: TField;
    FFieldName: string;
    FTitle: TColumnTitle;
    FWidth: Integer;
    FAlignment: TAlignment;
    FHasAlignment, FReadOnly, FVisible, FExpanded: Boolean;
    FColor: TColor;
    FFont: TFont;
    FPickList: TStringList;
    FButtonStyle: TColumnButtonStyle;
    FDropDownRows: Integer;
    function GetGrid: TCustomDBGrid;
    function GetField: TField;
    procedure SetField(Value: TField);
    procedure SetFieldName(const Value: string);
    function GetWidth: Integer;
    procedure SetWidth(Value: Integer);
    function GetAlignment: TAlignment;
    procedure SetAlignment(Value: TAlignment);
    function GetReadOnly: Boolean;
    procedure SetVisible(Value: Boolean);
    procedure SetColor(Value: TColor);
    procedure SetFont(Value: TFont);
    procedure SetTitle(Value: TColumnTitle);
    function GetPickList: TStrings;
    procedure SetPickList(Value: TStrings);
    procedure FontChanged(Sender: TObject);
  protected
    function GetDisplayName: string; override;
  public
    constructor Create(ACollection: TCollection); override;
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    { the width its field's DisplayWidth and its title need }
    function DefaultWidth: Integer;
    property Grid: TCustomDBGrid read GetGrid;
    property Field: TField read GetField write SetField;
  published
    property Alignment: TAlignment read GetAlignment write SetAlignment;
    { cbsAuto: a list to drop down, when it has a PickList or its field looks its value up }
    property ButtonStyle: TColumnButtonStyle read FButtonStyle write FButtonStyle default cbsAuto;
    { clNone: the grid's }
    property Color: TColor read FColor write SetColor default clNone;
    property DropDownRows: Integer read FDropDownRows write FDropDownRows default 7;
    property Expanded: Boolean read FExpanded write FExpanded default False;
    property FieldName: string read FFieldName write SetFieldName;
    { its Color is the cells' }
    property Font: TFont read FFont write SetFont;
    { what the cell's list offers }
    property PickList: TStrings read GetPickList write SetPickList;
    property ReadOnly: Boolean read GetReadOnly write FReadOnly default False;
    property Title: TColumnTitle read FTitle write SetTitle;
    property Width: Integer read GetWidth write SetWidth;
    property Visible: Boolean read FVisible write SetVisible default True;
  end;

  TColumnClass = class of TColumn;

  TDBGridColumnsState = (csDefault, csCustomized);

  TDBGridColumns = class(TCollection)
  private
    FGrid: TCustomDBGrid;
    FState: TDBGridColumnsState;
    function GetColumn(Index: Integer): TColumn;
    procedure SetColumn(Index: Integer; Value: TColumn);
    procedure SetState(Value: TDBGridColumnsState);
  protected
    function GetOwner: TPersistent; override;
    procedure Update(Item: TCollectionItem); override;
    procedure Notify(Item: TCollectionItem; Action: TCollectionNotification); override;
  public
    constructor Create(AGrid: TCustomDBGrid; AColumnClass: TColumnClass);
    function Add: TColumn;
    { a column for each of the dataset's visible fields, the program's from now on }
    procedure RebuildColumns;
    { csDefault: made from the dataset's fields }
    property State: TDBGridColumnsState read FState write SetState;
    property Grid: TCustomDBGrid read FGrid;
    property Items[Index: Integer]: TColumn read GetColumn write SetColumn; default;
  end;

  { the records chosen in a grid with dgMultiSelect, in the dataset's order }
  TBookmarkList = class(TObject)
  private
    FGrid: TCustomDBGrid;
    FList: array of TBookmark;
    function GetCount: Integer;
    function GetItem(Index: Integer): TBookmark;
    function GetCurrentRowSelected: Boolean;
    procedure SetCurrentRowSelected(Value: Boolean);
    function DataSet: TDataSet;
    procedure Remove(Index: Integer);
  public
    constructor Create(AGrid: TCustomDBGrid);
    procedure Clear;
    { the records themselves, out of the dataset }
    procedure Delete;
    { where it is, or would be }
    function Find(const Item: TBookmark; var Index: Integer): Boolean;
    function IndexOf(const Item: TBookmark): Integer;
    { those of records that are gone taken out; True: there were any }
    function Refresh: Boolean;
    property Count: Integer read GetCount;
    property CurrentRowSelected: Boolean read GetCurrentRowSelected write SetCurrentRowSelected;
    property Items[Index: Integer]: TBookmark read GetItem; default;
  end;

  TGridDataLink = class(TDataLink)
  private
    FGrid: TCustomDBGrid;
  protected
    procedure ActiveChanged; override;
    procedure DataSetChanged; override;
    procedure DataSetScrolled(Distance: Integer); override;
    procedure EditingChanged; override;
    procedure FocusControl(Field: TFieldRef); override;
    procedure LayoutChanged; override;
    procedure RecordChanged(Field: TField); override;
    procedure UpdateData; override;
  end;

  TDrawColumnCellEvent = procedure(Sender: TObject; const Rect: TRect; DataCol: Integer; Column: TColumn;
    State: TGridDrawState) of object;
  TDrawDataCellEvent = procedure(Sender: TObject; const Rect: TRect; Field: TField; State: TGridDrawState) of object;
  TDBGridClickEvent = procedure(Column: TColumn) of object;

  TCustomDBGrid = class(TStringGrid)
  private
    FDataLink: TGridDataLink;
    FColumns: TDBGridColumns;
    FShown: TList;
    FDBOptions: TDBGridOptions;
    FTitleFont: TFont;
    FLocked: Integer;
    FLaying, FFilling, FMoving, FNeedLayout: Boolean;
    FSelectedRows: TBookmarkList;
    { Shift's: where the rows chosen begin }
    FAnchor: TBookmark;
    FSelecting, FPressed: Boolean;
    FRecords: Integer;
    { a column was dragged: the widths of those the grid makes itself stay }
    FKeepWidths: Boolean;
    FOnColumnMoved: TMovedEvent;
    FOnEditButtonClick: TNotifyEvent;
    function MultiSelect: Boolean;
    procedure MarkRows;
    procedure SelectStep(By: Integer);
    function ShownColumn(ACol: Longint): TColumn;
    function LooksUp(F: TField): Boolean;
    FOnDrawColumnCell: TDrawColumnCellEvent;
    FOnDrawDataCell: TDrawDataCellEvent;
    FOnTitleClick, FOnCellClick: TDBGridClickEvent;
    FOnColEnter, FOnColExit: TNotifyEvent;
    function GetDataSource: TDataSource;
    procedure SetDataSource(Value: TDataSource);
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
    procedure SetColumns(Value: TDBGridColumns);
    procedure SetDBOptions(Value: TDBGridOptions);
    procedure SetTitleFont(Value: TFont);
    function GetFieldCount: Integer;
    function GetFields(Index: Integer): TField;
    function GetSelectedField: TField;
    procedure SetSelectedField(Value: TField);
    function GetSelectedIndex: Integer;
    procedure SetSelectedIndex(Value: Integer);
    procedure SetOnDrawColumnCell(const Value: TDrawColumnCellEvent);
    procedure SetOnDrawDataCell(const Value: TDrawDataCellEvent);
    procedure MakeColumns;
    procedure ShowRecord;
    procedure FillRow(ARow: Integer);
    procedure FillRows;
    procedure GoToColumn(NewCol: Integer);
    function FirstRow: Integer;
    function FirstCol: Integer;
    function CanChange: Boolean;
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    function SelectCell(ACol, ARow: Longint): Boolean; override;
    function CanEditShow: Boolean; override;
    function GetEditText(ACol, ARow: Longint): string; override;
    procedure SetEditText(ACol, ARow: Longint; const Value: string); override;
    procedure FixedCellClick(ACol, ARow: Longint); override;
    function CellPress(ACol, ARow: Longint): Boolean; override;
    function CanMoveColumn(FromIndex, ToIndex: Longint): Boolean; override;
    { of Columns }
    procedure ColumnMoved(FromIndex, ToIndex: Longint); override;
    function GetEditStyle(ACol, ARow: Longint): TEditStyle; override;
    function ListOnly(ACol, ARow: Longint): Boolean; override;
    procedure GetPickList(ACol, ARow: Longint; Items: TStrings; var ItemIndex, DropDownRows: Integer); override;
    function PickListChosen(ItemIndex: Integer): Boolean; override;
    procedure EditButtonClick; override;
    procedure ScrollTo(APos: Integer); override;
    procedure ColWidthsChanged; override;
    procedure DrawCell(ACol, ARow: Longint; ARect: TRect; AState: TGridDrawState); override;
    procedure KeyDown(var Key: Word; Shift: TShiftState); override;
    procedure ColEnter; virtual;
    procedure ColExit; virtual;
    procedure CellClick(Column: TColumn); virtual;
    procedure TitleClick(Column: TColumn); virtual;
    { the columns, titles and rows again }
    procedure LayoutChanged; virtual;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    procedure Resize; override;
    procedure DoExit; override;
    procedure MouseUp(Button: TMouseButton; Shift: TShiftState; X, Y: Integer); override;
    { the cell as the grid draws it, on Canvas, its font and brush as the program has set them }
    procedure DefaultDrawColumnCell(const Rect: TRect; DataCol: Integer; Column: TColumn; State: TGridDrawState);
    procedure DefaultDrawDataCell(const Rect: TRect; Field: TField; State: TGridDrawState);
    procedure BeginLayout;
    procedure EndLayout;
    property DataLink: TGridDataLink read FDataLink;
    property FieldCount: Integer read GetFieldCount;
    property Fields[FieldIndex: Integer]: TField read GetFields;
    property SelectedField: TField read GetSelectedField write SetSelectedField;
    property SelectedIndex: Integer read GetSelectedIndex write SetSelectedIndex;
    property SelectedRows: TBookmarkList read FSelectedRows;
    property Columns: TDBGridColumns read FColumns write SetColumns;
    property DataSource: TDataSource read GetDataSource write SetDataSource;
    property Options: TDBGridOptions read FDBOptions write SetDBOptions default [dgEditing, dgTitles, dgIndicator,
      dgColumnResize, dgColLines, dgRowLines, dgTabs, dgConfirmDelete, dgCancelOnExit, dgTitleClick, dgTitleHotTrack];
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly default False;
    property TitleFont: TFont read FTitleFont write SetTitleFont;
    { after the grid has drawn the cell; with DefaultDrawing False instead of it }
    property OnDrawColumnCell: TDrawColumnCellEvent read FOnDrawColumnCell write SetOnDrawColumnCell;
    property OnDrawDataCell: TDrawDataCellEvent read FOnDrawDataCell write SetOnDrawDataCell;
    property OnTitleClick: TDBGridClickEvent read FOnTitleClick write FOnTitleClick;
    property OnCellClick: TDBGridClickEvent read FOnCellClick write FOnCellClick;
    property OnColEnter: TNotifyEvent read FOnColEnter write FOnColEnter;
    property OnColExit: TNotifyEvent read FOnColExit write FOnColExit;
    { the user has dragged a column by its title: its index in Columns, and where it was }
    property OnColumnMoved: TMovedEvent read FOnColumnMoved write FOnColumnMoved;
    property OnEditButtonClick: TNotifyEvent read FOnEditButtonClick write FOnEditButtonClick;
  end;

  TDBGrid = class(TCustomDBGrid)
  published
    property Columns;
    property DataSource;
    property DefaultDrawing;
    property Options;
    property ReadOnly;
    property TitleFont;
    property OnCellClick;
    property OnColEnter;
    property OnColExit;
    property OnColumnMoved;
    property OnEditButtonClick;
    property OnDrawColumnCell;
    property OnDrawDataCell;
    property OnTitleClick;
  end;

implementation

uses
  Variants, Dialogs, DBCtrls;

procedure ax_set_grid_scroll(C: Pointer; Pos, Max: Integer); cdecl; external;
procedure ax_set_grid_current(C: Pointer; Col, Row: Integer); cdecl; external;
procedure ax_set_grid_mark(C: Pointer; Row, Mark: Integer); cdecl; external;
procedure ax_set_col_look(C: Pointer; Col, Align, TitleAlign: Integer; Back, Ink: Cardinal); cdecl; external;
procedure npg_grid_draws(Bind: Pointer; AOn: Integer); external;

{ a TColor as AESXCL has them: $RRGGBB }
function Rgb(Color: TColor): Cardinal;
var
  V: Longint;
begin
  V := ColorToRGB(Color);
  Result := ((V and $FF) shl 16) or (V and $FF00) or ((V shr 16) and $FF);
end;

const
  { AX_GM...: the sign in the indicator column }
  gmNone = 0;
  gmArrow = 1;
  gmEdit = 2;
  gmInsert = 3;
  { AX_CLNONE }
  NoColor = $FFFFFFFF;
  { Ctrl+Home, Ctrl+End }
  FarAway = $8000000;
  IndicatorWidth = 14;

{ --- TColumnTitle --- }

constructor TColumnTitle.Create(AColumn: TColumn);
begin
  inherited Create;
  FColumn := AColumn;
  FColor := clBtnFace;
  FFont := TFont.Create;
end;

destructor TColumnTitle.Destroy;
begin
  FFont.Free;
  inherited Destroy;
end;

procedure TColumnTitle.Assign(Source: TPersistent);
begin
  if Source is TColumnTitle then
  begin
    FCaption := TColumnTitle(Source).FCaption;
    FHasCaption := TColumnTitle(Source).FHasCaption;
    FAlignment := TColumnTitle(Source).FAlignment;
    FColor := TColumnTitle(Source).FColor;
    FFont.Assign(TColumnTitle(Source).FFont);
    FColumn.Changed(False);
  end
  else
    inherited Assign(Source);
end;

{ its own, or the field's label }
function TColumnTitle.GetCaption: string;
begin
  if FHasCaption then
    Result := FCaption
  else if FColumn.Field <> nil then
    Result := FColumn.Field.DisplayLabel
  else
    Result := FColumn.FieldName;
end;

procedure TColumnTitle.SetCaption(const Value: string);
begin
  FCaption := Value;
  FHasCaption := True;
  FColumn.Changed(False);
end;

procedure TColumnTitle.SetAlignment(Value: TAlignment);
begin
  FAlignment := Value;
  FColumn.Changed(False);
end;

procedure TColumnTitle.SetFont(Value: TFont);
begin
  FFont.Assign(Value);
end;

{ --- TColumn --- }

constructor TColumn.Create(ACollection: TCollection);
begin
  FTitle := TColumnTitle.Create(Self);
  FFont := TFont.Create;
  FFont.OnChange := FontChanged;
  FColor := clNone;
  FVisible := True;
  FWidth := -1;
  FDropDownRows := 7;
  inherited Create(ACollection);
end;

destructor TColumn.Destroy;
begin
  inherited Destroy;
  FTitle.Free;
  FFont.Free;
  FPickList.Free;
end;

procedure TColumn.Assign(Source: TPersistent);
var
  C: TColumn;
begin
  if Source is TColumn then
  begin
    C := TColumn(Source);
    FFieldName := C.FFieldName;
    FField := nil;
    FWidth := C.FWidth;
    FAlignment := C.FAlignment;
    FHasAlignment := C.FHasAlignment;
    FReadOnly := C.FReadOnly;
    FVisible := C.FVisible;
    FColor := C.FColor;
    FButtonStyle := C.FButtonStyle;
    FDropDownRows := C.FDropDownRows;
    FFont.Assign(C.FFont);
    PickList := C.FPickList;
    Title := C.Title;
  end
  else
    inherited Assign(Source);
end;

function TColumn.GetDisplayName: string;
begin
  Result := FFieldName;
  if Result = '' then
    Result := inherited GetDisplayName;
end;

function TColumn.GetGrid: TCustomDBGrid;
begin
  Result := nil;
  if Collection is TDBGridColumns then
    Result := TDBGridColumns(Collection).Grid;
end;

function TColumn.GetField: TField;
begin
  if (FField = nil) and (FFieldName <> '') and (Grid <> nil) and Grid.DataLink.Active then
    FField := Grid.DataLink.DataSet.FindField(FFieldName);
  Result := FField;
end;

procedure TColumn.SetField(Value: TField);
begin
  FField := Value;
  if Value <> nil then
    FFieldName := Value.FieldName;
  Changed(False);
end;

procedure TColumn.SetFieldName(const Value: string);
begin
  FFieldName := Value;
  FField := nil;
  Changed(False);
end;

function TColumn.DefaultWidth: Integer;
var
  W: Integer;
begin
  if Grid = nil then
  begin
    Result := 64;
    Exit;
  end;
  Result := 64;
  if Field <> nil then
    Result := Field.DisplayWidth * Grid.Canvas.TextWidth('0') + 8;
  W := Grid.Canvas.TextWidth(Title.Caption) + 8;
  if (dgTitles in Grid.Options) and (Result < W) then
    Result := W;
end;

function TColumn.GetWidth: Integer;
begin
  if not FVisible then
    Result := 0
  else if FWidth >= 0 then
    Result := FWidth
  else
    Result := DefaultWidth;
end;

procedure TColumn.SetWidth(Value: Integer);
begin
  if Value < 0 then
    Value := 0;
  FWidth := Value;
  Changed(False);
end;

function TColumn.GetAlignment: TAlignment;
begin
  if FHasAlignment then
    Result := FAlignment
  else if Field <> nil then
    Result := Field.Alignment
  else
    Result := taLeftJustify;
end;

procedure TColumn.SetAlignment(Value: TAlignment);
begin
  FAlignment := Value;
  FHasAlignment := True;
  Changed(False);
end;

function TColumn.GetReadOnly: Boolean;
begin
  Result := FReadOnly or (Field <> nil) and Field.ReadOnly;
end;

procedure TColumn.SetVisible(Value: Boolean);
begin
  if Value = FVisible then
    Exit;
  FVisible := Value;
  Changed(True);
end;

procedure TColumn.SetColor(Value: TColor);
begin
  FColor := Value;
  Changed(False);
end;

procedure TColumn.SetFont(Value: TFont);
begin
  FFont.Assign(Value);
end;

procedure TColumn.FontChanged(Sender: TObject);
begin
  Changed(False);
end;

procedure TColumn.SetTitle(Value: TColumnTitle);
begin
  FTitle.Assign(Value);
end;

function TColumn.GetPickList: TStrings;
begin
  if FPickList = nil then
    FPickList := TStringList.Create;
  Result := FPickList;
end;

procedure TColumn.SetPickList(Value: TStrings);
begin
  if (Value = nil) or (Value.Count = 0) then
    FreeAndNil(FPickList)
  else
    PickList.Assign(Value);
end;

{ --- TDBGridColumns --- }

constructor TDBGridColumns.Create(AGrid: TCustomDBGrid; AColumnClass: TColumnClass);
begin
  inherited Create(AColumnClass);
  FGrid := AGrid;
end;

function TDBGridColumns.GetOwner: TPersistent;
begin
  Result := FGrid;
end;

function TDBGridColumns.Add: TColumn;
begin
  Result := TColumn(inherited Add);
end;

function TDBGridColumns.GetColumn(Index: Integer): TColumn;
begin
  Result := TColumn(GetItem(Index));
end;

procedure TDBGridColumns.SetColumn(Index: Integer; Value: TColumn);
begin
  SetItem(Index, Value);
end;

{ a column of the program's: from now on its own are shown }
procedure TDBGridColumns.Notify(Item: TCollectionItem; Action: TCollectionNotification);
begin
  inherited Notify(Item, Action);
  if (FGrid <> nil) and not FGrid.FLaying and (Action = cnAdded) and (FState = csDefault) then
    FState := csCustomized;
end;

procedure TDBGridColumns.Update(Item: TCollectionItem);
begin
  inherited Update(Item);
  if (FGrid <> nil) and not FGrid.FLaying then
  begin
    if Count = 0 then
      FState := csDefault;
    FGrid.LayoutChanged;
  end;
end;

procedure TDBGridColumns.SetState(Value: TDBGridColumnsState);
begin
  if Value = FState then
    Exit;
  FState := Value;
  FGrid.LayoutChanged;
end;

procedure TDBGridColumns.RebuildColumns;
var
  Was: TDBGridColumnsState;
begin
  Was := FState;
  FState := csDefault;
  FGrid.MakeColumns;
  FState := csCustomized;
  if Was = csDefault then
    FGrid.LayoutChanged
  else
    FGrid.LayoutChanged;
end;

{ --- TGridDataLink --- }

procedure TGridDataLink.ActiveChanged;
begin
  inherited ActiveChanged;
  if (FGrid <> nil) and not Active then
  begin
    FGrid.FSelectedRows.FList := nil;
    FGrid.FSelecting := False;
  end;
  if FGrid <> nil then
    FGrid.LayoutChanged;
end;

procedure TGridDataLink.LayoutChanged;
begin
  if FGrid <> nil then
    FGrid.LayoutChanged;
end;

procedure TGridDataLink.DataSetChanged;
var
  N: Integer;
begin
  if FGrid = nil then
    Exit;
  { fewer records: those of the ones chosen that are gone }
  if (FGrid.FSelectedRows.Count > 0) and Active then
  begin
    N := DataSet.RecordCount;
    if N < FGrid.FRecords then
      FGrid.FSelectedRows.Refresh;
    FGrid.FRecords := N;
  end;
  FGrid.FillRows;
end;

procedure TGridDataLink.DataSetScrolled(Distance: Integer);
begin
  if FGrid <> nil then
    FGrid.FillRows;
end;

procedure TGridDataLink.EditingChanged;
begin
  if (FGrid <> nil) and Active then
    FGrid.ShowRecord;
end;

procedure TGridDataLink.RecordChanged(Field: TField);
begin
  if (FGrid <> nil) and Active then
    FGrid.FillRow(FGrid.FirstRow + ActiveRecord);
end;

{ the record is posted: what is being typed into the field }
procedure TGridDataLink.UpdateData;
begin
  if (FGrid <> nil) and FGrid.EditorMode then
    FGrid.HideEditor(True);
end;

procedure TGridDataLink.FocusControl(Field: TFieldRef);
begin
  if (FGrid = nil) or (Field^ = nil) then
    Exit;
  FGrid.SelectedField := Field^;
  if (FGrid.SelectedField = Field^) and FGrid.CanFocus then
  begin
    Field^ := nil;
    FGrid.SetFocus;
  end;
end;

{ --- TBookmarkList --- }

constructor TBookmarkList.Create(AGrid: TCustomDBGrid);
begin
  inherited Create;
  FGrid := AGrid;
end;

{ nil: closed }
function TBookmarkList.DataSet: TDataSet;
begin
  Result := nil;
  if (FGrid.FDataLink <> nil) and FGrid.FDataLink.Active then
    Result := FGrid.FDataLink.DataSet;
end;

function TBookmarkList.GetCount: Integer;
begin
  Result := Length(FList);
end;

function TBookmarkList.GetItem(Index: Integer): TBookmark;
begin
  if (Index < 0) or (Index > High(FList)) then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
  Result := FList[Index];
end;

function TBookmarkList.Find(const Item: TBookmark; var Index: Integer): Boolean;
var
  Lo, Hi, Mid, C: Integer;
  D: TDataSet;
begin
  Result := False;
  Index := 0;
  D := DataSet;
  if (Item = nil) or (D = nil) then
    Exit;
  Lo := 0;
  Hi := High(FList);
  while Lo <= Hi do
  begin
    Mid := (Lo + Hi) div 2;
    C := D.CompareBookmarks(FList[Mid], Item);
    if C = 0 then
    begin
      Index := Mid;
      Exit(True);
    end;
    if C < 0 then
      Lo := Mid + 1
    else
      Hi := Mid - 1;
  end;
  Index := Lo;
end;

function TBookmarkList.IndexOf(const Item: TBookmark): Integer;
begin
  if not Find(Item, Result) then
    Result := -1;
end;

function TBookmarkList.GetCurrentRowSelected: Boolean;
var
  I: Integer;
begin
  Result := (Count > 0) and (DataSet <> nil) and Find(DataSet.Bookmark, I);
end;

procedure TBookmarkList.SetCurrentRowSelected(Value: Boolean);
var
  I, K: Integer;
  B: TBookmark;
begin
  if (DataSet = nil) or DataSet.IsEmpty or (DataSet.State = dsInsert) then
    Exit;
  B := DataSet.Bookmark;
  if (B = nil) or (Find(B, I) = Value) then
    Exit;
  if Value then
  begin
    if Count = 0 then
      FGrid.FRecords := DataSet.RecordCount;
    SetLength(FList, Length(FList) + 1);
    for K := High(FList) downto I + 1 do
      FList[K] := FList[K - 1];
    FList[I] := B;
  end
  else
    Remove(I);
  FGrid.MarkRows;
end;

procedure TBookmarkList.Remove(Index: Integer);
var
  K: Integer;
begin
  for K := Index to High(FList) - 1 do
    FList[K] := FList[K + 1];
  SetLength(FList, Length(FList) - 1);
end;

procedure TBookmarkList.Clear;
begin
  if Count = 0 then
    Exit;
  FList := nil;
  FGrid.MarkRows;
end;

procedure TBookmarkList.Delete;
var
  D: TDataSet;
  L: array of TBookmark;
  I: Integer;
begin
  D := DataSet;
  if (D = nil) or (Count = 0) then
    Exit;
  { (kept here: the grid takes out each one that goes) }
  L := FList;
  FList := nil;
  D.DisableControls;
  try
    for I := High(L) downto 0 do
      if D.BookmarkValid(L[I]) then
      begin
        D.Bookmark := L[I];
        D.Delete;
      end;
  finally
    D.EnableControls;
  end;
  FGrid.MarkRows;
end;

function TBookmarkList.Refresh: Boolean;
var
  I: Integer;
begin
  Result := False;
  if DataSet = nil then
    Exit;
  for I := High(FList) downto 0 do
    if not DataSet.BookmarkValid(FList[I]) then
    begin
      Remove(I);
      Result := True;
    end;
  if FGrid.FSelecting and not DataSet.BookmarkValid(FGrid.FAnchor) then
    FGrid.FSelecting := False;
  if Result then
    FGrid.MarkRows;
end;

{ --- TCustomDBGrid --- }

constructor TCustomDBGrid.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FShown := TList.Create;
  FTitleFont := TFont.Create;
  FSelectedRows := TBookmarkList.Create(Self);
  FColumns := TDBGridColumns.Create(Self, TColumn);
  FDBOptions := [dgEditing, dgTitles, dgIndicator, dgColumnResize, dgColLines, dgRowLines, dgTabs, dgConfirmDelete,
    dgCancelOnExit, dgTitleClick, dgTitleHotTrack];
  FDataLink := TGridDataLink.Create;
  FDataLink.FGrid := Self;
end;

destructor TCustomDBGrid.Destroy;
begin
  FDataLink.FGrid := nil;
  FDataLink.Free;
  FDataLink := nil;
  FColumns.FGrid := nil;
  FColumns.Free;
  FColumns := nil;
  FShown.Free;
  FTitleFont.Free;
  FSelectedRows.Free;
  inherited Destroy;
end;

procedure TCustomDBGrid.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  DefaultRowHeight := 20;
  if Assigned(FOnDrawColumnCell) or Assigned(FOnDrawDataCell) or not DefaultDrawing then
    npg_grid_draws(ABind, 1);
  LayoutChanged;
end;

procedure TCustomDBGrid.Notification(AComponent: TComponent; Operation: TOperation);
var
  I: Integer;
begin
  inherited Notification(AComponent, Operation);
  if (Operation <> opRemove) or (FDataLink = nil) then
    Exit;
  if AComponent = FDataLink.DataSource then
    FDataLink.DataSource := nil
  else if AComponent is TField then
    for I := 0 to FColumns.Count - 1 do
      if FColumns[I].FField = AComponent then
        FColumns[I].FField := nil;
end;

function TCustomDBGrid.FirstRow: Integer;
begin
  Result := Ord(dgTitles in FDBOptions);
end;

function TCustomDBGrid.FirstCol: Integer;
begin
  Result := Ord(dgIndicator in FDBOptions);
end;

function TCustomDBGrid.CanChange: Boolean;
begin
  Result := FDataLink.Active and not FDataLink.ReadOnly and FDataLink.DataSet.CanModify;
end;

procedure TCustomDBGrid.BeginLayout;
begin
  Inc(FLocked);
end;

procedure TCustomDBGrid.EndLayout;
begin
  Dec(FLocked);
  if (FLocked = 0) and FNeedLayout then
    LayoutChanged;
end;

{ the columns of a grid that has none of the program's }
procedure TCustomDBGrid.MakeColumns;
var
  I, N: Integer;
  F: TField;
  Same: Boolean;
  Fields, Widths: array of PtrInt;
begin
  if FColumns.State <> csDefault then
    Exit;
  { the same fields as before: the widths the user has given stay }
  N := 0;
  Same := FDataLink.Active;
  if FDataLink.Active then
    for I := 0 to FDataLink.DataSet.FieldCount - 1 do
      if FDataLink.DataSet.Fields[I].Visible then
      begin
        Same := Same and (N < FColumns.Count) and (FColumns[N].FField = FDataLink.DataSet.Fields[I]);
        Inc(N);
      end;
  if Same and (N = FColumns.Count) then
    Exit;
  if FKeepWidths then
  begin
    SetLength(Fields, FColumns.Count);
    SetLength(Widths, FColumns.Count);
    for I := 0 to FColumns.Count - 1 do
    begin
      Fields[I] := PtrInt(FColumns[I].FField);
      Widths[I] := FColumns[I].FWidth;
    end;
  end;
  FColumns.Clear;
  if FDataLink.Active then
    for I := 0 to FDataLink.DataSet.FieldCount - 1 do
    begin
      F := FDataLink.DataSet.Fields[I];
      if F.Visible then
        FColumns.Add.Field := F;
    end;
  for N := 0 to High(Fields) do
    for I := 0 to FColumns.Count - 1 do
      if PtrInt(FColumns[I].FField) = Fields[N] then
        FColumns[I].FWidth := Widths[N];
end;

procedure TCustomDBGrid.LayoutChanged;
var
  I: Integer;
  C: TColumn;
  O: TGridOptions;
  Back, Ink: Cardinal;
begin
  if (csDestroying in ComponentState) or (FDataLink = nil) or FLaying then
    Exit;
  FNeedLayout := FLocked > 0;
  if FNeedLayout then
    Exit;
  FLaying := True;
  try
    HideEditor(False);
    { a field of a dataset that is closed, or whose fields were made again }
    if not FDataLink.Active or (FColumns.State = csCustomized) then
      for I := 0 to FColumns.Count - 1 do
        if FColumns[I].FFieldName <> '' then
          FColumns[I].FField := nil;
    MakeColumns;
    FShown.Clear;
    for I := 0 to FColumns.Count - 1 do
      if FColumns[I].Visible then
        FShown.Add(FColumns[I]);
    O := [];
    if dgTitles in FDBOptions then
      O := O + [goFixedVertLine, goFixedHorzLine];
    if dgColLines in FDBOptions then
      Include(O, goVertLine);
    if dgRowLines in FDBOptions then
      Include(O, goHorzLine);
    if dgColumnResize in FDBOptions then
      O := O + [goColSizing, goColMoving];
    if dgTabs in FDBOptions then
      Include(O, goTabs);
    if dgRowSelect in FDBOptions then
      Include(O, goRowSelect)
    else if dgEditing in FDBOptions then
      Include(O, goEditing);
    inherited Options := O;
    I := FShown.Count;
    if I = 0 then
      I := 1;
    FixedCols := 0;
    FixedRows := 0;
    ColCount := FirstCol + I;
    if RowCount < FirstRow + 1 then
      RowCount := FirstRow + 1;
    FixedCols := FirstCol;
    FixedRows := FirstRow;
    if FirstCol > 0 then
    begin
      ColWidths[0] := IndicatorWidth;
      if FirstRow > 0 then
        Cells[0, 0] := '';
    end;
    if FShown.Count = 0 then
    begin
      ColWidths[FirstCol] := 64;
      ax_set_col_look(Handle, FirstCol, 0, 0, NoColor, NoColor);
      if FirstRow > 0 then
        Cells[FirstCol, 0] := '';
    end;
    for I := 0 to FShown.Count - 1 do
    begin
      C := TColumn(FShown[I]);
      ColWidths[FirstCol + I] := C.Width;
      Back := NoColor;
      Ink := NoColor;
      if (C.Color <> clNone) and (C.Color <> clWindow) then
        Back := Rgb(C.Color);
      if (C.Font.Color <> clWindowText) and (C.Font.Color <> clBlack) then
        Ink := Rgb(C.Font.Color);
      ax_set_col_look(Handle, FirstCol + I, Ord(C.Alignment), Ord(C.Title.Alignment), Back, Ink);
      if FirstRow > 0 then
        Cells[FirstCol + I, 0] := C.Title.Caption;
    end;
  finally
    FLaying := False;
  end;
  FillRows;
end;

{ a record's texts; the dataset's active record is the row's while they are read }
procedure TCustomDBGrid.FillRow(ARow: Integer);
var
  I, Was, N: Integer;
  F: TField;
  S: string;
begin
  if FLaying or (csDestroying in ComponentState) then
    Exit;
  N := ARow - FirstRow;
  if (N < 0) or (ARow >= RowCount) then
    Exit;
  if FirstCol > 0 then
    Cells[0, ARow] := '';
  if not FDataLink.Active or (N >= FDataLink.RecordCount) then
  begin
    for I := FirstCol to ColCount - 1 do
      Cells[I, ARow] := '';
    Exit;
  end;
  Was := FDataLink.ActiveRecord;
  try
    if Was <> N then
      FDataLink.ActiveRecord := N;
    for I := 0 to FShown.Count - 1 do
    begin
      F := TColumn(FShown[I]).Field;
      S := '';
      if F <> nil then
        S := F.DisplayText;
      if Cells[FirstCol + I, ARow] <> S then
        Cells[FirstCol + I, ARow] := S;
    end;
  finally
    if Was <> N then
      FDataLink.ActiveRecord := Was;
  end;
end;

{ as many rows as there is room for and records are }
procedure TCustomDBGrid.FillRows;
var
  I, N: Integer;
begin
  if FLaying or FFilling or (FDataLink = nil) or (csDestroying in ComponentState) then
    Exit;
  FFilling := True;
  try
    N := 0;
    if FDataLink.Active then
    begin
      ax_set_grid_scroll(Handle, 0, 0);
      N := VisibleRowCount;
      if N < 1 then
        N := 1;
      FDataLink.BufferCount := N;
      N := FDataLink.RecordCount;
    end;
    if N < 1 then
      N := 1;
    if RowCount <> FirstRow + N then
      RowCount := FirstRow + N;
    for I := 0 to N - 1 do
      FillRow(FirstRow + I);
  finally
    FFilling := False;
  end;
  MarkRows;
  ShowRecord;
end;

function TCustomDBGrid.MultiSelect: Boolean;
begin
  Result := (dgMultiSelect in FDBOptions) and FDataLink.Active;
end;

{ the rows whose records are chosen }
procedure TCustomDBGrid.MarkRows;
var
  I, K, Was: Integer;
  AOn: Boolean;
begin
  if FLaying or FFilling or (FDataLink = nil) or (csDestroying in ComponentState) then
    Exit;
  Was := 0;
  if FDataLink.Active then
    Was := FDataLink.ActiveRecord;
  try
    for I := 0 to RowCount - FirstRow - 1 do
    begin
      AOn := False;
      if MultiSelect and (FSelectedRows.Count > 0) and (I < FDataLink.RecordCount) and
        not ((I = Was) and (FDataLink.DataSet.State = dsInsert)) then
      begin
        FDataLink.ActiveRecord := I;
        AOn := FSelectedRows.Find(FDataLink.DataSet.Bookmark, K);
      end;
      MarkRow(FirstRow + I, AOn);
    end;
  finally
    if FDataLink.Active then
      FDataLink.ActiveRecord := Was;
  end;
end;

{ Shift and a move of By records: those between are chosen, or no longer when it goes back }
procedure TCustomDBGrid.SelectStep(By: Integer);
var
  D: TDataSet;
  Dir, C: Integer;
  Add: Boolean;
  Left: TBookmark;
begin
  D := FDataLink.DataSet;
  if D.State in dsEditModes then
    D.CheckBrowseMode;
  if By < 0 then
    Dir := -1
  else
    Dir := 1;
  if not FSelecting then
  begin
    FSelectedRows.Clear;
    FAnchor := D.Bookmark;
    FSelecting := True;
    FSelectedRows.CurrentRowSelected := True;
  end;
  while By <> 0 do
  begin
    Left := D.Bookmark;
    C := D.CompareBookmarks(Left, FAnchor);
    if D.MoveBy(Dir) = 0 then
      Exit;
    Add := (C = 0) or ((C > 0) = (Dir > 0));
    if Add then
      FSelectedRows.CurrentRowSelected := True
    else if FSelectedRows.Find(Left, C) then
    begin
      FSelectedRows.Remove(C);
      MarkRows;
    end;
    By := By - Dir;
  end;
end;

{ the current record's row, its sign, and the bar }
procedure TCustomDBGrid.ShowRecord;
var
  D: TDataSet;
  Mark, C, Pos, Max: Integer;
begin
  if FLaying or (csDestroying in ComponentState) then
    Exit;
  if not FDataLink.Active then
  begin
    ax_set_grid_scroll(Handle, 0, 0);
    ax_set_grid_mark(Handle, 0, gmNone);
    Exit;
  end;
  D := FDataLink.DataSet;
  C := Col;
  if C < FirstCol then
    C := FirstCol;
  ax_set_grid_current(Handle, C, FirstRow + FDataLink.ActiveRecord);
  Mark := gmArrow;
  if D.State = dsInsert then
    Mark := gmInsert
  else if D.State = dsEdit then
    Mark := gmEdit;
  ax_set_grid_mark(Handle, FirstRow + FDataLink.ActiveRecord, Mark);
  Pos := 0;
  Max := 0;
  if D.IsSequenced then
  begin
    Max := D.RecordCount - 1;
    Pos := D.RecNo - 1;
    if D.State = dsInsert then
      Pos := FDataLink.ActiveRecord;
  end
  else if not (D.BOF and D.EOF) then
  begin
    { how many there are is not known: the first, the last, somewhere between }
    Max := 2;
    Pos := 1;
    if D.BOF then
      Pos := 0
    else if D.EOF then
      Pos := 2;
  end;
  if Pos < 0 then
    Pos := 0;
  { all of them in sight }
  if (Max < 0) or D.IsSequenced and (Max < FDataLink.BufferCount) and (Max < FDataLink.RecordCount) then
  begin
    Max := 0;
    Pos := 0;
  end;
  ax_set_grid_scroll(Handle, Pos, Max);
end;

procedure TCustomDBGrid.Resize;
begin
  inherited Resize;
  if FDataLink.Active then
    FillRows;
end;

procedure TCustomDBGrid.ScrollTo(APos: Integer);
var
  D: TDataSet;
begin
  if not FDataLink.Active then
    Exit;
  D := FDataLink.DataSet;
  D.CheckBrowseMode;
  if D.IsSequenced then
    D.RecNo := APos + 1
  else if APos = 0 then
    D.First
  else
    D.Last;
end;

procedure TCustomDBGrid.GoToColumn(NewCol: Integer);
begin
  if NewCol < FirstCol then
    NewCol := FirstCol;
  if NewCol >= ColCount then
    NewCol := ColCount - 1;
  if NewCol = Col then
    Exit;
  ColExit;
  ax_set_grid_current(Handle, NewCol, Row);
  ColEnter;
end;

{ the user, or the program, moves the current cell: the dataset goes there, and the grid follows it }
function TCustomDBGrid.SelectCell(ACol, ARow: Longint): Boolean;
var
  D: TDataSet;
  By: Integer;
  Shift: TShiftState;
begin
  Result := False;
  if not FDataLink.Active or FMoving then
    Exit;
  FMoving := True;
  try
    D := FDataLink.DataSet;
    By := ARow - Row;
    if MultiSelect and not FPressed and (By <> 0) and UserKeys(Shift) then
    begin
      if ssShift in Shift then
      begin
        if Abs(By) >= FarAway div 2 then
          ACol := Col;
        SelectStep(By);
        GoToColumn(ACol);
        Exit;
      end;
      FSelecting := False;
      FSelectedRows.Clear;
    end;
    { Ctrl+Home, Ctrl+End: the column stays }
    if ARow <= -FarAway then
    begin
      D.First;
      ACol := Col;
    end
    else if ARow >= FarAway then
    begin
      D.Last;
      ACol := Col;
    end
    else if (By = 1) and (dgEditing in FDBOptions) and CanChange and (FDataLink.ActiveRecord >= FDataLink.RecordCount - 1) then
    begin
      { below the last: a new one, unless the last is new and empty }
      if (D.State = dsInsert) and not D.Modified then
        Exit;
      D.MoveBy(1);
      if D.EOF then
        D.Append;
    end
    else if (By < 0) and (D.State = dsInsert) and not D.Modified then
    begin
      { up from a new and empty one: it goes }
      if D.EOF or (FDataLink.ActiveRecord >= FDataLink.RecordCount - 1) then
      begin
        D.Cancel;
        if By < -1 then
          D.MoveBy(By + 1);
      end
      else
      begin
        D.Cancel;
        D.MoveBy(By);
      end;
    end
    else if By <> 0 then
      D.MoveBy(By);
    GoToColumn(ACol);
  finally
    FMoving := False;
  end;
end;

{ --- changing --- }

function TCustomDBGrid.ShownColumn(ACol: Longint): TColumn;
begin
  Result := nil;
  if (ACol >= FirstCol) and (ACol - FirstCol < FShown.Count) then
    Result := TColumn(FShown[ACol - FirstCol]);
end;

{ a field whose value comes from another dataset by its key: choosing one sets the key }
function TCustomDBGrid.LooksUp(F: TField): Boolean;
begin
  Result := (F <> nil) and (F.FieldKind = fkLookup) and (F.LookupDataSet <> nil) and (F.KeyFields <> '') and
    (F.LookupKeyFields <> '') and (F.LookupResultField <> '') and (F.DataSet <> nil);
end;

function TCustomDBGrid.GetEditStyle(ACol, ARow: Longint): TEditStyle;
var
  C: TColumn;
begin
  Result := esSimple;
  C := ShownColumn(ACol);
  if C = nil then
    Exit;
  if C.ButtonStyle = cbsEllipsis then
    Result := esEllipsis
  else if (C.ButtonStyle = cbsAuto) and (LooksUp(C.Field) or (C.FPickList <> nil) and (C.FPickList.Count > 0)) then
    Result := esPickList;
end;

function TCustomDBGrid.ListOnly(ACol, ARow: Longint): Boolean;
begin
  Result := (ShownColumn(ACol) <> nil) and LooksUp(ShownColumn(ACol).Field);
end;

procedure TCustomDBGrid.GetPickList(ACol, ARow: Longint; Items: TStrings; var ItemIndex, DropDownRows: Integer);
var
  C: TColumn;
  F, K: TField;
  L: TDataSet;
  B: TBookmark;
  Key: Variant;
begin
  C := ShownColumn(ACol);
  if C = nil then
    Exit;
  F := C.Field;
  DropDownRows := C.DropDownRows;
  if not LooksUp(F) then
  begin
    Items.Assign(C.PickList);
    if F <> nil then
      ItemIndex := Items.IndexOf(F.Text);
    Exit;
  end;
  { the lookup dataset's records, in their order }
  L := F.LookupDataSet;
  L.Active := True;
  Key := F.DataSet.FieldValues[F.KeyFields];
  K := L.FieldByName(F.LookupResultField);
  L.DisableControls;
  B := L.Bookmark;
  try
    L.First;
    while not L.EOF do
    begin
      if (ItemIndex < 0) and not VarIsNull(Key) and not VarIsArray(Key) and
        (VarToStr(L.FieldValues[F.LookupKeyFields]) = VarToStr(Key)) then
        ItemIndex := Items.Count;
      Items.Add(K.DisplayText);
      L.Next;
    end;
  finally
    if L.BookmarkValid(B) then
      L.Bookmark := B;
    L.EnableControls;
  end;
end;

function TCustomDBGrid.PickListChosen(ItemIndex: Integer): Boolean;
var
  F: TField;
  L: TDataSet;
  B: TBookmark;
  Key: Variant;
begin
  Result := False;
  F := SelectedField;
  if not LooksUp(F) then
    Exit;
  Result := True;
  L := F.LookupDataSet;
  L.DisableControls;
  B := L.Bookmark;
  try
    L.First;
    L.MoveBy(ItemIndex);
    Key := L.FieldValues[F.LookupKeyFields];
  finally
    if L.BookmarkValid(B) then
      L.Bookmark := B;
    L.EnableControls;
  end;
  FDataLink.Edit;
  if FDataLink.Editing then
    F.DataSet.FieldValues[F.KeyFields] := Key;
end;

procedure TCustomDBGrid.EditButtonClick;
begin
  if Assigned(FOnEditButtonClick) then
    FOnEditButtonClick(Self);
end;

function TCustomDBGrid.CanEditShow: Boolean;
var
  C: TColumn;
begin
  Result := False;
  if not CanChange or not (dgEditing in FDBOptions) or (Col - FirstCol >= FShown.Count) then
    Exit;
  C := TColumn(FShown[Col - FirstCol]);
  if (C.Field = nil) or not DataSource.AutoEdit and not FDataLink.Editing then
    Exit;
  if LooksUp(C.Field) then
  begin
    { its key is what changes }
    if C.FReadOnly or (C.ButtonStyle = cbsNone) then
      Exit;
  end
  else if C.ReadOnly or not C.Field.CanModify or C.Field.IsBlob and (C.ButtonStyle <> cbsEllipsis) then
    Exit;
  if (FDataLink.DataSet.BOF and FDataLink.DataSet.EOF) and (FDataLink.DataSet.State = dsBrowse) then
    FDataLink.DataSet.Append
  else
    FDataLink.Edit;
  if FDataLink.Editing then
    Result := inherited CanEditShow;
end;

{ the field's text as it is typed (no money sign, no thousands) }
function TCustomDBGrid.GetEditText(ACol, ARow: Longint): string;
var
  F: TField;
begin
  F := TColumn(FShown[ACol - FirstCol]).Field;
  Result := F.Text;
  if Assigned(OnGetEditText) then
    OnGetEditText(Self, ACol, ARow, Result);
end;

procedure TCustomDBGrid.SetEditText(ACol, ARow: Longint; const Value: string);
var
  F: TField;
begin
  if FLaying or FFilling or (ACol - FirstCol >= FShown.Count) then
    Exit;
  F := TColumn(FShown[ACol - FirstCol]).Field;
  if (F = nil) or not FDataLink.Active or LooksUp(F) or F.IsBlob then
    Exit;
  if Assigned(OnSetEditText) then
    OnSetEditText(Self, ACol, ARow, Value);
  try
    if F.Text <> Value then
    begin
      if not FDataLink.Editing then
        FDataLink.Edit;
      if FDataLink.Editing then
        F.Text := Value;
    end;
  finally
    { as the field shows it, or as it was when it does not take it }
    FillRow(ARow);
  end;
end;

procedure TCustomDBGrid.KeyDown(var Key: Word; Shift: TShiftState);
begin
  inherited KeyDown(Key, Shift);
  if (Key = 0) or not FDataLink.Active or EditorMode then
    Exit;
  case Key of
    VK_INSERT:
      if (Shift = []) and CanChange and (dgEditing in FDBOptions) then
      begin
        FDataLink.DataSet.Insert;
        Key := 0;
      end;
    VK_DELETE:
      if (Shift = [ssCtrl]) and CanChange and not (FDataLink.DataSet.BOF and FDataLink.DataSet.EOF) then
      begin
        Key := 0;
        if MultiSelect and (FSelectedRows.Count > 1) then
        begin
          if not (dgConfirmDelete in FDBOptions) or
            (MessageDlg(SDeleteMultipleRecordsQuestion, mtConfirmation, mbOKCancel, 0) = mrOk) then
            FSelectedRows.Delete;
        end
        else if not (dgConfirmDelete in FDBOptions) or
          (MessageDlg(SDeleteRecordQuestion, mtConfirmation, mbOKCancel, 0) = mrOk) then
          FDataLink.DataSet.Delete;
      end;
    VK_ESCAPE:
      if FDataLink.Editing then
      begin
        FDataLink.DataSet.Cancel;
        Key := 0;
      end;
  end;
end;

procedure TCustomDBGrid.DoExit;
begin
  if EditorMode then
    HideEditor(True);
  if FDataLink.Active and (dgCancelOnExit in FDBOptions) and (FDataLink.DataSet.State = dsInsert) and
    not FDataLink.DataSet.Modified then
    FDataLink.DataSet.Cancel;
  inherited DoExit;
end;

{ --- the mouse --- }

procedure TCustomDBGrid.FixedCellClick(ACol, ARow: Longint);
begin
  if (ARow < FirstRow) and (ACol >= FirstCol) and (ACol - FirstCol < FShown.Count) then
  begin
    if dgTitleClick in FDBOptions then
      TitleClick(TColumn(FShown[ACol - FirstCol]));
  end
  else if (ARow >= FirstRow) and FDataLink.Active and CellPress(Col, ARow) then
    SelectCell(Col, ARow);
end;

{ the record chosen too, with dgMultiSelect: alone, one more (or no longer) with Ctrl, all from the last with Shift }
function TCustomDBGrid.CellPress(ACol, ARow: Longint): Boolean;
var
  Shift: TShiftState;
begin
  Result := True;
  if not MultiSelect or not UserKeys(Shift) or (ARow - FirstRow >= FDataLink.RecordCount) then
    Exit;
  if ssShift in Shift then
  begin
    SelectCell(ACol, ARow);
    Exit;
  end;
  FPressed := True;
  try
    SelectCell(ACol, ARow);
  finally
    FPressed := False;
  end;
  FSelecting := False;
  if ssCtrl in Shift then
    FSelectedRows.CurrentRowSelected := not FSelectedRows.CurrentRowSelected
  else if (FSelectedRows.Count <> 1) or not FSelectedRows.CurrentRowSelected then
  begin
    FSelectedRows.Clear;
    FSelectedRows.CurrentRowSelected := True;
  end;
end;

{ the columns are the program's or the dataset's fields': the grid shows what they say then }
function TCustomDBGrid.CanMoveColumn(FromIndex, ToIndex: Longint): Boolean;
var
  A, B, Cur: TColumn;
  Field: TField;
  I, F, T: Integer;
begin
  Result := False;
  A := ShownColumn(FromIndex);
  B := ShownColumn(ToIndex);
  if (A = nil) or (B = nil) then
    Exit;
  F := A.Index;
  T := B.Index;
  Cur := ShownColumn(Col);
  Field := nil;
  if Cur <> nil then
    Field := Cur.Field;
  FKeepWidths := True;
  BeginLayout;
  try
    if (FColumns.State = csDefault) and (A.Field <> nil) and (B.Field <> nil) then
    begin
      A.Field.Index := B.Field.Index;
      FNeedLayout := True;
      Cur := nil;
    end
    else
      A.Index := T;
  finally
    EndLayout;
    FKeepWidths := False;
  end;
  { the current cell goes with its column }
  for I := 0 to FShown.Count - 1 do
    if (Cur <> nil) and (TColumn(FShown[I]) = Cur) or (Cur = nil) and (Field <> nil) and (TColumn(FShown[I]).Field = Field) then
      ax_set_grid_current(Handle, FirstCol + I, Row);
  ColumnMoved(F, T);
end;

procedure TCustomDBGrid.ColumnMoved(FromIndex, ToIndex: Longint);
begin
  if Assigned(FOnColumnMoved) then
    FOnColumnMoved(Self, FromIndex, ToIndex);
end;

procedure TCustomDBGrid.MouseUp(Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
var
  C, R: Longint;
begin
  inherited MouseUp(Button, Shift, X, Y);
  if Button <> mbLeft then
    Exit;
  MouseToCell(X, Y, C, R);
  if (R >= FirstRow) and (C >= FirstCol) and (C - FirstCol < FShown.Count) then
    CellClick(TColumn(FShown[C - FirstCol]));
end;

procedure TCustomDBGrid.ColWidthsChanged;
var
  I: Integer;
begin
  inherited ColWidthsChanged;
  if FLaying then
    Exit;
  FLaying := True;
  try
    for I := 0 to FShown.Count - 1 do
      if ColWidths[FirstCol + I] <> TColumn(FShown[I]).Width then
        TColumn(FShown[I]).Width := ColWidths[FirstCol + I];
  finally
    FLaying := False;
  end;
end;

procedure TCustomDBGrid.ColEnter;
begin
  if Assigned(FOnColEnter) then
    FOnColEnter(Self);
end;

procedure TCustomDBGrid.ColExit;
begin
  if Assigned(FOnColExit) then
    FOnColExit(Self);
end;

procedure TCustomDBGrid.CellClick(Column: TColumn);
begin
  if Assigned(FOnCellClick) then
    FOnCellClick(Column);
end;

procedure TCustomDBGrid.TitleClick(Column: TColumn);
begin
  if Assigned(FOnTitleClick) then
    FOnTitleClick(Column);
end;

{ --- drawing --- }

procedure TCustomDBGrid.SetOnDrawColumnCell(const Value: TDrawColumnCellEvent);
begin
  FOnDrawColumnCell := Value;
  npg_grid_draws(NCBind, Ord(Assigned(Value) or Assigned(FOnDrawDataCell)));
end;

procedure TCustomDBGrid.SetOnDrawDataCell(const Value: TDrawDataCellEvent);
begin
  FOnDrawDataCell := Value;
  npg_grid_draws(NCBind, Ord(Assigned(Value) or Assigned(FOnDrawColumnCell)));
end;

procedure TCustomDBGrid.DrawCell(ACol, ARow: Longint; ARect: TRect; AState: TGridDrawState);
var
  C: TColumn;
  Was: Integer;
begin
  if (ACol < FirstCol) or (ARow < FirstRow) or (ACol - FirstCol >= FShown.Count) or not FDataLink.Active or
    (ARow - FirstRow >= FDataLink.RecordCount) then
    Exit;
  C := TColumn(FShown[ACol - FirstCol]);
  Canvas.Font.Assign(C.Font);
  if gdSelected in AState then
  begin
    Canvas.Brush.Color := clHighlight;
    Canvas.Font.Color := clHighlightText;
  end
  else if C.Color <> clNone then
    Canvas.Brush.Color := C.Color
  else
    Canvas.Brush.Color := clWindow;
  { the dataset on the row's record while the program draws it }
  Was := FDataLink.ActiveRecord;
  try
    FDataLink.ActiveRecord := ARow - FirstRow;
    if not DefaultDrawing then
      Canvas.FillRect(ARect);
    if Assigned(FOnDrawDataCell) and (C.Field <> nil) then
      FOnDrawDataCell(Self, ARect, C.Field, AState);
    if Assigned(FOnDrawColumnCell) then
      FOnDrawColumnCell(Self, ARect, C.Index, C, AState);
  finally
    FDataLink.ActiveRecord := Was;
  end;
end;

procedure DrawText(Canvas: TCanvas; const R: TRect; const S: string; Alignment: TAlignment);
var
  X, W: Integer;
begin
  Canvas.FillRect(R);
  W := Canvas.TextWidth(S);
  X := R.Left + 3;
  if Alignment = taRightJustify then
    X := R.Right - W - 3
  else if Alignment = taCenter then
    X := (R.Left + R.Right - W) div 2;
  if X < R.Left + 3 then
    X := R.Left + 3;
  Canvas.TextRect(R, X, (R.Top + R.Bottom - Canvas.TextHeight(S)) div 2, S);
end;

procedure TCustomDBGrid.DefaultDrawColumnCell(const Rect: TRect; DataCol: Integer; Column: TColumn;
  State: TGridDrawState);
var
  S: string;
begin
  S := '';
  if Column.Field <> nil then
    S := Column.Field.DisplayText;
  DrawText(Canvas, Rect, S, Column.Alignment);
end;

procedure TCustomDBGrid.DefaultDrawDataCell(const Rect: TRect; Field: TField; State: TGridDrawState);
begin
  if Field <> nil then
    DrawText(Canvas, Rect, Field.DisplayText, Field.Alignment);
end;

{ --- the rest --- }

function TCustomDBGrid.GetDataSource: TDataSource;
begin
  Result := FDataLink.DataSource;
end;

procedure TCustomDBGrid.SetDataSource(Value: TDataSource);
begin
  if Value = FDataLink.DataSource then
    Exit;
  FDataLink.DataSource := Value;
  if Value <> nil then
    Value.FreeNotification(Self);
  LayoutChanged;
end;

function TCustomDBGrid.GetReadOnly: Boolean;
begin
  Result := FDataLink.ReadOnly;
end;

procedure TCustomDBGrid.SetReadOnly(Value: Boolean);
begin
  FDataLink.ReadOnly := Value;
end;

procedure TCustomDBGrid.SetColumns(Value: TDBGridColumns);
begin
  FColumns.Assign(Value);
end;

procedure TCustomDBGrid.SetDBOptions(Value: TDBGridOptions);
begin
  if Value = FDBOptions then
    Exit;
  FDBOptions := Value;
  if not (dgMultiSelect in Value) then
  begin
    FSelectedRows.Clear;
    FSelecting := False;
  end;
  LayoutChanged;
end;

procedure TCustomDBGrid.SetTitleFont(Value: TFont);
begin
  FTitleFont.Assign(Value);
end;

function TCustomDBGrid.GetFieldCount: Integer;
begin
  Result := 0;
  if FDataLink.Active then
    Result := FColumns.Count;
end;

function TCustomDBGrid.GetFields(Index: Integer): TField;
begin
  Result := FColumns[Index].Field;
end;

{ an index of Columns, whether some are hidden or not }
function TCustomDBGrid.GetSelectedIndex: Integer;
begin
  Result := Col - FirstCol;
  if (Result >= 0) and (Result < FShown.Count) then
    Result := TColumn(FShown[Result]).Index;
end;

procedure TCustomDBGrid.SetSelectedIndex(Value: Integer);
var
  I: Integer;
begin
  for I := 0 to FShown.Count - 1 do
    if TColumn(FShown[I]).Index = Value then
      GoToColumn(FirstCol + I);
end;

function TCustomDBGrid.GetSelectedField: TField;
var
  I: Integer;
begin
  Result := nil;
  I := Col - FirstCol;
  if (I >= 0) and (I < FShown.Count) then
    Result := TColumn(FShown[I]).Field;
end;

procedure TCustomDBGrid.SetSelectedField(Value: TField);
var
  I: Integer;
begin
  for I := 0 to FShown.Count - 1 do
    if TColumn(FShown[I]).Field = Value then
      GoToColumn(FirstCol + I);
end;

end.
