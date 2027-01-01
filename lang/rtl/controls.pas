unit Controls;
{ gxPascal's Controls: the components of AESBuilder's forms (src/ncomp: each with its
  members and events, the same for C and gxBasic), on NAppGUI (the npgui library).

  A component's object is a TNCComponent: the form makes it for each control, menu item,
  timer, dialog ... of its .nform (its unit's $R) and binds it to the run time's (FBind);
  one the program makes that is not in a cell (a timer, a dialog, an image list) binds
  itself as it is first used. A control the program makes (TButton.Create(Self)) is
  one of no form until its Parent is set, as Delphi's; its Left, Top, Caption ... may be
  set before that or after. Its properties and methods are the descriptors' (ncompgen
  writes the units' classes: nc<unit>.inc), reached through NCGet, NCSet and NCCall; its
  events come from npgui as the components' numbers (ne...). A control of a cell is a
  TControl: its place (Left, Top, Width, Height, Align, Anchors), its looks (Color,
  Font), Parent and, of a TWinControl, Controls. AESXCL's controls know all that: the
  classes ask them. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Types, Graphics, UITypes;

const
  { UITypes' values }
  mbLeft = UITypes.mbLeft;
  mbRight = UITypes.mbRight;
  mbMiddle = UITypes.mbMiddle;
  dmManual = UITypes.dmManual;
  dmAutomatic = UITypes.dmAutomatic;
  dsDragEnter = UITypes.dsDragEnter;
  dsDragLeave = UITypes.dsDragLeave;
  dsDragMove = UITypes.dsDragMove;
  dkDrag = UITypes.dkDrag;
  dkDock = UITypes.dkDock;
  ssNone = UITypes.ssNone;
  ssHorizontal = UITypes.ssHorizontal;
  ssVertical = UITypes.ssVertical;
  ssBoth = UITypes.ssBoth;
  bsNone = UITypes.bsNone;
  bsSingle = UITypes.bsSingle;
  bsSizeable = UITypes.bsSizeable;
  bsDialog = UITypes.bsDialog;
  bsToolWindow = UITypes.bsToolWindow;
  bsSizeToolWin = UITypes.bsSizeToolWin;

const
  { nform's kinds (npgui.h) }
  nkLabel = 1;
  nkButton = 2;
  nkCheck = 3;
  nkCheck3 = 4;
  nkRadio = 5;
  nkEdit = 6;
  nkPopup = 7;
  nkCombo = 8;
  nkListBox = 9;
  nkSlider = 10;
  nkProgress = 11;
  nkUpDown = 12;
  nkTextView = 13;
  nkView = 14;
  nkHLine = 15;
  nkVLine = 16;
  nkImageView = 17;
  nkTableView = 18;
  nkWebView = 19;
  nkPicture = 20;
  nkShape = 21;
  nkDriveList = 22;
  nkDirList = 23;
  nkFileList = 24;
  nkLayout = 25;
  nkMenuItem = 26;
  nkTimer = 27;
  nkNonVisual = 28;

  { the components' events (ncomp.h NC_EV_), and a window's close box }
  neClick = 0;
  neChange = 1;
  neTimer = 2;
  neEnter = 3;
  neExit = 4;
  neKeyPress = 5;
  neDblClick = 6;
  nePaint = 7;
  nePathChange = 8;
  nePatternChange = 9;
  neFind = 10;
  neReplace = 11;
  neExecute = 12;
  neDrawCell = 13;
  neMouseDown = 14;
  neMouseMove = 15;
  neMouseUp = 16;
  neClose = 100;
  { a form's own (one that draws on itself) }
  neKeyDown = 101;
  neKeyUp = 102;
  { the program's language changed (A6d): the form's .xfm words are translated, OnLanguageChange the rest }
  neLanguage = 103;
  { a form's or a control's size changed: OnResize }
  neResize = 104;

  { a scroll bar's OnScroll, a splitter's OnMoved and OnCanResize, a tab control's OnChanging, the mouse's wheel, over a
    control and gone from it, a form's OnActivate and OnDeactivate, a page's OnShow and OnHide }
  neScroll = 128;
  neMoved = 129;
  neCanResize = 130;
  neChanging = 131;
  neWheel = 132;
  neMouseEnter = 133;
  neMouseLeave = 134;
  neActivate = 135;
  neDeactivate = 136;
  neShow = 137;
  neHide = 138;
  neConstrain = 139;
  neContext = 140;
  neShortCut = 141;
  neDrag = 142;

  { the keys' codes (Windows' virtual keys, Delphi's from its Windows unit): OnKeyDown's Key }
  VK_BACK = 8;
  VK_TAB = 9;
  VK_RETURN = 13;
  VK_SHIFT = 16;
  VK_CONTROL = 17;
  VK_MENU = 18;
  VK_CAPITAL = 20;
  VK_ESCAPE = 27;
  VK_SPACE = 32;
  VK_PRIOR = 33;
  VK_NEXT = 34;
  VK_END = 35;
  VK_HOME = 36;
  VK_LEFT = 37;
  VK_UP = 38;
  VK_RIGHT = 39;
  VK_DOWN = 40;
  VK_INSERT = 45;
  VK_DELETE = 46;
  VK_LWIN = 91;
  VK_RWIN = 92;
  VK_APPS = 93;
  VK_NUMPAD0 = 96;
  VK_NUMPAD1 = 97;
  VK_NUMPAD2 = 98;
  VK_NUMPAD3 = 99;
  VK_NUMPAD4 = 100;
  VK_NUMPAD5 = 101;
  VK_NUMPAD6 = 102;
  VK_NUMPAD7 = 103;
  VK_NUMPAD8 = 104;
  VK_NUMPAD9 = 105;
  VK_MULTIPLY = 106;
  VK_ADD = 107;
  VK_SUBTRACT = 109;
  VK_DECIMAL = 110;
  VK_DIVIDE = 111;
  VK_F1 = 112;
  VK_F2 = 113;
  VK_F3 = 114;
  VK_F4 = 115;
  VK_F5 = 116;
  VK_F6 = 117;
  VK_F7 = 118;
  VK_F8 = 119;
  VK_F9 = 120;
  VK_F10 = 121;
  VK_F11 = 122;
  VK_F12 = 123;
  VK_NUMLOCK = 144;

  { a modal form's results, as MessageDlg's }
  mrNone = 0;
  mrOk = 1;
  mrCancel = 2;
  mrAbort = 3;
  mrRetry = 4;
  mrIgnore = 5;
  mrYes = 6;
  mrNo = 7;
  mrAll = 8;
  mrNoToAll = 9;
  mrYesToAll = 10;
  mrClose = 11;

  { the mouse's form over a control: Cursor }
  crDefault = 0;
  crNone = -1;
  crArrow = -2;
  crCross = -3;
  crIBeam = -4;
  crSizeNESW = -6;
  crSizeNS = -7;
  crSizeNWSE = -8;
  crSizeWE = -9;
  crUpArrow = -10;
  crHourGlass = -11;
  crDrag = -12;
  crNoDrop = -13;
  crHSplit = -14;
  crVSplit = -15;
  crNo = -18;
  crAppStart = -19;
  crHelp = -20;
  crHandPoint = -21;
  crSizeAll = -22;

{ np-names }
const
  nmAlignment = 0; nmLayout = 1; nmAutoSize = 2; nmWordWrap = 3; nmTransparent = 4; nmShowAccelChar = 5;
  nmDefault = 6; nmCancel = 7; nmImageIndex = 8; nmCaption = 9; nmVerticalAlignment = 10; nmShowCaption = 11;
  nmBevelOuter = 12; nmBevelInner = 13; nmBevelWidth = 14; nmBorderWidth = 15; nmBorderStyle = 16;
  nmParentBackground = 17; nmFullRepaint = 18; nmKind = 19; nmMargin = 20; nmSpacing = 21; nmNumGlyphs = 22;
  nmDown = 23; nmGroupIndex = 24; nmAllowAllUp = 25; nmFlat = 26; nmAutoSelect = 27; nmCharCase = 28;
  nmNumbersOnly = 29; nmHideSelection = 30; nmScrollBars = 31; nmWantReturns = 32; nmWantTabs = 33; nmStyle = 34;
  nmSorted = 35; nmExtendedSelect = 36; nmColumns = 37; nmTopIndex = 38; nmItemHeight = 39; nmAutoComplete = 40;
  nmDropDownCount = 41; nmMaxLength = 42; nmDroppedDown = 43; nmAutoDropDown = 44; nmTextHint = 45; nmStep = 46;
  nmOrientation = 47; nmSmooth = 48; nmState = 49; nmFrequency = 50; nmLineSize = 51; nmPageSize = 52;
  nmTickMarks = 53; nmTickStyle = 54; nmSelStart = 55; nmSelEnd = 56; nmTabVisible = 57; nmMultiLine = 58;
  nmHotTrack = 59; nmTabHeight = 60; nmTabWidth = 61; nmTabPosition = 62; nmMin = 63; nmMax = 64; nmPosition = 65;
  nmIncrement = 66; nmWrap = 67; nmThousands = 68; nmArrowKeys = 69; nmAlignButton = 70; nmGrouped = 71;
  nmShowCaptions = 72; nmButtonWidth = 73; nmButtonHeight = 74; nmList = 75; nmWrapable = 76; nmEdgeBorders = 77;
  nmMinDate = 78; nmMaxDate = 79; nmEndDate = 80; nmMultiSelect = 81; nmShowToday = 82; nmShowTodayCircle = 83;
  nmWeekNumbers = 84; nmFirstDayOfWeek = 85; nmFormat = 86; nmShowCheckbox = 87; nmChecked = 88; nmDateMode = 89;
  nmReadOnly = 90; nmGridLineWidth = 91; nmCenter = 92; nmProportional = 93; nmIncrementalDisplay = 94;
  nmBeveled = 95; nmMinSize = 96; nmAutoSnap = 97; nmResizeStyle = 98; nmShape = 99; nmPenStyle = 100;
  nmBrushStyle = 101; nmFixedColor = 102; nmAlphaBlend = 103; nmAlphaBlendValue = 104; nmTransparentColor = 105;
  nmScaled = 106; nmBorderIcons = 107; nmAlignWithMargins = 108; nmBiDiMode = 109; nmDoubleBuffered = 110;
  nmDragCursor = 111; nmDragKind = 112; nmDragMode = 113; nmHelpContext = 114; nmHelpKeyword = 115; nmHelpType = 116;
  nmParentBiDiMode = 117; nmParentDoubleBuffered = 118; nmParentShowHint = 119; nmShowHint = 120;
{ np-names end }

type
  TCursor = -32768..32767;
  TFormBorderStyle = UITypes.TFormBorderStyle;
  TBorderStyle = bsNone..bsSingle;
  TBorderWidth = 0..MaxInt;
  TBevelCut = (bvNone, bvLowered, bvRaised, bvSpace);
  TBevelWidth = 1..MaxInt;
  TScrollBarKind = (sbHorizontal, sbVertical);
  TScrollStyle = UITypes.TScrollStyle;
  TVerticalAlignment = (taAlignTop, taAlignBottom, taVerticalCenter);
  TAlign = (alNone, alTop, alBottom, alLeft, alRight, alClient);
  TAnchorKind = (akLeft, akTop, akRight, akBottom);
  TAnchors = set of TAnchorKind;
  TModalResult = Integer;
  TCaption = string;
  { Graphics' (Delphi's Controls has it from there) }
  TColor = Graphics.TColor;
  TKeyPressEvent = procedure(Sender: TObject; var Key: Char) of object;
  TMouseButton = UITypes.TMouseButton;
  TMouseEvent = procedure(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer) of object;
  TMouseMoveEvent = procedure(Sender: TObject; Shift: TShiftState; X, Y: Integer) of object;
  TKeyEvent = procedure(Sender: TObject; var Key: Word; Shift: TShiftState) of object;

  { a member's value, in or out (ncomprt.h's NCVal): Kind its type (the run time's) }
  TNCVal = record
    Kind: Integer;
    I: Int64;
    R: Double;
    S: PAnsiChar;
  end;
  PNCVal = ^TNCVal;

  { what the run time says went wrong }
  ENCError = class(Exception);

  TNCComponent = class(TComponent)
  private
    FBind: Pointer;
    FItems: TStrings;
    FAction: TBasicAction;
  protected
    { a control's, a menu item's Action (ActnList's TAction): they take its Caption, Enabled, Checked ... as it has
      them, but what the program sets of theirs after it; a click runs it, unless OnClick has a handler }
    function GetAction: TBasicAction;
    procedure SetAction(Value: TBasicAction); virtual;
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    FOnClick: TNotifyEvent;
    FOnChange: TNotifyEvent;
    FOnTimer: TNotifyEvent;
    FOnEnter: TNotifyEvent;
    FOnExit: TNotifyEvent;
    FOnKeyPress: TKeyPressEvent;
    FOnDblClick: TNotifyEvent;
    FOnPaint: TNotifyEvent;
    FOnPathChange: TNotifyEvent;
    FOnPatternChange: TNotifyEvent;
    FOnFind: TNotifyEvent;
    FOnReplace: TNotifyEvent;
    FOnExecute: TNotifyEvent;
    FOnDrawCell: TNotifyEvent;
    FOnMouseDown: TMouseEvent;
    FOnMouseMove: TMouseMoveEvent;
    FOnMouseUp: TMouseEvent;
    procedure DoOther(Event: Integer); virtual;
    { a list's items: the control's own, as a TStrings }
    function NCItems: TStrings;
  public
    { the events, as they happen (or as the program says they do: a button's Click): each its handler }
    procedure Click; virtual;
    procedure Change; virtual;
    procedure NCTimer; virtual;
    procedure DoEnter; virtual;
    procedure DoExit; virtual;
    procedure KeyPress(var Key: Char); virtual;
    procedure DblClick; virtual;
    procedure Paint; virtual;
    procedure MouseDown(Button: TMouseButton; Shift: TShiftState; X, Y: Integer); virtual;
    procedure MouseMove(Shift: TShiftState; X, Y: Integer); virtual;
    procedure MouseUp(Button: TMouseButton; Shift: TShiftState; X, Y: Integer); virtual;
    destructor Destroy; override;
    { its .nform word: a component the program makes binds itself as one of these }
    class function NCWord: string; virtual;
    { the run time's component (a timer, a dialog the program made: made now; nil none) }
    function NCBind: Pointer;
    { the form's binder: its component from the form's table }
    procedure NPAttach(ABind: Pointer); virtual;
    { an event from npgui (ne...); Key: a KeyPress's key (a 16-bit code point) }
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; virtual;
    { AESXCL's control or component }
    function NPHandle: Pointer; virtual;
    { a form file's Action; Own: what of it the file says itself (AESXCL's AXO_) }
    procedure NPSetAction(Value: TBasicAction; Own: Integer);
  end;

  { a component's sub-object (a font dialog's Font): its members are the component's, under a prefix }
  TNCSub = class(TObject)
  protected
    FOwner: TNCComponent;
    FPrefix: string;
  public
    constructor Create(AOwner: TNCComponent; const APrefix: string);
  end;

  { a component AESXCL does not have (a notification icon): npgui's events come to it all the same }
  TNPComponent = class(TComponent)
  public
    destructor Destroy; override;
    function NPEvent(Event: Integer; Key: Pointer): Integer; virtual;
  end;

  TWinControl = class;
  TControl = class;

  THelpContext = -MaxLongint..MaxLongint;
  THelpType = (htKeyword, htContext);
  TBiDiMode = (bdLeftToRight, bdRightToLeft, bdRightToLeftNoAlign, bdRightToLeftReadingOnly);
  TDragMode = UITypes.TDragMode;
  TDragKind = UITypes.TDragKind;
  TDragState = UITypes.TDragState;
  { what is dragged, when it is not the control itself: OnStartDrag's }
  TDragObject = class(TObject)
  private
    FDragTarget: TObject;
    FDragPos: TPoint;
  public
    property DragTarget: TObject read FDragTarget;
    property DragPos: TPoint read FDragPos;
  end;
  TDragControlObject = class(TDragObject)
  private
    FControl: TControl;
  public
    constructor Create(AControl: TControl);
    property Control: TControl read FControl;
  end;
  TDragOverEvent = procedure(Sender, Source: TObject; X, Y: Integer; State: TDragState; var Accept: Boolean) of object;
  TDragDropEvent = procedure(Sender, Source: TObject; X, Y: Integer) of object;
  TStartDragEvent = procedure(Sender: TObject; var DragObject: TDragObject) of object;
  TEndDragEvent = procedure(Sender, Target: TObject; X, Y: Integer) of object;
  TContextPopupEvent = procedure(Sender: TObject; MousePos: TPoint; var Handled: Boolean) of object;
  TMouseWheelEvent = procedure(Sender: TObject; Shift: TShiftState; WheelDelta: Integer; MousePos: TPoint; var Handled: Boolean) of object;
  TMouseWheelUpDownEvent = procedure(Sender: TObject; Shift: TShiftState; MousePos: TPoint; var Handled: Boolean) of object;
  TCanResizeEvent = procedure(Sender: TObject; var NewWidth, NewHeight: Integer; var Resize: Boolean) of object;
  TConstrainedResizeEvent = procedure(Sender: TObject; var MinWidth, MinHeight, MaxWidth, MaxHeight: Integer) of object;

  TConstraintSize = 0..MaxInt;
  { the least and the greatest size a control or a form may have; 0: any }
  TSizeConstraints = class(TPersistent)
  private
    FControl: TControl;
    FOnChange: TNotifyEvent;
    function GetSize(Index: Integer): TConstraintSize;
    procedure SetSize(Index: Integer; Value: TConstraintSize);
  public
    constructor Create(Control: TControl);
    procedure Assign(Source: TPersistent); override;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
    property MaxHeight: TConstraintSize index 0 read GetSize write SetSize;
    property MaxWidth: TConstraintSize index 1 read GetSize write SetSize;
    property MinHeight: TConstraintSize index 2 read GetSize write SetSize;
    property MinWidth: TConstraintSize index 3 read GetSize write SetSize;
  end;

  { a control's Padding, its Margins: pixels at its four sides }
  TMargins = class(TPersistent)
  private
    FControl: TControl;
    FWord: string;
    function GetSide(Index: Integer): Integer;
    procedure SetSide(Index, Value: Integer);
  public
    constructor Create(AControl: TControl; const AWord: string);
    procedure Assign(Source: TPersistent); override;
    procedure SetBounds(ALeft, ATop, ARight, ABottom: Integer);
    property Left: Integer index 0 read GetSide write SetSide;
    property Top: Integer index 1 read GetSide write SetSide;
    property Right: Integer index 2 read GetSide write SetSide;
    property Bottom: Integer index 3 read GetSide write SetSide;
  end;
  TPadding = TMargins;

  { a form, and what is on it }
  TControl = class(TNCComponent)
  private
    FMargins: TMargins;
    FConstraints: TSizeConstraints;
    FOnCanResize: TCanResizeEvent;
    FOnConstrainedResize: TConstrainedResizeEvent;
    FOnContextPopup: TContextPopupEvent;
    FOnMouseEnter, FOnMouseLeave: TNotifyEvent;
    FOnMouseWheel: TMouseWheelEvent;
    FOnMouseWheelUp, FOnMouseWheelDown: TMouseWheelUpDownEvent;
    FOnStartDrag: TStartDragEvent;
    FOnDragOver: TDragOverEvent;
    FOnDragDrop: TDragDropEvent;
    FOnEndDrag: TEndDragEvent;
    function GetMargins: TMargins;
    procedure SetMargins(Value: TMargins);
    function GetConstraints: TSizeConstraints;
    procedure SetConstraints(Value: TSizeConstraints);
    procedure NPDrag(Key: Pointer);
    function GetDragMode: TDragMode;
    procedure SetDragMode(Value: TDragMode);
    function GetDragKind: TDragKind;
    procedure SetDragKind(Value: TDragKind);
    function GetHelpType: THelpType;
    procedure SetHelpType(Value: THelpType);
    function GetBiDiMode: TBiDiMode;
    procedure SetBiDiMode(Value: TBiDiMode);
    FFont: TFont;
    FFontTold: Boolean;
    FOnResize: TNotifyEvent;
    FPopupMenu: TNCComponent;
    function GetPopupMenu: TNCComponent;
    procedure SetPopupMenu(Value: TNCComponent);
    function GetInt(Index: Integer): Integer;
    procedure SetInt(Index: Integer; Value: Integer);
    function GetParent: TWinControl;
    procedure SetParent(Value: TWinControl);
    function GetAlign: TAlign;
    procedure SetAlign(Value: TAlign);
    function GetAnchors: TAnchors;
    procedure SetAnchors(Value: TAnchors);
    function GetCursor: TCursor;
    procedure SetCursor(Value: TCursor);
    function GetHint: string;
    procedure SetHint(const Value: string);
    function GetFont: TFont;
    procedure SetFont(Value: TFont);
    procedure FontChanged(Sender: TObject);
    function GetFlag(const AName: string): Boolean;
    function GetParentFont: Boolean;
    procedure SetParentFont(Value: Boolean);
    function GetParentColor: Boolean;
    procedure SetParentColor(Value: Boolean);
    procedure SetFlag(const AName: string; Value: Boolean);
    function GetBoundsRect: TRect;
    procedure SetBoundsRect(const Value: TRect);
    function GetClientRect: TRect;
    function GetNPKind: Integer;
  protected
    { AESXCL's control: a form's its window }
    function GetHandle: Pointer; virtual;
    { a member of it by AESXCL's name for it: a property's index is its place in NPNames (nm...) }
    function NPBool(Index: Integer): Boolean;
    procedure NPSetBool(Index: Integer; Value: Boolean);
    function NPInt(Index: Integer): Integer;
    procedure NPSetInt(Index: Integer; Value: Integer);
    function NPStr(Index: Integer): string;
    procedure NPSetStr(Index: Integer; const Value: string);
    function NPAlignment: TAlignment;
    procedure NPSetAlignment(Value: TAlignment);
    { another control or component as its member (FocusControl, Images, Associate) }
    procedure NPLink(const AWord: string; Value: TNCComponent);
    function GetEnabled: Boolean; virtual;
    procedure SetEnabled(Value: Boolean); virtual;
    function GetVisible: Boolean; virtual;
    procedure SetVisible(Value: Boolean); virtual;
    function GetColor: TColor; virtual;
    procedure SetColor(Value: TColor); virtual;
    { may it have this size; the limits it keeps to }
    function CanResize(var NewWidth, NewHeight: Integer): Boolean; virtual;
    procedure ConstrainedResize(var MinWidth, MinHeight, MaxWidth, MaxHeight: Integer); virtual;
    procedure DoContextPopup(MousePos: TPoint; var Handled: Boolean); virtual;
    procedure DoStartDrag(var DragObject: TDragObject); virtual;
    procedure DoEndDrag(Target: TObject; X, Y: Integer); virtual;
    procedure DragOver(Source: TObject; X, Y: Integer; State: TDragState; var Accept: Boolean); virtual;
    procedure MouseEnter; virtual;
    procedure MouseLeave; virtual;
    { WheelDelta: 120 a notch, above 0 away from the user; MousePos: the screen's }
    function DoMouseWheel(Shift: TShiftState; WheelDelta: Integer; MousePos: TPoint): Boolean; virtual;
    function DoMouseWheelUp(Shift: TShiftState; MousePos: TPoint): Boolean; virtual;
    function DoMouseWheelDown(Shift: TShiftState; MousePos: TPoint): Boolean; virtual;
    procedure Resize; virtual;
    procedure DoOther(Event: Integer); override;
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
  public
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
    { in OnMouseDown: what the mouse takes to another control, at once or once it has moved Threshold pixels }
    procedure BeginDrag(Immediate: Boolean; Threshold: Integer = -1);
    procedure EndDrag(Drop: Boolean);
    function Dragging: Boolean;
    procedure DragDrop(Source: TObject; X, Y: Integer); virtual;
    destructor Destroy; override;
    function NPHandle: Pointer; override;
    procedure SetFocus;
    { drawn again (a paint box's, a picture box's, a shape's: its OnPaint runs) }
    procedure Invalidate; virtual;
    procedure Repaint; virtual;
    procedure Refresh; virtual;
    procedure Update; virtual;
    procedure Show;
    procedure Hide;
    procedure SetBounds(ALeft, ATop, AWidth, AHeight: Integer); virtual;
    { over the others of its Parent, or under them }
    procedure BringToFront;
    procedure SendToBack;
    function HasParent: Boolean; override;
    function GetParentComponent: TComponent; override;
    { its corner's place on the screen, and a point's in it }
    function ClientOrigin: TPoint;
    function ClientToScreen(const Point: TPoint): TPoint;
    function ScreenToClient(const Point: TPoint): TPoint;
    { nform's kind }
    property NPKind: Integer read GetNPKind;
    property Enabled: Boolean read GetEnabled write SetEnabled;
    property Visible: Boolean read GetVisible write SetVisible;
    { what it is on: a form, a panel, a group box, a page control (its page that shows); nil: nothing yet }
    property Parent: TWinControl read GetParent write SetParent;
    property Left: Integer index 1 read GetInt write SetInt;
    property Top: Integer index 2 read GetInt write SetInt;
    property Width: Integer index 3 read GetInt write SetInt;
    property Height: Integer index 4 read GetInt write SetInt;
    property ClientWidth: Integer index 5 read GetInt;
    property ClientHeight: Integer index 6 read GetInt;
    property BoundsRect: TRect read GetBoundsRect write SetBoundsRect;
    property ClientRect: TRect read GetClientRect;
    property Align: TAlign read GetAlign write SetAlign;
    property Anchors: TAnchors read GetAnchors write SetAnchors;
    property Cursor: TCursor read GetCursor write SetCursor;
    property AlignWithMargins: Boolean index nmAlignWithMargins read NPBool write NPSetBool;
    property ShowHint: Boolean index nmShowHint read NPBool write NPSetBool;
    property ParentShowHint: Boolean index nmParentShowHint read NPBool write NPSetBool;
    property DragMode: TDragMode read GetDragMode write SetDragMode;
    property DragCursor: TCursor index nmDragCursor read NPInt write NPSetInt;
    property DragKind: TDragKind read GetDragKind write SetDragKind;
    property HelpContext: THelpContext index nmHelpContext read NPInt write NPSetInt;
    property HelpKeyword: string index nmHelpKeyword read NPStr write NPSetStr;
    property HelpType: THelpType read GetHelpType write SetHelpType;
    property BiDiMode: TBiDiMode read GetBiDiMode write SetBiDiMode;
    property ParentBiDiMode: Boolean index nmParentBiDiMode read NPBool write NPSetBool;
    { pixels kept free around it, inside its Parent, when it has an Align and AlignWithMargins }
    property Margins: TMargins read GetMargins write SetMargins;
    property Constraints: TSizeConstraints read GetConstraints write SetConstraints;
    { where the designer had it: where it is }
    property ExplicitLeft: Integer index 1 read GetInt;
    property ExplicitTop: Integer index 2 read GetInt;
    property ExplicitWidth: Integer index 3 read GetInt;
    property ExplicitHeight: Integer index 4 read GetInt;
    property OnCanResize: TCanResizeEvent read FOnCanResize write FOnCanResize;
    property OnConstrainedResize: TConstrainedResizeEvent read FOnConstrainedResize write FOnConstrainedResize;
    { the right button; Handled: its PopupMenu does not show }
    property OnContextPopup: TContextPopupEvent read FOnContextPopup write FOnContextPopup;
    property OnMouseEnter: TNotifyEvent read FOnMouseEnter write FOnMouseEnter;
    property OnMouseLeave: TNotifyEvent read FOnMouseLeave write FOnMouseLeave;
    property OnMouseWheel: TMouseWheelEvent read FOnMouseWheel write FOnMouseWheel;
    property OnMouseWheelUp: TMouseWheelUpDownEvent read FOnMouseWheelUp write FOnMouseWheelUp;
    property OnMouseWheelDown: TMouseWheelUpDownEvent read FOnMouseWheelDown write FOnMouseWheelDown;
    property OnStartDrag: TStartDragEvent read FOnStartDrag write FOnStartDrag;
    property OnDragOver: TDragOverEvent read FOnDragOver write FOnDragOver;
    property OnDragDrop: TDragDropEvent read FOnDragDrop write FOnDragDrop;
    property OnEndDrag: TEndDragEvent read FOnEndDrag write FOnEndDrag;
    { shown as the mouse rests on it }
    property Hint: string read GetHint write SetHint;
    property Color: TColor read GetColor write SetColor;
    property Font: TFont read GetFont write SetFont;
    property ParentColor: Boolean read GetParentColor write SetParentColor;
    property ParentFont: Boolean read GetParentFont write SetParentFont;
    property Action: TBasicAction read GetAction write SetAction;
    { a TPopupMenu: the right button shows it }
    property PopupMenu: TNCComponent read GetPopupMenu write SetPopupMenu;
    property OnResize: TNotifyEvent read FOnResize write FOnResize;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
    property OnDblClick: TNotifyEvent read FOnDblClick write FOnDblClick;
    property OnMouseDown: TMouseEvent read FOnMouseDown write FOnMouseDown;
    property OnMouseMove: TMouseMoveEvent read FOnMouseMove write FOnMouseMove;
    property OnMouseUp: TMouseEvent read FOnMouseUp write FOnMouseUp;
  end;

  { one that may have the focus, and may hold others }
  TWinControl = class(TControl)
  private
    FOnKeyDown: TKeyEvent;
    FOnKeyUp: TKeyEvent;
    FBrush: TBrush;
    function GetBrush: TBrush;
    procedure SetBrush(Value: TBrush);
    procedure BrushChanged(Sender: TObject);
    function GetShowing: Boolean;
    FPadding: TPadding;
    function GetPadding: TPadding;
    procedure SetPadding(Value: TPadding);
    function GetControl(Index: Integer): TControl;
    function GetControlCount: Integer;
    function GetTabStop: Boolean;
    procedure SetTabStop(Value: Boolean);
  protected
    { the controls on it go with it }
    procedure DestroyControls;
    { Key 0: taken, the control never has it }
    procedure KeyDown(var Key: Word; Shift: TShiftState); virtual;
    procedure KeyUp(var Key: Word; Shift: TShiftState); virtual;
  public
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
    destructor Destroy; override;
    function Focused: Boolean;
    function CanFocus: Boolean;
    function ContainsControl(Control: TControl): Boolean;
    { the painting held, and done once }
    procedure DisableAlign;
    procedure EnableAlign;
    property Handle: Pointer read GetHandle;
    property Controls[Index: Integer]: TControl read GetControl;
    property ControlCount: Integer read GetControlCount;
    property DoubleBuffered: Boolean index nmDoubleBuffered read NPBool write NPSetBool;
    property ParentDoubleBuffered: Boolean index nmParentDoubleBuffered read NPBool write NPSetBool;
    { it and all it is on are visible, in a form that shows }
    property Showing: Boolean read GetShowing;
    { its ground: its Color }
    property Brush: TBrush read GetBrush write SetBrush;
    property TabOrder: Integer index 10 read GetInt write SetInt;
    property TabStop: Boolean read GetTabStop write SetTabStop;
    { kept free at its sides, inside, for those with an Align }
    property Padding: TPadding read GetPadding write SetPadding;
    property OnEnter: TNotifyEvent read FOnEnter write FOnEnter;
    property OnExit: TNotifyEvent read FOnExit write FOnExit;
    property OnKeyDown: TKeyEvent read FOnKeyDown write FOnKeyDown;
    property OnKeyPress: TKeyPressEvent read FOnKeyPress write FOnKeyPress;
    property OnKeyUp: TKeyEvent read FOnKeyUp write FOnKeyUp;
  end;

  { one that has no focus: a label, a line, a picture }
  TGraphicControl = class(TControl)
  public
    property Handle: Pointer read GetHandle;
  end;

  TCustomControl = class(TWinControl)
  end;

  TWinControlClass = class of TWinControl;

  TControlClass = class of TControl;
  TNCComponentClass = class of TNCComponent;

  { the items of a list box, combo box or popup: its control's own }
  TNCItems = class(TStrings)
  private
    FOwner: TNCComponent;
    function Ctl: Pointer;
    function Kind: Integer;
  protected
    function Get(Index: Integer): string; override;
    function GetCount: Integer; override;
    procedure Put(Index: Integer; const S: string); override;
  public
    constructor Create(AOwner: TNCComponent);
    procedure Clear; override;
    procedure Delete(Index: Integer); override;
    procedure Insert(Index: Integer; const S: string); override;
  end;

{ npgui's mouse's Shift bits (1 Shift, 2 Alt, 4 Ctrl, 8 16 32 the left, right, middle button,
  64 a double click's) as a TShiftState }
function NPShiftState(Bits: Integer): TShiftState;

type
  { the mouse: where its pointer is on the screen }
  TMouse = class
  private
    FDragImmediate: Boolean;
    FDragThreshold: Integer;
    function GetCursorPos: TPoint;
  public
    constructor Create;
    { BeginDrag's Threshold where it gives none }
    property DragImmediate: Boolean read FDragImmediate write FDragImmediate;
    property DragThreshold: Integer read FDragThreshold write FDragThreshold;
    property CursorPos: TPoint read GetCursorPos;
  end;

var
  Mouse: TMouse;
  { Forms': a button's ModalResult to its form }
  NPModalHook: procedure(AOwner: TComponent; R: TModalResult);

{ the drag that is on, ended with nothing dropped }
procedure CancelDrag;
function IsDragObject(Sender: TObject): Boolean;

{ a member of the component by its Delphi name (VB6's where Delphi has none); a component
  with nothing bound gives 0, False or '' and does nothing }
function NCGet(C: TNCComponent; const Name: string; Args: PNCVal; N: Integer): TNCVal;
procedure NCSet(C: TNCComponent; const Name: string; const Value: TNCVal);
function NCCall(C: TNCComponent; const Name: string; Args: PNCVal; N: Integer): TNCVal;
function NCArgS(const S: string): TNCVal;
function NCArgI(I: Int64): TNCVal;
function NCArgR(R: Double): TNCVal;
function NCArgB(B: Boolean): TNCVal;
function NCValStr(const V: TNCVal): string;

{ npgui }
function npg_hidden: Integer; external;
function npg_bind_alone(const Word: string; Obj: Pointer): Pointer; external;
procedure npg_unbind(Bind: Pointer); external;
procedure npg_move_children(AFrom, ATo: Pointer); external;
function npg_member(Bind: Pointer; const Name: string; Op: Integer; Args: PNCVal; N: Integer; var Out: TNCVal): Integer; external;
function npg_cstr(S: PAnsiChar): string; external;
function npg_bind_control(Bind: Pointer): Pointer; external;
function npg_bind_kind(Bind: Pointer): Integer; external;
procedure npg_focus(Window, Ctl: Pointer); external;
procedure npg_forget(Obj: Pointer); external;
{ a control the program made, placed and moved (Ctl: AESXCL's) }
function npg_ctl_going(Ctl: Pointer): Integer; external;
function npg_ctl_parent(Ctl: Pointer): Pointer; external;
function npg_ctl_form(Ctl: Pointer): Pointer; external;
function npg_ctl_set_parent(Ctl, AParent: Pointer): Integer; external;
function npg_ctl_count(Ctl: Pointer): Integer; external;
function npg_ctl_child(Ctl: Pointer; Index: Integer): Pointer; external;
function npg_ctl_get(Ctl: Pointer; What: Integer): Integer; external;
procedure npg_ctl_set(Ctl: Pointer; What, Value: Integer); external;
procedure npg_ctl_bounds(Ctl: Pointer; ALeft, ATop, AWidth, AHeight: Integer); external;
function npg_ctl_member(Ctl: Pointer; const Name: string; ASet: Integer; Num, Str: Pointer): Integer; external;
function npg_count(Ctl: Pointer; Kind: Integer): Integer; external;
function npg_item(Ctl: Pointer; Kind: Integer; Index: Integer): string; external;
procedure npg_set_item(Ctl: Pointer; Kind: Integer; Index: Integer; const Text: string); external;
procedure npg_insert(Ctl: Pointer; Kind: Integer; Index: Integer; const Text: string); external;
procedure npg_delete(Ctl: Pointer; Kind: Integer; Index: Integer); external;
procedure npg_clear(Ctl: Pointer; Kind: Integer); external;
function npg_lines(Ctl: Pointer): string; external;
procedure npg_set_lines(Ctl: Pointer; const Text: string); external;
{ a component's canvas (Graphics' TCanvas.Handle): a paint box's, a picture box's, an image's picture;
  while one is drawn (or a draw grid's cell: Col, Row, Rect's left top right bottom) it draws there }
procedure npg_canvas_attach(Bind, Canvas: Pointer); external;
function npg_canvas_begin(Bind: Pointer; Col, Row, Rect: Pointer): Integer; external;
procedure npg_canvas_end(Bind: Pointer); external;
{ a view's mouse, as its last mouse event left it; drawn again; its size }
procedure npg_mouse(Bind: Pointer; var Button, Shift, X, Y: Integer); external;
procedure npg_invalidate(Bind: Pointer); external;
procedure npg_view_size(Bind: Pointer; var W, H: Integer); external;

const
  { the Hint where the mouse is, is another }
  neHint = 123;

var
  { the status bars that show it (AutoHint), and it }
  NPHintBars: TList;
  NPHintText: string;

{$DEFINE NC_OWN_TImageList}
{$I nccontrols.inc}

type
  TColorDepth = (cdDefault, cdDevice, cd4Bit, cd8Bit, cd16Bit, cd24Bit, cd32Bit);

  { Masked, ColorDepth and BkColor are kept: its pictures have 32 bits, with what is seen through }
  TImageList = class(TCustomImageList)
  private
    FNotMasked: Boolean;
    FColorDepth: TColorDepth;
    FBkColor: TColor;
    FBkSet: Boolean;
    function GetMasked: Boolean;
    procedure SetMasked(Value: Boolean);
    function GetBkColor: TColor;
    procedure SetBkColor(Value: TColor);
    function GetSize(Index: Integer): Integer;
    procedure SetSize(Index, Value: Integer);
  public
    function Add(const AFileName: string): Integer; overload;
    { a bitmap wider than the list's pictures (and as high): as many as it has; Mask: white
      where it is seen through }
    function Add(Image, Mask: TBitmap): Integer; overload;
    { that colour is seen through; clDefault: the one in its lower left corner }
    function AddMasked(Image: TBitmap; MaskColor: TColor): Integer;
    function AddIcon(Image: TIcon): Integer;
    procedure AddImages(Value: TCustomImageList);
    procedure Insert(Index: Integer; Image, Mask: TBitmap);
    procedure InsertMasked(Index: Integer; Image: TBitmap; MaskColor: TColor);
    procedure Replace(Index: Integer; Image, Mask: TBitmap);
    procedure ReplaceMasked(Index: Integer; NewImage: TBitmap; MaskColor: TColor);
    procedure Move(CurIndex, NewIndex: Integer);
    function GetBitmap(Index: Integer; Image: TBitmap): Boolean;
    procedure Draw(Canvas: TCanvas; X, Y, Index: Integer; Enabled: Boolean = True);
    { its pictures' size; another clears it }
    property Width: Integer index 0 read GetSize write SetSize;
    property Height: Integer index 1 read GetSize write SetSize;
    property Masked: Boolean read GetMasked write SetMasked;
    property ColorDepth: TColorDepth read FColorDepth write FColorDepth;
    property BkColor: TColor read GetBkColor write SetBkColor;
  end;

implementation

const
  { npgui.h's NPG_GET, NPG_SET, NPG_CALL; ncomprt.h's NC_OK, NC_NONE }
  opGet = 1;
  opSet = 2;
  opCall = 3;
  ncOK = 0;
  ncNone = -1;

{ the run time's errors, as Delphi's exceptions }
procedure NCCheck(R: Integer; C: TNCComponent; const Name: string);
var
  What: string;
begin
  if (R = ncOK) or (R = ncNone) then
    Exit;
  case R of
    5: What := 'Invalid call';
    380: What := 'Invalid property value';
    381: What := 'Invalid property index';
    438: What := 'Not supported';
  else
    What := 'Error ' + IntToStr(R);
  end;
  raise ENCError.CreateFmt('%s.%s: %s', [C.Name, Name, What]);
end;

function NCGet(C: TNCComponent; const Name: string; Args: PNCVal; N: Integer): TNCVal;
begin
  FillChar(Result, SizeOf(Result), 0);
  NCCheck(npg_member(C.NCBind, Name, opGet, Args, N, Result), C, Name);
end;

procedure NCSet(C: TNCComponent; const Name: string; const Value: TNCVal);
var
  V, Out: TNCVal;
begin
  V := Value;
  FillChar(Out, SizeOf(Out), 0);
  NCCheck(npg_member(C.NCBind, Name, opSet, @V, 1, Out), C, Name);
end;

function NCCall(C: TNCComponent; const Name: string; Args: PNCVal; N: Integer): TNCVal;
begin
  FillChar(Result, SizeOf(Result), 0);
  NCCheck(npg_member(C.NCBind, Name, opCall, Args, N, Result), C, Name);
end;

function NCArgS(const S: string): TNCVal;
begin
  FillChar(Result, SizeOf(Result), 0);
  Result.Kind := 1;
  Result.S := PAnsiChar(S);
end;

function NCArgI(I: Int64): TNCVal;
begin
  FillChar(Result, SizeOf(Result), 0);
  Result.Kind := 4;
  Result.I := I;
end;

function NCArgR(R: Double): TNCVal;
begin
  FillChar(Result, SizeOf(Result), 0);
  Result.Kind := 5;
  Result.R := R;
end;

function NCArgB(B: Boolean): TNCVal;
begin
  FillChar(Result, SizeOf(Result), 0);
  Result.Kind := 3;
  Result.I := Ord(B);
end;

function NCValStr(const V: TNCVal): string;
begin
  if V.S = nil then
    Result := ''
  else
    Result := npg_cstr(V.S);
end;

{ TNCComponent }

destructor TNCComponent.Destroy;
begin
  npg_forget(Self);
  npg_unbind(FBind);
  FBind := nil;
  FItems.Free;
  inherited Destroy;
end;

class function TNCComponent.NCWord: string;
begin
  Result := '';
end;

function TNCComponent.NCBind: Pointer;
begin
  if (FBind = nil) and (NCWord <> '') then
  begin
    FBind := npg_bind_alone(NCWord, Self);
    if FBind <> nil then
      NPAttach(FBind);
  end;
  Result := FBind;
end;

procedure TNCComponent.NPAttach(ABind: Pointer);
begin
  { one it made itself (a timer, as it was made) goes: the form's is the one, and has the controls that it made }
  if (FBind <> nil) and (FBind <> ABind) then
  begin
    npg_move_children(FBind, ABind);
    npg_unbind(FBind);
  end;
  FBind := ABind;
end;

function TNCComponent.NCItems: TStrings;
begin
  if FItems = nil then
    FItems := TNCItems.Create(Self);
  Result := FItems;
end;

function TNCComponent.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
var
  K: Char;
  P: ^SmallInt;
  MB, MS, MX, MY: Integer;
begin
  case Event of
    neClick: Click;
    neChange: Change;
    neTimer: NCTimer;
    neEnter: DoEnter;
    neExit: DoExit;
    neKeyPress:
      if Key <> nil then
      begin
        P := Key;
        if (P^ >= 0) and (P^ < 256) then
        begin
          K := Chr(P^);
          KeyPress(K);
          P^ := Ord(K);
        end;
      end;
    neDblClick: DblClick;
    nePaint: Paint;
    neMouseDown, neMouseMove, neMouseUp:
      begin
        npg_mouse(FBind, MB, MS, MX, MY);
        if Event = neMouseDown then
          MouseDown(TMouseButton(MB), NPShiftState(MS), MX, MY)
        else if Event = neMouseUp then
          MouseUp(TMouseButton(MB), NPShiftState(MS), MX, MY)
        else
          MouseMove(NPShiftState(MS), MX, MY);
      end;
  else
    DoOther(Event);
  end;
  Result := 1;
end;

procedure TNCComponent.Click;
begin
  if Assigned(FOnClick) then
    FOnClick(Self)
  else if FAction <> nil then
  begin
    FAction.ActionComponent := Self;
    try
      FAction.Execute;
    finally
      if FAction <> nil then
        FAction.ActionComponent := nil;
    end;
  end;
end;

procedure ax_link_action(C, Action: Pointer; Own: Integer); cdecl; external;
procedure npg_link(C: Pointer; const Prop: string; Target: Pointer); external;

function TNCComponent.NPHandle: Pointer;
begin
  Result := npg_bind_control(NCBind);
end;

procedure TNCComponent.NPSetAction(Value: TBasicAction; Own: Integer);
var
  H: Pointer;
begin
  if FAction <> nil then
    FAction.RemoveFreeNotification(Self);
  FAction := Value;
  H := nil;
  if Value <> nil then
  begin
    Value.FreeNotification(Self);
    H := Value.NPHandle;
  end;
  if NPHandle <> nil then
    ax_link_action(NPHandle, H, Own);
end;

function TNCComponent.GetAction: TBasicAction;
begin
  Result := FAction;
end;

procedure TNCComponent.SetAction(Value: TBasicAction);
begin
  if Value <> FAction then
    NPSetAction(Value, 0);
end;

procedure TNCComponent.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if (Operation = opRemove) and (AComponent = FAction) then
    FAction := nil;
end;

procedure TNCComponent.Change;
begin
  if Assigned(FOnChange) then
    FOnChange(Self);
end;

procedure TNCComponent.NCTimer;
begin
  if Assigned(FOnTimer) then
    FOnTimer(Self);
end;

procedure TNCComponent.DoEnter;
begin
  if Assigned(FOnEnter) then
    FOnEnter(Self);
end;

procedure TNCComponent.DoExit;
begin
  if Assigned(FOnExit) then
    FOnExit(Self);
end;

procedure TNCComponent.KeyPress(var Key: Char);
begin
  if Assigned(FOnKeyPress) then
    FOnKeyPress(Self, Key);
end;

procedure TNCComponent.DblClick;
begin
  if Assigned(FOnDblClick) then
    FOnDblClick(Self);
end;

procedure TNCComponent.Paint;
begin
  if Assigned(FOnPaint) then
    FOnPaint(Self);
end;

procedure TNCComponent.MouseDown(Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  if Assigned(FOnMouseDown) then
    FOnMouseDown(Self, Button, Shift, X, Y);
end;

procedure TNCComponent.MouseMove(Shift: TShiftState; X, Y: Integer);
begin
  if Assigned(FOnMouseMove) then
    FOnMouseMove(Self, Shift, X, Y);
end;

procedure TNCComponent.MouseUp(Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  if Assigned(FOnMouseUp) then
    FOnMouseUp(Self, Button, Shift, X, Y);
end;

function NPShiftState(Bits: Integer): TShiftState;
begin
  Result := [];
  if Bits and 1 <> 0 then Include(Result, ssShift);
  if Bits and 2 <> 0 then Include(Result, ssAlt);
  if Bits and 4 <> 0 then Include(Result, ssCtrl);
  if Bits and 8 <> 0 then Include(Result, ssLeft);
  if Bits and 16 <> 0 then Include(Result, ssRight);
  if Bits and 32 <> 0 then Include(Result, ssMiddle);
  if Bits and 64 <> 0 then Include(Result, ssDouble);
end;

procedure TNCComponent.DoOther(Event: Integer);
var
  E: TNotifyEvent;
begin
  case Event of
    nePathChange: E := FOnPathChange;
    nePatternChange: E := FOnPatternChange;
    neFind: E := FOnFind;
    neReplace: E := FOnReplace;
    neExecute: E := FOnExecute;
    neDrawCell: E := FOnDrawCell;
  else
    E := nil;
  end;
  if Assigned(E) then
    E(Self);
end;

{ TNPComponent }

destructor TNPComponent.Destroy;
begin
  npg_forget(Self);
  inherited Destroy;
end;

function TNPComponent.NPEvent(Event: Integer; Key: Pointer): Integer;
begin
  Result := 1;
end;

{ TNCSub }

constructor TNCSub.Create(AOwner: TNCComponent; const APrefix: string);
begin
  inherited Create;
  FOwner := AOwner;
  FPrefix := APrefix;
end;

{ TControl }

const
  { gxpgui.h's NPG_P_ }
  cpAlign = 7;
  cpAnchors = 8;
  cpCursor = 9;
  cpTabStop = 11;
  cpFocused = 12;
  cpCanFocus = 13;
  cpFront = 14;
  cpUpdate = 15;

destructor TControl.Destroy;
begin
  FMargins.Free;
  FMargins := nil;
  FConstraints.Free;
  FConstraints := nil;
  FFont.Free;
  FFont := nil;
  inherited Destroy;
end;

function TControl.GetInt(Index: Integer): Integer;
begin
  Result := npg_ctl_get(GetHandle, Index);
end;

procedure TControl.SetInt(Index: Integer; Value: Integer);
begin
  npg_ctl_set(GetHandle, Index, Value);
end;

function TControl.GetParent: TWinControl;
begin
  Result := TWinControl(npg_ctl_parent(GetHandle));
end;

procedure TControl.SetParent(Value: TWinControl);
var
  P: Pointer;
begin
  P := nil;
  if Value <> nil then
    P := Value.GetHandle;
  if (npg_ctl_set_parent(GetHandle, P) = 0) and (Value <> nil) then
    raise ENCError.CreateFmt('%s: %s cannot be its Parent', [ClassName, Value.ClassName]);
end;

function TControl.HasParent: Boolean;
begin
  Result := GetParent <> nil;
end;

function TControl.GetParentComponent: TComponent;
begin
  Result := GetParent;
end;

function TControl.GetAlign: TAlign;
begin
  Result := TAlign(GetInt(cpAlign));
end;

procedure TControl.SetAlign(Value: TAlign);
begin
  SetInt(cpAlign, Ord(Value));
end;

function TControl.GetAnchors: TAnchors;
var
  K: TAnchorKind;
  N: Integer;
begin
  N := GetInt(cpAnchors);
  Result := [];
  for K := akLeft to akBottom do
    if N and (1 shl Ord(K)) <> 0 then
      Include(Result, K);
end;

procedure TControl.SetAnchors(Value: TAnchors);
var
  K: TAnchorKind;
  N: Integer;
begin
  N := 0;
  for K := akLeft to akBottom do
    if K in Value then
      N := N or (1 shl Ord(K));
  SetInt(cpAnchors, N);
end;

function TControl.GetCursor: TCursor;
begin
  Result := GetInt(cpCursor);
end;

procedure TControl.SetCursor(Value: TCursor);
begin
  SetInt(cpCursor, Value);
end;

function TControl.GetHint: string;
begin
  Result := '';
  npg_ctl_member(GetHandle, 'Hint', 0, nil, @Result);
end;

procedure TControl.SetHint(const Value: string);
var
  S: string;
begin
  S := Value;
  npg_ctl_member(GetHandle, 'Hint', 1, nil, @S);
end;

function TControl.GetColor: TColor;
var
  N: Integer;
begin
  N := clWindow;
  npg_ctl_member(GetHandle, 'Color', 0, @N, nil);
  if N < 0 then                             { (Windows's number of a system colour) }
    N := Integer($FF000000 or (LongWord(N) and $FF));
  Result := TColor(N);
end;

procedure TControl.SetColor(Value: TColor);
var
  N: Integer;
begin
  N := Integer(Value);
  npg_ctl_member(GetHandle, 'Color', 1, @N, nil);
end;

const
{ np-table }
  NPNames: array[0..120] of string = (
    'Alignment', 'Layout', 'AutoSize', 'WordWrap', 'Transparent', 'ShowAccelChar', 'Default', 'Cancel', 'ImageIndex',
    'Caption', 'VerticalAlignment', 'ShowCaption', 'BevelOuter', 'BevelInner', 'BevelWidth', 'BorderWidth',
    'BorderStyle', 'ParentBackground', 'FullRepaint', 'Kind', 'Margin', 'Spacing', 'NumGlyphs', 'Down', 'GroupIndex',
    'AllowAllUp', 'Flat', 'AutoSelect', 'CharCase', 'NumbersOnly', 'HideSelection', 'ScrollBars', 'WantReturns',
    'WantTabs', 'Style', 'Sorted', 'ExtendedSelect', 'Columns', 'TopIndex', 'ItemHeight', 'AutoComplete',
    'DropDownCount', 'MaxLength', 'DroppedDown', 'AutoDropDown', 'TextHint', 'Step', 'Orientation', 'Smooth',
    'State', 'Frequency', 'LineSize', 'PageSize', 'TickMarks', 'TickStyle', 'SelStart', 'SelEnd', 'TabVisible',
    'MultiLine', 'HotTrack', 'TabHeight', 'TabWidth', 'TabPosition', 'Min', 'Max', 'Position', 'Increment', 'Wrap',
    'Thousands', 'ArrowKeys', 'AlignButton', 'Grouped', 'ShowCaptions', 'ButtonWidth', 'ButtonHeight', 'List',
    'Wrapable', 'EdgeBorders', 'MinDate', 'MaxDate', 'EndDate', 'MultiSelect', 'ShowToday', 'ShowTodayCircle',
    'WeekNumbers', 'FirstDayOfWeek', 'Format', 'ShowCheckbox', 'Checked', 'DateMode', 'ReadOnly', 'GridLineWidth',
    'Center', 'Proportional', 'IncrementalDisplay', 'Beveled', 'MinSize', 'AutoSnap', 'ResizeStyle', 'Shape',
    'Pen.Style', 'Brush.Style', 'FixedColor', 'AlphaBlend', 'AlphaBlendValue', 'TransparentColor', 'Scaled',
    'BorderIcons', 'AlignWithMargins', 'BiDiMode', 'DoubleBuffered', 'DragCursor', 'DragKind', 'DragMode',
    'HelpContext', 'HelpKeyword', 'HelpType', 'ParentBiDiMode', 'ParentDoubleBuffered', 'ParentShowHint', 'ShowHint');
{ np-table end }

function TControl.NPInt(Index: Integer): Integer;
begin
  Result := 0;
  npg_ctl_member(GetHandle, NPNames[Index], 0, @Result, nil);
end;

procedure TControl.NPSetInt(Index: Integer; Value: Integer);
begin
  npg_ctl_member(GetHandle, NPNames[Index], 1, @Value, nil);
end;

function TControl.NPBool(Index: Integer): Boolean;
begin
  Result := NPInt(Index) <> 0;
end;

procedure TControl.NPSetBool(Index: Integer; Value: Boolean);
begin
  NPSetInt(Index, Ord(Value));
end;

function TControl.NPStr(Index: Integer): string;
begin
  Result := '';
  npg_ctl_member(GetHandle, NPNames[Index], 0, nil, @Result);
end;

procedure TControl.NPSetStr(Index: Integer; const Value: string);
var
  S: string;
begin
  S := Value;
  npg_ctl_member(GetHandle, NPNames[Index], 1, nil, @S);
end;

{ AESXCL's words: left, center, right }
function TControl.NPAlignment: TAlignment;
begin
  case NPInt(nmAlignment) of
    1: Result := taCenter;
    2: Result := taRightJustify;
  else
    Result := taLeftJustify;
  end;
end;

procedure TControl.NPSetAlignment(Value: TAlignment);
begin
  case Value of
    taCenter: NPSetInt(nmAlignment, 1);
    taRightJustify: NPSetInt(nmAlignment, 2);
  else
    NPSetInt(nmAlignment, 0);
  end;
end;

procedure TControl.NPLink(const AWord: string; Value: TNCComponent);
begin
  if Value <> nil then
    npg_link(GetHandle, AWord, Value.NPHandle)
  else
    npg_link(GetHandle, AWord, nil);
end;

function TControl.GetFlag(const AName: string): Boolean;
var
  N: Integer;
begin
  N := 0;
  npg_ctl_member(GetHandle, AName, 0, @N, nil);
  Result := N <> 0;
end;

function TControl.GetParentFont: Boolean;
begin
  Result := GetFlag('ParentFont');
end;

procedure TControl.SetFlag(const AName: string; Value: Boolean);
var
  N: Integer;
begin
  N := Ord(Value);
  npg_ctl_member(GetHandle, AName, 1, @N, nil);
end;

procedure TControl.SetParentFont(Value: Boolean);
begin
  SetFlag('ParentFont', Value);
end;

function TControl.GetParentColor: Boolean;
begin
  Result := GetFlag('ParentColor');
end;

procedure TControl.SetParentColor(Value: Boolean);
begin
  SetFlag('ParentColor', Value);
end;

{ its font as it is now (its Parent's, until it has its own); a change of it is the control's }
function TControl.GetFont: TFont;
var
  S: string;
  N: Integer;
  St: TFontStyles;
begin
  if FFont = nil then
    FFont := TFont.Create;
  FFontTold := True;
  FFont.OnChange := nil;
  S := '';
  if npg_ctl_member(GetHandle, 'Font.Name', 0, nil, @S) <> 0 then
    FFont.Name := S;
  N := FFont.Size;
  npg_ctl_member(GetHandle, 'Font.Size', 0, @N, nil);
  FFont.Size := N;
  N := Integer(FFont.Color);
  npg_ctl_member(GetHandle, 'Font.Color', 0, @N, nil);
  FFont.Color := TColor(N);
  St := [];
  if GetFlag('Font.Bold') then Include(St, fsBold);
  if GetFlag('Font.Italic') then Include(St, fsItalic);
  if GetFlag('Font.Underline') then Include(St, fsUnderline);
  if GetFlag('Font.StrikeOut') then Include(St, fsStrikeOut);
  FFont.Style := St;
  FFont.OnChange := FontChanged;
  FFontTold := False;
  Result := FFont;
end;

procedure TControl.SetFont(Value: TFont);
begin
  GetFont.Assign(Value);
end;

procedure TControl.FontChanged(Sender: TObject);
var
  S, Was: string;
  N, Old: Integer;

  procedure Style(const AName: string; AOn: Boolean);
  begin
    if GetFlag(AName) <> AOn then
    begin
      N := Ord(AOn);
      npg_ctl_member(GetHandle, AName, 1, @N, nil);
    end;
  end;

begin
  if FFontTold then
    Exit;
  { what differs alone: each makes the font the control's own }
  S := FFont.Name;
  Was := '';
  npg_ctl_member(GetHandle, 'Font.Name', 0, nil, @Was);
  if (S <> Was) and (S <> 'default') then
    npg_ctl_member(GetHandle, 'Font.Name', 1, nil, @S);
  N := FFont.Size;
  Old := N;
  npg_ctl_member(GetHandle, 'Font.Size', 0, @Old, nil);
  if (N <> Old) and (N > 0) then
    npg_ctl_member(GetHandle, 'Font.Size', 1, @N, nil);
  N := Integer(FFont.Color);
  Old := N;
  npg_ctl_member(GetHandle, 'Font.Color', 0, @Old, nil);
  if N <> Old then
    npg_ctl_member(GetHandle, 'Font.Color', 1, @N, nil);
  Style('Font.Bold', fsBold in FFont.Style);
  Style('Font.Italic', fsItalic in FFont.Style);
  Style('Font.Underline', fsUnderline in FFont.Style);
  Style('Font.StrikeOut', fsStrikeOut in FFont.Style);
end;

function TControl.GetBoundsRect: TRect;
begin
  Result := Bounds(Left, Top, Width, Height);
end;

procedure TControl.SetBoundsRect(const Value: TRect);
begin
  SetBounds(Value.Left, Value.Top, Value.Right - Value.Left, Value.Bottom - Value.Top);
end;

function TControl.GetClientRect: TRect;
begin
  Result := Rect(0, 0, ClientWidth, ClientHeight);
end;

procedure TControl.SetBounds(ALeft, ATop, AWidth, AHeight: Integer);
begin
  npg_ctl_bounds(GetHandle, ALeft, ATop, AWidth, AHeight);
end;

function TControl.NPHandle: Pointer;
begin
  Result := GetHandle;
end;

function npg_popup_of(C: Pointer): Pointer; external;

{ one a form's file gave it is known to the control alone }
function TControl.GetPopupMenu: TNCComponent;
begin
  if FPopupMenu = nil then
    Result := TNCComponent(npg_popup_of(GetHandle))
  else
    Result := FPopupMenu;
end;

procedure TControl.SetPopupMenu(Value: TNCComponent);
begin
  if FPopupMenu <> nil then
    FPopupMenu.RemoveFreeNotification(Self);
  FPopupMenu := Value;
  if Value <> nil then
  begin
    Value.FreeNotification(Self);
    npg_link(GetHandle, 'PopupMenu', Value.NPHandle);
  end
  else
    npg_link(GetHandle, 'PopupMenu', nil);
end;

procedure TControl.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if (Operation = opRemove) and (AComponent = FPopupMenu) then
  begin
    FPopupMenu := nil;
    if not (csDestroying in ComponentState) then
      npg_link(GetHandle, 'PopupMenu', nil);
  end;
end;

procedure npg_origin(C: Pointer; var X, Y: Integer); external;
procedure npg_mouse_at(var X, Y: Integer); external;

function TControl.ClientOrigin: TPoint;
begin
  npg_origin(GetHandle, Result.X, Result.Y);
end;

function TControl.ClientToScreen(const Point: TPoint): TPoint;
var
  P: TPoint;
begin
  P := ClientOrigin;
  Result.X := P.X + Point.X;
  Result.Y := P.Y + Point.Y;
end;

function TControl.ScreenToClient(const Point: TPoint): TPoint;
var
  P: TPoint;
begin
  P := ClientOrigin;
  Result.X := Point.X - P.X;
  Result.Y := Point.Y - P.Y;
end;

function TMouse.GetCursorPos: TPoint;
begin
  npg_mouse_at(Result.X, Result.Y);
end;

procedure TControl.BringToFront;
begin
  SetInt(cpFront, 1);
end;

procedure TControl.SendToBack;
begin
  SetInt(cpFront, 0);
end;

procedure TControl.Show;
begin
  SetVisible(True);
end;

procedure TControl.Hide;
begin
  SetVisible(False);
end;

procedure TControl.Resize;
begin
  if Assigned(FOnResize) then
    FOnResize(Self);
end;

procedure TControl.DoOther(Event: Integer);
begin
  if Event = neResize then
    Resize
  else
    inherited DoOther(Event);
end;

function TControl.GetEnabled: Boolean;
begin
  Result := GetFlag('Enabled');
end;

procedure TControl.SetEnabled(Value: Boolean);
begin
  SetFlag('Enabled', Value);
end;

function TControl.GetVisible: Boolean;
begin
  Result := GetFlag('Visible');
end;

procedure TControl.SetVisible(Value: Boolean);
begin
  SetFlag('Visible', Value);
end;

function TControl.GetHandle: Pointer;
begin
  Result := npg_bind_control(NCBind);
end;

function TControl.GetNPKind: Integer;
begin
  Result := npg_bind_kind(NCBind);
end;

procedure TControl.SetFocus;
begin
  npg_focus(nil, GetHandle);
end;

procedure TControl.Invalidate;
begin
  npg_invalidate(NCBind);
end;

procedure TControl.Repaint;
begin
  npg_invalidate(NCBind);
end;

procedure TControl.Refresh;
begin
  npg_invalidate(NCBind);
end;

procedure TControl.Update;
begin
end;

{ TWinControl }

destructor TWinControl.Destroy;
begin
  FBrush.Free;
  FBrush := nil;
  { (a form's own go as its components, those that are not at its end) }
  if (FBind <> nil) and (npg_ctl_going(npg_bind_control(FBind)) = 0) then
    DestroyControls;
  inherited Destroy;
end;

function TWinControl.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
var
  P: ^SmallInt;
  W: Word;
  MB, MS, MX, MY: Integer;
begin
  if (Key = nil) or (Event <> neKeyDown) and (Event <> neKeyUp) then
    Exit(inherited NPEvent(Event, Key));
  P := Key;
  W := Word(P^);
  npg_mouse(FBind, MB, MS, MX, MY);
  if Event = neKeyDown then
    KeyDown(W, NPShiftState(MS))
  else
    KeyUp(W, NPShiftState(MS));
  P^ := SmallInt(W);
  Result := 1;
end;

procedure TWinControl.KeyDown(var Key: Word; Shift: TShiftState);
begin
  if Assigned(FOnKeyDown) then
    FOnKeyDown(Self, Key, Shift);
end;

procedure TWinControl.KeyUp(var Key: Word; Shift: TShiftState);
begin
  if Assigned(FOnKeyUp) then
    FOnKeyUp(Self, Key, Shift);
end;

procedure TWinControl.DestroyControls;
var
  C: TObject;
begin
  repeat
    C := TObject(npg_ctl_child(GetHandle, 0));
    C.Free;
  until C = nil;
end;

function TWinControl.GetControl(Index: Integer): TControl;
begin
  Result := TControl(npg_ctl_child(GetHandle, Index));
  if Result = nil then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
end;

function TWinControl.GetControlCount: Integer;
begin
  Result := npg_ctl_count(GetHandle);
end;

function TWinControl.GetTabStop: Boolean;
begin
  Result := GetInt(cpTabStop) <> 0;
end;

procedure TWinControl.SetTabStop(Value: Boolean);
begin
  SetInt(cpTabStop, Ord(Value));
end;

function TWinControl.Focused: Boolean;
begin
  Result := GetInt(cpFocused) <> 0;
end;

function TWinControl.CanFocus: Boolean;
begin
  Result := GetInt(cpCanFocus) <> 0;
end;

function TWinControl.ContainsControl(Control: TControl): Boolean;
begin
  while (Control <> nil) and (Control <> Self) do
    Control := Control.Parent;
  Result := Control <> nil;
end;

procedure TWinControl.DisableAlign;
begin
  SetInt(cpUpdate, 1);
end;

procedure TWinControl.EnableAlign;
begin
  SetInt(cpUpdate, 0);
end;

{ TNCItems }

constructor TNCItems.Create(AOwner: TNCComponent);
begin
  inherited Create;
  FOwner := AOwner;
end;

function TNCItems.Ctl: Pointer;
begin
  Result := npg_bind_control(FOwner.NCBind);
end;

function TNCItems.Kind: Integer;
begin
  Result := npg_bind_kind(FOwner.NCBind);
end;

function TNCItems.Get(Index: Integer): string;
begin
  if (Index < 0) or (Index >= GetCount) then
    Error('List index out of bounds (%d)', Index);
  Result := npg_item(Ctl, Kind, Index);
end;

function TNCItems.GetCount: Integer;
begin
  if Ctl = nil then
    Result := 0
  else
    Result := npg_count(Ctl, Kind);
end;

procedure TNCItems.Put(Index: Integer; const S: string);
begin
  if (Index < 0) or (Index >= GetCount) then
    Error('List index out of bounds (%d)', Index);
  npg_set_item(Ctl, Kind, Index, S);
end;

procedure TNCItems.Clear;
begin
  if Ctl <> nil then
    npg_clear(Ctl, Kind);
end;

procedure TNCItems.Delete(Index: Integer);
begin
  if (Index < 0) or (Index >= GetCount) then
    Error('List index out of bounds (%d)', Index);
  npg_delete(Ctl, Kind, Index);
end;

procedure TNCItems.Insert(Index: Integer; const S: string);
begin
  if (Index < 0) or (Index > GetCount) then
    Error('List index out of bounds (%d)', Index);
  if Ctl <> nil then
    npg_insert(Ctl, Kind, Index, S);
end;

{$I nccontrols_imp.inc}

{ TMargins }

constructor TMargins.Create(AControl: TControl; const AWord: string);
begin
  inherited Create;
  FControl := AControl;
  FWord := AWord;
end;

function TMargins.GetSide(Index: Integer): Integer;
const
  Sides: array[0..3] of string = ('.Left', '.Top', '.Right', '.Bottom');
begin
  Result := 0;
  npg_ctl_member(FControl.GetHandle, FWord + Sides[Index], 0, @Result, nil);
end;

procedure TMargins.SetSide(Index, Value: Integer);
const
  Sides: array[0..3] of string = ('.Left', '.Top', '.Right', '.Bottom');
begin
  npg_ctl_member(FControl.GetHandle, FWord + Sides[Index], 1, @Value, nil);
end;

procedure TMargins.SetBounds(ALeft, ATop, ARight, ABottom: Integer);
begin
  Left := ALeft;
  Top := ATop;
  Right := ARight;
  Bottom := ABottom;
end;

procedure TMargins.Assign(Source: TPersistent);
begin
  if Source is TMargins then
    SetBounds(TMargins(Source).Left, TMargins(Source).Top, TMargins(Source).Right, TMargins(Source).Bottom)
  else
    inherited Assign(Source);
end;

procedure ax_begin_drag(C: Pointer; Threshold: Integer); cdecl; external;
procedure ax_end_drag(Drop: Integer); cdecl; external;
function ax_dragging(C: Pointer): Integer; cdecl; external;

type
  TInt7 = array[0..6] of LongInt;
  PInt7 = ^TInt7;
  { gxpgui.c's NpgDrag }
  TNPDrag = record
    What, X, Y, Answer: LongInt;
    Target: Pointer;
  end;
  PNPDrag = ^TNPDrag;

var
  { the control that is dragged, and what goes for it (itself, or OnStartDrag's object) }
  DragOne: TControl;
  DragSource: TObject;

procedure CancelDrag;
begin
  ax_end_drag(0);
end;

function IsDragObject(Sender: TObject): Boolean;
begin
  Result := Sender is TDragObject;
end;

constructor TDragControlObject.Create(AControl: TControl);
begin
  inherited Create;
  FControl := AControl;
end;

constructor TMouse.Create;
begin
  inherited Create;
  FDragImmediate := True;
  FDragThreshold := 5;
end;

constructor TSizeConstraints.Create(Control: TControl);
begin
  inherited Create;
  FControl := Control;
end;

const
  Limits: array[0..3] of string = ('Constraints.MaxHeight', 'Constraints.MaxWidth', 'Constraints.MinHeight', 'Constraints.MinWidth');

function TSizeConstraints.GetSize(Index: Integer): TConstraintSize;
var
  N: Integer;
begin
  N := 0;
  npg_ctl_member(FControl.GetHandle, Limits[Index], 0, @N, nil);
  Result := N;
end;

procedure TSizeConstraints.SetSize(Index: Integer; Value: TConstraintSize);
var
  N, M: Integer;
begin
  N := Value;
  if N = GetSize(Index) then
    Exit;
  { the least size is not above the greatest }
  M := GetSize(Index xor 2);
  if (N > 0) and (M > 0) and ((Index < 2) = (N < M)) then
    npg_ctl_member(FControl.GetHandle, Limits[Index xor 2], 1, @N, nil);
  npg_ctl_member(FControl.GetHandle, Limits[Index], 1, @N, nil);
  if Assigned(FOnChange) then
    FOnChange(Self);
end;

procedure TSizeConstraints.Assign(Source: TPersistent);
begin
  if Source is TSizeConstraints then
  begin
    MinHeight := TSizeConstraints(Source).MinHeight;
    MinWidth := TSizeConstraints(Source).MinWidth;
    MaxHeight := TSizeConstraints(Source).MaxHeight;
    MaxWidth := TSizeConstraints(Source).MaxWidth;
  end
  else
    inherited Assign(Source);
end;

function TControl.GetDragMode: TDragMode;
begin
  Result := TDragMode(NPInt(nmDragMode));
end;

procedure TControl.SetDragMode(Value: TDragMode);
begin
  NPSetInt(nmDragMode, Ord(Value));
end;

function TControl.GetDragKind: TDragKind;
begin
  Result := TDragKind(NPInt(nmDragKind));
end;

procedure TControl.SetDragKind(Value: TDragKind);
begin
  NPSetInt(nmDragKind, Ord(Value));
end;

function TControl.GetHelpType: THelpType;
begin
  Result := THelpType(NPInt(nmHelpType));
end;

procedure TControl.SetHelpType(Value: THelpType);
begin
  NPSetInt(nmHelpType, Ord(Value));
end;

function TControl.GetBiDiMode: TBiDiMode;
begin
  Result := TBiDiMode(NPInt(nmBiDiMode));
end;

procedure TControl.SetBiDiMode(Value: TBiDiMode);
begin
  NPSetInt(nmBiDiMode, Ord(Value));
end;
function TControl.GetMargins: TMargins;
begin
  if FMargins = nil then
    FMargins := TMargins.Create(Self, 'Margins');
  Result := FMargins;
end;

procedure TControl.SetMargins(Value: TMargins);
begin
  GetMargins.Assign(Value);
end;

function TControl.GetConstraints: TSizeConstraints;
begin
  if FConstraints = nil then
    FConstraints := TSizeConstraints.Create(Self);
  Result := FConstraints;
end;

procedure TControl.SetConstraints(Value: TSizeConstraints);
begin
  GetConstraints.Assign(Value);
end;

function TControl.CanResize(var NewWidth, NewHeight: Integer): Boolean;
begin
  Result := True;
  if Assigned(FOnCanResize) then
    FOnCanResize(Self, NewWidth, NewHeight, Result);
end;

procedure TControl.ConstrainedResize(var MinWidth, MinHeight, MaxWidth, MaxHeight: Integer);
begin
  if Assigned(FOnConstrainedResize) then
    FOnConstrainedResize(Self, MinWidth, MinHeight, MaxWidth, MaxHeight);
end;

procedure TControl.DoContextPopup(MousePos: TPoint; var Handled: Boolean);
begin
  if Assigned(FOnContextPopup) then
    FOnContextPopup(Self, MousePos, Handled);
end;

procedure TControl.MouseEnter;
begin
  if Assigned(FOnMouseEnter) then
    FOnMouseEnter(Self);
end;

procedure TControl.MouseLeave;
begin
  if Assigned(FOnMouseLeave) then
    FOnMouseLeave(Self);
end;

function TControl.DoMouseWheel(Shift: TShiftState; WheelDelta: Integer; MousePos: TPoint): Boolean;
begin
  Result := False;
  if Assigned(FOnMouseWheel) then
    FOnMouseWheel(Self, Shift, WheelDelta, MousePos, Result);
  if not Result then
    if WheelDelta > 0 then
      Result := DoMouseWheelUp(Shift, MousePos)
    else
      Result := DoMouseWheelDown(Shift, MousePos);
end;

function TControl.DoMouseWheelUp(Shift: TShiftState; MousePos: TPoint): Boolean;
begin
  Result := False;
  if Assigned(FOnMouseWheelUp) then
    FOnMouseWheelUp(Self, Shift, MousePos, Result);
end;

function TControl.DoMouseWheelDown(Shift: TShiftState; MousePos: TPoint): Boolean;
begin
  Result := False;
  if Assigned(FOnMouseWheelDown) then
    FOnMouseWheelDown(Self, Shift, MousePos, Result);
end;

procedure TControl.BeginDrag(Immediate: Boolean; Threshold: Integer = -1);
begin
  if Immediate then
    Threshold := 0
  else if Threshold < 0 then
    Threshold := Mouse.DragThreshold;
  ax_begin_drag(GetHandle, Threshold);
end;

procedure TControl.EndDrag(Drop: Boolean);
begin
  if DragOne = Self then
    ax_end_drag(Ord(Drop));
end;

function TControl.Dragging: Boolean;
begin
  Result := (DragOne = Self) and (ax_dragging(GetHandle) <> 0);
end;

procedure TControl.DoStartDrag(var DragObject: TDragObject);
begin
  if Assigned(FOnStartDrag) then
    FOnStartDrag(Self, DragObject);
end;

procedure TControl.DoEndDrag(Target: TObject; X, Y: Integer);
begin
  if Assigned(FOnEndDrag) then
    FOnEndDrag(Self, Target, X, Y);
end;

procedure TControl.DragOver(Source: TObject; X, Y: Integer; State: TDragState; var Accept: Boolean);
begin
  Accept := False;
  if Assigned(FOnDragOver) then
  begin
    Accept := True;
    FOnDragOver(Self, Source, X, Y, State, Accept);
  end;
end;

procedure TControl.DragDrop(Source: TObject; X, Y: Integer);
begin
  if Assigned(FOnDragDrop) then
    FOnDragDrop(Self, Source, X, Y);
end;

{ the source's, all of a drag (AX_DRAGSTART ... AX_DRAGEND) }
procedure TControl.NPDrag(Key: Pointer);
const
  States: array[1..3] of TDragState = (dsDragEnter, dsDragLeave, dsDragMove);
var
  D: PNPDrag;
  O: TDragObject;
  T: TControl;
  Accept: Boolean;
begin
  D := Key;
  if D^.What = 0 then
  begin
    O := nil;
    DragOne := Self;
    DoStartDrag(O);
    if O <> nil then
      DragSource := O
    else
      DragSource := Self;
    Exit;
  end;
  T := TControl(D^.Target);
  if DragSource is TDragObject then
  begin
    TDragObject(DragSource).FDragTarget := T;
    TDragObject(DragSource).FDragPos := Mouse.CursorPos;
  end;
  case D^.What of
    1..3:
      begin
        Accept := False;
        T.DragOver(DragSource, D^.X, D^.Y, States[D^.What], Accept);
        D^.Answer := Ord(Accept);
      end;
    4: T.DragDrop(DragSource, D^.X, D^.Y);
    5:
      begin
        DragOne := nil;
        DragSource := nil;
        DoEndDrag(T, D^.X, D^.Y);
      end;
  end;
end;

function TControl.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
var
  Q: PInt7;
  Done: Boolean;
begin
  Result := 1;
  Q := Key;
  case Event of
    neConstrain:
      begin
        Q^[6] := Ord(CanResize(Q^[0], Q^[1]));
        if Q^[6] <> 0 then
          ConstrainedResize(Q^[2], Q^[3], Q^[4], Q^[5]);
      end;
    neContext:
      begin
        Done := False;
        DoContextPopup(Point(Q^[0], Q^[1]), Done);
        Q^[2] := Ord(Done);
      end;
    neDrag: NPDrag(Key);
    neMouseEnter: MouseEnter;
    neMouseLeave: MouseLeave;
    neWheel:
      if Q <> nil then
        { three lines a notch }
        Q^[4] := Ord(DoMouseWheel(NPShiftState(Q^[3]), -Q^[0] * 40, Mouse.CursorPos));
  else
    Result := inherited NPEvent(Event, Key);
  end;
end;

procedure ax_images_size(C: Pointer; var W, H: Integer); cdecl; external;
procedure ax_set_image_size(C: Pointer; W, H: Integer); cdecl; external;
procedure ax_images_move(C: Pointer; From, Dest: Integer); cdecl; external;
function npc_images_put(C, Canvas, Mask: Pointer; Color, At: Integer): Integer; external;
function npc_images_get(C: Pointer; I: Integer; Canvas: Pointer): Integer; external;

{ its canvas; nil none }
function CanvasOf(B: TBitmap): Pointer;
begin
  if B = nil then
    Result := nil
  else
    Result := B.Canvas.Handle;
end;

function ListPut(L: TImageList; Image, Mask: TBitmap; Color, At: Integer): Integer;
begin
  Result := -1;
  if Image = nil then
    Exit;
  Result := npc_images_put(L.NPHandle, Image.Canvas.Handle, CanvasOf(Mask), Color, At);
end;

function TImageList.Add(const AFileName: string): Integer;
begin
  Result := inherited Add(AFileName);
end;

function TImageList.Add(Image, Mask: TBitmap): Integer;
begin
  Result := ListPut(Self, Image, Mask, -1, -1);
end;

function TImageList.AddMasked(Image: TBitmap; MaskColor: TColor): Integer;
begin
  Result := ListPut(Self, Image, nil, MaskColor, -1);
end;

function TImageList.AddIcon(Image: TIcon): Integer;
begin
  Result := ListPut(Self, Image, nil, -1, -1);
end;

procedure TImageList.AddImages(Value: TCustomImageList);
var
  B: TBitmap;
  I: Integer;
begin
  if Value = nil then
    Exit;
  B := TBitmap.Create;
  try
    for I := 0 to Value.Count - 1 do
      if TImageList(Value).GetBitmap(I, B) then
        Add(B, nil);
  finally
    B.Free;
  end;
end;

procedure TImageList.Insert(Index: Integer; Image, Mask: TBitmap);
begin
  if (Index < 0) or (Index > Count) then
    raise EArgumentOutOfRangeException.Create('Invalid ImageList Index');
  ListPut(Self, Image, Mask, -1, Index);
end;

procedure TImageList.InsertMasked(Index: Integer; Image: TBitmap; MaskColor: TColor);
begin
  if (Index < 0) or (Index > Count) then
    raise EArgumentOutOfRangeException.Create('Invalid ImageList Index');
  ListPut(Self, Image, nil, MaskColor, Index);
end;

procedure TImageList.Replace(Index: Integer; Image, Mask: TBitmap);
begin
  Insert(Index, Image, Mask);
  Delete(Index + 1);
end;

procedure TImageList.ReplaceMasked(Index: Integer; NewImage: TBitmap; MaskColor: TColor);
begin
  InsertMasked(Index, NewImage, MaskColor);
  Delete(Index + 1);
end;

procedure TImageList.Move(CurIndex, NewIndex: Integer);
begin
  ax_images_move(NPHandle, CurIndex, NewIndex);
end;

function TImageList.GetBitmap(Index: Integer; Image: TBitmap): Boolean;
begin
  Result := (Image <> nil) and (Index >= 0) and (Index < Count);
  if not Result then
    Exit;
  Image.SetSize(Width, Height);
  Result := npc_images_get(NPHandle, Index, Image.Canvas.Handle) <> 0;
end;

procedure TImageList.Draw(Canvas: TCanvas; X, Y, Index: Integer; Enabled: Boolean);
var
  B: TBitmap;
begin
  B := TBitmap.Create;
  try
    if GetBitmap(Index, B) then
      Canvas.Draw(X, Y, B);
  finally
    B.Free;
  end;
end;

function TImageList.GetSize(Index: Integer): Integer;
var
  W, H: Integer;
begin
  ax_images_size(NPHandle, W, H);
  if Index = 0 then
    Result := W
  else
    Result := H;
end;

procedure TImageList.SetSize(Index, Value: Integer);
var
  W, H: Integer;
begin
  ax_images_size(NPHandle, W, H);
  if (Value < 1) or ((Index = 0) and (Value = W)) or ((Index = 1) and (Value = H)) then
    Exit;
  Clear;
  if Index = 0 then
    W := Value
  else
    H := Value;
  ax_set_image_size(NPHandle, W, H);
end;

function TImageList.GetMasked: Boolean;
begin
  Result := not FNotMasked;
end;

procedure TImageList.SetMasked(Value: Boolean);
begin
  FNotMasked := not Value;
end;

function TImageList.GetBkColor: TColor;
begin
  if FBkSet then
    Result := FBkColor
  else
    Result := clNone;
end;

procedure TImageList.SetBkColor(Value: TColor);
begin
  FBkColor := Value;
  FBkSet := True;
end;

function TWinControl.GetShowing: Boolean;
var
  C: TControl;
begin
  C := Self;
  while (C <> nil) and C.Visible do
  begin
    if C.Parent = nil then
      Exit(Pointer(C) = npg_ctl_form(NPHandle));
    C := C.Parent;
  end;
  Result := False;
end;

function TWinControl.GetBrush: TBrush;
begin
  if FBrush = nil then
  begin
    FBrush := TBrush.Create;
    FBrush.Color := Color;
    FBrush.OnChange := BrushChanged;
  end;
  Result := FBrush;
end;

procedure TWinControl.SetBrush(Value: TBrush);
begin
  GetBrush.Assign(Value);
end;

procedure TWinControl.BrushChanged(Sender: TObject);
begin
  Color := FBrush.Color;
end;

function TWinControl.GetPadding: TPadding;
begin
  if FPadding = nil then
    FPadding := TPadding.Create(Self, 'Padding');
  Result := FPadding;
end;

procedure TWinControl.SetPadding(Value: TPadding);
begin
  GetPadding.Assign(Value);
end;

procedure ax_set_thousands_separator(C: Integer); cdecl; external;

initialization
  ax_set_thousands_separator(Ord(ThousandSeparator));
  Mouse := TMouse.Create;
  NPHintBars := TList.Create;

finalization
  NPHintBars.Free;
  NPHintBars := nil;
  Mouse.Free;
  Mouse := nil;
end.
