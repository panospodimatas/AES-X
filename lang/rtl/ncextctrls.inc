{ ncextctrls.inc - ExtCtrls's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TImage (VB6's Image, .nform imageview): A picture }
  TCustomImage = class(TGraphicControl)
  private
    function GetPicture: string;
    procedure SetPicture(const Value: string);
    function GetStretch: Boolean;
    procedure SetStretch(Value: Boolean);
  public
    class function NCWord: string; override;
    property Picture: string read GetPicture write SetPicture;
    property Stretch: Boolean read GetStretch write SetStretch;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TImage}
  TImage = class(TCustomImage)
  end;
{$ENDIF}

  { TPictureBox's Font }
  TCustomPictureBoxFont = class(TNCSub)
  private
    function GetColor: TColor;
    procedure SetColor(Value: TColor);
  public
    property Color: TColor read GetColor write SetColor;
  end;

  { TPictureBox (VB6's PictureBox, .nform picture): A picture, a colour, and what the program draws }
  TCustomPictureBox = class(TWinControl)
  private
    FNCFont: TCustomPictureBoxFont;
    function GetFont: TCustomPictureBoxFont;
    function GetPicture: string;
    procedure SetPicture(const Value: string);
    function GetColor: TColor;
    procedure SetColor(Value: TColor);
  public
    class function NCWord: string; override;
    destructor Destroy; override;
    property Picture: string read GetPicture write SetPicture;
    property Color: TColor read GetColor write SetColor;
    procedure Refresh;
    property Font: TCustomPictureBoxFont read GetFont;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
    property OnDblClick: TNotifyEvent read FOnDblClick write FOnDblClick;
    property OnPaint: TNotifyEvent read FOnPaint write FOnPaint;
    property OnMouseDown: TMouseEvent read FOnMouseDown write FOnMouseDown;
    property OnMouseMove: TMouseMoveEvent read FOnMouseMove write FOnMouseMove;
    property OnMouseUp: TMouseEvent read FOnMouseUp write FOnMouseUp;
  end;

{$IFNDEF NC_OWN_TPictureBox}
  TPictureBox = class(TCustomPictureBox)
  end;
{$ENDIF}

  { TShape's Pen }
  TCustomShapePen = class(TNCSub)
  private
    function GetColor: TColor;
    procedure SetColor(Value: TColor);
    function GetWidth: Integer;
    procedure SetWidth(Value: Integer);
  public
    property Color: TColor read GetColor write SetColor;
    property Width: Integer read GetWidth write SetWidth;
  end;

  { TShape's Brush }
  TCustomShapeBrush = class(TNCSub)
  private
    function GetColor: TColor;
    procedure SetColor(Value: TColor);
  public
    property Color: TColor read GetColor write SetColor;
  end;

  { TShape (VB6's Shape, .nform shape): A rectangle, a square, an oval or a circle }
  TCustomShape = class(TGraphicControl)
  private
    FNCPen: TCustomShapePen;
    function GetPen: TCustomShapePen;
    FNCBrush: TCustomShapeBrush;
    function GetBrush: TCustomShapeBrush;
    function GetShape: string;
    procedure SetShape(const Value: string);
  public
    class function NCWord: string; override;
    destructor Destroy; override;
    property Shape: string read GetShape write SetShape;
    property Pen: TCustomShapePen read GetPen;
    property Brush: TCustomShapeBrush read GetBrush;
    property OnMouseDown: TMouseEvent read FOnMouseDown write FOnMouseDown;
    property OnMouseMove: TMouseMoveEvent read FOnMouseMove write FOnMouseMove;
    property OnMouseUp: TMouseEvent read FOnMouseUp write FOnMouseUp;
  end;

{$IFNDEF NC_OWN_TShape}
  TShape = class(TCustomShape)
  end;
{$ENDIF}

  { TPaintBox (VB6's View, .nform view): A surface the program draws (its OnDraw) }
  TCustomPaintBox = class(TGraphicControl)
  private
  public
    class function NCWord: string; override;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
    property OnMouseDown: TMouseEvent read FOnMouseDown write FOnMouseDown;
    property OnMouseMove: TMouseMoveEvent read FOnMouseMove write FOnMouseMove;
    property OnMouseUp: TMouseEvent read FOnMouseUp write FOnMouseUp;
  end;

{$IFNDEF NC_OWN_TPaintBox}
  TPaintBox = class(TCustomPaintBox)
  end;
{$ENDIF}

  { THLine (VB6's Line, .nform hline): A horizontal line }
  TCustomHLine = class(TGraphicControl)
  private
  public
    class function NCWord: string; override;
  end;

{$IFNDEF NC_OWN_THLine}
  THLine = class(TCustomHLine)
  end;
{$ENDIF}

  { TVLine (VB6's Line, .nform vline): A vertical line }
  TCustomVLine = class(TGraphicControl)
  private
  public
    class function NCWord: string; override;
  end;

{$IFNDEF NC_OWN_TVLine}
  TVLine = class(TCustomVLine)
  end;
{$ENDIF}

  { TLine's Pen }
  TCustomLinePen = class(TNCSub)
  private
    function GetColor: TColor;
    procedure SetColor(Value: TColor);
    function GetWidth: Integer;
    procedure SetWidth(Value: Integer);
  public
    property Color: TColor read GetColor write SetColor;
    property Width: Integer read GetWidth write SetWidth;
  end;

  { TLine (VB6's Line, .nform line): A line from X1, Y1 to X2, Y2 }
  TCustomLine = class(TGraphicControl)
  private
    FNCPen: TCustomLinePen;
    function GetPen: TCustomLinePen;
    function GetX1: Double;
    procedure SetX1(Value: Double);
    function GetY1: Double;
    procedure SetY1(Value: Double);
    function GetX2: Double;
    procedure SetX2(Value: Double);
    function GetY2: Double;
    procedure SetY2(Value: Double);
    function GetBorderStyle: Integer;
    procedure SetBorderStyle(Value: Integer);
  public
    class function NCWord: string; override;
    destructor Destroy; override;
    property X1: Double read GetX1 write SetX1;
    property Y1: Double read GetY1 write SetY1;
    property X2: Double read GetX2 write SetX2;
    property Y2: Double read GetY2 write SetY2;
    property BorderStyle: Integer read GetBorderStyle write SetBorderStyle;
    property Pen: TCustomLinePen read GetPen;
  end;

{$IFNDEF NC_OWN_TLine}
  TLine = class(TCustomLine)
  end;
{$ENDIF}

  { TDataControl (VB6's Data, .nform data): Four buttons that go through records: first, previous, next, last }
  TCustomDataControl = class(TGraphicControl)
  private
    function GetCaption: string;
    procedure SetCaption(const Value: string);
    function GetButton: Integer;
  public
    class function NCWord: string; override;
    property Caption: string read GetCaption write SetCaption;
    property Button: Integer read GetButton;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TDataControl}
  TDataControl = class(TCustomDataControl)
  end;
{$ENDIF}

  { TTimer (VB6's Timer, .nform timer): Calls its OnTimer every Interval milliseconds }
  TCustomTimer = class(TNCComponent)
  private
    function GetEnabled: Boolean;
    procedure SetEnabled(Value: Boolean);
    function GetInterval: Integer;
    procedure SetInterval(Value: Integer);
  public
    class function NCWord: string; override;
    property Enabled: Boolean read GetEnabled write SetEnabled;
    property Interval: Integer read GetInterval write SetInterval;
    property OnTimer: TNotifyEvent read FOnTimer write FOnTimer;
  end;

{$IFNDEF NC_OWN_TTimer}
  TTimer = class(TCustomTimer)
  end;
{$ENDIF}

  { TPanel (VB6's Panel, .nform panel): A framed area with its own layout }
  TCustomPanel = class(TWinControl)
  private
    function GetColor: TColor;
    procedure SetColor(Value: TColor);
  public
    class function NCWord: string; override;
    property Color: TColor read GetColor write SetColor;
  end;

{$IFNDEF NC_OWN_TPanel}
  TPanel = class(TCustomPanel)
  end;
{$ENDIF}

  { TRadioGroup (VB6's RadioGroup, .nform radiogroup): Radio buttons from its items, in a titled frame }
  TCustomRadioGroup = class(TWinControl)
  private
    function GetCaption: string;
    procedure SetCaption(const Value: string);
    function GetItemIndex: Integer;
    procedure SetItemIndex(Value: Integer);
  public
    class function NCWord: string; override;
    property Caption: string read GetCaption write SetCaption;
    property ItemIndex: Integer read GetItemIndex write SetItemIndex;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TRadioGroup}
  TRadioGroup = class(TCustomRadioGroup)
  end;
{$ENDIF}

  { TSplitter (VB6's Splitter, .nform splitter): Its layout's two cells (two columns or two rows) with a bar between them the user drags; Position: the first one's size }
  TCustomSplitter = class(TWinControl)
  private
    function GetPosition: Integer;
    procedure SetPosition(Value: Integer);
  public
    class function NCWord: string; override;
    property Position: Integer read GetPosition write SetPosition;
  end;

{$IFNDEF NC_OWN_TSplitter}
  TSplitter = class(TCustomSplitter)
  end;
{$ENDIF}

  { TBevel (VB6's Bevel, .nform bevel): A sunken or raised line or box }
  TCustomBevel = class(TGraphicControl)
  private
    function GetShape: string;
    procedure SetShape(const Value: string);
    function GetStyle: string;
    procedure SetStyle(const Value: string);
  public
    class function NCWord: string; override;
    property Shape: string read GetShape write SetShape;
    property Style: string read GetStyle write SetStyle;
  end;

{$IFNDEF NC_OWN_TBevel}
  TBevel = class(TCustomBevel)
  end;
{$ENDIF}

  { TColorBox (VB6's ColorBox, .nform colorbox): A colour chosen from a list that drops down, each with its swatch }
  TCustomColorBox = class(TWinControl)
  private
    function GetStyle: string;
    procedure SetStyle(const Value: string);
    function GetSelected: TColor;
    procedure SetSelected(Value: TColor);
    function GetItemIndex: Integer;
    procedure SetItemIndex(Value: Integer);
    function GetCount: Integer;
    function GetColors(AIndex: Integer): TColor;
    function GetColorNames(AIndex: Integer): string;
  public
    class function NCWord: string; override;
    property Style: string read GetStyle write SetStyle;
    property Selected: TColor read GetSelected write SetSelected;
    property ItemIndex: Integer read GetItemIndex write SetItemIndex;
    property Count: Integer read GetCount;
    property Colors[AIndex: Integer]: TColor read GetColors;
    property ColorNames[AIndex: Integer]: string read GetColorNames;
    procedure AddColor(AColor: TColor; const AName: string);
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

{$IFNDEF NC_OWN_TColorBox}
  TColorBox = class(TCustomColorBox)
  end;
{$ENDIF}

  { TLabeledEdit's EditLabel }
  TCustomLabeledEditEditLabel = class(TNCSub)
  private
    function GetCaption: string;
    procedure SetCaption(const Value: string);
  public
    property Caption: string read GetCaption write SetCaption;
  end;

  { TLabeledEdit (VB6's LabeledEdit, .nform labelededit): An edit with its caption beside it }
  TCustomLabeledEdit = class(TWinControl)
  private
    FNCEditLabel: TCustomLabeledEditEditLabel;
    function GetEditLabel: TCustomLabeledEditEditLabel;
    function GetText: string;
    procedure SetText(const Value: string);
    function GetReadOnly: Boolean;
    procedure SetReadOnly(Value: Boolean);
  public
    class function NCWord: string; override;
    destructor Destroy; override;
    property Text: string read GetText write SetText;
    property ReadOnly: Boolean read GetReadOnly write SetReadOnly;
    property EditLabel: TCustomLabeledEditEditLabel read GetEditLabel;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
    property OnEnter: TNotifyEvent read FOnEnter write FOnEnter;
    property OnExit: TNotifyEvent read FOnExit write FOnExit;
    property OnKeyPress: TKeyPressEvent read FOnKeyPress write FOnKeyPress;
  end;

{$IFNDEF NC_OWN_TLabeledEdit}
  TLabeledEdit = class(TCustomLabeledEdit)
  end;
{$ENDIF}

