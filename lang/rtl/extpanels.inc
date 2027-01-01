{ ExtCtrls's panels that place what is in them: TFlowPanel, TGridPanel (AESXCL's ax_flow.c does the placing) }

type
  TFlowStyle = (fsLeftRightTopBottom, fsRightLeftTopBottom, fsLeftRightBottomTop, fsRightLeftBottomTop,
    fsTopBottomLeftRight, fsBottomTopLeftRight, fsTopBottomRightLeft, fsBottomTopRightLeft);

  { Its controls one after the other, in their order; AutoWrap: a new line where there is no more room.  A control with
    AlignWithMargins has its Margins around it }
  TCustomFlowPanel = class(TPanel)
  private
    FFlowStyle: TFlowStyle;
    FNotWrap: Boolean;
    procedure SetFlowStyle(Value: TFlowStyle);
    function GetAutoWrap: Boolean;
    procedure SetAutoWrap(Value: Boolean);
  public
    procedure NPAttach(ABind: Pointer); override;
    function GetControlIndex(AControl: TControl): Integer;
    procedure SetControlIndex(AControl: TControl; Index: Integer);
    property FlowStyle: TFlowStyle read FFlowStyle write SetFlowStyle;
    property AutoWrap: Boolean read GetAutoWrap write SetAutoWrap;
  end;

  TFlowPanel = class(TCustomFlowPanel)
  end;

  TCustomGridPanel = class;

  { ssAbsolute: Value pixels; ssPercent: Value's part (of all the Values') of what the others leave; ssAuto: as large as
    the largest control in it }
  TSizeStyle = (ssAbsolute, ssPercent, ssAuto);
  { no free cell for one more control: one more row, one more column, or it is in none }
  TGridPanelExpandStyle = (emAddRows, emAddColumns, emFixedSize);
  EGridPanelException = class(Exception);

  TCellItem = class(TCollectionItem)
  private
    FSizeStyle: TSizeStyle;
    FValue: Double;
    procedure SetSizeStyle(Value: TSizeStyle);
    procedure SetValue(Value: Double);
    function GetSize: Integer;
  public
    constructor Create(ACollection: TCollection); override;
    procedure Assign(Source: TPersistent); override;
    { its size in pixels now }
    property Size: Integer read GetSize;
    property SizeStyle: TSizeStyle read FSizeStyle write SetSizeStyle;
    property Value: Double read FValue write SetValue;
  end;

  TColumnItem = class(TCellItem)
  end;

  TRowItem = class(TCellItem)
  end;

  TCellCollection = class(TOwnedCollection)
  private
    FRows, FReading: Boolean;
    procedure Sync;
  protected
    procedure Update(Item: TCollectionItem); override;
  public
    function Owner: TCustomGridPanel;
  end;

  TColumnCollection = class(TCellCollection)
  private
    function GetCell(Index: Integer): TColumnItem;
    procedure SetCell(Index: Integer; Value: TColumnItem);
  public
    constructor Create(AOwner: TPersistent);
    function Add: TColumnItem;
    property Items[Index: Integer]: TColumnItem read GetCell write SetCell; default;
  end;

  TRowCollection = class(TCellCollection)
  private
    function GetCell(Index: Integer): TRowItem;
    procedure SetCell(Index: Integer; Value: TRowItem);
  public
    constructor Create(AOwner: TPersistent);
    function Add: TRowItem;
    property Items[Index: Integer]: TRowItem read GetCell write SetCell; default;
  end;

  TCellSpan = 1..MaxInt;

  { which cell a control is in }
  TControlItem = class(TCollectionItem)
  private
    FControl: TControl;
    FColumn, FRow, FColumnSpan, FRowSpan: Integer;
    procedure SetControl(Value: TControl);
    procedure SetColumn(Value: Integer);
    procedure SetRow(Value: Integer);
    procedure SetColumnSpan(Value: TCellSpan);
    procedure SetRowSpan(Value: TCellSpan);
    function GetColumnSpan: TCellSpan;
    function GetRowSpan: TCellSpan;
    procedure Place;
  public
    constructor Create(ACollection: TCollection); override;
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    { a control that is there changes places with this one }
    procedure SetLocation(AColumn, ARow: Integer; APushed: Boolean = False);
    property Control: TControl read FControl write SetControl;
    property Column: Integer read FColumn write SetColumn;
    property ColumnSpan: TCellSpan read GetColumnSpan write SetColumnSpan;
    property Row: Integer read FRow write SetRow;
    property RowSpan: TCellSpan read GetRowSpan write SetRowSpan;
  end;

  TControlCollection = class(TOwnedCollection)
  private
    FReading: Boolean;
    function GetAt(Index: Integer): TControlItem;
    procedure SetAt(Index: Integer; Value: TControlItem);
    function GetControl(AColumn, ARow: Integer): TControl;
    procedure SetControl(AColumn, ARow: Integer; Value: TControl);
    function GetControlItem(AColumn, ARow: Integer): TControlItem;
    procedure Sync;
  public
    constructor Create(AOwner: TPersistent);
    function Owner: TCustomGridPanel;
    function Add: TControlItem;
    { in the next free cell of that column, that row (-1: any) }
    procedure AddControl(AControl: TControl; AColumn: Integer = -1; ARow: Integer = -1);
    procedure RemoveControl(AControl: TControl);
    function IndexOf(AControl: TControl): Integer;
    property Controls[AColumn, ARow: Integer]: TControl read GetControl write SetControl;
    property ControlItems[AColumn, ARow: Integer]: TControlItem read GetControlItem;
    property Items[Index: Integer]: TControlItem read GetAt write SetAt; default;
  end;

  { Columns and rows of cells, two of each at first: a control made in it gets the next free one.  There it is as its
    Align says (alClient: all of the cell), or its Anchors: left and right as wide as the cell, none in its middle }
  TCustomGridPanel = class(TPanel)
  private
    FColumns: TColumnCollection;
    FRows: TRowCollection;
    FControls: TControlCollection;
    FExpandStyle: TGridPanelExpandStyle;
    function GetColumns: TColumnCollection;
    procedure SetColumns(Value: TColumnCollection);
    function GetRows: TRowCollection;
    procedure SetRows(Value: TRowCollection);
    function GetControls: TControlCollection;
    procedure SetControls(Value: TControlCollection);
    procedure SetExpandStyle(Value: TGridPanelExpandStyle);
    function GetCellCount: Integer;
    function GetCellRect(AColumn, ARow: Integer): TRect;
    function GetCellSize(AColumn, ARow: Integer): TPoint;
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
  public
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    function IsColumnEmpty(AColumn: Integer): Boolean;
    function IsRowEmpty(ARow: Integer): Boolean;
    property CellCount: Integer read GetCellCount;
    property CellRect[AColumn, ARow: Integer]: TRect read GetCellRect;
    property CellSize[AColumn, ARow: Integer]: TPoint read GetCellSize;
    property ColumnCollection: TColumnCollection read GetColumns write SetColumns;
    property RowCollection: TRowCollection read GetRows write SetRows;
    property ControlCollection: TControlCollection read GetControls write SetControls;
    property ExpandStyle: TGridPanelExpandStyle read FExpandStyle write SetExpandStyle;
  end;

  TGridPanel = class(TCustomGridPanel)
  end;
