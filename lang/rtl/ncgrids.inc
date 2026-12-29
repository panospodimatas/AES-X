{ ncgrids.inc - Grids's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TStringGrid (VB6's StringGrid, .nform stringgrid): Rows and columns of text; a click or an arrow key chooses a cell }
  TCustomStringGrid = class(TWinControl)
  private
    function GetColCount: Integer;
    procedure SetColCount(Value: Integer);
    function GetRowCount: Integer;
    procedure SetRowCount(Value: Integer);
    function GetFixedCols: Integer;
    procedure SetFixedCols(Value: Integer);
    function GetFixedRows: Integer;
    procedure SetFixedRows(Value: Integer);
    function GetCol: Integer;
    procedure SetCol(Value: Integer);
    function GetRow: Integer;
    procedure SetRow(Value: Integer);
    function GetDefaultColWidth: Integer;
    procedure SetDefaultColWidth(Value: Integer);
    function GetDefaultRowHeight: Integer;
    procedure SetDefaultRowHeight(Value: Integer);
    function GetCells(ACol: Integer; ARow: Integer): string;
  public
    class function NCWord: string; override;
    property ColCount: Integer read GetColCount write SetColCount;
    property RowCount: Integer read GetRowCount write SetRowCount;
    property FixedCols: Integer read GetFixedCols write SetFixedCols;
    property FixedRows: Integer read GetFixedRows write SetFixedRows;
    property Col: Integer read GetCol write SetCol;
    property Row: Integer read GetRow write SetRow;
    property DefaultColWidth: Integer read GetDefaultColWidth write SetDefaultColWidth;
    property DefaultRowHeight: Integer read GetDefaultRowHeight write SetDefaultRowHeight;
    property Cells[ACol: Integer; ARow: Integer]: string read GetCells;
    procedure SetCell(ACol: Integer; ARow: Integer; const AValue: string);
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TStringGrid}
  TStringGrid = class(TCustomStringGrid)
  end;
{$ENDIF}

  { TDrawGrid's Canvas.Font }
  TCustomDrawGridCanvasFont = class(TNCSub)
  private
    procedure SetColor(Value: TColor);
  public
    property Color: TColor write SetColor;
  end;

  { TDrawGrid's Canvas }
  TCustomDrawGridCanvas = class(TNCSub)
  private
    FNCFont: TCustomDrawGridCanvasFont;
    function GetFont: TCustomDrawGridCanvasFont;
  public
    destructor Destroy; override;
    property Font: TCustomDrawGridCanvasFont read GetFont;
  end;

  { TDrawGrid (VB6's DrawGrid, .nform drawgrid): Rows and columns the program draws, a cell at a time (OnDrawCell) }
  TCustomDrawGrid = class(TWinControl)
  private
    FNCCanvas: TCustomDrawGridCanvas;
    function GetCanvas: TCustomDrawGridCanvas;
    function GetColCount: Integer;
    procedure SetColCount(Value: Integer);
    function GetRowCount: Integer;
    procedure SetRowCount(Value: Integer);
    function GetFixedCols: Integer;
    procedure SetFixedCols(Value: Integer);
    function GetFixedRows: Integer;
    procedure SetFixedRows(Value: Integer);
    function GetCol: Integer;
    procedure SetCol(Value: Integer);
    function GetRow: Integer;
    procedure SetRow(Value: Integer);
    function GetDefaultColWidth: Integer;
    procedure SetDefaultColWidth(Value: Integer);
    function GetDefaultRowHeight: Integer;
    procedure SetDefaultRowHeight(Value: Integer);
    function GetDrawCol: Integer;
    function GetDrawRow: Integer;
    function GetCellWidth: Double;
    function GetCellHeight: Double;
  public
    class function NCWord: string; override;
    destructor Destroy; override;
    property ColCount: Integer read GetColCount write SetColCount;
    property RowCount: Integer read GetRowCount write SetRowCount;
    property FixedCols: Integer read GetFixedCols write SetFixedCols;
    property FixedRows: Integer read GetFixedRows write SetFixedRows;
    property Col: Integer read GetCol write SetCol;
    property Row: Integer read GetRow write SetRow;
    property DefaultColWidth: Integer read GetDefaultColWidth write SetDefaultColWidth;
    property DefaultRowHeight: Integer read GetDefaultRowHeight write SetDefaultRowHeight;
    property DrawCol: Integer read GetDrawCol;
    property DrawRow: Integer read GetDrawRow;
    property CellWidth: Double read GetCellWidth;
    property CellHeight: Double read GetCellHeight;
    procedure FillCell(AColor: TColor);
    procedure TextOut(AX: Single; AY: Single; const AText: string);
    procedure Line(AX1: Single; AY1: Single; AX2: Single; AY2: Single; AColor: TColor);
    property Canvas: TCustomDrawGridCanvas read GetCanvas;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
    property OnDrawCell: TNotifyEvent read FOnDrawCell write FOnDrawCell;
  end;

{$IFNDEF NC_OWN_TDrawGrid}
  TDrawGrid = class(TCustomDrawGrid)
  end;
{$ENDIF}

