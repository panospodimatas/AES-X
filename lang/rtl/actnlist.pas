unit ActnList;
{ gxPascal's ActnList: TActionList and its TActions, Delphi's: one command of the program -- its Caption, Hint, ShortCut,
  ImageIndex, Enabled, Checked, Visible and OnExecute -- that buttons, check boxes, tool buttons and menu items share by
  their Action. They follow it as it changes, but for what the program sets of theirs afterwards; OnUpdate runs while the
  program is idle, so an action can say itself when it is there. A shortcut works in the form its list is on; a data
  module's actions have theirs by the menu items they are the Action of.

  The list keeps gxPascal's own actions by name too, those with no object: Add, Execute, IsEnabled, SetEnabled with a
  name, and OnNotify with ActionName (ncactnlist.inc, ncompgen's from the descriptors in src/ncomp/ncdesc.c). A form
  file's OnExecute of a list is OnExecute for a method as Delphi's (Action, Handled), OnNotify for one with a Sender. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Graphics, Controls, Menus;

{$DEFINE NC_OWN_TActionList}
{$I ncactnlist.inc}

type
  TActionList = class;
  TActionEvent = procedure(Action: TBasicAction; var Handled: Boolean) of object;
  THintEvent = procedure(var HintStr: string; var CanShow: Boolean) of object;
  { the actions work, wait as they are, or wait and are shown enabled }
  TActionListState = (asNormal, asSuspended, asSuspendedEnabled);

  TContainedAction = class(TBasicAction)
  private
    FCategory: string;
    FActionList: TActionList;
    procedure SetActionList(Value: TActionList);
    function GetIndex: Integer;
    procedure SetIndex(Value: Integer);
  protected
    procedure SetParentComponent(Value: TComponent); override;
  public
    destructor Destroy; override;
    function GetParentComponent: TComponent; override;
    function HasParent: Boolean; override;
    function Execute: Boolean; override;
    function Update: Boolean; override;
    property ActionList: TActionList read FActionList write SetActionList;
    property Category: string read FCategory write FCategory;
    property Index: Integer read GetIndex write SetIndex;
  end;
  TContainedActionClass = class of TContainedAction;

  TCustomAction = class(TContainedAction)
  private
    FHandle: Pointer;
    FAutoCheck: Boolean;
    FGroupIndex: Integer;
    FHelpContext: Integer;
    FDisableIfNoHandler: Boolean;
    FOnHint: THintEvent;
    function GetCaption: string;
    procedure SetCaption(const Value: string);
    function GetHint: string;
    procedure SetHint(const Value: string);
    function GetEnabled: Boolean;
    procedure SetEnabled(Value: Boolean);
    function GetVisible: Boolean;
    procedure SetVisible(Value: Boolean);
    function GetChecked: Boolean;
    procedure SetChecked(Value: Boolean);
    function GetShortCut: TShortCut;
    procedure SetShortCut(Value: TShortCut);
    function GetImageIndex: Integer;
    procedure SetImageIndex(Value: Integer);
    procedure SetGroupIndex(Value: Integer);
  protected
    procedure SetName(const NewName: TComponentName); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    function NPHandle: Pointer; override;
    { its OnUpdate first; not Enabled: nothing }
    function Execute: Boolean; override;
    property Caption: string read GetCaption write SetCaption;
    { Execute turns Checked }
    property AutoCheck: Boolean read FAutoCheck write FAutoCheck;
    property Checked: Boolean read GetChecked write SetChecked;
    property Enabled: Boolean read GetEnabled write SetEnabled;
    { one Checked of those with the same, but 0, in its list }
    property GroupIndex: Integer read FGroupIndex write SetGroupIndex;
    { kept }
    property HelpContext: Integer read FHelpContext write FHelpContext;
    { with nothing that runs it (OnExecute, its list's or the program's events) it is not Enabled }
    property DisableIfNoHandler: Boolean read FDisableIfNoHandler write FDisableIfNoHandler;
    property Hint: string read GetHint write SetHint;
    property ImageIndex: Integer read GetImageIndex write SetImageIndex;
    property ShortCut: TShortCut read GetShortCut write SetShortCut;
    property Visible: Boolean read GetVisible write SetVisible;
    property OnHint: THintEvent read FOnHint write FOnHint;
  end;

  TAction = class(TCustomAction)
  public
    constructor Create(AOwner: TComponent); override;
  end;

  TActionList = class(TCustomActionList)
  private
    FActions: TList;
    FImages: TImageList;
    FState: TActionListState;
    FOnExecuteAction: TActionEvent;
    FOnUpdateAction: TActionEvent;
    FOnChange: TNotifyEvent;
    function GetAction(Index: Integer): TContainedAction;
    function GetActionCount: Integer;
    procedure AddAction(Action: TContainedAction);
    procedure RemoveAction(Action: TContainedAction);
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    { the list's events: True: one has done it }
    function ExecuteAction(Action: TBasicAction): Boolean;
    function UpdateAction(Action: TBasicAction): Boolean;
    { its actions' OnUpdate now }
    procedure UpdateActions;
    property Actions[Index: Integer]: TContainedAction read GetAction; default;
    property ActionCount: Integer read GetActionCount;
    property Images: TImageList read FImages write FImages;
    property State: TActionListState read FState write FState;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
    property OnExecute: TActionEvent read FOnExecuteAction write FOnExecuteAction;
    property OnUpdate: TActionEvent read FOnUpdateAction write FOnUpdateAction;
    { an action with a name and no object: ActionName says which }
    property OnNotify: TNotifyEvent read FOnExecute write FOnExecute;
  end;

var
  { Forms': the program's OnActionExecute and OnActionUpdate, then what has the keys, its form, the main form as the
    action's target }
  NPAppAction: function(Action: TBasicAction; Update: Boolean): Boolean = nil;

implementation

function npg_action_new(Obj: Pointer): Pointer; external;
procedure npg_drop(C: Pointer); external;
function npg_cstr(P: PAnsiChar): string; external;
function npg_bind_control(Bind: Pointer): Pointer; external;
function ax_move_component(C, Parent: Pointer; Index: Integer): Integer; cdecl; external;
function ax_form_of(C: Pointer): Pointer; cdecl; external;
procedure ax_set_name(C: Pointer; S: PAnsiChar); cdecl; external;
procedure ax_set_caption(C: Pointer; S: PAnsiChar); cdecl; external;
function ax_caption(C: Pointer): PAnsiChar; cdecl; external;
procedure ax_set_enabled(C: Pointer; Value: Integer); cdecl; external;
function ax_enabled(C: Pointer): Integer; cdecl; external;
procedure ax_set_visible(C: Pointer; Value: Integer); cdecl; external;
function ax_visible(C: Pointer): Integer; cdecl; external;
procedure ax_set_checked(C: Pointer; Value: Integer); cdecl; external;
function ax_checked(C: Pointer): Integer; cdecl; external;
procedure ax_set_short_cut(C: Pointer; S: PAnsiChar); cdecl; external;
function ax_short_cut(C: Pointer): PAnsiChar; cdecl; external;
procedure ax_set_image_index(C: Pointer; I: Integer); cdecl; external;
function ax_image_index(C: Pointer): Integer; cdecl; external;
procedure ax_set_hint(C: Pointer; S: PAnsiChar); cdecl; external;
function ax_hint(C: Pointer): PAnsiChar; cdecl; external;

{$I ncactnlist_imp.inc}

{ ---- TContainedAction ---- }

destructor TContainedAction.Destroy;
begin
  ActionList := nil;
  inherited Destroy;
end;

procedure TContainedAction.SetActionList(Value: TActionList);
begin
  if Value = FActionList then
    Exit;
  if FActionList <> nil then
    FActionList.RemoveAction(Self);
  if Value <> nil then
    Value.AddAction(Self);
end;

function TContainedAction.GetIndex: Integer;
begin
  Result := -1;
  if FActionList <> nil then
    Result := FActionList.FActions.IndexOf(Self);
end;

procedure TContainedAction.SetIndex(Value: Integer);
begin
  if FActionList = nil then
    Exit;
  if Value < 0 then
    Value := 0;
  if Value >= FActionList.ActionCount then
    Value := FActionList.ActionCount - 1;
  FActionList.FActions.Move(Index, Value);
end;

procedure TContainedAction.SetParentComponent(Value: TComponent);
begin
  if Value is TActionList then
    ActionList := TActionList(Value);
end;

function TContainedAction.GetParentComponent: TComponent;
begin
  if FActionList <> nil then
    Result := FActionList
  else
    Result := inherited GetParentComponent;
end;

function TContainedAction.HasParent: Boolean;
begin
  Result := (FActionList <> nil) or inherited HasParent;
end;

function TContainedAction.Execute: Boolean;
begin
  Result := (FActionList <> nil) and FActionList.ExecuteAction(Self) or inherited Execute or
    Assigned(NPAppAction) and NPAppAction(Self, False);
end;

function TContainedAction.Update: Boolean;
begin
  Result := (FActionList <> nil) and FActionList.UpdateAction(Self) or inherited Update or
    Assigned(NPAppAction) and NPAppAction(Self, True);
end;

{ ---- TCustomAction ---- }

constructor TCustomAction.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FHandle := npg_action_new(Self);
end;

destructor TCustomAction.Destroy;
begin
  inherited Destroy;
  npg_drop(FHandle);
  FHandle := nil;
end;

function TCustomAction.NPHandle: Pointer;
begin
  Result := FHandle;
end;

procedure TCustomAction.Assign(Source: TPersistent);
begin
  if Source is TCustomAction then
  begin
    AutoCheck := TCustomAction(Source).AutoCheck;
    Caption := TCustomAction(Source).Caption;
    Checked := TCustomAction(Source).Checked;
    Enabled := TCustomAction(Source).Enabled;
    GroupIndex := TCustomAction(Source).GroupIndex;
    HelpContext := TCustomAction(Source).HelpContext;
    Hint := TCustomAction(Source).Hint;
    ImageIndex := TCustomAction(Source).ImageIndex;
    ShortCut := TCustomAction(Source).ShortCut;
    Visible := TCustomAction(Source).Visible;
    OnExecute := TCustomAction(Source).OnExecute;
    OnUpdate := TCustomAction(Source).OnUpdate;
    OnHint := TCustomAction(Source).OnHint;
  end
  else
    inherited Assign(Source);
end;

procedure TCustomAction.SetName(const NewName: TComponentName);
var
  Told: Boolean;
begin
  { an action the program makes: its caption is its name, till it has another (a form file's says its own) }
  Told := (Caption = Name) and not (csLoading in ComponentState);
  inherited SetName(NewName);
  ax_set_name(FHandle, PAnsiChar(string(NewName)));
  if Told then
    Caption := NewName;
end;

function TCustomAction.GetCaption: string;
begin
  Result := npg_cstr(ax_caption(FHandle));
end;

procedure TCustomAction.SetCaption(const Value: string);
begin
  ax_set_caption(FHandle, PAnsiChar(Value));
end;

function TCustomAction.GetHint: string;
begin
  Result := npg_cstr(ax_hint(FHandle));
end;

procedure TCustomAction.SetHint(const Value: string);
begin
  ax_set_hint(FHandle, PAnsiChar(Value));
end;

function TCustomAction.GetEnabled: Boolean;
begin
  Result := ax_enabled(FHandle) <> 0;
end;

procedure TCustomAction.SetEnabled(Value: Boolean);
begin
  if Value <> Enabled then
    ax_set_enabled(FHandle, Ord(Value));
end;

function TCustomAction.GetVisible: Boolean;
begin
  Result := ax_visible(FHandle) <> 0;
end;

procedure TCustomAction.SetVisible(Value: Boolean);
begin
  if Value <> Visible then
    ax_set_visible(FHandle, Ord(Value));
end;

function TCustomAction.GetChecked: Boolean;
begin
  Result := ax_checked(FHandle) <> 0;
end;

procedure TCustomAction.SetChecked(Value: Boolean);
var
  I: Integer;
  A: TContainedAction;
begin
  if Value = Checked then
    Exit;
  ax_set_checked(FHandle, Ord(Value));
  if Value and (FGroupIndex > 0) and (ActionList <> nil) then
    for I := 0 to ActionList.ActionCount - 1 do
    begin
      A := ActionList[I];
      if (A <> Self) and (A is TCustomAction) and (TCustomAction(A).FGroupIndex = FGroupIndex) then
        TCustomAction(A).Checked := False;
    end;
end;

procedure TCustomAction.SetGroupIndex(Value: Integer);
var
  I: Integer;
  A: TContainedAction;
begin
  if Value = FGroupIndex then
    Exit;
  FGroupIndex := Value;
  if Checked and (Value > 0) and (ActionList <> nil) then
    for I := 0 to ActionList.ActionCount - 1 do
    begin
      A := ActionList[I];
      if (A <> Self) and (A is TCustomAction) and TCustomAction(A).Checked and
        (TCustomAction(A).FGroupIndex = Value) then
      begin
        Checked := False;
        Exit;
      end;
    end;
end;

function TCustomAction.GetShortCut: TShortCut;
begin
  Result := TextToShortCut(npg_cstr(ax_short_cut(FHandle)));
end;

procedure TCustomAction.SetShortCut(Value: TShortCut);
begin
  ax_set_short_cut(FHandle, PAnsiChar(ShortCutToText(Value)));
end;

function TCustomAction.GetImageIndex: Integer;
begin
  Result := ax_image_index(FHandle);
end;

procedure TCustomAction.SetImageIndex(Value: Integer);
begin
  ax_set_image_index(FHandle, Value);
end;

function TCustomAction.Execute: Boolean;
begin
  Result := False;
  if (ActionList <> nil) and (ActionList.State <> asNormal) then
    Exit;
  Update;
  if Enabled and FAutoCheck then
    if not Checked or (FGroupIndex = 0) then
      Checked := not Checked;
  Result := Enabled and inherited Execute;
end;

constructor TAction.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  DisableIfNoHandler := True;
end;

{ ---- TActionList ---- }

constructor TActionList.Create(AOwner: TComponent);
begin
  FActions := TList.Create;
  inherited Create(AOwner);
end;

destructor TActionList.Destroy;
begin
  while FActions.Count > 0 do
    TObject(FActions.Last).Free;
  inherited Destroy;
  FActions.Free;
end;

procedure TActionList.NPAttach(ABind: Pointer);
var
  I: Integer;
  H, F: Pointer;
begin
  inherited NPAttach(ABind);
  H := npg_bind_control(ABind);
  if H = nil then
    Exit;
  { one the program makes: on its form, for the shortcuts }
  if Owner is TWinControl then
  begin
    F := ax_form_of(TWinControl(Owner).Handle);
    if F <> ax_form_of(H) then
      ax_move_component(H, F, -1);
  end;
  for I := 0 to FActions.Count - 1 do
    ax_move_component(TContainedAction(FActions[I]).NPHandle, H, -1);
end;

procedure TActionList.AddAction(Action: TContainedAction);
begin
  FActions.Add(Action);
  Action.FActionList := Self;
  if (Action.NPHandle <> nil) and (NPHandle <> nil) then
    ax_move_component(Action.NPHandle, NPHandle, -1);
  if Assigned(FOnChange) then
    FOnChange(Self);
end;

procedure npg_action_out(C: Pointer); external;

procedure TActionList.RemoveAction(Action: TContainedAction);
begin
  FActions.Remove(Action);
  Action.FActionList := nil;
  npg_action_out(Action.NPHandle);
  if Assigned(FOnChange) and not (csDestroying in ComponentState) then
    FOnChange(Self);
end;

function TActionList.GetAction(Index: Integer): TContainedAction;
begin
  Result := TContainedAction(FActions[Index]);
end;

function TActionList.GetActionCount: Integer;
begin
  Result := FActions.Count;
end;

function TActionList.ExecuteAction(Action: TBasicAction): Boolean;
begin
  Result := False;
  if Assigned(FOnExecuteAction) then
    FOnExecuteAction(Action, Result);
end;

function TActionList.UpdateAction(Action: TBasicAction): Boolean;
begin
  Result := False;
  if Assigned(FOnUpdateAction) then
    FOnUpdateAction(Action, Result);
end;

procedure TActionList.UpdateActions;
var
  I: Integer;
begin
  for I := 0 to FActions.Count - 1 do
    TContainedAction(FActions[I]).Update;
end;

end.
