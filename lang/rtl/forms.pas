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
  form (the first one CreateForm made) and lets the loop go on when the program's
  body ends; code after Application.Run runs before the loop, not after it. The
  program ends as its main form closes. An exception that leaves an event handler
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
  SysUtils, Classes, Graphics, Controls;

type
  TCloseAction = (caNone, caHide, caFree, caMinimize);
  { an MDI form's children are its MDIChildren: shown as they are made, in its window; the form of the .xfm says so
    (FormStyle), or the program before the form shows }
  TFormStyle = (fsNormal, fsMDIChild, fsMDIForm, fsStayOnTop);
  TWindowState = (wsNormal, wsMinimized, wsMaximized);
  TTileMode = (tbHorizontal, tbVertical);
  TCloseEvent = procedure(Sender: TObject; var Action: TCloseAction) of object;
  TCloseQueryEvent = procedure(Sender: TObject; var CanClose: Boolean) of object;
  TExceptionEvent = procedure(Sender: TObject; E: Exception) of object;

  TForm = class;
  TFormClass = class of TForm;
  TFormBinder = procedure(AForm: TForm);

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
    FKeyPreview: Boolean;
    FOnLanguageChange: TNotifyEvent;
    FTileMode: TTileMode;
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
  protected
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
    procedure DoHide; virtual;
    procedure DoClose(var Action: TCloseAction); virtual;
  public
    procedure Paint; override;
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Show;
    procedure Hide;
    procedure Close;
    function ShowModal: Integer; virtual;
    function CloseQuery: Boolean; virtual;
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
    { a menu item (TMenuItem): the list of the children goes under what it has }
    property WindowMenu: TNCComponent read GetWindowMenu write SetWindowMenu;
    property KeyPreview: Boolean read FKeyPreview write FKeyPreview;
    property OnPaint: TNotifyEvent read FOnPaint write FOnPaint;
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

  TApplication = class(TComponent)
  private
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
    procedure ProcessMessages;
    procedure ShowException(E: Exception);
    function MessageBox(const Text, Caption: string; Flags: Longint): Integer;
    procedure NPFreeReleased;
    property MainForm: TForm read FMainForm;
    property Title: string read FTitle write FTitle;
    { Delphi 2007's, which its programs set: every window is on the taskbar here }
    property MainFormOnTaskbar: Boolean read FMainFormOnTaskbar write FMainFormOnTaskbar;
    property Terminated: Boolean read FTerminated;
    property OnException: TExceptionEvent read FOnException write FOnException;
  end;

{$I ncforms.inc}

var
  Application: TApplication;

{ The .nform binders: the compiler's, one for each form's class }
procedure RegisterFormBinder(AClass: TClass; Binder: TFormBinder);

implementation

uses
  Types;

const
  { npg_mdi's }
  MDI_STYLE = 0;
  MDI_SETSTYLE = 1;
  MDI_COUNT = 2;
  MDI_ARRANGE = 3;
  MDI_NEXT = 4;
  MDI_STATE = 5;
  MDI_SETSTATE = 6;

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
procedure npg_terminate; external;
procedure npg_set_dispatch(Fn: TNPGDispatch); external;
procedure npg_set_destroy(Fn: TNPGDestroy); external;
function npg_msgbox(const Text: string; Flags: Integer; const Title: string): Integer; external;
function npg_surface(Layout, Obj: Pointer): Pointer; external;
procedure npg_surface_free(Surface: Pointer); external;
procedure npg_surface_window(Surface, Window: Pointer); external;
procedure npg_surface_focus(Surface: Pointer); external;
procedure npg_surface_canvas(Surface, Canvas: Pointer); external;
function npg_surface_begin(Surface: Pointer): Integer; external;
procedure npg_surface_end(Surface: Pointer); external;
procedure npg_surface_mouse(Surface: Pointer; var Button, Shift, X, Y: Integer); external;
function npg_surface_shift(Surface: Pointer): Integer; external;
procedure npg_surface_color(Surface: Pointer; Color: Integer); external;
procedure npg_surface_invalidate(Surface: Pointer); external;
procedure npg_client_size(Surface, Window: Pointer; var W, H: Integer); external;
procedure npg_set_client_size(Surface, Window: Pointer; W, H: Integer); external;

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

constructor TForm.Create(AOwner: TComponent);
var
  B: TFormBinder;
begin
  inherited Create(AOwner);
  FCanvas := TCanvas.Create;
  FColor := clBtnFace;
  FEnabled := True;
  B := FindBinder(ClassType);
  if Assigned(B) then
    B(Self);
  if FWindow = nil then
    NPSetLayout(npg_layout_empty, nil, nil, nil, ClassName);
  DoCreate;
  if FormStyle = fsMDIChild then
    Show;
end;

function ax_active_control(Form: Pointer): Pointer; cdecl; external;

function TForm.GetActiveControl: TWinControl;
var
  A: Pointer;
  I: Integer;
begin
  Result := nil;
  A := ax_active_control(FWindow);
  if A <> nil then
    for I := 0 to ComponentCount - 1 do
      if (Components[I] is TWinControl) and (TWinControl(Components[I]).Parent <> nil) and
        (TWinControl(Components[I]).Handle = A) then
      begin
        Result := TWinControl(Components[I]);
        Exit;
      end;
end;

procedure TForm.SetActiveControl(Value: TWinControl);
begin
  if Value <> nil then
    Value.SetFocus;
end;

destructor TForm.Destroy;
begin
  DoDestroy;
  if (Application <> nil) and (Application.FMainForm = Self) then
    Application.FMainForm := nil;
  if FShown then
    npg_window_hide(FWindow);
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
end;

function TForm.NPAdd(AClass: TNCComponentClass; AIndex: Integer; const AName: string): TNCComponent;
begin
  Result := AClass.Create(Self);
  Result.Name := AName;
  Result.NPAttach(npg_bind(FDefs, AIndex, FNF, FLayout, FWindow, Result));
end;

function TForm.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
var
  MB, MS, MX, MY: Integer;
  P: ^SmallInt;
  W: Word;
  K: Char;
begin
  Result := 0;
  case Event of
    neClose: Close;
    neLanguage:
      if Assigned(FOnLanguageChange) then
        FOnLanguageChange(Self);
    neResize: Resize;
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
  end;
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
  if FSurface <> nil then
    npg_surface_color(FSurface, Value)
  else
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
  npg_window_show(FWindow);
  npg_surface_focus(FSurface);
  DoShow;
end;

procedure TForm.Hide;
begin
  if not FShown then
    Exit;
  FShown := False;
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
  FTitle := ChangeFileExt(ExtractFileName(ParamStr(0)), '');
end;

destructor TApplication.Destroy;
begin
  NPFreeReleased;
  DestroyComponents;
  FReleased.Free;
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
    FMainForm := TForm(C);
end;

procedure TApplication.Run;
begin
  if FMainForm <> nil then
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
end;

procedure TApplication.ShowException(E: Exception);
begin
  if Assigned(FOnException) then
    FOnException(Self, E)
  else
    npg_msgbox(E.Message, $10, FTitle);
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
      Result := TNCComponent(Obj).NPEvent(Event, Key);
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
  Application.Free;
  Application := nil;
end;

{$I ncforms_imp.inc}

procedure NPModal(AOwner: TComponent; R: TModalResult);
begin
  if AOwner is TForm then
    TForm(AOwner).ModalResult := R;
end;

initialization
  Application := TApplication.Create(nil);
  npg_set_dispatch(@NPDispatch);
  npg_set_destroy(@NPDestroy);
  NPModalHook := @NPModal;

finalization
  Application.Free;
  Application := nil;
end.
