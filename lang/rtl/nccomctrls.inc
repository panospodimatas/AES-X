{ nccomctrls.inc - ComCtrls's components for gxPascal; made by ncompgen from the descriptors
  (src/ncomp/ncdesc.c), do not edit. Each TCustom<name> has the component's members and
  events; T<name> is it, unless the unit defines NC_OWN_T<name> and declares its own. }

type
  { TTrackBar (VB6's Slider, .nform slider): A value the user drags }
  TCustomTrackBar = class(TWinControl)
  private
    function GetPosition: Integer;
    procedure SetPosition(Value: Integer);
    function GetMin: Integer;
    procedure SetMin(Value: Integer);
    function GetMax: Integer;
    procedure SetMax(Value: Integer);
  public
    class function NCWord: string; override;
    property Position: Integer read GetPosition write SetPosition;
    property Min: Integer read GetMin write SetMin;
    property Max: Integer read GetMax write SetMax;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

{$IFNDEF NC_OWN_TTrackBar}
  TTrackBar = class(TCustomTrackBar)
  end;
{$ENDIF}

  { TUpDown (VB6's UpDown, .nform updown): Two arrows, up and down }
  TCustomUpDown = class(TWinControl)
  private
  public
    class function NCWord: string; override;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

{$IFNDEF NC_OWN_TUpDown}
  TUpDown = class(TCustomUpDown)
  end;
{$ENDIF}

  { TRichEdit's SelAttributes }
  TCustomRichEditSelAttributes = class(TNCSub)
  private
    procedure SetName(const Value: string);
    procedure SetSize(Value: Integer);
    procedure SetBold(Value: Boolean);
    procedure SetItalic(Value: Boolean);
    procedure SetColor(Value: TColor);
  public
    property Name: string write SetName;
    property Size: Integer write SetSize;
    property Bold: Boolean write SetBold;
    property Italic: Boolean write SetItalic;
    property Color: TColor write SetColor;
  end;

  { TRichEdit (VB6's RichTextBox, .nform richedit): Text of many lines in fonts, sizes and colours }
  TCustomRichEdit = class(TWinControl)
  private
    FNCSelAttributes: TCustomRichEditSelAttributes;
    function GetSelAttributes: TCustomRichEditSelAttributes;
    function GetText: string;
    procedure SetText(const Value: string);
    procedure SetSelText(const Value: string);
  public
    class function NCWord: string; override;
    destructor Destroy; override;
    property Text: string read GetText write SetText;
    property SelText: string write SetSelText;
    procedure Append(const AText: string);
    procedure Select(AStart: Integer; ALength: Integer);
    procedure ApplyToSelection;
    procedure Clear;
    property SelAttributes: TCustomRichEditSelAttributes read GetSelAttributes;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
    property OnEnter: TNotifyEvent read FOnEnter write FOnEnter;
    property OnExit: TNotifyEvent read FOnExit write FOnExit;
    property OnKeyPress: TKeyPressEvent read FOnKeyPress write FOnKeyPress;
  end;

{$IFNDEF NC_OWN_TRichEdit}
  TRichEdit = class(TCustomRichEdit)
  end;
{$ENDIF}

  { TProgressBar (VB6's ProgressBar, .nform progress): How far something has got }
  TCustomProgressBar = class(TWinControl)
  private
    function GetPosition: Integer;
    procedure SetPosition(Value: Integer);
    function GetMin: Integer;
    procedure SetMin(Value: Integer);
    function GetMax: Integer;
    procedure SetMax(Value: Integer);
  public
    class function NCWord: string; override;
    property Position: Integer read GetPosition write SetPosition;
    property Min: Integer read GetMin write SetMin;
    property Max: Integer read GetMax write SetMax;
  end;

{$IFNDEF NC_OWN_TProgressBar}
  TProgressBar = class(TCustomProgressBar)
  end;
{$ENDIF}

  { TListView (VB6's TableView, .nform tableview): Rows and columns }
  TCustomListView = class(TNPViewControl)
  private
  public
    class function NCWord: string; override;
  end;

{$IFNDEF NC_OWN_TListView}
  TListView = class(TCustomListView)
  end;
{$ENDIF}

  { TToolBar (VB6's Toolbar, .nform toolbar): A row of tool buttons (speed buttons) in its own layout }
  TCustomToolBar = class(TWinControl)
  private
    function GetColor: TColor;
    procedure SetColor(Value: TColor);
  public
    class function NCWord: string; override;
    property Color: TColor read GetColor write SetColor;
  end;

{$IFNDEF NC_OWN_TToolBar}
  TToolBar = class(TCustomToolBar)
  end;
{$ENDIF}

  { TTabControl (VB6's TabControl, .nform tabcontrol): Tabs over one layout; OnChange as the user picks one }
  TCustomTabControl = class(TWinControl)
  private
    function GetTabIndex: Integer;
    procedure SetTabIndex(Value: Integer);
    function GetTabCount: Integer;
    function GetTabText(AIndex: Integer): string;
  public
    class function NCWord: string; override;
    property TabIndex: Integer read GetTabIndex write SetTabIndex;
    property TabCount: Integer read GetTabCount;
    property TabText[AIndex: Integer]: string read GetTabText;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

{$IFNDEF NC_OWN_TTabControl}
  TTabControl = class(TCustomTabControl)
  end;
{$ENDIF}

  { TPageControl (VB6's TabStrip, .nform pagecontrol): Pages under tabs: each column of its layout is a page }
  TCustomPageControl = class(TWinControl)
  private
    function GetActivePageIndex: Integer;
    procedure SetActivePageIndex(Value: Integer);
    function GetPageCount: Integer;
  public
    class function NCWord: string; override;
    property ActivePageIndex: Integer read GetActivePageIndex write SetActivePageIndex;
    property PageCount: Integer read GetPageCount;
  end;

{$IFNDEF NC_OWN_TPageControl}
  TPageControl = class(TCustomPageControl)
  end;
{$ENDIF}

  { THeaderControl (VB6's HeaderControl, .nform headercontrol): Column titles in sections; OnClick tells which (ClickedSection) }
  TCustomHeaderControl = class(TWinControl)
  private
    function GetSectionCount: Integer;
    function GetSectionText(AIndex: Integer): string;
    function GetClickedSection: Integer;
  public
    class function NCWord: string; override;
    property SectionCount: Integer read GetSectionCount;
    property SectionText[AIndex: Integer]: string read GetSectionText;
    property ClickedSection: Integer read GetClickedSection;
    procedure AddSection(const AText: string);
    procedure ClearSections;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_THeaderControl}
  THeaderControl = class(TCustomHeaderControl)
  end;
{$ENDIF}

  { TTreeView (VB6's TreeView, .nform treeview): Nodes under nodes, opened and closed; a click or an arrow key chooses one }
  TCustomTreeView = class(TNPViewControl)
  private
    function GetCount: Integer;
    function GetItemText(AIndex: Integer): string;
    function GetParentIndex(AIndex: Integer): Integer;
    function GetSelected: Integer;
    procedure SetSelected(Value: Integer);
    function GetSelectedPath: string;
  public
    class function NCWord: string; override;
    property Count: Integer read GetCount;
    property ItemText[AIndex: Integer]: string read GetItemText;
    property ParentIndex[AIndex: Integer]: Integer read GetParentIndex;
    property Selected: Integer read GetSelected write SetSelected;
    property SelectedPath: string read GetSelectedPath;
    function AddChild(AParent: Integer; const AText: string): Integer;
    procedure Expand(AIndex: Integer);
    procedure Collapse(AIndex: Integer);
    procedure Clear;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TTreeView}
  TTreeView = class(TCustomTreeView)
  end;
{$ENDIF}

  { TMonthCalendar (VB6's MonthView, .nform monthcalendar): A month's days; a click or an arrow key chooses one }
  TCustomMonthCalendar = class(TWinControl)
  private
    function GetDate: string;
    procedure SetDate(const Value: string);
    function GetFirstDayOfWeek: string;
    procedure SetFirstDayOfWeek(const Value: string);
    function GetYear: Integer;
    procedure SetYear(Value: Integer);
    function GetMonth: Integer;
    procedure SetMonth(Value: Integer);
    function GetDay: Integer;
    procedure SetDay(Value: Integer);
    function GetDayOfWeek: Integer;
  public
    class function NCWord: string; override;
    property Date: string read GetDate write SetDate;
    property FirstDayOfWeek: string read GetFirstDayOfWeek write SetFirstDayOfWeek;
    property Year: Integer read GetYear write SetYear;
    property Month: Integer read GetMonth write SetMonth;
    property Day: Integer read GetDay write SetDay;
    property DayOfWeek: Integer read GetDayOfWeek;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
  end;

{$IFNDEF NC_OWN_TMonthCalendar}
  TMonthCalendar = class(TCustomMonthCalendar)
  end;
{$ENDIF}

  { TDateTimePicker (VB6's DTPicker, .nform datetimepicker): A date (or a time) whose parts the arrow keys change; a calendar drops down }
  TCustomDateTimePicker = class(TWinControl)
  private
    function GetDate: string;
    procedure SetDate(const Value: string);
    function GetTime: string;
    procedure SetTime(const Value: string);
    function GetKind: string;
    procedure SetKind(const Value: string);
    function GetYear: Integer;
    procedure SetYear(Value: Integer);
    function GetMonth: Integer;
    procedure SetMonth(Value: Integer);
    function GetDay: Integer;
    procedure SetDay(Value: Integer);
    function GetDayOfWeek: Integer;
    function GetHour: Integer;
    procedure SetHour(Value: Integer);
    function GetMinute: Integer;
    procedure SetMinute(Value: Integer);
    function GetSecond: Integer;
    procedure SetSecond(Value: Integer);
  public
    class function NCWord: string; override;
    property Date: string read GetDate write SetDate;
    property Time: string read GetTime write SetTime;
    property Kind: string read GetKind write SetKind;
    property Year: Integer read GetYear write SetYear;
    property Month: Integer read GetMonth write SetMonth;
    property Day: Integer read GetDay write SetDay;
    property DayOfWeek: Integer read GetDayOfWeek;
    property Hour: Integer read GetHour write SetHour;
    property Minute: Integer read GetMinute write SetMinute;
    property Second: Integer read GetSecond write SetSecond;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

{$IFNDEF NC_OWN_TDateTimePicker}
  TDateTimePicker = class(TCustomDateTimePicker)
  end;
{$ENDIF}

  { TStatusBar (VB6's StatusBar, .nform statusbar): A bar with a line of text, for a form's bottom }
  TCustomStatusBar = class(TWinControl)
  private
    function GetSimpleText: string;
    procedure SetSimpleText(const Value: string);
  public
    class function NCWord: string; override;
    property SimpleText: string read GetSimpleText write SetSimpleText;
  end;

{$IFNDEF NC_OWN_TStatusBar}
  TStatusBar = class(TCustomStatusBar)
  end;
{$ENDIF}

