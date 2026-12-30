unit DBGrids;
{ gxPascal's DBGrids: Delphi's TDBGrid, a dataset's records in rows and its fields in columns. The dataset holds the
  records; the grid shows as many as it has room for, and its bar and keys move the dataset. Without columns of the
  program's (Columns) there is one for each visible field, made anew as the dataset opens.
  Not here: more records chosen than one (dgMultiSelect), columns moved with the mouse. }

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
    property ButtonStyle: TColumnButtonStyle read FButtonStyle write FButtonStyle default cbsAuto;
    { clNone: the grid's }
    property Color: TColor read FColor write SetColor default clNone;
    property DropDownRows: Integer read FDropDownRows write FDropDownRows default 7;
    property Expanded: Boolean read FExpanded write FExpanded default False;
    property FieldName: string read FFieldName write SetFieldName;
    { its Color is the cells' }
    property Font: TFont read FFont write SetFont;
    { kept for the program: the cell itself is an edit field }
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
    procedure MoveColumn(NewCol: Integer);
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
    property OnDrawColumnCell;
    property OnDrawDataCell;
    property OnTitleClick;
  end;

implementation

uses
  Dialogs, DBCtrls;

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
    FFont.Assign(C.FFont);
    PickList := C.PickList;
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
  if FGrid <> nil then
    FGrid.LayoutChanged;
end;

procedure TGridDataLink.LayoutChanged;
begin
  if FGrid <> nil then
    FGrid.LayoutChanged;
end;

procedure TGridDataLink.DataSetChanged;
begin
  if FGrid <> nil then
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

{ --- TCustomDBGrid --- }

constructor TCustomDBGrid.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FShown := TList.Create;
  FTitleFont := TFont.Create;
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
  FColumns.Clear;
  if FDataLink.Active then
    for I := 0 to FDataLink.DataSet.FieldCount - 1 do
    begin
      F := FDataLink.DataSet.Fields[I];
      if F.Visible then
        FColumns.Add.Field := F;
    end;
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
      Include(O, goColSizing);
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
  ShowRecord;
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

procedure TCustomDBGrid.MoveColumn(NewCol: Integer);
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
begin
  Result := False;
  if not FDataLink.Active or FMoving then
    Exit;
  FMoving := True;
  try
    D := FDataLink.DataSet;
    By := ARow - Row;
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
    MoveColumn(ACol);
  finally
    FMoving := False;
  end;
end;

{ --- changing --- }

function TCustomDBGrid.CanEditShow: Boolean;
var
  C: TColumn;
begin
  Result := False;
  if not CanChange or not (dgEditing in FDBOptions) or (Col - FirstCol >= FShown.Count) then
    Exit;
  C := TColumn(FShown[Col - FirstCol]);
  if (C.Field = nil) or C.ReadOnly or not C.Field.CanModify or C.Field.IsBlob or not DataSource.AutoEdit and
    not FDataLink.Editing then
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
  if (F = nil) or not FDataLink.Active then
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
        if not (dgConfirmDelete in FDBOptions) or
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
  else if (ARow >= FirstRow) and FDataLink.Active then
    SelectCell(Col, ARow);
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
      MoveColumn(FirstCol + I);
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
      MoveColumn(FirstCol + I);
end;

end.
