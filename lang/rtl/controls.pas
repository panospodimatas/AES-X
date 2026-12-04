unit Controls;
{ gxPascal's Controls: the components of AESBuilder's forms (src/ncomp: each with its
  members and events, the same for C and gxBasic), on NAppGUI (the npgui library).

  A component's object is a TNCComponent: the form makes it for each control, menu item,
  timer, dialog ... of its .nform (its unit's $R) and binds it to the run time's (FBind);
  one the program makes that is not in a cell (a timer, a dialog, an image list) binds
  itself as it is first used. Its properties and methods are the descriptors' (ncompgen
  writes the units' classes: nc<unit>.inc), reached through NCGet, NCSet and NCCall; its
  events come from npgui as the components' numbers (ne...). A control of a cell is a
  TControl: Enabled, Visible, SetFocus. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Types, Graphics;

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

type
  TModalResult = Integer;
  TCaption = string;
  { Graphics' (Delphi's Controls has it from there) }
  TColor = Graphics.TColor;
  TKeyPressEvent = procedure(Sender: TObject; var Key: Char) of object;
  TMouseButton = (mbLeft, mbRight, mbMiddle);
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
  protected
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
    procedure Timer; virtual;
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
  end;

  { a component's sub-object (a font dialog's Font): its members are the component's, under a prefix }
  TNCSub = class(TObject)
  protected
    FOwner: TNCComponent;
    FPrefix: string;
  public
    constructor Create(AOwner: TNCComponent; const APrefix: string);
  end;

  { a control in a cell of a form's layout }
  TControl = class(TNCComponent)
  private
    FWindow: Pointer;
    function GetEnabled: Boolean;
    procedure SetEnabled(Value: Boolean);
    function GetVisible: Boolean;
    procedure SetVisible(Value: Boolean);
    function GetHandle: Pointer;
    function GetNPKind: Integer;
  public
    { the form's window, for SetFocus }
    procedure NPSetWindow(AWindow: Pointer);
    procedure SetFocus;
    { drawn again (a paint box's, a picture box's, a shape's: its OnPaint runs) }
    procedure Invalidate;
    procedure Repaint;
    procedure Refresh;
    procedure Update;
    { NAppGUI's control; nform's kind }
    property Handle: Pointer read GetHandle;
    property NPKind: Integer read GetNPKind;
    property Enabled: Boolean read GetEnabled write SetEnabled;
    property Visible: Boolean read GetVisible write SetVisible;
  end;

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

var
  { Forms': a button's ModalResult to its form }
  NPModalHook: procedure(AOwner: TComponent; R: TModalResult);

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
function npg_member(Bind: Pointer; const Name: string; Op: Integer; Args: PNCVal; N: Integer; var Out: TNCVal): Integer; external;
function npg_cstr(S: PAnsiChar): string; external;
function npg_bind_control(Bind: Pointer): Pointer; external;
function npg_bind_kind(Bind: Pointer): Integer; external;
procedure npg_focus(Window, Ctl: Pointer); external;
procedure npg_forget(Obj: Pointer); external;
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

{$I nccontrols.inc}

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
    FBind := npg_bind_alone(NCWord, Self);
  Result := FBind;
end;

procedure TNCComponent.NPAttach(ABind: Pointer);
begin
  { one it made itself (a timer, as it was made) goes: the form's is the one }
  if (FBind <> nil) and (FBind <> ABind) then
    npg_unbind(FBind);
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
    neTimer: Timer;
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
    FOnClick(Self);
end;

procedure TNCComponent.Change;
begin
  if Assigned(FOnChange) then
    FOnChange(Self);
end;

procedure TNCComponent.Timer;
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

{ TNCSub }

constructor TNCSub.Create(AOwner: TNCComponent; const APrefix: string);
begin
  inherited Create;
  FOwner := AOwner;
  FPrefix := APrefix;
end;

{ TControl }

procedure TControl.NPSetWindow(AWindow: Pointer);
begin
  FWindow := AWindow;
end;

function TControl.GetEnabled: Boolean;
begin
  Result := (FBind = nil) or (NCGet(Self, 'Enabled', nil, 0).I <> 0);
end;

procedure TControl.SetEnabled(Value: Boolean);
begin
  NCSet(Self, 'Enabled', NCArgB(Value));
end;

function TControl.GetVisible: Boolean;
begin
  Result := (FBind = nil) or (NCGet(Self, 'Visible', nil, 0).I <> 0);
end;

procedure TControl.SetVisible(Value: Boolean);
begin
  NCSet(Self, 'Visible', NCArgB(Value));
end;

function TControl.GetHandle: Pointer;
begin
  Result := npg_bind_control(FBind);
end;

function TControl.GetNPKind: Integer;
begin
  Result := npg_bind_kind(FBind);
end;

procedure TControl.SetFocus;
begin
  npg_focus(FWindow, Handle);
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

{ TNCItems }

constructor TNCItems.Create(AOwner: TNCComponent);
begin
  inherited Create;
  FOwner := AOwner;
end;

function TNCItems.Ctl: Pointer;
begin
  Result := npg_bind_control(FOwner.FBind);
end;

function TNCItems.Kind: Integer;
begin
  Result := npg_bind_kind(FOwner.FBind);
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

end.
