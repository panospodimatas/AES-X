unit StdActns;
{ gxPascal's StdActns: Delphi's actions that work without a handler: Cut, Copy, Paste, Select All and Delete for the edit
  field, memo, rich or code editor that has the keys (or their Control), Close, Cascade, Tile ... for an MDI form's
  children, Exit for the program; Open, Save As, Font and Colour have their Dialog, and OnAccept once the user has chosen.
  Each is Enabled while there is something it can do. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Classes, Controls, Forms, ActnList, Dialogs;

type
  { from this for a program's own: Execute runs ExecuteTarget }
  THintAction = class(TCustomAction)
  end;

  TEditAction = class(TAction)
  private
    FControl: TWinControl;
    procedure SetControl(Value: TWinControl);
  protected
    { the edit's selection has characters }
    function HasSelection(Target: TObject): Boolean;
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
  public
    destructor Destroy; override;
    function HandlesTarget(Target: TObject): Boolean; override;
    procedure UpdateTarget(Target: TObject); override;
    { nil: the one that has the keys }
    property Control: TWinControl read FControl write SetControl;
  end;

  TEditCut = class(TEditAction)
  public
    procedure ExecuteTarget(Target: TObject); override;
  end;

  TEditCopy = class(TEditAction)
  public
    procedure ExecuteTarget(Target: TObject); override;
  end;

  TEditPaste = class(TEditAction)
  public
    procedure UpdateTarget(Target: TObject); override;
    procedure ExecuteTarget(Target: TObject); override;
  end;

  TEditSelectAll = class(TEditAction)
  public
    procedure UpdateTarget(Target: TObject); override;
    procedure ExecuteTarget(Target: TObject); override;
  end;

  { the edit's last change (its CanUndo) }
  TEditUndo = class(TEditAction)
  public
    procedure UpdateTarget(Target: TObject); override;
    procedure ExecuteTarget(Target: TObject); override;
  end;

  TEditDelete = class(TEditAction)
  public
    procedure ExecuteTarget(Target: TObject); override;
  end;

  { an MDI form's: its Form, or the main form }
  TWindowAction = class(TAction)
  private
    FForm: TForm;
    procedure SetForm(Value: TForm);
  protected
    function GetForm(Target: TObject): TForm;
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
  public
    destructor Destroy; override;
    function HandlesTarget(Target: TObject): Boolean; override;
    procedure UpdateTarget(Target: TObject); override;
    property Form: TForm read FForm write SetForm;
  end;

  TWindowClose = class(TWindowAction)
  public
    procedure ExecuteTarget(Target: TObject); override;
  end;

  TWindowCascade = class(TWindowAction)
  public
    procedure ExecuteTarget(Target: TObject); override;
  end;

  TWindowTileHorizontal = class(TWindowAction)
  public
    procedure ExecuteTarget(Target: TObject); override;
  end;

  TWindowTileVertical = class(TWindowAction)
  public
    procedure ExecuteTarget(Target: TObject); override;
  end;

  TWindowMinimizeAll = class(TWindowAction)
  public
    procedure ExecuteTarget(Target: TObject); override;
  end;

  TWindowArrange = class(TWindowAction)
  public
    procedure ExecuteTarget(Target: TObject); override;
  end;

  TFileExit = class(TCustomAction)
  public
    function HandlesTarget(Target: TObject): Boolean; override;
    procedure ExecuteTarget(Target: TObject); override;
  end;

  TCommonDialogAction = class(TCustomAction)
  private
    FExecuteResult: Boolean;
    FBeforeExecute: TNotifyEvent;
    FOnAccept: TNotifyEvent;
    FOnCancel: TNotifyEvent;
  protected
    function RunDialog: Boolean; virtual; abstract;
  public
    function HandlesTarget(Target: TObject): Boolean; override;
    procedure ExecuteTarget(Target: TObject); override;
    { the user has chosen }
    property ExecuteResult: Boolean read FExecuteResult;
    property BeforeExecute: TNotifyEvent read FBeforeExecute write FBeforeExecute;
    property OnAccept: TNotifyEvent read FOnAccept write FOnAccept;
    property OnCancel: TNotifyEvent read FOnCancel write FOnCancel;
  end;

  TFileOpen = class(TCommonDialogAction)
  private
    FDialog: TOpenDialog;
  protected
    function RunDialog: Boolean; override;
  public
    constructor Create(AOwner: TComponent); override;
    property Dialog: TOpenDialog read FDialog;
  end;

  TFileSaveAs = class(TCommonDialogAction)
  private
    FDialog: TSaveDialog;
  protected
    function RunDialog: Boolean; override;
  public
    constructor Create(AOwner: TComponent); override;
    property Dialog: TSaveDialog read FDialog;
  end;

  TFontEdit = class(TCommonDialogAction)
  private
    FDialog: TFontDialog;
  protected
    function RunDialog: Boolean; override;
  public
    constructor Create(AOwner: TComponent); override;
    property Dialog: TFontDialog read FDialog;
  end;

  TColorSelect = class(TCommonDialogAction)
  private
    FDialog: TColorDialog;
  protected
    function RunDialog: Boolean; override;
  public
    constructor Create(AOwner: TComponent); override;
    property Dialog: TColorDialog read FDialog;
  end;

implementation

function npg_is_text(C: Pointer): Integer; external;
function ax_sel_length(C: Pointer): Integer; cdecl; external;
procedure ax_select_all(C: Pointer); cdecl; external;
procedure ax_set_sel_text(C: Pointer; S: PAnsiChar); cdecl; external;
procedure ax_cut_to_clipboard(C: Pointer); cdecl; external;
procedure ax_copy_to_clipboard(C: Pointer); cdecl; external;
procedure ax_paste_from_clipboard(C: Pointer); cdecl; external;
function ax_undo(C: Pointer): Integer; cdecl; external;
function ax_can_undo(C: Pointer): Integer; cdecl; external;
function ax_clipboard_has(Formats: Integer): Integer; cdecl; external;

{ ---- TEditAction ---- }

destructor TEditAction.Destroy;
begin
  Control := nil;
  inherited Destroy;
end;

procedure TEditAction.SetControl(Value: TWinControl);
begin
  if FControl <> nil then
    FControl.RemoveFreeNotification(Self);
  FControl := Value;
  if Value <> nil then
    Value.FreeNotification(Self);
end;

procedure TEditAction.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if (Operation = opRemove) and (AComponent = FControl) then
    FControl := nil;
end;

function TEditAction.HandlesTarget(Target: TObject): Boolean;
begin
  Result := (Target is TWinControl) and ((FControl = nil) or (Target = FControl)) and
    (npg_is_text(TWinControl(Target).Handle) <> 0);
end;

function TEditAction.HasSelection(Target: TObject): Boolean;
begin
  Result := ax_sel_length(TWinControl(Target).Handle) > 0;
end;

procedure TEditAction.UpdateTarget(Target: TObject);
begin
  Enabled := HasSelection(Target);
end;

procedure TEditCut.ExecuteTarget(Target: TObject);
begin
  ax_cut_to_clipboard(TWinControl(Target).Handle);
end;

procedure TEditCopy.ExecuteTarget(Target: TObject);
begin
  ax_copy_to_clipboard(TWinControl(Target).Handle);
end;

procedure TEditPaste.UpdateTarget(Target: TObject);
begin
  Enabled := ax_clipboard_has(1) <> 0;
end;

procedure TEditPaste.ExecuteTarget(Target: TObject);
begin
  ax_paste_from_clipboard(TWinControl(Target).Handle);
end;

procedure TEditSelectAll.UpdateTarget(Target: TObject);
begin
  Enabled := True;
end;

procedure TEditSelectAll.ExecuteTarget(Target: TObject);
begin
  ax_select_all(TWinControl(Target).Handle);
end;

procedure TEditUndo.UpdateTarget(Target: TObject);
begin
  Enabled := ax_can_undo(TWinControl(Target).Handle) <> 0;
end;

procedure TEditUndo.ExecuteTarget(Target: TObject);
begin
  ax_undo(TWinControl(Target).Handle);
end;

procedure TEditDelete.ExecuteTarget(Target: TObject);
begin
  if HasSelection(Target) then
    ax_set_sel_text(TWinControl(Target).Handle, '');
end;

{ ---- TWindowAction ---- }

destructor TWindowAction.Destroy;
begin
  Form := nil;
  inherited Destroy;
end;

procedure TWindowAction.SetForm(Value: TForm);
begin
  if FForm <> nil then
    FForm.RemoveFreeNotification(Self);
  FForm := Value;
  if Value <> nil then
    Value.FreeNotification(Self);
end;

procedure TWindowAction.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if (Operation = opRemove) and (AComponent = FForm) then
    FForm := nil;
end;

function TWindowAction.GetForm(Target: TObject): TForm;
begin
  Result := FForm;
  if Result = nil then
    Result := Application.MainForm;
end;

function TWindowAction.HandlesTarget(Target: TObject): Boolean;
var
  F: TForm;
begin
  F := GetForm(Target);
  Result := (F <> nil) and (F.FormStyle = fsMDIForm);
end;

procedure TWindowAction.UpdateTarget(Target: TObject);
begin
  Enabled := GetForm(Target).MDIChildCount > 0;
end;

procedure TWindowClose.ExecuteTarget(Target: TObject);
begin
  if GetForm(Target).ActiveMDIChild <> nil then
    GetForm(Target).ActiveMDIChild.Close;
end;

procedure TWindowCascade.ExecuteTarget(Target: TObject);
begin
  GetForm(Target).Cascade;
end;

procedure TWindowTileHorizontal.ExecuteTarget(Target: TObject);
begin
  GetForm(Target).TileMode := tbHorizontal;
  GetForm(Target).Tile;
end;

procedure TWindowTileVertical.ExecuteTarget(Target: TObject);
begin
  GetForm(Target).TileMode := tbVertical;
  GetForm(Target).Tile;
end;

procedure TWindowMinimizeAll.ExecuteTarget(Target: TObject);
var
  I: Integer;
begin
  for I := GetForm(Target).MDIChildCount - 1 downto 0 do
    GetForm(Target).MDIChildren[I].WindowState := wsMinimized;
end;

procedure TWindowArrange.ExecuteTarget(Target: TObject);
begin
  GetForm(Target).ArrangeIcons;
end;

{ ---- the dialogs' ---- }

function TCommonDialogAction.HandlesTarget(Target: TObject): Boolean;
begin
  Result := True;
end;

procedure TCommonDialogAction.ExecuteTarget(Target: TObject);
begin
  if Assigned(FBeforeExecute) then
    FBeforeExecute(Self);
  FExecuteResult := RunDialog;
  if FExecuteResult then
  begin
    if Assigned(FOnAccept) then
      FOnAccept(Self);
  end
  else if Assigned(FOnCancel) then
    FOnCancel(Self);
end;

constructor TFileOpen.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FDialog := TOpenDialog.Create(Self);
end;

function TFileOpen.RunDialog: Boolean;
begin
  Result := FDialog.Execute;
end;

constructor TFileSaveAs.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FDialog := TSaveDialog.Create(Self);
end;

function TFileSaveAs.RunDialog: Boolean;
begin
  Result := FDialog.Execute;
end;

constructor TFontEdit.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FDialog := TFontDialog.Create(Self);
end;

function TFontEdit.RunDialog: Boolean;
begin
  Result := FDialog.Execute;
end;

constructor TColorSelect.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FDialog := TColorDialog.Create(Self);
end;

function TColorSelect.RunDialog: Boolean;
begin
  Result := FDialog.Execute;
end;

{ ---- TFileExit ---- }

function TFileExit.HandlesTarget(Target: TObject): Boolean;
begin
  Result := True;
end;

procedure TFileExit.ExecuteTarget(Target: TObject);
begin
  if Application.MainForm <> nil then
    Application.MainForm.Close
  else
    Application.Terminate;
end;

end.
