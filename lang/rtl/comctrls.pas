unit ComCtrls;
{ gxPascal's ComCtrls: track bars, progress bars, up-downs, rich edits, list views,
  tab and page controls, tool bars, status bars, headers, tree views, month calendars
  and date and time pickers: the components' classes (nccomctrls.inc, ncompgen's), and
  what Delphi's have beyond them here. A track bar's and a progress bar's Position,
  Min and Max are the run time's (whole numbers here). An up-down has no value of its
  own in NAppGUI: Position is the object's, Min to Max, one Increment an arrow; its
  OnClick tells which arrow. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Graphics, Controls;

type
  TProgressBarStyle = (pbstNormal, pbstMarquee);
  TUDBtnType = (btNext, btPrev);
  TUDClickEvent = procedure(Sender: TObject; Button: TUDBtnType) of object;

{$DEFINE NC_OWN_TProgressBar}
{$DEFINE NC_OWN_TUpDown}
{$DEFINE NC_OWN_TPageControl}
{$DEFINE NC_OWN_TTreeView}
{$DEFINE NC_OWN_TListView}
{$DEFINE NC_OWN_TStatusBar}
{$I nccomctrls.inc}

type
  TProgressBar = class(TCustomProgressBar)
  private
    FStyle: TProgressBarStyle;
    procedure SetStyle(Value: TProgressBarStyle);
  public
    procedure StepBy(Delta: Integer);
    property Style: TProgressBarStyle read FStyle write SetStyle;
  end;

  TPageControl = class;

  { a page control's page: one the program makes shows as its PageControl (or Parent) is set }
  TTabSheet = class(TWinControl)
  private
    function GetCaption: string;
    procedure SetCaption(const Value: string);
    function GetPageControl: TPageControl;
    procedure SetPageControl(Value: TPageControl);
    function GetPageIndex: Integer;
  public
    class function NCWord: string; override;
    { its tab's words }
    property Caption: string read GetCaption write SetCaption;
    property PageControl: TPageControl read GetPageControl write SetPageControl;
    { which of its page control's it is; -1: it has none }
    property PageIndex: Integer read GetPageIndex;
  end;

  TPageControl = class(TCustomPageControl)
  private
    function GetPage(Index: Integer): TTabSheet;
    function GetActivePage: TTabSheet;
    procedure SetActivePage(Value: TTabSheet);
  public
    procedure SelectNextPage(GoForward: Boolean);
    { an .xfm's pages too: each an object as it is first asked for }
    property Pages[Index: Integer]: TTabSheet read GetPage;
    property ActivePage: TTabSheet read GetActivePage write SetActivePage;
    { the user chose another page }
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

  TUpDown = class(TCustomUpDown)
  private
    FMin: Integer;
    FMax: Integer;
    FPosition: Integer;
    FIncrement: Integer;
    FWrap: Boolean;
    FOnUDClick: TUDClickEvent;
    procedure SetPosition(Value: Integer);
  protected
    procedure Step(Button: TUDBtnType);
  public
    constructor Create(AOwner: TComponent); override;
    { npgui: the up arrow a click, the down one a change }
    procedure Click; override;
    procedure Change; override;
    property Min: Integer read FMin write FMin;
    property Max: Integer read FMax write FMax;
    property Position: Integer read FPosition write SetPosition;
    property Increment: Integer read FIncrement write FIncrement;
    property Wrap: Boolean read FWrap write FWrap;
    property OnClick: TUDClickEvent read FOnUDClick write FOnUDClick;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

{$I comctrlsx.inc}

procedure npg_progress_undefined(Ctl: Pointer; On: Integer); external;

implementation

{$I nccomctrls_imp.inc}

function npg_bind_sheet(Pages: Pointer; Index: Integer; Obj: Pointer): Pointer; external;
function npg_sheet(Pages: Pointer; Index: Integer): Pointer; external;
function npg_sheet_index(Sheet: Pointer): Integer; external;
function npg_ctl_member(Ctl: Pointer; const Name: string; ASet: Integer; Num, Str: Pointer): Integer; external;
function npg_bind_control(Bind: Pointer): Pointer; external;
function npg_cstr(S: PAnsiChar): string; external;

{$I comctrlsx_imp.inc}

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

{ TPageControl }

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

procedure TPageControl.SelectNextPage(GoForward: Boolean);
begin
  if PageCount > 0 then
    if GoForward then
      ActivePageIndex := (ActivePageIndex + 1) mod PageCount
    else
      ActivePageIndex := (ActivePageIndex + PageCount - 1) mod PageCount;
end;

{ TProgressBar }

procedure TProgressBar.SetStyle(Value: TProgressBarStyle);
begin
  FStyle := Value;
  npg_progress_undefined(Handle, Ord(Value = pbstMarquee));
  if Value = pbstNormal then
    Position := Position;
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

{ TUpDown }

constructor TUpDown.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FMax := 100;
  FIncrement := 1;
end;

procedure TUpDown.SetPosition(Value: Integer);
begin
  if Value < FMin then
    Value := FMin;
  if Value > FMax then
    Value := FMax;
  FPosition := Value;
end;

procedure TUpDown.Step(Button: TUDBtnType);
var
  P: Integer;
begin
  if Button = btNext then
    P := FPosition + FIncrement
  else
    P := FPosition - FIncrement;
  if P > FMax then
  begin
    if FWrap then
      P := FMin
    else
      P := FMax;
  end
  else if P < FMin then
  begin
    if FWrap then
      P := FMax
    else
      P := FMin;
  end;
  if P <> FPosition then
  begin
    FPosition := P;
    if Assigned(FOnChange) then
      FOnChange(Self);
  end;
  if Assigned(FOnUDClick) then
    FOnUDClick(Self, Button);
end;

procedure TUpDown.Click;
begin
  Step(btNext);
end;

procedure TUpDown.Change;
begin
  Step(btPrev);
end;

end.
