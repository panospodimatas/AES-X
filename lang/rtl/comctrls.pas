unit ComCtrls;
{ gxPascal's ComCtrls: track bars, progress bars, up-downs, rich edits, list views, tab and page controls, tool bars
  and their buttons, status bars, headers, tree views, month calendars and date and time pickers: the components'
  classes (nccomctrls.inc, ncompgen's), and what Delphi's have beyond them here. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Types, Graphics, Controls, StdCtrls, Menus, UITypes;

const
  { UITypes' values }
  ebLeft = UITypes.ebLeft;
  ebTop = UITypes.ebTop;
  ebRight = UITypes.ebRight;
  ebBottom = UITypes.ebBottom;

type
  TProgressBarStyle = (pbstNormal, pbstMarquee);
  TProgressBarOrientation = (pbHorizontal, pbVertical);
  TProgressBarState = (pbsNormal, pbsError, pbsPaused);
  TTrackBarOrientation = (trHorizontal, trVertical);
  TTickMark = (tmBottomRight, tmTopLeft, tmBoth);
  TTickStyle = (tsNone, tsAuto, tsManual);
  TUDBtnType = (btNext, btPrev);
  TUDOrientation = (udHorizontal, udVertical);
  TUDAlignButton = (udLeft, udRight);
  TUDClickEvent = procedure(Sender: TObject; Button: TUDBtnType) of object;
  TUDChangingEvent = procedure(Sender: TObject; var AllowChange: Boolean) of object;
  TTabPosition = (tpTop, tpBottom, tpLeft, tpRight);
  TTabStyle = (tsTabs, tsButtons, tsFlatButtons);
  TTabChangingEvent = procedure(Sender: TObject; var AllowChange: Boolean) of object;
  TToolButtonStyle = (tbsButton, tbsCheck, tbsDropDown, tbsSeparator, tbsDivider);
  TEdgeBorder = UITypes.TEdgeBorder;
  TEdgeBorders = set of TEdgeBorder;
  TCalDayOfWeek = (dowMonday, dowTuesday, dowWednesday, dowThursday, dowFriday, dowSaturday, dowSunday, dowLocaleDefault);
  TDateTimeKind = (dtkDate, dtkTime);
  TDTDateMode = (dmComboBox, dmUpDown);
  TDTDateFormat = (dfShort, dfLong);
  TNumberingStyle = (nsNone, nsBullet);

{$DEFINE NC_OWN_TProgressBar}
{$DEFINE NC_OWN_TTrackBar}
{$DEFINE NC_OWN_TUpDown}
{$DEFINE NC_OWN_TPageControl}
{$DEFINE NC_OWN_TTabControl}
{$DEFINE NC_OWN_TToolBar}
{$DEFINE NC_OWN_TTreeView}
{$DEFINE NC_OWN_TListView}
{$DEFINE NC_OWN_TStatusBar}
{$DEFINE NC_OWN_TMonthCalendar}
{$DEFINE NC_OWN_TDateTimePicker}
{$DEFINE NC_OWN_TRichEdit}
{$DEFINE NC_OWN_THeaderControl}

type
  { a list view, a tree view: with the Canvas its drawing events draw on }
  TNPViewControl = class(TWinControl)
  private
    FCanvas: TCanvas;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    property Canvas: TCanvas read FCanvas;
  end;

{$I nccomctrls.inc}

type
  TProgressBar = class(TCustomProgressBar)
  private
    FStyle: TProgressBarStyle;
    function GetOrientation: TProgressBarOrientation;
    procedure SetOrientation(Value: TProgressBarOrientation);
    function GetState: TProgressBarState;
    procedure SetState(Value: TProgressBarState);
    procedure SetStyle(Value: TProgressBarStyle);
  public
    procedure StepIt;
    procedure StepBy(Delta: Integer);
    property Style: TProgressBarStyle read FStyle write SetStyle;
    property Step: Integer index nmStep read NPInt write NPSetInt;
    property Orientation: TProgressBarOrientation read GetOrientation write SetOrientation;
    property Smooth: Boolean index nmSmooth read NPBool write NPSetBool;
    property State: TProgressBarState read GetState write SetState;
  end;

  TTrackBar = class(TCustomTrackBar)
  private
    function GetOrientation: TTrackBarOrientation;
    procedure SetOrientation(Value: TTrackBarOrientation);
    function GetTickMarks: TTickMark;
    procedure SetTickMarks(Value: TTickMark);
    function GetTickStyle: TTickStyle;
    procedure SetTickStyle(Value: TTickStyle);
  public
    { a tick mark there; TickStyle tsManual: those alone, and the two ends }
    procedure SetTick(Value: Integer);
    { SelStart to SelEnd: a part of it marked }
    property Frequency: Integer index nmFrequency read NPInt write NPSetInt;
    property LineSize: Integer index nmLineSize read NPInt write NPSetInt;
    property PageSize: Integer index nmPageSize read NPInt write NPSetInt;
    property Orientation: TTrackBarOrientation read GetOrientation write SetOrientation;
    property TickMarks: TTickMark read GetTickMarks write SetTickMarks;
    property TickStyle: TTickStyle read GetTickStyle write SetTickStyle;
    property SelStart: Integer index nmSelStart read NPInt write NPSetInt;
    property SelEnd: Integer index nmSelEnd read NPInt write NPSetInt;
  end;

  TPageControl = class;

  { a page control's page: one the program makes shows as its PageControl (or Parent) is set }
  TTabSheet = class(TWinControl)
  private
    FOnShow: TNotifyEvent;
    FOnHide: TNotifyEvent;
    function GetCaption: string;
    procedure SetCaption(const Value: string);
    function GetPageControl: TPageControl;
    procedure SetPageControl(Value: TPageControl);
    function GetPageIndex: Integer;
    procedure SetPageIndex(Value: Integer);
    function GetTabIndex: Integer;
  protected
    procedure DoOther(Event: Integer); override;
    procedure DoShow; virtual;
    procedure DoHide; virtual;
  public
    class function NCWord: string; override;
    { its tab's words }
    property Caption: string read GetCaption write SetCaption;
    { a picture of its PageControl's Images; -1 none }
    property ImageIndex: Integer index nmImageIndex read NPInt write NPSetInt;
    property PageControl: TPageControl read GetPageControl write SetPageControl;
    { which of its page control's it is; -1: it has none }
    property PageIndex: Integer read GetPageIndex write SetPageIndex;
    { ... of those whose tabs are seen }
    property TabIndex: Integer read GetTabIndex;
    property TabVisible: Boolean index nmTabVisible read NPBool write NPSetBool;
    { its page is seen, and is not any more }
    property OnShow: TNotifyEvent read FOnShow write FOnShow;
    property OnHide: TNotifyEvent read FOnHide write FOnHide;
  end;

  TPageControl = class(TCustomPageControl)
  private
    FImages: TImageList;
    FOnChanging: TTabChangingEvent;
    function GetTabPosition: TTabPosition;
    procedure SetTabPosition(Value: TTabPosition);
    function GetStyle: TTabStyle;
    procedure SetStyle(Value: TTabStyle);
    procedure SetImages(Value: TImageList);
    function GetPage(Index: Integer): TTabSheet;
    function GetActivePage: TTabSheet;
    procedure SetActivePage(Value: TTabSheet);
  public
    function CanChange: Boolean; virtual;
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
    { the user chooses another: AllowChange False, not }
    property OnChanging: TTabChangingEvent read FOnChanging write FOnChanging;
    procedure SelectNextPage(GoForward: Boolean; CheckTabVisible: Boolean = True);
    { the page after CurPage, or before it: round from the end; CheckTabVisible: of those whose tabs are seen }
    function FindNextPage(CurPage: TTabSheet; GoForward, CheckTabVisible: Boolean): TTabSheet;
    { an .xfm's pages too: each an object as it is first asked for }
    property Pages[Index: Integer]: TTabSheet read GetPage;
    property ActivePage: TTabSheet read GetActivePage write SetActivePage;
    { the user chose another page }
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
    property MultiLine: Boolean index nmMultiLine read NPBool write NPSetBool;
    property HotTrack: Boolean index nmHotTrack read NPBool write NPSetBool;
    property TabHeight: SmallInt index nmTabHeight read NPInt write NPSetInt;
    property TabWidth: SmallInt index nmTabWidth read NPInt write NPSetInt;
    property TabPosition: TTabPosition read GetTabPosition write SetTabPosition;
    property Style: TTabStyle read GetStyle write SetStyle;
    property Images: TImageList read FImages write SetImages;
  end;

  TTabControl = class(TCustomTabControl)
  private
    FImages: TImageList;
    FOnChanging: TTabChangingEvent;
    function GetTabPosition: TTabPosition;
    procedure SetTabPosition(Value: TTabPosition);
    function GetStyle: TTabStyle;
    procedure SetStyle(Value: TTabStyle);
    procedure SetImages(Value: TImageList);
    function GetTabs: TStrings;
    procedure SetTabs(Value: TStrings);
  public
    function CanChange: Boolean; virtual;
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
    { the user chooses another: AllowChange False, not }
    property OnChanging: TTabChangingEvent read FOnChanging write FOnChanging;
    property Tabs: TStrings read GetTabs write SetTabs;
    property MultiLine: Boolean index nmMultiLine read NPBool write NPSetBool;
    property HotTrack: Boolean index nmHotTrack read NPBool write NPSetBool;
    property TabHeight: SmallInt index nmTabHeight read NPInt write NPSetInt;
    property TabWidth: SmallInt index nmTabWidth read NPInt write NPSetInt;
    property TabPosition: TTabPosition read GetTabPosition write SetTabPosition;
    property Style: TTabStyle read GetStyle write SetStyle;
    property Images: TImageList read FImages write SetImages;
  end;

  { an up-down: its Position from Min to Max, an arrow one Increment; the number in its Associate, which it stands beside }
  TUpDown = class(TCustomUpDown)
  private
    FAssociate: TWinControl;
    FOnUDClick: TUDClickEvent;
    FOnChanging: TUDChangingEvent;
    function GetOrientation: TUDOrientation;
    procedure SetOrientation(Value: TUDOrientation);
    procedure SetAssociate(Value: TWinControl);
    function GetAlignButton: TUDAlignButton;
    procedure SetAlignButton(Value: TUDAlignButton);
  public
    function CanChange: Boolean; virtual;
    { an arrow pressed, or its associate's arrow key }
    procedure Click; override;
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    property Associate: TWinControl read FAssociate write SetAssociate;
    property AlignButton: TUDAlignButton read GetAlignButton write SetAlignButton;
    property OnClick: TUDClickEvent read FOnUDClick write FOnUDClick;
    property OnChanging: TUDChangingEvent read FOnChanging write FOnChanging;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
    property Min: Integer index nmMin read NPInt write NPSetInt;
    property Max: Integer index nmMax read NPInt write NPSetInt;
    property Position: Integer index nmPosition read NPInt write NPSetInt;
    property Increment: Integer index nmIncrement read NPInt write NPSetInt;
    property Wrap: Boolean index nmWrap read NPBool write NPSetBool;
    property Orientation: TUDOrientation read GetOrientation write SetOrientation;
    property Thousands: Boolean index nmThousands read NPBool write NPSetBool;
    property ArrowKeys: Boolean index nmArrowKeys read NPBool write NPSetBool;
  end;

  TToolBar = class;

  { a tool bar's button: its picture one of the bar's Images, its Caption seen with the bar's ShowCaptions }
  TToolButton = class(TGraphicControl)
  private
    FDropdownMenu: TPopupMenu;
    FMenuItem: TMenuItem;
    FMarked, FIndeterminate, FWrap: Boolean;
    procedure SetMenuItem(Value: TMenuItem);
    function GetStyle: TToolButtonStyle;
    procedure SetStyle(Value: TToolButtonStyle);
    procedure SetDropdownMenu(Value: TPopupMenu);
    function GetIndex: Integer;
    function GetToolBar: TToolBar;
  public
    class function NCWord: string; override;
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    procedure Click; override;
    { has the item's Caption, Hint, ImageIndex and Enabled, and does what it does when it has no OnClick }
    property MenuItem: TMenuItem read FMenuItem write SetMenuItem;
    { kept }
    property Marked: Boolean read FMarked write FMarked;
    property Indeterminate: Boolean read FIndeterminate write FIndeterminate;
    property Wrap: Boolean read FWrap write FWrap;
    { which of its bar's it is }
    property Index: Integer read GetIndex;
    property ToolBar: TToolBar read GetToolBar;
    { shown under it as it is pressed (Style tbsDropDown: on its arrow) }
    property DropdownMenu: TPopupMenu read FDropdownMenu write SetDropdownMenu;
    property Caption: string index nmCaption read NPStr write NPSetStr;
    property ImageIndex: Integer index nmImageIndex read NPInt write NPSetInt;
    property Down: Boolean index nmDown read NPBool write NPSetBool;
    property Grouped: Boolean index nmGrouped read NPBool write NPSetBool;
    property AllowAllUp: Boolean index nmAllowAllUp read NPBool write NPSetBool;
    property Style: TToolButtonStyle read GetStyle write SetStyle;
  end;

  TToolBar = class(TCustomToolBar)
  private
    FImages: TImageList;
    FFlat: Boolean;
    procedure SetImages(Value: TImageList);
    function GetButton(Index: Integer): TToolButton;
    function GetButtonCount: Integer;
    function GetEdgeBorders: TEdgeBorders;
    procedure SetEdgeBorders(Value: TEdgeBorders);
  public
    constructor Create(AOwner: TComponent); override;
    { its tool buttons, in their order }
    property ButtonCount: Integer read GetButtonCount;
    property Buttons[Index: Integer]: TToolButton read GetButton;
    { its lines at its edges }
    property EdgeBorders: TEdgeBorders read GetEdgeBorders write SetEdgeBorders;
    { kept: its buttons are always flat }
    property Flat: Boolean read FFlat write FFlat;
    property ShowCaptions: Boolean index nmShowCaptions read NPBool write NPSetBool;
    property ButtonWidth: Integer index nmButtonWidth read NPInt write NPSetInt;
    property ButtonHeight: Integer index nmButtonHeight read NPInt write NPSetInt;
    property List: Boolean index nmList read NPBool write NPSetBool;
    property Wrapable: Boolean index nmWrapable read NPBool write NPSetBool;
    property Images: TImageList read FImages write SetImages;
  end;

  TMonthCalendar = class(TCustomMonthCalendar)
  private
    FFirstDay: TCalDayOfWeek;
    function GetDate: TDate;
    procedure SetDate(Value: TDate);
    function GetMinDate: TDate;
    procedure SetMinDate(Value: TDate);
    function GetMaxDate: TDate;
    procedure SetMaxDate(Value: TDate);
    function GetEndDate: TDate;
    procedure SetEndDate(Value: TDate);
    function GetFirstDayOfWeek: TCalDayOfWeek;
    procedure SetFirstDayOfWeek(Value: TCalDayOfWeek);
  public
    constructor Create(AOwner: TComponent); override;
    property Date: TDate read GetDate write SetDate;
    { 0: no such end }
    property MinDate: TDate read GetMinDate write SetMinDate;
    property MaxDate: TDate read GetMaxDate write SetMaxDate;
    { MultiSelect: the days chosen are Date to EndDate }
    property EndDate: TDate read GetEndDate write SetEndDate;
    property FirstDayOfWeek: TCalDayOfWeek read GetFirstDayOfWeek write SetFirstDayOfWeek;
    property MultiSelect: Boolean index nmMultiSelect read NPBool write NPSetBool;
    property ShowToday: Boolean index nmShowToday read NPBool write NPSetBool;
    property ShowTodayCircle: Boolean index nmShowTodayCircle read NPBool write NPSetBool;
    property WeekNumbers: Boolean index nmWeekNumbers read NPBool write NPSetBool;
  end;

  TDateTimePicker = class(TCustomDateTimePicker)
  private
    FDateFormat: TDTDateFormat;
    function GetDateMode: TDTDateMode;
    procedure SetDateMode(Value: TDTDateMode);
    function GetKind: TDateTimeKind;
    procedure SetKind(Value: TDateTimeKind);
    procedure SetDateFormat(Value: TDTDateFormat);
    function GetDate: TDate;
    procedure SetDate(Value: TDate);
    function GetMinDate: TDate;
    procedure SetMinDate(Value: TDate);
    function GetMaxDate: TDate;
    procedure SetMaxDate(Value: TDate);
    function GetTime: TTime;
    procedure SetTime(Value: TTime);
    function GetDateTime: TDateTime;
    procedure SetDateTime(Value: TDateTime);
  public
    property Date: TDate read GetDate write SetDate;
    property Time: TTime read GetTime write SetTime;
    property DateTime: TDateTime read GetDateTime write SetDateTime;
    { 0: no such end }
    property MinDate: TDate read GetMinDate write SetMinDate;
    property MaxDate: TDate read GetMaxDate write SetMaxDate;
    { dfLong: the month's name in it; a Format of the program's goes before it }
    property DateFormat: TDTDateFormat read FDateFormat write SetDateFormat;
    property Format: string index nmFormat read NPStr write NPSetStr;
    property ShowCheckbox: Boolean index nmShowCheckbox read NPBool write NPSetBool;
    property Checked: Boolean index nmChecked read NPBool write NPSetBool;
    property DateMode: TDTDateMode read GetDateMode write SetDateMode;
    property Kind: TDateTimeKind read GetKind write SetKind;
  end;

  { a rich edit's paragraph: kept (its lines are all at the left) }
  TParaAttributes = class(TPersistent)
  private
    FAlignment: TAlignment;
    FFirstIndent, FLeftIndent, FRightIndent: Integer;
    FNumbering: TNumberingStyle;
  public
    procedure Assign(Source: TPersistent); override;
    property Alignment: TAlignment read FAlignment write FAlignment;
    property FirstIndent: Integer read FFirstIndent write FFirstIndent;
    property LeftIndent: Integer read FLeftIndent write FLeftIndent;
    property RightIndent: Integer read FRightIndent write FRightIndent;
    property Numbering: TNumberingStyle read FNumbering write FNumbering;
  end;

  TRichEdit = class(TCustomRichEdit)
  private
    FLines: TNPMemoLines;
    FParagraph: TParaAttributes;
    FPlainText: Boolean;
    function GetScrollBars: TScrollStyle;
    procedure SetScrollBars(Value: TScrollStyle);
    function GetBorderStyle: TBorderStyle;
    procedure SetBorderStyle(Value: TBorderStyle);
    function GetLines: TStrings;
    procedure SetLines(Value: TStrings);
    procedure SetParagraph(Value: TParaAttributes);
    function GetSelStart: Integer;
    procedure SetSelStart(Value: Integer);
    function GetSelLength: Integer;
    procedure SetSelLength(Value: Integer);
    function GetSelText: string;
    procedure SetSelText(const Value: string);
    function GetCaretPos: TPoint;
    procedure SetCaretPos(const Value: TPoint);
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure SelectAll;
    procedure CutToClipboard;
    procedure CopyToClipboard;
    procedure PasteFromClipboard;
    procedure ClearSelection;
    procedure Undo;
    procedure ClearUndo;
    function CanUndo: Boolean;
    { LoadFromFile and SaveToFile: its text, as it is (no RTF) }
    property Lines: TStrings read GetLines write SetLines;
    property SelStart: Integer read GetSelStart write SetSelStart;
    property SelLength: Integer read GetSelLength write SetSelLength;
    property SelText: string read GetSelText write SetSelText;
    property CaretPos: TPoint read GetCaretPos write SetCaretPos;
    { kept, as WordWrap and HideSelection }
    property Paragraph: TParaAttributes read FParagraph write SetParagraph;
    property PlainText: Boolean read FPlainText write FPlainText;
    property WantReturns: Boolean index nmWantReturns read NPBool write NPSetBool;
    property WantTabs: Boolean index nmWantTabs read NPBool write NPSetBool;
    property WordWrap: Boolean index nmWordWrap read NPBool write NPSetBool;
    property HideSelection: Boolean index nmHideSelection read NPBool write NPSetBool;
    property ScrollBars: TScrollStyle read GetScrollBars write SetScrollBars;
    property BorderStyle: TBorderStyle read GetBorderStyle write SetBorderStyle;
    property ReadOnly: Boolean index nmReadOnly read NPBool write NPSetBool;
  end;

{$I comctrlsx.inc}
{$I comctrlsy.inc}

procedure npg_progress_undefined(Ctl: Pointer; On: Integer); external;

implementation

{$I nccomctrls_imp.inc}

procedure npg_canvas_attach(Bind, Canvas: Pointer); cdecl; external;

{ TNPViewControl }

constructor TNPViewControl.Create(AOwner: TComponent);
begin
  FCanvas := TCanvas.Create;
  inherited Create(AOwner);
end;

destructor TNPViewControl.Destroy;
begin
  inherited Destroy;
  FCanvas.Free;
end;

procedure TNPViewControl.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  npg_canvas_attach(ABind, FCanvas.Handle);
end;

function npg_bind_sheet(Pages: Pointer; Index: Integer; Obj: Pointer): Pointer; external;
function npg_sheet(Pages: Pointer; Index: Integer): Pointer; external;
function npg_sheet_index(Sheet: Pointer): Integer; external;
procedure npg_sheet_move(Sheet: Pointer; Index: Integer); external;
function npg_ctl_member(Ctl: Pointer; const Name: string; ASet: Integer; Num, Str: Pointer): Integer; external;
function npg_bind_control(Bind: Pointer): Pointer; external;
function npg_cstr(S: PAnsiChar): string; external;
procedure ax_set_tick(C: Pointer; Value: Integer); cdecl; external;
function ax_updown_dir(C: Pointer): Integer; cdecl; external;
procedure ax_set_drop_down_menu(C, Menu: Pointer); cdecl; external;
procedure ax_date(C: Pointer; Y, M, D: Pointer); cdecl; external;
procedure ax_set_date(C: Pointer; Y, M, D: Integer); cdecl; external;
procedure ax_time(C: Pointer; H, M, S: Pointer); cdecl; external;
procedure ax_set_time(C: Pointer; H, M, S: Integer); cdecl; external;
function ax_sel_start(C: Pointer): Integer; cdecl; external;
procedure ax_set_sel_start(C: Pointer; I: Integer); cdecl; external;
function ax_sel_length(C: Pointer): Integer; cdecl; external;
procedure ax_set_sel_length(C: Pointer; I: Integer); cdecl; external;
function ax_sel_text(C: Pointer): PAnsiChar; cdecl; external;
procedure ax_select_all(C: Pointer); cdecl; external;
procedure ax_cut_to_clipboard(C: Pointer); cdecl; external;
procedure ax_copy_to_clipboard(C: Pointer); cdecl; external;
procedure ax_paste_from_clipboard(C: Pointer); cdecl; external;
function ax_undo(C: Pointer): Integer; cdecl; external;
function ax_can_undo(C: Pointer): Integer; cdecl; external;
procedure ax_clear_undo(C: Pointer); cdecl; external;
procedure ax_caret_pos(C: Pointer; X, Y: Pointer); cdecl; external;
procedure ax_set_caret_pos(C: Pointer; X, Y: Integer); cdecl; external;

type
  { an event's numbers: what it asks, then the answer }
  TInt2 = array[0..1] of LongInt;
  PInt2 = ^TInt2;

{ AESXCL's days: 20261230; 0 none }
function YmdDate(N: Integer): TDate;
begin
  if N <= 0 then
    Result := 0
  else
    Result := EncodeDate(N div 10000, N div 100 mod 100, N mod 100);
end;

function DateYmd(D: TDate): Integer;
var
  Y, M, Day: Word;
begin
  Result := 0;
  if D = 0 then
    Exit;
  DecodeDate(D, Y, M, Day);
  Result := Y * 10000 + M * 100 + Day;
end;

{$I comctrlsx_imp.inc}
{$I comctrlsy_imp.inc}

{ TProgressBar }

function TProgressBar.GetOrientation: TProgressBarOrientation;
begin
  Result := TProgressBarOrientation(NPInt(nmOrientation));
end;

procedure TProgressBar.SetOrientation(Value: TProgressBarOrientation);
begin
  NPSetInt(nmOrientation, Ord(Value));
end;

function TProgressBar.GetState: TProgressBarState;
begin
  Result := TProgressBarState(NPInt(nmState));
end;

procedure TProgressBar.SetState(Value: TProgressBarState);
begin
  NPSetInt(nmState, Ord(Value));
end;

procedure TProgressBar.SetStyle(Value: TProgressBarStyle);
begin
  FStyle := Value;
  npg_progress_undefined(Handle, Ord(Value = pbstMarquee));
  if Value = pbstNormal then
    Position := Position;
end;

{ past Max: from Min again, as Delphi's }
procedure TProgressBar.StepIt;
var
  P: Integer;
begin
  P := Position + Step;
  if P > Max then
    P := Min + P - Max;
  Position := P;
end;

procedure TProgressBar.StepBy(Delta: Integer);
var
  P: Integer;
begin
  P := Position + Delta;
  if P > Max then
    P := Max;
  if P < Min then
    P := Min;
  Position := P;
end;

{ TTrackBar }

function TTrackBar.GetOrientation: TTrackBarOrientation;
begin
  Result := TTrackBarOrientation(NPInt(nmOrientation));
end;

procedure TTrackBar.SetOrientation(Value: TTrackBarOrientation);
begin
  NPSetInt(nmOrientation, Ord(Value));
end;

function TTrackBar.GetTickMarks: TTickMark;
begin
  Result := TTickMark(NPInt(nmTickMarks));
end;

procedure TTrackBar.SetTickMarks(Value: TTickMark);
begin
  NPSetInt(nmTickMarks, Ord(Value));
end;

function TTrackBar.GetTickStyle: TTickStyle;
begin
  Result := TTickStyle(NPInt(nmTickStyle));
end;

procedure TTrackBar.SetTickStyle(Value: TTickStyle);
begin
  NPSetInt(nmTickStyle, Ord(Value));
end;

procedure TTrackBar.SetTick(Value: Integer);
begin
  ax_set_tick(Handle, Value);
end;

{ TTabSheet }

class function TTabSheet.NCWord: string;
begin
  Result := 'TTabSheet';
end;

function TTabSheet.GetCaption: string;
begin
  Result := '';
  npg_ctl_member(Handle, 'Caption', 0, nil, @Result);
end;

procedure TTabSheet.SetCaption(const Value: string);
var
  S: string;
begin
  S := Value;
  npg_ctl_member(Handle, 'Caption', 1, nil, @S);
end;

function TTabSheet.GetPageControl: TPageControl;
begin
  Result := TPageControl(Parent);
end;

procedure TTabSheet.SetPageControl(Value: TPageControl);
begin
  Parent := Value;
end;

function TTabSheet.GetPageIndex: Integer;
begin
  if Parent = nil then
    Exit(-1);
  Result := npg_sheet_index(Handle);
end;

procedure TTabSheet.SetPageIndex(Value: Integer);
begin
  if Parent <> nil then
    npg_sheet_move(Handle, Value);
end;

function TTabSheet.GetTabIndex: Integer;
var
  I: Integer;
begin
  Result := -1;
  if (Parent = nil) or not TabVisible then
    Exit;
  Result := 0;
  for I := 0 to PageIndex - 1 do
    if PageControl.Pages[I].TabVisible then
      Inc(Result);
end;

procedure TTabSheet.DoShow;
begin
  if Assigned(FOnShow) then
    FOnShow(Self);
end;

procedure TTabSheet.DoHide;
begin
  if Assigned(FOnHide) then
    FOnHide(Self);
end;

procedure TTabSheet.DoOther(Event: Integer);
begin
  case Event of
    neShow: DoShow;
    neHide: DoHide;
  else
    inherited DoOther(Event);
  end;
end;

{ TPageControl }

function TPageControl.GetTabPosition: TTabPosition;
begin
  Result := TTabPosition(NPInt(nmTabPosition));
end;

procedure TPageControl.SetTabPosition(Value: TTabPosition);
begin
  NPSetInt(nmTabPosition, Ord(Value));
end;

function TPageControl.GetStyle: TTabStyle;
begin
  Result := TTabStyle(NPInt(nmStyle));
end;

procedure TPageControl.SetStyle(Value: TTabStyle);
begin
  NPSetInt(nmStyle, Ord(Value));
end;

procedure TPageControl.SetImages(Value: TImageList);
begin
  FImages := Value;
  NPLink('Images', Value);
end;

function TPageControl.CanChange: Boolean;
begin
  Result := True;
  if Assigned(FOnChanging) then
    FOnChanging(Self, Result);
end;

function TPageControl.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
begin
  if (Event = neChanging) and (Key <> nil) then
  begin
    PInt2(Key)^[1] := Ord(CanChange);
    Result := 1;
  end
  else
    Result := inherited NPEvent(Event, Key);
end;

function TPageControl.GetPage(Index: Integer): TTabSheet;
begin
  if (Index < 0) or (Index >= PageCount) then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
  Result := TTabSheet(npg_sheet(Handle, Index));
  if Result = nil then
  begin
    { (no component owns it: it goes with the page control) }
    Result := TTabSheet.Create(nil);
    Result.NPAttach(npg_bind_sheet(Handle, Index, Result));
  end;
end;

function TPageControl.GetActivePage: TTabSheet;
begin
  Result := nil;
  if (ActivePageIndex >= 0) and (ActivePageIndex < PageCount) then
    Result := GetPage(ActivePageIndex);
end;

procedure TPageControl.SetActivePage(Value: TTabSheet);
begin
  if (Value <> nil) and (Value.Parent = Self) then
    ActivePageIndex := Value.PageIndex;
end;

function TPageControl.FindNextPage(CurPage: TTabSheet; GoForward, CheckTabVisible: Boolean): TTabSheet;
var
  I, N, Tries: Integer;
begin
  Result := nil;
  N := PageCount;
  if N = 0 then
    Exit;
  if CurPage <> nil then
    I := CurPage.PageIndex
  else if GoForward then
    I := N - 1
  else
    I := 0;
  for Tries := 1 to N do
  begin
    if GoForward then
      I := (I + 1) mod N
    else
      I := (I + N - 1) mod N;
    Result := GetPage(I);
    if not CheckTabVisible or Result.TabVisible then
      Exit;
  end;
  Result := nil;
end;

procedure TPageControl.SelectNextPage(GoForward: Boolean; CheckTabVisible: Boolean = True);
var
  Page: TTabSheet;
begin
  Page := FindNextPage(ActivePage, GoForward, CheckTabVisible);
  if (Page <> nil) and (Page <> ActivePage) and CanChange then
  begin
    ActivePage := Page;
    Change;
  end;
end;

{ TTabControl }

function TTabControl.GetTabPosition: TTabPosition;
begin
  Result := TTabPosition(NPInt(nmTabPosition));
end;

procedure TTabControl.SetTabPosition(Value: TTabPosition);
begin
  NPSetInt(nmTabPosition, Ord(Value));
end;

function TTabControl.GetStyle: TTabStyle;
begin
  Result := TTabStyle(NPInt(nmStyle));
end;

procedure TTabControl.SetStyle(Value: TTabStyle);
begin
  NPSetInt(nmStyle, Ord(Value));
end;

procedure TTabControl.SetImages(Value: TImageList);
begin
  FImages := Value;
  NPLink('Images', Value);
end;

function TTabControl.CanChange: Boolean;
begin
  Result := True;
  if Assigned(FOnChanging) then
    FOnChanging(Self, Result);
end;

function TTabControl.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
begin
  if (Event = neChanging) and (Key <> nil) then
  begin
    PInt2(Key)^[1] := Ord(CanChange);
    Result := 1;
  end
  else
    Result := inherited NPEvent(Event, Key);
end;

function TTabControl.GetTabs: TStrings;
begin
  Result := NCItems;
end;

procedure TTabControl.SetTabs(Value: TStrings);
begin
  NCItems.Assign(Value);
end;

{ TUpDown }

function TUpDown.GetOrientation: TUDOrientation;
begin
  Result := TUDOrientation(NPInt(nmOrientation));
end;

procedure TUpDown.SetOrientation(Value: TUDOrientation);
begin
  NPSetInt(nmOrientation, Ord(Value));
end;

function TUpDown.CanChange: Boolean;
begin
  Result := True;
  if Assigned(FOnChanging) then
    FOnChanging(Self, Result);
end;

function TUpDown.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
begin
  if (Event = neChanging) and (Key <> nil) then
  begin
    PInt2(Key)^[1] := Ord(CanChange);
    Result := 1;
  end
  else
    Result := inherited NPEvent(Event, Key);
end;

procedure TUpDown.Click;
begin
  if not Assigned(FOnUDClick) then
    Exit;
  if ax_updown_dir(Handle) < 0 then
    FOnUDClick(Self, btPrev)
  else
    FOnUDClick(Self, btNext);
end;

procedure TUpDown.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if (Operation = opRemove) and (AComponent = FAssociate) then
  begin
    FAssociate := nil;
    if not (csDestroying in ComponentState) then
      NPLink('Associate', nil);
  end;
end;

procedure TUpDown.SetAssociate(Value: TWinControl);
begin
  FAssociate := Value;
  if Value <> nil then
    Value.FreeNotification(Self);
  NPLink('Associate', Value);
end;

function TUpDown.GetAlignButton: TUDAlignButton;
begin
  if NPInt(nmAlignButton) = 1 then
    Result := udLeft
  else
    Result := udRight;
end;

procedure TUpDown.SetAlignButton(Value: TUDAlignButton);
begin
  NPSetInt(nmAlignButton, Ord(Value = udLeft));
end;

{ TToolButton }

function TToolButton.GetStyle: TToolButtonStyle;
begin
  Result := TToolButtonStyle(NPInt(nmStyle));
end;

procedure TToolButton.SetStyle(Value: TToolButtonStyle);
begin
  NPSetInt(nmStyle, Ord(Value));
end;

class function TToolButton.NCWord: string;
begin
  Result := 'TToolButton';
end;

procedure TToolButton.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if (Operation = opRemove) and (AComponent = FMenuItem) then
    FMenuItem := nil;
  if (Operation = opRemove) and (AComponent = FDropdownMenu) then
  begin
    FDropdownMenu := nil;
    if not (csDestroying in ComponentState) then
      ax_set_drop_down_menu(Handle, nil);
  end;
end;

procedure TToolButton.SetMenuItem(Value: TMenuItem);
begin
  FMenuItem := Value;
  if Value = nil then
    Exit;
  Value.FreeNotification(Self);
  Caption := Value.Caption;
  Hint := Value.Hint;
  Enabled := Value.Enabled;
  if Value.ImageIndex >= 0 then
    ImageIndex := Value.ImageIndex;
end;

procedure TToolButton.Click;
begin
  if (FMenuItem <> nil) and not Assigned(OnClick) then
    FMenuItem.Click
  else
    inherited Click;
end;

procedure TToolButton.SetDropdownMenu(Value: TPopupMenu);
begin
  FDropdownMenu := Value;
  if Value = nil then
    ax_set_drop_down_menu(Handle, nil)
  else
  begin
    Value.FreeNotification(Self);
    ax_set_drop_down_menu(Handle, Value.NPHandle);
  end;
end;

function TToolButton.GetToolBar: TToolBar;
begin
  if Parent is TToolBar then
    Result := TToolBar(Parent)
  else
    Result := nil;
end;

function TToolButton.GetIndex: Integer;
var
  B: TToolBar;
begin
  B := ToolBar;
  if B <> nil then
    for Result := 0 to B.ButtonCount - 1 do
      if B.Buttons[Result] = Self then
        Exit;
  Result := -1;
end;

{ TToolBar }

procedure TToolBar.SetImages(Value: TImageList);
begin
  FImages := Value;
  NPLink('Images', Value);
end;

constructor TToolBar.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FFlat := True;
end;

function TToolBar.GetButtonCount: Integer;
var
  I: Integer;
begin
  Result := 0;
  for I := 0 to ControlCount - 1 do
    if Controls[I] is TToolButton then
      Inc(Result);
end;

function TToolBar.GetButton(Index: Integer): TToolButton;
var
  I, N: Integer;
begin
  N := Index;
  for I := 0 to ControlCount - 1 do
    if Controls[I] is TToolButton then
    begin
      if N = 0 then
        Exit(TToolButton(Controls[I]));
      Dec(N);
    end;
  raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
end;

{ (not said: a line at its bottom) }
function TToolBar.GetEdgeBorders: TEdgeBorders;
var
  N: Integer;
  E: TEdgeBorder;
begin
  N := NPInt(nmEdgeBorders);
  Result := [];
  for E := ebLeft to ebBottom do
    if (N >= 0) and (N and (1 shl Ord(E)) <> 0) then
      Include(Result, E);
end;

procedure TToolBar.SetEdgeBorders(Value: TEdgeBorders);
var
  N: Integer;
  E: TEdgeBorder;
begin
  N := 0;
  for E := ebLeft to ebBottom do
    if E in Value then
      N := N or (1 shl Ord(E));
  NPSetInt(nmEdgeBorders, N);
end;

{ TMonthCalendar }


function TMonthCalendar.GetDate: TDate;
var
  Y, M, D: Integer;
begin
  ax_date(Handle, @Y, @M, @D);
  Result := EncodeDate(Y, M, D);
end;

procedure TMonthCalendar.SetDate(Value: TDate);
var
  Y, M, D: Word;
begin
  DecodeDate(Value, Y, M, D);
  ax_set_date(Handle, Y, M, D);
end;

function TMonthCalendar.GetMinDate: TDate;
begin
  Result := YmdDate(NPInt(nmMinDate));
end;

procedure TMonthCalendar.SetMinDate(Value: TDate);
begin
  NPSetInt(nmMinDate, DateYmd(Value));
end;

function TMonthCalendar.GetMaxDate: TDate;
begin
  Result := YmdDate(NPInt(nmMaxDate));
end;

procedure TMonthCalendar.SetMaxDate(Value: TDate);
begin
  NPSetInt(nmMaxDate, DateYmd(Value));
end;

function TMonthCalendar.GetEndDate: TDate;
begin
  Result := YmdDate(NPInt(nmEndDate));
end;

procedure TMonthCalendar.SetEndDate(Value: TDate);
begin
  NPSetInt(nmEndDate, DateYmd(Value));
end;

constructor TMonthCalendar.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FFirstDay := dowLocaleDefault;
end;

{ dowLocaleDefault: as AESXCL has it, from Monday }
function TMonthCalendar.GetFirstDayOfWeek: TCalDayOfWeek;
begin
  Result := FFirstDay;
  if inherited FirstDayOfWeek <> 'monday' then
    Result := TCalDayOfWeek(NPInt(nmFirstDayOfWeek));
end;

procedure TMonthCalendar.SetFirstDayOfWeek(Value: TCalDayOfWeek);
begin
  FFirstDay := Value;
  if Value = dowLocaleDefault then
    Value := dowMonday;
  NPSetInt(nmFirstDayOfWeek, Ord(Value));
end;

{ TDateTimePicker }

function TDateTimePicker.GetDateMode: TDTDateMode;
begin
  Result := TDTDateMode(NPInt(nmDateMode));
end;

procedure TDateTimePicker.SetDateMode(Value: TDTDateMode);
begin
  NPSetInt(nmDateMode, Ord(Value));
end;

function TDateTimePicker.GetKind: TDateTimeKind;
begin
  Result := TDateTimeKind(NPInt(nmKind));
end;

procedure TDateTimePicker.SetKind(Value: TDateTimeKind);
begin
  NPSetInt(nmKind, Ord(Value));
end;

function TDateTimePicker.GetDate: TDate;
var
  Y, M, D: Integer;
begin
  ax_date(Handle, @Y, @M, @D);
  Result := EncodeDate(Y, M, D);
end;

procedure TDateTimePicker.SetDate(Value: TDate);
var
  Y, M, D: Word;
begin
  DecodeDate(Value, Y, M, D);
  ax_set_date(Handle, Y, M, D);
end;

function TDateTimePicker.GetMinDate: TDate;
begin
  Result := YmdDate(NPInt(nmMinDate));
end;

procedure TDateTimePicker.SetMinDate(Value: TDate);
begin
  NPSetInt(nmMinDate, DateYmd(Value));
end;

function TDateTimePicker.GetMaxDate: TDate;
begin
  Result := YmdDate(NPInt(nmMaxDate));
end;

procedure TDateTimePicker.SetMaxDate(Value: TDate);
begin
  NPSetInt(nmMaxDate, DateYmd(Value));
end;

function TDateTimePicker.GetTime: TTime;
var
  H, M, S: Integer;
begin
  ax_time(Handle, @H, @M, @S);
  Result := EncodeTime(H, M, S, 0);
end;

procedure TDateTimePicker.SetTime(Value: TTime);
var
  H, M, S, Ms: Word;
begin
  DecodeTime(Value, H, M, S, Ms);
  ax_set_time(Handle, H, M, S);
end;

function TDateTimePicker.GetDateTime: TDateTime;
begin
  Result := GetDate + GetTime;
end;

procedure TDateTimePicker.SetDateTime(Value: TDateTime);
begin
  SetDate(Value);
  SetTime(Value);
end;

procedure TDateTimePicker.SetDateFormat(Value: TDTDateFormat);
begin
  if (Value = dfLong) and (Format = '') then
    Format := 'd MMMM yyyy'
  else if (Value = dfShort) and (Format = 'd MMMM yyyy') then
    Format := '';
  FDateFormat := Value;
end;

{ TParaAttributes }

procedure TParaAttributes.Assign(Source: TPersistent);
var
  P: TParaAttributes;
begin
  if not (Source is TParaAttributes) then
  begin
    inherited Assign(Source);
    Exit;
  end;
  P := TParaAttributes(Source);
  FAlignment := P.FAlignment;
  FFirstIndent := P.FFirstIndent;
  FLeftIndent := P.FLeftIndent;
  FRightIndent := P.FRightIndent;
  FNumbering := P.FNumbering;
end;

{ TRichEdit }

function TRichEdit.GetScrollBars: TScrollStyle;
begin
  Result := TScrollStyle(NPInt(nmScrollBars));
end;

procedure TRichEdit.SetScrollBars(Value: TScrollStyle);
begin
  NPSetInt(nmScrollBars, Ord(Value));
end;

function TRichEdit.GetBorderStyle: TBorderStyle;
begin
  Result := TBorderStyle(NPInt(nmBorderStyle));
end;

procedure TRichEdit.SetBorderStyle(Value: TBorderStyle);
begin
  NPSetInt(nmBorderStyle, Ord(Value));
end;

constructor TRichEdit.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FParagraph := TParaAttributes.Create;
end;

destructor TRichEdit.Destroy;
begin
  inherited Destroy;
  FLines.Free;
  FParagraph.Free;
end;

function TRichEdit.GetLines: TStrings;
begin
  if FLines = nil then
    FLines := TNPMemoLines.Create(Self);
  Result := FLines;
end;

procedure TRichEdit.SetLines(Value: TStrings);
begin
  GetLines.Assign(Value);
end;

procedure TRichEdit.SetParagraph(Value: TParaAttributes);
begin
  FParagraph.Assign(Value);
end;

function TRichEdit.GetSelStart: Integer;
begin
  Result := ax_sel_start(Handle);
end;

procedure TRichEdit.SetSelStart(Value: Integer);
begin
  ax_set_sel_start(Handle, Value);
end;

function TRichEdit.GetSelLength: Integer;
begin
  Result := ax_sel_length(Handle);
end;

procedure TRichEdit.SetSelLength(Value: Integer);
begin
  ax_set_sel_length(Handle, Value);
end;

function TRichEdit.GetSelText: string;
begin
  Result := npg_cstr(ax_sel_text(Handle));
end;

procedure TRichEdit.SetSelText(const Value: string);
begin
  inherited SelText := Value;
end;

function TRichEdit.GetCaretPos: TPoint;
var
  X, Y: Integer;
begin
  ax_caret_pos(Handle, @X, @Y);
  Result.X := X;
  Result.Y := Y;
end;

procedure TRichEdit.SetCaretPos(const Value: TPoint);
begin
  ax_set_caret_pos(Handle, Value.X, Value.Y);
end;

procedure TRichEdit.SelectAll;
begin
  ax_select_all(Handle);
end;

procedure TRichEdit.CutToClipboard;
begin
  ax_cut_to_clipboard(Handle);
end;

procedure TRichEdit.CopyToClipboard;
begin
  ax_copy_to_clipboard(Handle);
end;

procedure TRichEdit.PasteFromClipboard;
begin
  ax_paste_from_clipboard(Handle);
end;

procedure TRichEdit.Undo;
begin
  ax_undo(Handle);
end;

procedure TRichEdit.ClearUndo;
begin
  ax_clear_undo(Handle);
end;

function TRichEdit.CanUndo: Boolean;
begin
  Result := ax_can_undo(Handle) <> 0;
end;

procedure TRichEdit.ClearSelection;
begin
  if SelLength > 0 then
    SelText := '';
end;

end.
