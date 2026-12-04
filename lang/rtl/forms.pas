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
  TPaintBox. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Graphics, Controls;

type
  TCloseAction = (caNone, caHide, caFree, caMinimize);
  TCloseEvent = procedure(Sender: TObject; var Action: TCloseAction) of object;
  TCloseQueryEvent = procedure(Sender: TObject; var CanClose: Boolean) of object;
  TExceptionEvent = procedure(Sender: TObject; E: Exception) of object;

  TForm = class;
  TFormClass = class of TForm;
  TFormBinder = procedure(AForm: TForm);

  TForm = class(TComponent)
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
    FOnPaint: TNotifyEvent;
    FOnClick: TNotifyEvent;
    FOnDblClick: TNotifyEvent;
    FOnMouseDown: TMouseEvent;
    FOnMouseMove: TMouseMoveEvent;
    FOnMouseUp: TMouseEvent;
    FOnKeyDown: TKeyEvent;
    FOnKeyUp: TKeyEvent;
    FOnKeyPress: TKeyPressEvent;
    FOnLanguageChange: TNotifyEvent;
    procedure SetColor(Value: TColor);
    function GetClientWidth: Integer;
    function GetClientHeight: Integer;
    procedure SetClientWidth(Value: Integer);
    procedure SetClientHeight(Value: Integer);
    procedure SetCaption(const Value: string);
    procedure SetModalResult(Value: TModalResult);
    procedure SetVisible(Value: Boolean);
  protected
    procedure DoCreate; virtual;
    procedure DoDestroy; virtual;
    procedure DoShow; virtual;
    procedure DoHide; virtual;
    procedure DoClose(var Action: TCloseAction); virtual;
    procedure Paint; virtual;
    procedure Click; virtual;
    procedure DblClick; virtual;
    procedure MouseDown(Button: TMouseButton; Shift: TShiftState; X, Y: Integer); virtual;
    procedure MouseMove(Shift: TShiftState; X, Y: Integer); virtual;
    procedure MouseUp(Button: TMouseButton; Shift: TShiftState; X, Y: Integer); virtual;
    procedure KeyDown(var Key: Word; Shift: TShiftState); virtual;
    procedure KeyUp(var Key: Word; Shift: TShiftState); virtual;
    procedure KeyPress(var Key: Char); virtual;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Show;
    procedure Hide;
    procedure Close;
    function ShowModal: Integer; virtual;
    function CloseQuery: Boolean; virtual;
    { freed once the event that asks it is over }
    procedure Release;
    { what the .xfm's binder calls }
    { ALayout: the AESXCL form, ADefs: the table of its components (the compiler's glue); ANF, AMenuBar: nil }
    procedure NPSetLayout(ALayout, AMenuBar, ANF, ADefs: Pointer; const ATitle: string);
    { the component of line AIndex of the table, an object of AClass }
    function NPAdd(AClass: TNCComponentClass; AIndex: Integer; const AName: string): TNCComponent;
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer;
    { drawn again: OnPaint runs }
    procedure Invalidate;
    procedure Repaint;
    procedure Refresh;
    property Handle: Pointer read FWindow;
    property Canvas: TCanvas read FCanvas;
    property Color: TColor read FColor write SetColor;
    property ClientWidth: Integer read GetClientWidth write SetClientWidth;
    property ClientHeight: Integer read GetClientHeight write SetClientHeight;
    property Width: Integer read GetClientWidth write SetClientWidth;
    property Height: Integer read GetClientHeight write SetClientHeight;
    { Delphi's: the form's key events come first; a form that draws on itself has them all }
    property KeyPreview: Boolean read FKeyPreview write FKeyPreview;
    property OnPaint: TNotifyEvent read FOnPaint write FOnPaint;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
    property OnDblClick: TNotifyEvent read FOnDblClick write FOnDblClick;
    property OnMouseDown: TMouseEvent read FOnMouseDown write FOnMouseDown;
    property OnMouseMove: TMouseMoveEvent read FOnMouseMove write FOnMouseMove;
    property OnMouseUp: TMouseEvent read FOnMouseUp write FOnMouseUp;
    property OnKeyDown: TKeyEvent read FOnKeyDown write FOnKeyDown;
    property OnKeyUp: TKeyEvent read FOnKeyUp write FOnKeyUp;
    property OnKeyPress: TKeyPressEvent read FOnKeyPress write FOnKeyPress;
    property Caption: string read FCaption write SetCaption;
    property ModalResult: TModalResult read FModalResult write SetModalResult;
    property Visible: Boolean read FShown write SetVisible;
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
  B := FindBinder(ClassType);
  if Assigned(B) then
    B(Self);
  if FWindow = nil then
    NPSetLayout(npg_layout_empty, nil, nil, nil, ClassName);
  DoCreate;
end;

destructor TForm.Destroy;
begin
  DoDestroy;
  if (Application <> nil) and (Application.FMainForm = Self) then
    Application.FMainForm := nil;
  if FShown then
    npg_window_hide(FWindow);
  DestroyComponents;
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
  if Result is TControl then
    TControl(Result).NPSetWindow(FWindow);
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

procedure TForm.Click;
begin
  if Assigned(FOnClick) then
    FOnClick(Self);
end;

procedure TForm.DblClick;
begin
  if Assigned(FOnDblClick) then
    FOnDblClick(Self);
end;

procedure TForm.MouseDown(Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  if Assigned(FOnMouseDown) then
    FOnMouseDown(Self, Button, Shift, X, Y);
end;

procedure TForm.MouseMove(Shift: TShiftState; X, Y: Integer);
begin
  if Assigned(FOnMouseMove) then
    FOnMouseMove(Self, Shift, X, Y);
end;

procedure TForm.MouseUp(Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  if Assigned(FOnMouseUp) then
    FOnMouseUp(Self, Button, Shift, X, Y);
end;

procedure TForm.KeyDown(var Key: Word; Shift: TShiftState);
begin
  if Assigned(FOnKeyDown) then
    FOnKeyDown(Self, Key, Shift);
end;

procedure TForm.KeyUp(var Key: Word; Shift: TShiftState);
begin
  if Assigned(FOnKeyUp) then
    FOnKeyUp(Self, Key, Shift);
end;

procedure TForm.KeyPress(var Key: Char);
begin
  if Assigned(FOnKeyPress) then
    FOnKeyPress(Self, Key);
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

procedure TForm.SetColor(Value: TColor);
begin
  FColor := Value;
  npg_surface_color(FSurface, Value);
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
begin
  CanClose := True;
  if Assigned(FOnCloseQuery) then
    FOnCloseQuery(Self, CanClose);
  Result := CanClose;
end;

procedure TForm.Close;
var
  Action: TCloseAction;
begin
  if not CloseQuery then
    Exit;
  Action := caHide;
  DoClose(Action);
  if Action = caNone then
    Exit;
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
    if TObject(Obj) is TForm then
      Result := TForm(Obj).NPEvent(Event, Key)
    else if TObject(Obj) is TNCComponent then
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
