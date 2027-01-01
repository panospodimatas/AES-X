unit Forms;
{ gxPascal's Forms: TForm, TApplication and Application, on AESXCL's forms.

  A form's class is the one its unit's $R of an .xfm names (object Login: TLogin); the
  compiler binds the .xfm to it: as the form is made, AESXCL makes it from the .xfm,
  each component of it (control, menu item, timer, dialog ...) an object of its class
  (TButton, TEdit, TOpenDialog ...) in the field of its name, and each OnXxx = Method
  the object's event. Handlers the .xfm does not name are bound by Delphi's IDE's
  names: FormCreate, FormShow, FormHide, FormClose, FormCloseQuery, FormDestroy, a
  timer's <name>Timer, a paint box's <name>Paint ...

  A program that uses Forms runs in AESXCL's loop: Application.Run shows the main
  form (the first one CreateForm made) and returns when the program ends, as Delphi's:
  its main form closed (hidden, it goes on) or Terminate; with no main form, when none
  is shown any more. A body with no Application.Run ends where it ends. An exception that leaves an event handler
  shows in a message box, and the program goes on (EAbort shows nothing).

  A form with no controls (no .xfm, or one with none) draws on itself: its Canvas
  (kept, as a paint box's, outside OnPaint), OnPaint, OnClick, OnDblClick,
  OnMouseDown/Move/Up, and the keys (OnKeyDown, OnKeyUp, OnKeyPress); its methods
  FormPaint, FormMouseDown ... are bound by their names. Width and Height are its
  client area's, as ClientWidth and ClientHeight. A form with controls draws on a
  TPaintBox; one with no .xfm may do both, its controls made by the program (each its
  Parent := the form), over what it draws. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Types, Graphics, Controls, Menus, ActnList, UITypes;

const
  { UITypes' values }
  caNone = UITypes.caNone;
  caHide = UITypes.caHide;
  caFree = UITypes.caFree;
  caMinimize = UITypes.caMinimize;
  wsNormal = UITypes.wsNormal;
  wsMinimized = UITypes.wsMinimized;
  wsMaximized = UITypes.wsMaximized;

type
  TCloseAction = UITypes.TCloseAction;
  { an MDI form's children are its MDIChildren: shown as they are made, in its window; the form of the .xfm says so
    (FormStyle), or the program before the form shows }
  TFormStyle = (fsNormal, fsMDIChild, fsMDIForm, fsStayOnTop);
  TWindowState = UITypes.TWindowState;
  TTileMode = (tbHorizontal, tbVertical);
  TCloseEvent = procedure(Sender: TObject; var Action: TCloseAction) of object;
  TCloseQueryEvent = procedure(Sender: TObject; var CanClose: Boolean) of object;
  TExceptionEvent = procedure(Sender: TObject; E: Exception) of object;

  TPosition = (poDesigned, poDefault, poDefaultPosOnly, poDefaultSizeOnly, poScreenCenter, poDesktopCenter,
    poMainFormCenter, poOwnerFormCenter);
  TFormBorderStyle = Controls.TFormBorderStyle;
  TBorderStyle = Controls.TBorderStyle;
  TIdleEvent = procedure(Sender: TObject; var Done: Boolean) of object;

  TBorderIcon = (biSystemMenu, biMinimize, biMaximize, biHelp);
  TBorderIcons = set of TBorderIcon;
  { Msg.CharCode: the key (VK_); Handled: nothing else has it }
  TShortCutEvent = procedure(var Msg: TWMKey; var Handled: Boolean) of object;

  { a scroll box's or a form's bar: there while it is needed (Visible False: never); Position 0 is the top }
  TControlScrollBar = class(TPersistent)
  private
    FControl: TWinControl;
    FKind: TScrollBarKind;
    function GetN(Index: Integer): Integer;
    procedure SetN(Index, Value: Integer);
    function GetVisible: Boolean;
    procedure SetVisible(Value: Boolean);
  public
    constructor Create(AControl: TWinControl; AKind: TScrollBarKind);
    procedure Assign(Source: TPersistent); override;
    { it is there now }
    function IsScrollBarVisible: Boolean;
    property Kind: TScrollBarKind read FKind;
    property Position: Integer index 0 read GetN write SetN;
    { how far there is to see: as far as the controls go, at least }
    property Range: Integer index 1 read GetN write SetN;
    { an arrow's step }
    property Increment: Integer index 2 read GetN write SetN;
    property Visible: Boolean read GetVisible write SetVisible;
  end;

  TForm = class;
  TCustomForm = TForm;
  TFormClass = class of TForm;
  { a form's, a frame's, a data module's }
  TFormBinder = procedure(AForm: TComponent);

  TForm = class(TWinControl)
  private
    FWindow: Pointer;
    FLayout: Pointer;
    FMenuBar: Pointer;
    FNF: Pointer;
    FDefs: Pointer;
    FCaption: string;
    FModalResult: TModalResult;
    FModal: Boolean;
    FInModal: Boolean;
    FShown: Boolean;
    FEnabled: Boolean;
    FOnCreate: TNotifyEvent;
    FOnDestroy: TNotifyEvent;
    FOnShow: TNotifyEvent;
    FOnHide: TNotifyEvent;
    FOnClose: TCloseEvent;
    FOnCloseQuery: TCloseQueryEvent;
    FSurface: Pointer;
    FCanvas: TCanvas;
    FColor: TColor;
    FIcon: TIcon;
    FHelpFile: string;
    FTransparentColorValue: TColor;
    FHorz, FVert: TControlScrollBar;
    FOnActivate, FOnDeactivate: TNotifyEvent;
    FOnShortCut: TShortCutEvent;
    function GetIcon: TIcon;
    procedure SetIcon(Value: TIcon);
    function GetBorderIcons: TBorderIcons;
    procedure SetBorderIcons(Value: TBorderIcons);
    function GetBar(Index: Integer): TControlScrollBar;
    procedure SetBar(Index: Integer; Value: TControlScrollBar);
    function GetAutoScroll: Boolean;
    procedure SetAutoScroll(Value: Boolean);
    function GetKeyPreview: Boolean;
    procedure SetKeyPreview(Value: Boolean);
    procedure SetOnPaint(const Value: TNotifyEvent);
    function GetAlphaBlendValue: Byte;
    procedure SetAlphaBlendValue(Value: Byte);
    FOnLanguageChange: TNotifyEvent;
    FTileMode: TTileMode;
    FBinding: Boolean;
    procedure NPInit(Binder: TFormBinder);
    function GetFormStyle: TFormStyle;
    procedure SetFormStyle(Value: TFormStyle);
    function GetWindowState: TWindowState;
    procedure SetWindowState(Value: TWindowState);
    function GetMDIChildCount: Integer;
    function GetMDIChild(I: Integer): TForm;
    function GetActiveMDIChild: TForm;
    function GetWindowMenu: TNCComponent;
    procedure SetWindowMenu(Value: TNCComponent);
    function GetClientWidth: Integer;
    function GetClientHeight: Integer;
    procedure SetClientWidth(Value: Integer);
    procedure SetClientHeight(Value: Integer);
    procedure SetCaption(const Value: string);
    procedure SetModalResult(Value: TModalResult);
    function GetActiveControl: TWinControl;
    procedure SetActiveControl(Value: TWinControl);
    function GetMenu: TMainMenu;
    procedure SetMenu(Value: TMainMenu);
    function GetPosition: TPosition;
    procedure SetPosition(Value: TPosition);
    function GetBorderStyle: TFormBorderStyle;
    procedure SetBorderStyle(Value: TFormBorderStyle);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    function GetHandle: Pointer; override;
    function GetVisible: Boolean; override;
    procedure SetVisible(Value: Boolean); override;
    function GetEnabled: Boolean; override;
    procedure SetEnabled(Value: Boolean); override;
    function GetColor: TColor; override;
    procedure SetColor(Value: TColor); override;
    procedure DoCreate; virtual;
    procedure DoDestroy; virtual;
    procedure DoShow; virtual;
    procedure Activate; virtual;
    procedure Deactivate; virtual;
    procedure DoHide; virtual;
    procedure DoClose(var Action: TCloseAction); virtual;
  public
    procedure Paint; override;
    constructor Create(AOwner: TComponent); override;
    { without its form file }
    constructor CreateNew(AOwner: TComponent; Dummy: Integer = 0); virtual;
    destructor Destroy; override;
    procedure Show;
    procedure Hide;
    procedure Close;
    function ShowModal: Integer; virtual;
    function CloseQuery: Boolean; virtual;
    { OnShortCut, for a key }
    function IsShortCut(var Message: TWMKey): Boolean; virtual;
    { freed once the event that asks it is over }
    procedure Release;
    { an MDI form's: its children one over the other, side by side (TileMode), the minimized ones in a row, the next one
      and the one before it to the top }
    procedure Cascade;
    procedure Tile;
    procedure ArrangeIcons;
    procedure Next;
    procedure Previous;
    { what the .xfm's binder calls }
    { ALayout: the AESXCL form, ADefs: the table of its components (the compiler's glue); ANF, AMenuBar: nil }
    procedure NPSetLayout(ALayout, AMenuBar, ANF, ADefs: Pointer; const ATitle: string);
    { the component of line AIndex of the table, an object of AClass }
    function NPAdd(AClass: TNCComponentClass; AIndex: Integer; const AName: string): TNCComponent;
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
    { drawn again: OnPaint runs }
    procedure Invalidate; override;
    procedure Repaint; override;
    procedure Refresh; override;
    property Handle: Pointer read FWindow;
    { the control that has the keys, or will as the form shows }
    property ActiveControl: TWinControl read GetActiveControl write SetActiveControl;
    property Canvas: TCanvas read FCanvas;
    property ClientWidth: Integer read GetClientWidth write SetClientWidth;
    property ClientHeight: Integer read GetClientHeight write SetClientHeight;
    property Width: Integer read GetClientWidth write SetClientWidth;
    property Height: Integer read GetClientHeight write SetClientHeight;
    { Delphi's: the form's key events come first; a form that draws on itself has them all }
    property FormStyle: TFormStyle read GetFormStyle write SetFormStyle;
    property WindowState: TWindowState read GetWindowState write SetWindowState;
    property MDIChildCount: Integer read GetMDIChildCount;
    property MDIChildren[I: Integer]: TForm read GetMDIChild;
    property ActiveMDIChild: TForm read GetActiveMDIChild;
    property TileMode: TTileMode read FTileMode write FTileMode;
    { its menu bar; the first TMainMenu the program makes for it is }
    property Menu: TMainMenu read GetMenu write SetMenu;
    { where it opens, before it is shown }
    property Position: TPosition read GetPosition write SetPosition;
    property BorderStyle: TFormBorderStyle read GetBorderStyle write SetBorderStyle;
    { a menu item (TMenuItem): the list of the children goes under what it has }
    property WindowMenu: TNCComponent read GetWindowMenu write SetWindowMenu;
    property KeyPreview: Boolean read GetKeyPreview write SetKeyPreview;
    { its title's buttons, before it is shown; without biSystemMenu it has none }
    property BorderIcons: TBorderIcons read GetBorderIcons write SetBorderIcons;
    { its controls scroll when it is made too small for them }
    property AutoScroll: Boolean read GetAutoScroll write SetAutoScroll;
    property HorzScrollBar: TControlScrollBar index 0 read GetBar write SetBar;
    property VertScrollBar: TControlScrollBar index 1 read GetBar write SetBar;
    { kept: the window has the program's icon, and is not seen through }
    property Icon: TIcon read GetIcon write SetIcon;
    property HelpFile: string read FHelpFile write FHelpFile;
    property TransparentColorValue: TColor read FTransparentColorValue write FTransparentColorValue;
    property AlphaBlend: Boolean index nmAlphaBlend read NPBool write NPSetBool;
    property AlphaBlendValue: Byte read GetAlphaBlendValue write SetAlphaBlendValue;
    property TransparentColor: Boolean index nmTransparentColor read NPBool write NPSetBool;
    property Scaled: Boolean index nmScaled read NPBool write NPSetBool;
    { it is the window on top, it no longer is }
    property OnActivate: TNotifyEvent read FOnActivate write FOnActivate;
    property OnDeactivate: TNotifyEvent read FOnDeactivate write FOnDeactivate;
    property OnShortCut: TShortCutEvent read FOnShortCut write FOnShortCut;
    { it draws on its Canvas, under its controls }
    property OnPaint: TNotifyEvent read FOnPaint write SetOnPaint;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
    property OnDblClick: TNotifyEvent read FOnDblClick write FOnDblClick;
    property OnMouseDown: TMouseEvent read FOnMouseDown write FOnMouseDown;
    property OnMouseMove: TMouseMoveEvent read FOnMouseMove write FOnMouseMove;
    property OnMouseUp: TMouseEvent read FOnMouseUp write FOnMouseUp;
    property OnKeyPress: TKeyPressEvent read FOnKeyPress write FOnKeyPress;
    property Caption: string read FCaption write SetCaption;
    property ModalResult: TModalResult read FModalResult write SetModalResult;
    property OnCreate: TNotifyEvent read FOnCreate write FOnCreate;
    property OnDestroy: TNotifyEvent read FOnDestroy write FOnDestroy;
    property OnShow: TNotifyEvent read FOnShow write FOnShow;
    property OnHide: TNotifyEvent read FOnHide write FOnHide;
    property OnClose: TCloseEvent read FOnClose write FOnClose;
    property OnCloseQuery: TCloseQueryEvent read FOnCloseQuery write FOnCloseQuery;
    { A6d: the language changed (LangPacks.SetLanguage); the .xfm's words already are in it }
    property OnLanguageChange: TNotifyEvent read FOnLanguageChange write FOnLanguageChange;
  end;

  { Part of a form, with a .xfm of its own (object Frame1: TFrame1), that forms have as one control: made by the form's
    file (inline Frame11: TFrame1, whose inherited controls say what is different there) or by the program (Create,
    then Parent). Its controls are its own: two of a kind may be on a form }
  TCustomFrame = class(TWinControl)
  private
    FNF: Pointer;
    FDefs: Pointer;
    FMade: Boolean;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    class function NCWord: string; override;
    procedure NPAttach(ABind: Pointer); override;
    { what the .xfm's binder calls: see TForm }
    procedure NPSetLayout(ALayout, AMenuBar, ANF, ADefs: Pointer; const ATitle: string);
    function NPAdd(AClass: TNCComponentClass; AIndex: Integer; const AName: string): TNCComponent;
  end;
  TCustomFrameClass = class of TCustomFrame;

  TFrame = class(TCustomFrame)
  end;

  { a screen; there is one }
  TMonitor = class
  private
    function GetPart(Index: Integer): Integer;
    function GetBoundsRect: TRect;
    function GetWorkareaRect: TRect;
    function GetPrimary: Boolean;
  public
    property Left: Integer index 6 read GetPart;
    property Top: Integer index 6 read GetPart;
    property Width: Integer index 0 read GetPart;
    property Height: Integer index 1 read GetPart;
    property MonitorNum: Integer index 6 read GetPart;
    property BoundsRect: TRect read GetBoundsRect;
    property WorkareaRect: TRect read GetWorkareaRect;
    property Primary: Boolean read GetPrimary;
  end;

  TScreen = class(TComponent)
  private
    FForms: TList;
    FModules: TList;
    FShown: TList;
    FFonts: TStringList;
    FMonitor: TMonitor;
    FCursor: TCursor;
    FOnActiveFormChange: TNotifyEvent;
    FOnActiveControlChange: TNotifyEvent;
    function GetForm(Index: Integer): TForm;
    function GetFormCount: Integer;
    function GetDataModule(Index: Integer): TDataModule;
    function GetDataModuleCount: Integer;
    function GetActiveForm: TForm;
    function GetActiveControl: TWinControl;
    function GetFonts: TStrings;
    function GetPart(Index: Integer): Integer;
    function GetMonitor(Index: Integer): TMonitor;
    function GetWorkAreaRect: TRect;
    function GetDesktopRect: TRect;
    procedure SetCursor(Value: TCursor);
    function GetCursors(Index: Integer): THandle;
    procedure SetCursors(Index: Integer; Value: THandle);
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    { the form on top, of the program's; its control with the keys }
    property ActiveForm: TForm read GetActiveForm;
    property ActiveCustomForm: TForm read GetActiveForm;
    property ActiveControl: TWinControl read GetActiveControl;
    { every window's, over the controls' own, till it is crDefault: crHourGlass while the program works }
    property Cursor: TCursor read FCursor write SetCursor;
    { the program's own pointers, by the number a control's Cursor gives: Graphics' TCursorImage's Handle, on Windows any
      of LoadCursor's; 0 takes it away. One of cr...'s numbers: in its place }
    property Cursors[Index: Integer]: THandle read GetCursors write SetCursors;
    property FormCount: Integer read GetFormCount;
    property Forms[Index: Integer]: TForm read GetForm;
    property CustomFormCount: Integer read GetFormCount;
    property CustomForms[Index: Integer]: TForm read GetForm;
    property DataModuleCount: Integer read GetDataModuleCount;
    property DataModules[Index: Integer]: TDataModule read GetDataModule;
    property Fonts: TStrings read GetFonts;
    property Width: Integer index 0 read GetPart;
    property Height: Integer index 1 read GetPart;
    { without the menu bar, the task bar }
    property WorkAreaLeft: Integer index 2 read GetPart;
    property WorkAreaTop: Integer index 3 read GetPart;
    property WorkAreaWidth: Integer index 4 read GetPart;
    property WorkAreaHeight: Integer index 5 read GetPart;
    property WorkAreaRect: TRect read GetWorkAreaRect;
    property DesktopLeft: Integer index 6 read GetPart;
    property DesktopTop: Integer index 6 read GetPart;
    property DesktopWidth: Integer index 0 read GetPart;
    property DesktopHeight: Integer index 1 read GetPart;
    property DesktopRect: TRect read GetDesktopRect;
    { 96: a form's measures are }
    property PixelsPerInch: Integer index 7 read GetPart;
    property MonitorCount: Integer index 8 read GetPart;
    property Monitors[Index: Integer]: TMonitor read GetMonitor;
    property PrimaryMonitor: TMonitor read FMonitor;
    property OnActiveFormChange: TNotifyEvent read FOnActiveFormChange write FOnActiveFormChange;
    property OnActiveControlChange: TNotifyEvent read FOnActiveControlChange write FOnActiveControlChange;
  end;

  { AppEvnts' TApplicationEvents }
  TNPAppEvents = class(TComponent)
  private
    FOnException: TExceptionEvent;
    FOnIdle: TIdleEvent;
    FOnHint: TNotifyEvent;
    FOnActivate: TNotifyEvent;
    FOnDeactivate: TNotifyEvent;
    FOnMinimize: TNotifyEvent;
    FOnRestore: TNotifyEvent;
    FOnActionExecute: TActionEvent;
    FOnActionUpdate: TActionEvent;
  protected
    procedure NPFirst;
    procedure NPCancel;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    property OnActionExecute: TActionEvent read FOnActionExecute write FOnActionExecute;
    property OnActionUpdate: TActionEvent read FOnActionUpdate write FOnActionUpdate;
    property OnActivate: TNotifyEvent read FOnActivate write FOnActivate;
    property OnDeactivate: TNotifyEvent read FOnDeactivate write FOnDeactivate;
    property OnException: TExceptionEvent read FOnException write FOnException;
    property OnHint: TNotifyEvent read FOnHint write FOnHint;
    property OnIdle: TIdleEvent read FOnIdle write FOnIdle;
    property OnMinimize: TNotifyEvent read FOnMinimize write FOnMinimize;
    property OnRestore: TNotifyEvent read FOnRestore write FOnRestore;
  end;

  TApplication = class(TComponent)
  private
    FHint: string;
    FHelpFile: string;
    FIcon: TIcon;
    FHintColor: TColor;
    FHintShortPause: Integer;
    function GetIcon: TIcon;
    procedure SetIcon(Value: TIcon);
    function GetHintPause: Integer;
    procedure SetHintPause(Value: Integer);
    function GetHintHidePause: Integer;
    procedure SetHintHidePause(Value: Integer);
    function GetShowHint: Boolean;
    procedure SetShowHint(Value: Boolean);
    FActive: Boolean;
    FMinimized: Boolean;
    FShowMainForm: Boolean;
    FEvents: TList;
    FCancel: Boolean;
    FOnIdle: TIdleEvent;
    FOnHint: TNotifyEvent;
    FOnActivate: TNotifyEvent;
    FOnDeactivate: TNotifyEvent;
    FOnMinimize: TNotifyEvent;
    FOnRestore: TNotifyEvent;
    FOnActionExecute: TActionEvent;
    FOnActionUpdate: TActionEvent;
    function GetExeName: string;
    procedure SetHint(const Value: string);
    procedure Tell(What: Integer);
    procedure WindowState;
    FMainForm: TForm;
    FTitle: string;
    FTerminated: Boolean;
    FReleased: TList;
    FOnException: TExceptionEvent;
    FMainFormOnTaskbar: Boolean;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Initialize;
    procedure CreateForm(InstanceClass: TComponentClass; var Reference);
    procedure Run;
    procedure Terminate;
    { what has come (keys, the mouse, timers), handled now, in the middle of long work }
    procedure ProcessMessages;
    procedure HandleMessage;
    procedure ShowException(E: Exception);
    { in an except part: OnException, or its message shown }
    procedure HandleException(Sender: TObject);
    { the main form's window }
    procedure Minimize;
    procedure Restore;
    procedure BringToFront;
    { OnActionExecute, OnActionUpdate: True: one has done it }
    function ExecuteAction(Action: TBasicAction): Boolean;
    function UpdateAction(Action: TBasicAction): Boolean;
    { npgui's events for the program }
    function NPEvent(Event: Integer; Key: Pointer): Integer;
    function MessageBox(const Text, Caption: string; Flags: Longint): Integer;
    procedure NPFreeReleased;
    property MainForm: TForm read FMainForm;
    property Title: string read FTitle write FTitle;
    { Delphi 2007's, which its programs set: every window is on the taskbar here }
    property MainFormOnTaskbar: Boolean read FMainFormOnTaskbar write FMainFormOnTaskbar;
    property Terminated: Boolean read FTerminated;
    { one of its windows is on top }
    property Active: Boolean read FActive;
    property ExeName: string read GetExeName;
    { the Hint where the mouse is, the part after a |; OnHint as it changes }
    property Hint: string read FHint write SetHint;
    { False: no control shows its Hint }
    property ShowHint: Boolean read GetShowHint write SetShowHint;
    { milliseconds: the mouse at rest before a Hint shows, and how long it does }
    property HintPause: Integer read GetHintPause write SetHintPause;
    property HintHidePause: Integer read GetHintHidePause write SetHintHidePause;
    { kept: the system's colour, the program's own icon }
    property HintColor: TColor read FHintColor write FHintColor;
    property HintShortPause: Integer read FHintShortPause write FHintShortPause;
    property Icon: TIcon read GetIcon write SetIcon;
    property HelpFile: string read FHelpFile write FHelpFile;
    { False before Run: the main form waits for its Show }
    property ShowMainForm: Boolean read FShowMainForm write FShowMainForm;
    property OnActionExecute: TActionEvent read FOnActionExecute write FOnActionExecute;
    property OnActionUpdate: TActionEvent read FOnActionUpdate write FOnActionUpdate;
    property OnActivate: TNotifyEvent read FOnActivate write FOnActivate;
    property OnDeactivate: TNotifyEvent read FOnDeactivate write FOnDeactivate;
    { all that came is handled; Done := False: again at once }
    property OnIdle: TIdleEvent read FOnIdle write FOnIdle;
    property OnHint: TNotifyEvent read FOnHint write FOnHint;
    property OnMinimize: TNotifyEvent read FOnMinimize write FOnMinimize;
    property OnRestore: TNotifyEvent read FOnRestore write FOnRestore;
    property OnException: TExceptionEvent read FOnException write FOnException;
  end;

{$DEFINE NC_OWN_TScrollBox}
{$I ncforms.inc}

type
  { its controls scroll in it: their Left and Top are where they are now }
  TScrollBox = class(TCustomScrollBox)
  private
    FHorz, FVert: TControlScrollBar;
    function GetBar(Index: Integer): TControlScrollBar;
    procedure SetBar(Index: Integer; Value: TControlScrollBar);
    function GetAutoScroll: Boolean;
    procedure SetAutoScroll(Value: Boolean);
    function GetBorderStyle: TBorderStyle;
    procedure SetBorderStyle(Value: TBorderStyle);
  public
    destructor Destroy; override;
    { scrolled so that the control is seen (the focus does it) }
    procedure ScrollInView(AControl: TControl);
    procedure ScrollBy(DeltaX, DeltaY: Integer);
    property HorzScrollBar: TControlScrollBar index 0 read GetBar write SetBar;
    property VertScrollBar: TControlScrollBar index 1 read GetBar write SetBar;
    { as far as its controls go; False: as the bars' Range says }
    property AutoScroll: Boolean read GetAutoScroll write SetAutoScroll;
    property BorderStyle: TBorderStyle read GetBorderStyle write SetBorderStyle;
  end;

var
  Application: TApplication;
  Screen: TScreen;

{ The .nform binders: the compiler's, one for each form's class }
procedure RegisterFormBinder(AClass: TClass; Binder: TFormBinder);
{ ... what a data module's binder calls: see TForm.NPSetLayout and NPAdd }
procedure NPModuleLayout(M: TDataModule; ALayout, AMenuBar, ANF, ADefs: Pointer; const ATitle: string);
function NPModuleAdd(M: TDataModule; AClass: TNCComponentClass; AIndex: Integer; const AName: string): TNCComponent;
{ ... the Name its file has, for a form or a data module: of two of a class the second is Form1_1 }
procedure NPNamed(C: TComponent; const AName: string);
{ ... a component of another unit's as this one's Images, PopupMenu ... }
procedure NPLink(C: TNCComponent; const AProp: string; Target: TNCComponent);
{ ... what a form's file gives a control of a frame on it: AText its properties, as the file has them }
procedure NPOver(C: TNCComponent; const AText: string);

{ of a Hint 'Save|Saves the file': Save, Saves the file }
function GetShortHint(const Hint: string): string;
function GetLongHint(const Hint: string): string;

implementation

const
  { npg_mdi's }
  MDI_STYLE = 0;
  MDI_SETSTYLE = 1;
  MDI_COUNT = 2;
  MDI_ARRANGE = 3;
  MDI_NEXT = 4;
  MDI_STATE = 5;
  MDI_SETSTATE = 6;
  { gxpgui.h's NPG_E_: an action's, the program's }
  neActionExecute = 113;
  neActionUpdate = 114;
  neAppIdle = 120;
  neAppForm = 121;
  neAppControl = 122;
  neAppHint = 123;

type
  TNPGDispatch = function(Obj: Pointer; Event: Integer; Key: Pointer): Integer;
  TNPGDestroy = procedure;
  TBinderRec = record
    Cls: TClass;
    Binder: TFormBinder;
  end;

var
  Binders: array of TBinderRec;

function npg_window(Obj, Layout: Pointer; const Title: string; MenuBar: Pointer): Pointer; external;
procedure npg_window_title(Window: Pointer; const Title: string); external;
procedure npg_window_show(Window: Pointer); external;
procedure npg_window_hide(Window: Pointer); external;
function npg_window_modal(Window: Pointer): Integer; external;
procedure npg_window_stop_modal(Window: Pointer; Code: Integer); external;
procedure npg_window_destroy(Window: Pointer); external;
procedure npg_window_enable(Window: Pointer; Value: Integer); external;
function npg_mdi(Window: Pointer; Op, Arg: Integer): Integer; external;
function npg_mdi_form(Window: Pointer; Index: Integer): Pointer; external;
function npg_mdi_menu(Window: Pointer): Pointer; external;
procedure npg_mdi_set_menu(Window, Bind: Pointer); external;
procedure npg_window_going(Window: Pointer); external;
function npg_layout_empty: Pointer; external;
function npg_bind(Defs: Pointer; Index: Integer; NF, Layout, Window, Obj: Pointer): Pointer; external;
procedure npg_free(P: Pointer); external;
procedure npg_run; external;
procedure npg_wait; external;
procedure npg_main_form(AOn: Integer); external;
procedure npg_set_cursor_shape(Cursor: Integer; Shape: Pointer); external;
function ax_cursor_shape(Cursor: Integer): Pointer; cdecl; external;
procedure npg_terminate; external;
procedure npg_set_dispatch(Fn: TNPGDispatch); external;
procedure npg_set_destroy(Fn: TNPGDestroy); external;
function npg_msgbox(const Text: string; Flags: Integer; const Title: string): Integer; external;
procedure ax_set_auto_scroll(C: Pointer; AOn: Integer); cdecl; external;
function ax_auto_scroll(C: Pointer): Integer; cdecl; external;
procedure ax_set_scroll_range(C: Pointer; Vert, N: Integer); cdecl; external;
function ax_scroll_range(C: Pointer; Vert: Integer): Integer; cdecl; external;
procedure ax_set_scroll_pos(C: Pointer; Vert, N: Integer); cdecl; external;
function ax_scroll_pos(C: Pointer; Vert: Integer): Integer; cdecl; external;
procedure ax_set_scroll_visible(C: Pointer; Vert, AOn: Integer); cdecl; external;
function ax_scroll_visible(C: Pointer; Vert: Integer): Integer; cdecl; external;
function ax_scroll_shown(C: Pointer; Vert: Integer): Integer; cdecl; external;
procedure ax_set_scroll_increment(C: Pointer; Vert, N: Integer); cdecl; external;
function ax_scroll_increment(C: Pointer; Vert: Integer): Integer; cdecl; external;
procedure ax_scroll_in_view(C: Pointer); cdecl; external;
procedure ax_set_key_preview(C: Pointer; AOn: Integer); cdecl; external;
function ax_key_preview(C: Pointer): Integer; cdecl; external;
procedure ax_set_hints(AOn: Integer); cdecl; external;
function ax_hints: Integer; cdecl; external;
procedure ax_set_hint_times(Pause, Hide: Integer); cdecl; external;
function ax_hint_pause: Integer; cdecl; external;
function ax_hint_hide_pause: Integer; cdecl; external;
function npg_surface(Layout, Obj: Pointer): Pointer; external;
procedure npg_surface_free(Surface: Pointer); external;
procedure npg_surface_window(Surface, Window: Pointer); external;
procedure npg_surface_focus(Surface: Pointer); external;
procedure npg_surface_canvas(Surface, Canvas: Pointer); external;
function npg_surface_begin(Surface: Pointer): Integer; external;
procedure npg_surface_end(Surface: Pointer); external;
procedure npg_surface_mouse(Surface: Pointer; var Button, Shift, X, Y: Integer); external;
function npg_surface_shift(Surface: Pointer): Integer; external;
function npg_surface_color(Surface: Pointer; Color: Integer): Integer; external;
procedure npg_surface_need(Surface: Pointer); external;
procedure npg_surface_invalidate(Surface: Pointer); external;
procedure npg_client_size(Surface, Window: Pointer; var W, H: Integer); external;
procedure npg_set_client_size(Surface, Window: Pointer; W, H: Integer); external;
procedure npg_app(Obj: Pointer); external;
function npg_process: Integer; external;
function npg_active_form: Pointer; external;
function npg_screen(What: Integer): Integer; external;
function npg_hint_here: string; external;
function npg_obj(C: Pointer): Pointer; external;
procedure npg_link(C: Pointer; const Prop: string; Target: Pointer); external;
function npg_over(C: Pointer; const Text: string): Integer; external;
procedure npg_frame_size(NF: Pointer; var W, H: Integer); external;
function npg_prop_set(C: Pointer; const Name, Value: string): Integer; external;
function npg_cstr(P: PAnsiChar): string; external;
function ax_font_count: Integer; cdecl; external;
function ax_font_family(I: Integer): PAnsiChar; cdecl; external;
procedure ax_set_screen_cursor(Cursor: Integer); cdecl; external;
procedure ax_set_menu(Form, Menu: Pointer); cdecl; external;
function ax_menu(Form: Pointer): Pointer; cdecl; external;
function ax_form_of(C: Pointer): Pointer; cdecl; external;
function ax_move_component(C, Parent: Pointer; Index: Integer): Integer; cdecl; external;
procedure ax_set_form_position(Form: Pointer; Value: Integer); cdecl; external;
function ax_form_position(Form: Pointer): Integer; cdecl; external;
procedure ax_set_border_style(Form: Pointer; Value: Integer); cdecl; external;
function ax_border_style(Form: Pointer): Integer; cdecl; external;

procedure RegisterFormBinder(AClass: TClass; Binder: TFormBinder);
var
  N: Integer;
begin
  N := Length(Binders);
  SetLength(Binders, N + 1);
  Binders[N].Cls := AClass;
  Binders[N].Binder := Binder;
end;

{ The class's binder, or its nearest ancestor's }
function FindBinder(AClass: TClass): TFormBinder;
var
  I: Integer;
begin
  Result := nil;
  while AClass <> nil do
  begin
    for I := 0 to Length(Binders) - 1 do
      if Binders[I].Cls = AClass then
      begin
        Result := Binders[I].Binder;
        Exit;
      end;
    AClass := AClass.ClassParent;
  end;
end;

{ TForm }

procedure TForm.NPInit(Binder: TFormBinder);
begin
  FCanvas := TCanvas.Create;
  FColor := clBtnFace;
  FEnabled := True;
  if Screen <> nil then
    Screen.FForms.Add(Self);
  FBinding := True;
  if Assigned(Binder) then
    Binder(Self);
  FBinding := False;
  if FWindow = nil then
    NPSetLayout(npg_layout_empty, nil, nil, nil, ClassName);
end;

constructor TForm.CreateNew(AOwner: TComponent; Dummy: Integer = 0);
begin
  inherited Create(AOwner);
  NPInit(nil);
end;

constructor TForm.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  NPInit(FindBinder(ClassType));
  DoCreate;
  if FormStyle = fsMDIChild then
    Show;
end;

function ax_active_control(Form: Pointer): Pointer; cdecl; external;

function TForm.GetActiveControl: TWinControl;
var
  A: TObject;
begin
  { (a frame's too) }
  Result := nil;
  A := TObject(npg_obj(ax_active_control(FWindow)));
  if A is TWinControl then
    Result := TWinControl(A);
end;

procedure TForm.SetActiveControl(Value: TWinControl);
begin
  if Value <> nil then
    Value.SetFocus;
end;

destructor TForm.Destroy;
begin
  DoDestroy;
  if FShown then
    npg_window_hide(FWindow);
  if (Application <> nil) and (Application.FMainForm = Self) then
  begin
    Application.FMainForm := nil;
    npg_main_form(0);
  end;
  if Screen <> nil then
  begin
    Screen.FForms.Remove(Self);
    Screen.FShown.Remove(Self);
  end;
  { another component's controls on it first, then its own, with its window }
  npg_window_going(FWindow);
  DestroyComponents;
  if FWindow <> nil then
    DestroyControls;
  if FWindow <> nil then
    npg_window_destroy(FWindow);
  FWindow := nil;
  npg_surface_free(FSurface);
  FSurface := nil;
  FCanvas.Free;
  FCanvas := nil;
  FIcon.Free;
  FHorz.Free;
  FVert.Free;
  npg_free(FNF);
  FNF := nil;
  npg_forget(Self);
  inherited Destroy;
end;

procedure TForm.NPSetLayout(ALayout, AMenuBar, ANF, ADefs: Pointer; const ATitle: string);
begin
  FLayout := ALayout;
  FMenuBar := AMenuBar;
  FNF := ANF;
  FDefs := ADefs;
  FCaption := ATitle;
  { no controls: the form draws on itself }
  FSurface := npg_surface(ALayout, Self);
  FWindow := npg_window(Self, ALayout, ATitle, AMenuBar);
  npg_surface_window(FSurface, FWindow);
  if FSurface <> nil then
    npg_surface_canvas(FSurface, FCanvas.Handle);
  if Assigned(FOnPaint) then
    npg_surface_need(FSurface);
end;

type
  { the line of the table for a frame that a form file has: its constructor makes its controls there }
  TPending = record
    On: Boolean;
    Defs, NF, Layout, Window: Pointer;
    Index: Integer;
  end;

var
  Pending: TPending;

{ the component of line AIndex of a table, an object of AClass }
function AddTo(AOwner: TComponent; ADefs, ANF, ALayout, AWindow: Pointer; AClass: TNCComponentClass; AIndex: Integer;
  const AName: string): TNCComponent;
begin
  if AClass.InheritsFrom(TCustomFrame) then
  begin
    Pending.On := True;
    Pending.Defs := ADefs;
    Pending.NF := ANF;
    Pending.Layout := ALayout;
    Pending.Window := AWindow;
    Pending.Index := AIndex;
    Result := AClass.Create(AOwner);
    Result.Name := AName;
    Exit;
  end;
  Result := AClass.Create(AOwner);
  Result.Name := AName;
  Result.NPAttach(npg_bind(ADefs, AIndex, ANF, ALayout, AWindow, Result));
end;

function TForm.NPAdd(AClass: TNCComponentClass; AIndex: Integer; const AName: string): TNCComponent;
begin
  Result := AddTo(Self, FDefs, FNF, FLayout, FWindow, AClass, AIndex, AName);
end;

procedure NPLink(C: TNCComponent; const AProp: string; Target: TNCComponent);
begin
  if (C <> nil) and (Target <> nil) then
    if (AProp = 'PopupMenu') and (C is TControl) then
      TControl(C).PopupMenu := Target
    else
      npg_link(C.NPHandle, AProp, Target.NPHandle);
end;

procedure NPNamed(C: TComponent; const AName: string);
var
  N: string;
  I: Integer;

  function Taken: Boolean;
  var
    J: Integer;
  begin
    Result := True;
    for J := 0 to Screen.FForms.Count - 1 do
      if (Screen.FForms[J] <> Pointer(C)) and SameText(TComponent(Screen.FForms[J]).Name, N) then
        Exit;
    for J := 0 to Screen.FModules.Count - 1 do
      if (Screen.FModules[J] <> Pointer(C)) and SameText(TComponent(Screen.FModules[J]).Name, N) then
        Exit;
    Result := False;
  end;

begin
  N := AName;
  I := 0;
  while (Screen <> nil) and Taken do
  begin
    Inc(I);
    N := AName + '_' + IntToStr(I);
  end;
  C.Name := N;
end;

procedure NPOver(C: TNCComponent; const AText: string);
begin
  if C <> nil then
    npg_over(C.NPHandle, AText);
end;

{ ---- frames ---- }

constructor TCustomFrame.Create(AOwner: TComponent);
var
  P: TPending;
  W, H: Integer;
begin
  inherited Create(AOwner);
  if Pending.On then
  begin
    P := Pending;
    Pending.On := False;
    NPAttach(npg_bind(P.Defs, P.Index, P.NF, P.Layout, P.Window, Self));
  end
  else
  begin
    NCBind;
    { as large as its design }
    if FNF <> nil then
    begin
      npg_frame_size(FNF, W, H);
      SetBounds(0, 0, W, H);
    end;
  end;
end;

destructor TCustomFrame.Destroy;
begin
  inherited Destroy;
  npg_free(FNF);
end;

class function TCustomFrame.NCWord: string;
begin
  Result := 'TPanel';
end;

procedure TCustomFrame.NPAttach(ABind: Pointer);
var
  B: TFormBinder;
begin
  inherited NPAttach(ABind);
  if FMade or (ABind = nil) then
    Exit;
  FMade := True;
  npg_prop_set(Handle, 'BevelOuter', 'bvNone');
  npg_prop_set(Handle, 'Caption', '');
  B := FindBinder(ClassType);
  if Assigned(B) then
    B(Self);
end;

procedure TCustomFrame.NPSetLayout(ALayout, AMenuBar, ANF, ADefs: Pointer; const ATitle: string);
begin
  FNF := ANF;
  FDefs := ADefs;
end;

function TCustomFrame.NPAdd(AClass: TNCComponentClass; AIndex: Integer; const AName: string): TNCComponent;
begin
  Result := AddTo(Self, FDefs, FNF, Handle, nil, AClass, AIndex, AName);
end;

{ ---- data modules: a form never shown has their components ---- }

type
  TModuleRec = record
    M: TDataModule;
    Defs: Pointer;
  end;

var
  Binding: TModuleRec;

procedure NPModuleLayout(M: TDataModule; ALayout, AMenuBar, ANF, ADefs: Pointer; const ATitle: string);
begin
  M.NPForm := ALayout;
  Binding.M := M;
  Binding.Defs := ADefs;
end;

function NPModuleAdd(M: TDataModule; AClass: TNCComponentClass; AIndex: Integer; const AName: string): TNCComponent;
begin
  Result := AddTo(M, Binding.Defs, nil, M.NPForm, nil, AClass, AIndex, AName);
end;

procedure ModuleMade(M: TDataModule);
var
  B: TFormBinder;
  Was: TModuleRec;
begin
  if Screen <> nil then
    Screen.FModules.Add(M);
  B := FindBinder(M.ClassType);
  Was := Binding;
  if Assigned(B) then
    B(M);
  Binding := Was;
end;

procedure ModuleGone(M: TDataModule);
begin
  if Screen <> nil then
    Screen.FModules.Remove(M);
  if M.NPForm <> nil then
    npg_window_destroy(M.NPForm);
  M.NPForm := nil;
end;

{ ---- TForm's menu, place and border ---- }

procedure TForm.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if (Operation = opInsert) and not FBinding and (AComponent is TMainMenu) and (AComponent.Owner = Self) and
    (FWindow <> nil) and (ax_menu(FWindow) = nil) then
    Menu := TMainMenu(AComponent);
end;

function TForm.GetMenu: TMainMenu;
var
  O: TObject;
begin
  Result := nil;
  O := TObject(npg_obj(ax_menu(FWindow)));
  if O is TMainMenu then
    Result := TMainMenu(O);
end;

procedure TForm.SetMenu(Value: TMainMenu);
begin
  if Value = nil then
    ax_set_menu(FWindow, nil)
  else
  begin
    if ax_form_of(Value.NPHandle) <> FWindow then
      ax_move_component(Value.NPHandle, FWindow, -1);
    ax_set_menu(FWindow, Value.NPHandle);
  end;
end;

function TForm.GetPosition: TPosition;
begin
  Result := TPosition(ax_form_position(FWindow));
end;

procedure TForm.SetPosition(Value: TPosition);
begin
  ax_set_form_position(FWindow, Ord(Value));
end;

function TForm.GetBorderStyle: TFormBorderStyle;
begin
  Result := TFormBorderStyle(ax_border_style(FWindow));
end;

procedure TForm.SetBorderStyle(Value: TFormBorderStyle);
begin
  ax_set_border_style(FWindow, Ord(Value));
end;

{ ---- Screen ---- }

function TMonitor.GetPart(Index: Integer): Integer;
begin
  Result := Screen.GetPart(Index);
end;

function TMonitor.GetBoundsRect: TRect;
begin
  Result := Screen.DesktopRect;
end;

function TMonitor.GetWorkareaRect: TRect;
begin
  Result := Screen.WorkAreaRect;
end;

function TMonitor.GetPrimary: Boolean;
begin
  Result := True;
end;

constructor TScreen.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FForms := TList.Create;
  FModules := TList.Create;
  FShown := TList.Create;
  FMonitor := TMonitor.Create;
end;

destructor TScreen.Destroy;
begin
  FForms.Free;
  FModules.Free;
  FShown.Free;
  FMonitor.Free;
  FFonts.Free;
  inherited Destroy;
end;

function TScreen.GetForm(Index: Integer): TForm;
begin
  Result := TForm(FForms[Index]);
end;

function TScreen.GetFormCount: Integer;
begin
  Result := FForms.Count;
end;

function TScreen.GetDataModule(Index: Integer): TDataModule;
begin
  Result := TDataModule(FModules[Index]);
end;

function TScreen.GetDataModuleCount: Integer;
begin
  Result := FModules.Count;
end;

function TScreen.GetActiveForm: TForm;
begin
  { another program's window on top, or windows not shown (tests): the form shown last }
  Result := TForm(npg_active_form);
  if (Result = nil) and (FShown.Count > 0) then
    Result := TForm(FShown.Last);
end;

function TScreen.GetActiveControl: TWinControl;
begin
  Result := nil;
  if ActiveForm <> nil then
    Result := ActiveForm.ActiveControl;
end;

function TScreen.GetFonts: TStrings;
var
  I: Integer;
begin
  if FFonts = nil then
  begin
    FFonts := TStringList.Create;
    for I := 0 to ax_font_count - 1 do
      FFonts.Add(npg_cstr(ax_font_family(I)));
    FFonts.Sorted := True;
  end;
  Result := FFonts;
end;

function TScreen.GetPart(Index: Integer): Integer;
begin
  case Index of
    0..5: Result := npg_screen(Index);
    7: Result := 96;
    8: Result := 1;
  else
    Result := 0;
  end;
end;

function TScreen.GetMonitor(Index: Integer): TMonitor;
begin
  if Index <> 0 then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
  Result := FMonitor;
end;

function TScreen.GetWorkAreaRect: TRect;
begin
  Result := Bounds(WorkAreaLeft, WorkAreaTop, WorkAreaWidth, WorkAreaHeight);
end;

function TScreen.GetDesktopRect: TRect;
begin
  Result := Bounds(0, 0, Width, Height);
end;

procedure TScreen.SetCursor(Value: TCursor);
begin
  FCursor := Value;
  ax_set_screen_cursor(Value);
end;

function TScreen.GetCursors(Index: Integer): THandle;
begin
  Result := THandle(ax_cursor_shape(Index));
end;

procedure TScreen.SetCursors(Index: Integer; Value: THandle);
begin
  npg_set_cursor_shape(Index, Pointer(Value));
end;

type
  TInt3 = array[0..2] of LongInt;
  PInt3 = ^TInt3;

function TForm.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
var
  MB, MS, MX, MY: Integer;
  P: ^SmallInt;
  W: Word;
  K: Char;
  Q: PInt3;
  M: TWMKey;
begin
  Result := 0;
  case Event of
    neClose: Close;
    neLanguage:
      if Assigned(FOnLanguageChange) then
        FOnLanguageChange(Self);
    neResize: Resize;
    neActivate: Activate;
    neDeactivate: Deactivate;
    neShortCut:
      if Key <> nil then
      begin
        Q := Key;
        FillChar(M, SizeOf(M), 0);
        M.Msg := $100;                      { WM_KEYDOWN }
        M.CharCode := Q^[0];
        M.KeyData := Q^[1] shl 29;
        Q^[2] := Ord(IsShortCut(M));
      end;
    nePaint: Paint;
    neClick: Click;
    neDblClick: DblClick;
    neMouseDown, neMouseMove, neMouseUp:
      begin
        npg_surface_mouse(FSurface, MB, MS, MX, MY);
        if Event = neMouseDown then
          MouseDown(TMouseButton(MB), NPShiftState(MS), MX, MY)
        else if Event = neMouseUp then
          MouseUp(TMouseButton(MB), NPShiftState(MS), MX, MY)
        else
          MouseMove(NPShiftState(MS), MX, MY);
      end;
    neKeyDown, neKeyUp:
      if Key <> nil then
      begin
        P := Key;
        W := Word(P^);
        if Event = neKeyDown then
          KeyDown(W, NPShiftState(npg_surface_shift(FSurface)))
        else
          KeyUp(W, NPShiftState(npg_surface_shift(FSurface)));
        P^ := SmallInt(W);
      end;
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
  else
    { what all controls have }
    if (Event >= neWheel) and (Event <> neShow) and (Event <> neHide) then
      Result := inherited NPEvent(Event, Key);
  end;
end;

function TForm.GetAlphaBlendValue: Byte;
begin
  Result := Byte(NPInt(nmAlphaBlendValue));
end;

procedure TForm.SetAlphaBlendValue(Value: Byte);
begin
  NPSetInt(nmAlphaBlendValue, Ord(Value));
end;
procedure TForm.Activate;
begin
  if Assigned(FOnActivate) then
    FOnActivate(Self);
end;

procedure TForm.Deactivate;
begin
  if Assigned(FOnDeactivate) then
    FOnDeactivate(Self);
end;

function TForm.IsShortCut(var Message: TWMKey): Boolean;
begin
  Result := False;
  if Assigned(FOnShortCut) then
    FOnShortCut(Message, Result);
end;

function TForm.GetIcon: TIcon;
begin
  if FIcon = nil then
    FIcon := TIcon.Create;
  Result := FIcon;
end;

procedure TForm.SetIcon(Value: TIcon);
begin
  GetIcon.Assign(Value);
end;

function TForm.GetBorderIcons: TBorderIcons;
var
  I: TBorderIcon;
  N: Integer;
begin
  Result := [];
  N := NPInt(nmBorderIcons);
  for I := biSystemMenu to biHelp do
    if N and (1 shl Ord(I)) <> 0 then
      Include(Result, I);
end;

procedure TForm.SetBorderIcons(Value: TBorderIcons);
var
  I: TBorderIcon;
  N: Integer;
begin
  N := 0;
  for I := biSystemMenu to biHelp do
    if I in Value then
      N := N or (1 shl Ord(I));
  NPSetInt(nmBorderIcons, N);
end;

function TForm.GetBar(Index: Integer): TControlScrollBar;
begin
  if FHorz = nil then
  begin
    FHorz := TControlScrollBar.Create(Self, sbHorizontal);
    FVert := TControlScrollBar.Create(Self, sbVertical);
  end;
  if Index = 0 then
    Result := FHorz
  else
    Result := FVert;
end;

procedure TForm.SetBar(Index: Integer; Value: TControlScrollBar);
begin
  GetBar(Index).Assign(Value);
end;

function TForm.GetAutoScroll: Boolean;
begin
  Result := ax_auto_scroll(FWindow) <> 0;
end;

procedure TForm.SetAutoScroll(Value: Boolean);
begin
  ax_set_auto_scroll(FWindow, Ord(Value));
end;

function TForm.GetKeyPreview: Boolean;
begin
  Result := ax_key_preview(FWindow) <> 0;
end;

procedure TForm.SetKeyPreview(Value: Boolean);
begin
  ax_set_key_preview(FWindow, Ord(Value));
end;

procedure TForm.SetOnPaint(const Value: TNotifyEvent);
begin
  FOnPaint := Value;
  if Assigned(Value) then
    npg_surface_need(FSurface);
end;

procedure TForm.Paint;
begin
  if npg_surface_begin(FSurface) = 0 then
    Exit;
  FCanvas.NPSave;
  try
    FCanvas.Brush.Color := FColor;
    FCanvas.NPSetClip(Rect(0, 0, ClientWidth, ClientHeight), True);
    if Assigned(FOnPaint) then
      FOnPaint(Self);
  finally
    FCanvas.NPSetClip(Rect(0, 0, 0, 0), False);
    npg_surface_end(FSurface);
    FCanvas.NPRestore;
  end;
end;

procedure TForm.Invalidate;
begin
  npg_surface_invalidate(FSurface);
end;

procedure TForm.Repaint;
begin
  npg_surface_invalidate(FSurface);
end;

procedure TForm.Refresh;
begin
  npg_surface_invalidate(FSurface);
end;

function TForm.GetHandle: Pointer;
begin
  Result := FWindow;
end;

function TForm.GetColor: TColor;
begin
  Result := FColor;
end;

procedure TForm.SetColor(Value: TColor);
begin
  FColor := Value;
  if npg_surface_color(FSurface, Value) = 0 then
    inherited SetColor(Value);
end;

function TForm.GetEnabled: Boolean;
begin
  Result := FEnabled;
end;

procedure TForm.SetEnabled(Value: Boolean);
begin
  FEnabled := Value;
  npg_window_enable(FWindow, Ord(Value));
end;

function TForm.GetVisible: Boolean;
begin
  Result := FShown;
end;

function TForm.GetClientWidth: Integer;
var
  W, H: Integer;
begin
  npg_client_size(FSurface, FWindow, W, H);
  Result := W;
end;

function TForm.GetClientHeight: Integer;
var
  W, H: Integer;
begin
  npg_client_size(FSurface, FWindow, W, H);
  Result := H;
end;

procedure TForm.SetClientWidth(Value: Integer);
begin
  npg_set_client_size(FSurface, FWindow, Value, GetClientHeight);
end;

procedure TForm.SetClientHeight(Value: Integer);
begin
  npg_set_client_size(FSurface, FWindow, GetClientWidth, Value);
end;

procedure TForm.DoCreate;
begin
  if Assigned(FOnCreate) then
    FOnCreate(Self);
end;

procedure TForm.DoDestroy;
begin
  if Assigned(FOnDestroy) then
    FOnDestroy(Self);
end;

procedure TForm.DoShow;
begin
  if Assigned(FOnShow) then
    FOnShow(Self);
end;

procedure TForm.DoHide;
begin
  if Assigned(FOnHide) then
    FOnHide(Self);
end;

procedure TForm.DoClose(var Action: TCloseAction);
begin
  if Assigned(FOnClose) then
    FOnClose(Self, Action);
end;

procedure TForm.SetCaption(const Value: string);
begin
  FCaption := Value;
  if FWindow <> nil then
    npg_window_title(FWindow, Value);
end;

procedure TForm.SetModalResult(Value: TModalResult);
begin
  FModalResult := Value;
  if FInModal and (Value <> mrNone) then
    npg_window_stop_modal(FWindow, Value);
end;

procedure TForm.SetVisible(Value: Boolean);
begin
  if Value then
    Show
  else
    Hide;
end;

procedure TForm.Show;
begin
  if FShown then
    Exit;
  FShown := True;
  if Screen <> nil then
  begin
    Screen.FShown.Remove(Self);
    Screen.FShown.Add(Self);
  end;
  npg_window_show(FWindow);
  npg_surface_focus(FSurface);
  DoShow;
end;

procedure TForm.Hide;
begin
  if not FShown then
    Exit;
  FShown := False;
  if Screen <> nil then
    Screen.FShown.Remove(Self);
  npg_window_hide(FWindow);
  DoHide;
end;

function TForm.ShowModal: Integer;
var
  R: Integer;
begin
  FModalResult := mrNone;
  FModal := True;
  FShown := True;
  if Screen <> nil then
    Screen.FShown.Add(Self);
  try
    DoShow;
    { OnShow may have answered already }
    if FModalResult = mrNone then
    begin
      FInModal := True;
      try
        R := npg_window_modal(FWindow);
      finally
        FInModal := False;
      end;
      if FModalResult = mrNone then
        FModalResult := R;
    end;
  finally
    FModal := False;
    FShown := False;
    if Screen <> nil then
      Screen.FShown.Remove(Self);
  end;
  DoHide;
  Result := FModalResult;
end;

function TForm.CloseQuery: Boolean;
var
  CanClose: Boolean;
  I: Integer;
begin
  { an MDI form's children first }
  Result := False;
  for I := 0 to MDIChildCount - 1 do
    if not MDIChildren[I].CloseQuery then
      Exit;
  CanClose := True;
  if Assigned(FOnCloseQuery) then
    FOnCloseQuery(Self, CanClose);
  Result := CanClose;
end;

function TForm.GetFormStyle: TFormStyle;
begin
  Result := TFormStyle(npg_mdi(FWindow, MDI_STYLE, 0));
end;

procedure TForm.SetFormStyle(Value: TFormStyle);
begin
  npg_mdi(FWindow, MDI_SETSTYLE, Ord(Value));
end;

function TForm.GetWindowState: TWindowState;
begin
  Result := TWindowState(npg_mdi(FWindow, MDI_STATE, 0));
end;

procedure TForm.SetWindowState(Value: TWindowState);
begin
  npg_mdi(FWindow, MDI_SETSTATE, Ord(Value));
end;

function TForm.GetMDIChildCount: Integer;
begin
  Result := npg_mdi(FWindow, MDI_COUNT, 0);
end;

function TForm.GetMDIChild(I: Integer): TForm;
begin
  Result := nil;
  if I >= 0 then
    Result := TForm(npg_mdi_form(FWindow, I));
end;

function TForm.GetActiveMDIChild: TForm;
begin
  Result := TForm(npg_mdi_form(FWindow, -1));
end;

function TForm.GetWindowMenu: TNCComponent;
begin
  Result := TNCComponent(npg_mdi_menu(FWindow));
end;

procedure TForm.SetWindowMenu(Value: TNCComponent);
begin
  if Value = nil then
    npg_mdi_set_menu(FWindow, nil)
  else
    npg_mdi_set_menu(FWindow, Value.NCBind);
end;

procedure TForm.Cascade;
begin
  npg_mdi(FWindow, MDI_ARRANGE, 0);
end;

procedure TForm.Tile;
begin
  npg_mdi(FWindow, MDI_ARRANGE, 1 + Ord(FTileMode));
end;

procedure TForm.ArrangeIcons;
begin
  npg_mdi(FWindow, MDI_ARRANGE, 3);
end;

procedure TForm.Next;
begin
  npg_mdi(FWindow, MDI_NEXT, 0);
end;

procedure TForm.Previous;
begin
  npg_mdi(FWindow, MDI_NEXT, 1);
end;

procedure TForm.Close;
var
  Action: TCloseAction;
begin
  if not CloseQuery then
    Exit;
  Action := caHide;
  if FormStyle = fsMDIChild then
    Action := caMinimize;
  DoClose(Action);
  if Action = caNone then
    Exit;
  if (Action = caMinimize) and not FModal then
  begin
    WindowState := wsMinimized;
    Exit;
  end;
  if FModal then
  begin
    if FModalResult = mrNone then
      SetModalResult(mrCancel);
  end
  else
    Hide;
  if (Application <> nil) and (Self = Application.FMainForm) then
    Application.Terminate
  else if Action = caFree then
    Release;
end;

procedure TForm.Release;
begin
  if Application <> nil then
    Application.FReleased.Add(Self)
  else
    Free;
end;

{ TApplication }

constructor TApplication.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FReleased := TList.Create;
  FEvents := TList.Create;
  FShowMainForm := True;
  FHintColor := clInfoBk;
  FHintShortPause := 50;
  FTitle := ChangeFileExt(ExtractFileName(ParamStr(0)), '');
end;

function TApplication.GetIcon: TIcon;
begin
  if FIcon = nil then
    FIcon := TIcon.Create;
  Result := FIcon;
end;

procedure TApplication.SetIcon(Value: TIcon);
begin
  GetIcon.Assign(Value);
end;

function TApplication.GetHintPause: Integer;
begin
  Result := ax_hint_pause;
end;

procedure TApplication.SetHintPause(Value: Integer);
begin
  ax_set_hint_times(Value, -1);
end;

function TApplication.GetHintHidePause: Integer;
begin
  Result := ax_hint_hide_pause;
end;

procedure TApplication.SetHintHidePause(Value: Integer);
begin
  ax_set_hint_times(-1, Value);
end;

function TApplication.GetShowHint: Boolean;
begin
  Result := ax_hints <> 0;
end;

procedure TApplication.SetShowHint(Value: Boolean);
begin
  ax_set_hints(Ord(Value));
end;

destructor TApplication.Destroy;
begin
  NPFreeReleased;
  DestroyComponents;
  FReleased.Free;
  FEvents.Free;
  FIcon.Free;
  inherited Destroy;
end;

procedure TApplication.Initialize;
begin
end;

procedure TApplication.CreateForm(InstanceClass: TComponentClass; var Reference);
var
  C: TComponent;
begin
  C := InstanceClass.Create(Self);
  TComponent(Reference) := C;
  if (FMainForm = nil) and (C is TForm) then
  begin
    FMainForm := TForm(C);
    npg_main_form(1);
  end;
end;

procedure TApplication.Run;
begin
  if (FMainForm <> nil) and FShowMainForm then
    FMainForm.Show;
  npg_run;
end;

procedure TApplication.Terminate;
begin
  FTerminated := True;
  npg_terminate;
end;

procedure TApplication.ProcessMessages;
begin
  npg_process;
end;

procedure TApplication.HandleMessage;
begin
  npg_wait;
end;

procedure TApplication.ShowException(E: Exception);
var
  I: Integer;
  Told: Boolean;
begin
  Told := False;
  FCancel := False;
  for I := FEvents.Count - 1 downto 0 do
    if (I < FEvents.Count) and not FCancel and Assigned(TNPAppEvents(FEvents[I]).FOnException) then
    begin
      Told := True;
      TNPAppEvents(FEvents[I]).FOnException(Self, E);
    end;
  if FCancel then
    Exit;
  if Assigned(FOnException) then
    FOnException(Self, E)
  else if not Told then
    npg_msgbox(E.Message, $10, FTitle);
end;

procedure TApplication.HandleException(Sender: TObject);
begin
  if (ExceptObject is Exception) and not (ExceptObject is EAbort) then
    ShowException(Exception(ExceptObject));
end;

procedure TApplication.Minimize;
begin
  if FMainForm <> nil then
    FMainForm.WindowState := wsMinimized;
  WindowState;
end;

procedure TApplication.Restore;
begin
  if (FMainForm <> nil) and (FMainForm.WindowState = wsMinimized) then
    FMainForm.WindowState := wsNormal;
  WindowState;
end;

procedure TApplication.BringToFront;
begin
  if Screen.ActiveForm <> nil then
    Screen.ActiveForm.BringToFront
  else if FMainForm <> nil then
    FMainForm.BringToFront;
end;

function TApplication.GetExeName: string;
begin
  Result := ParamStr(0);
end;

const
  aeHint = 0;
  aeActivate = 1;
  aeDeactivate = 2;
  aeMinimize = 3;
  aeRestore = 4;

{ one of the program's plain events: the components', the last one first, then Application's }
procedure TApplication.Tell(What: Integer);
var
  I: Integer;

  procedure Run(H, A, D, M, R: TNotifyEvent);
  var
    E: TNotifyEvent;
  begin
    case What of
      aeHint: E := H;
      aeActivate: E := A;
      aeDeactivate: E := D;
      aeMinimize: E := M;
    else
      E := R;
    end;
    if Assigned(E) then
      E(Self);
  end;

begin
  FCancel := False;
  for I := FEvents.Count - 1 downto 0 do
    if (I < FEvents.Count) and not FCancel then
      with TNPAppEvents(FEvents[I]) do
        Run(FOnHint, FOnActivate, FOnDeactivate, FOnMinimize, FOnRestore);
  if not FCancel then
    Run(FOnHint, FOnActivate, FOnDeactivate, FOnMinimize, FOnRestore);
end;

procedure TApplication.SetHint(const Value: string);
var
  I: Integer;
begin
  if Value = FHint then
    Exit;
  FHint := Value;
  Tell(aeHint);
  if Assigned(FOnHint) then
    Exit;
  NPHintText := Value;
  for I := NPHintBars.Count - 1 downto 0 do
    TNCComponent(NPHintBars[I]).NPEvent(neHint);
end;

{ the main form's window minimized, or shown again }
procedure TApplication.WindowState;
var
  Now: Boolean;
begin
  Now := (FMainForm <> nil) and FMainForm.FShown and (FMainForm.WindowState = wsMinimized);
  if Now = FMinimized then
    Exit;
  FMinimized := Now;
  if Now then
    Tell(aeMinimize)
  else
    Tell(aeRestore);
end;

function TApplication.ExecuteAction(Action: TBasicAction): Boolean;
var
  I: Integer;
begin
  Result := False;
  for I := FEvents.Count - 1 downto 0 do
    if (I < FEvents.Count) and not Result and Assigned(TNPAppEvents(FEvents[I]).FOnActionExecute) then
      TNPAppEvents(FEvents[I]).FOnActionExecute(Action, Result);
  if not Result and Assigned(FOnActionExecute) then
    FOnActionExecute(Action, Result);
end;

function TApplication.UpdateAction(Action: TBasicAction): Boolean;
var
  I: Integer;
begin
  Result := False;
  for I := FEvents.Count - 1 downto 0 do
    if (I < FEvents.Count) and not Result and Assigned(TNPAppEvents(FEvents[I]).FOnActionUpdate) then
      TNPAppEvents(FEvents[I]).FOnActionUpdate(Action, Result);
  if not Result and Assigned(FOnActionUpdate) then
    FOnActionUpdate(Action, Result);
end;

function TApplication.NPEvent(Event: Integer; Key: Pointer): Integer;
var
  P: ^SmallInt;
  Done, D: Boolean;
  I: Integer;
begin
  Result := 1;
  case Event of
    neAppIdle:
      begin
        P := Key;
        Done := True;
        FCancel := False;
        for I := FEvents.Count - 1 downto 0 do
          if (I < FEvents.Count) and not FCancel and Assigned(TNPAppEvents(FEvents[I]).FOnIdle) then
          begin
            D := True;
            TNPAppEvents(FEvents[I]).FOnIdle(Self, D);
            Done := Done and D;
          end;
        if not FCancel and Assigned(FOnIdle) then
        begin
          D := True;
          FOnIdle(Self, D);
          Done := Done and D;
        end;
        P^ := Ord(Done);
        WindowState;
      end;
    neAppForm:
      begin
        if FActive <> (npg_active_form <> nil) then
        begin
          FActive := not FActive;
          if FActive then
            Tell(aeActivate)
          else
            Tell(aeDeactivate);
        end;
        if (npg_active_form <> nil) and Assigned(Screen.FOnActiveFormChange) then
          Screen.FOnActiveFormChange(Screen);
      end;
    neAppControl:
      if Assigned(Screen.FOnActiveControlChange) then
        Screen.FOnActiveControlChange(Screen);
    neAppHint:
      Hint := GetLongHint(npg_hint_here);
  end;
end;

function GetShortHint(const Hint: string): string;
var
  I: Integer;
begin
  I := Pos('|', Hint);
  if I = 0 then
    Result := Hint
  else
    Result := Copy(Hint, 1, I - 1);
end;

function GetLongHint(const Hint: string): string;
var
  I: Integer;
begin
  I := Pos('|', Hint);
  if I = 0 then
    Result := Hint
  else
    Result := Copy(Hint, I + 1, Length(Hint));
end;

{ ---- the program's events as components ---- }

constructor TNPAppEvents.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  if Application <> nil then
    Application.FEvents.Add(Self);
end;

destructor TNPAppEvents.Destroy;
begin
  if Application <> nil then
    Application.FEvents.Remove(Self);
  inherited Destroy;
end;

procedure TNPAppEvents.NPFirst;
begin
  Application.FEvents.Remove(Self);
  Application.FEvents.Add(Self);
end;

procedure TNPAppEvents.NPCancel;
begin
  Application.FCancel := True;
end;

{ An action with no handler of its own: the program's events, then its target: the control that has the keys, the form on
  top, the main form }
function AppAction(Action: TBasicAction; Update: Boolean): Boolean;

  function Target(C: TComponent): Boolean;
  begin
    Result := Action.HandlesTarget(C);
    if Result then
      if Update then
        Action.UpdateTarget(C)
      else
        Action.ExecuteTarget(C);
  end;

var
  C: TWinControl;
  F: TForm;
begin
  if Update then
    Result := Application.UpdateAction(Action)
  else
    Result := Application.ExecuteAction(Action);
  if Result then
    Exit;
  C := Screen.ActiveControl;
  F := Screen.ActiveForm;
  Result := (C <> nil) and Target(C);
  if not Result then
    Result := Target(F);
  if not Result and (Application.FMainForm <> nil) and (F <> Application.FMainForm) then
    Result := Target(Application.FMainForm);
  if Update and not Result and (Action is TCustomAction) then
    with TCustomAction(Action) do
      if DisableIfNoHandler and Enabled and not Assigned(OnExecute) and not Assigned(Application.FOnActionExecute) and
        ((ActionList = nil) or not Assigned(ActionList.OnExecute)) then
        Enabled := False;
end;

function TApplication.MessageBox(const Text, Caption: string; Flags: Longint): Integer;
begin
  if Caption = '' then
    Result := npg_msgbox(Text, Flags, FTitle)
  else
    Result := npg_msgbox(Text, Flags, Caption);
end;

procedure TApplication.NPFreeReleased;
var
  F: TObject;
begin
  while FReleased.Count > 0 do
  begin
    F := TObject(FReleased.Last);
    FReleased.Delete(FReleased.Count - 1);
    F.Free;
  end;
end;

{ npgui's events to their objects }
function NPDispatch(Obj: Pointer; Event: Integer; Key: Pointer): Integer;
begin
  Result := 1;
  try
    if TObject(Obj) is TNCComponent then
      Result := TNCComponent(Obj).NPEvent(Event, Key)
    else if TObject(Obj) is TBasicAction then
    begin
      if Event = neActionExecute then
        TBasicAction(Obj).Execute
      else if Event = neActionUpdate then
        TBasicAction(Obj).Update;
    end
    else if TObject(Obj) is TNPComponent then
      Result := TNPComponent(Obj).NPEvent(Event, Key)
    else if TObject(Obj) = Application then
      Result := Application.NPEvent(Event, Key);
  except
    on E: EAbort do
      ;
    on E: Exception do
      Application.ShowException(E);
  end;
  if Application <> nil then
    Application.NPFreeReleased;
end;

{ The loop has ended: the forms go, while NAppGUI is still there }
procedure NPDestroy;
begin
  npg_app(nil);
  Application.Free;
  Application := nil;
end;

{$I ncforms_imp.inc}

{ TControlScrollBar }

constructor TControlScrollBar.Create(AControl: TWinControl; AKind: TScrollBarKind);
begin
  inherited Create;
  FControl := AControl;
  FKind := AKind;
end;

procedure TControlScrollBar.Assign(Source: TPersistent);
begin
  if Source is TControlScrollBar then
  begin
    Visible := TControlScrollBar(Source).Visible;
    Range := TControlScrollBar(Source).Range;
    Increment := TControlScrollBar(Source).Increment;
    Position := TControlScrollBar(Source).Position;
  end
  else
    inherited Assign(Source);
end;

function TControlScrollBar.GetN(Index: Integer): Integer;
begin
  case Index of
    0: Result := ax_scroll_pos(FControl.Handle, Ord(FKind));
    1: Result := ax_scroll_range(FControl.Handle, Ord(FKind));
  else
    Result := ax_scroll_increment(FControl.Handle, Ord(FKind));
  end;
end;

procedure TControlScrollBar.SetN(Index, Value: Integer);
begin
  case Index of
    0: ax_set_scroll_pos(FControl.Handle, Ord(FKind), Value);
    1: ax_set_scroll_range(FControl.Handle, Ord(FKind), Value);
  else
    ax_set_scroll_increment(FControl.Handle, Ord(FKind), Value);
  end;
end;

function TControlScrollBar.GetVisible: Boolean;
begin
  Result := ax_scroll_visible(FControl.Handle, Ord(FKind)) <> 0;
end;

procedure TControlScrollBar.SetVisible(Value: Boolean);
begin
  ax_set_scroll_visible(FControl.Handle, Ord(FKind), Ord(Value));
end;

function TControlScrollBar.IsScrollBarVisible: Boolean;
begin
  Result := ax_scroll_shown(FControl.Handle, Ord(FKind)) <> 0;
end;

{ TScrollBox }

destructor TScrollBox.Destroy;
begin
  inherited Destroy;
  FHorz.Free;
  FVert.Free;
end;

function TScrollBox.GetBar(Index: Integer): TControlScrollBar;
begin
  if FHorz = nil then
  begin
    FHorz := TControlScrollBar.Create(Self, sbHorizontal);
    FVert := TControlScrollBar.Create(Self, sbVertical);
  end;
  if Index = 0 then
    Result := FHorz
  else
    Result := FVert;
end;

procedure TScrollBox.SetBar(Index: Integer; Value: TControlScrollBar);
begin
  GetBar(Index).Assign(Value);
end;

function TScrollBox.GetAutoScroll: Boolean;
begin
  Result := ax_auto_scroll(Handle) <> 0;
end;

procedure TScrollBox.SetAutoScroll(Value: Boolean);
begin
  ax_set_auto_scroll(Handle, Ord(Value));
end;

function TScrollBox.GetBorderStyle: TBorderStyle;
begin
  Result := TBorderStyle(Ord(NPInt(nmBevelOuter) <> 0));
end;

procedure TScrollBox.SetBorderStyle(Value: TBorderStyle);
begin
  NPSetInt(nmBevelOuter, Ord(Value = bsSingle));
end;

procedure TScrollBox.ScrollInView(AControl: TControl);
begin
  if AControl <> nil then
    ax_scroll_in_view(AControl.NPHandle);
end;

procedure TScrollBox.ScrollBy(DeltaX, DeltaY: Integer);
begin
  HorzScrollBar.Position := HorzScrollBar.Position - DeltaX;
  VertScrollBar.Position := VertScrollBar.Position - DeltaY;
end;

procedure NPModal(AOwner: TComponent; R: TModalResult);
begin
  if AOwner is TForm then
    TForm(AOwner).ModalResult := R;
end;

initialization
  Screen := TScreen.Create(nil);
  Application := TApplication.Create(nil);
  NPModuleMade := @ModuleMade;
  NPModuleGone := @ModuleGone;
  NPAppAction := @AppAction;
  npg_app(Application);
  npg_set_dispatch(@NPDispatch);
  npg_set_destroy(@NPDestroy);
  NPModalHook := @NPModal;

finalization
  Application.Free;
  Application := nil;
  Screen.Free;
  Screen := nil;
end.
