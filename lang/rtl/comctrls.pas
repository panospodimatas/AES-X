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
  Classes, Graphics, Controls;

type
  TProgressBarStyle = (pbstNormal, pbstMarquee);
  TUDBtnType = (btNext, btPrev);
  TUDClickEvent = procedure(Sender: TObject; Button: TUDBtnType) of object;

{$DEFINE NC_OWN_TProgressBar}
{$DEFINE NC_OWN_TUpDown}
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

procedure npg_progress_undefined(Ctl: Pointer; On: Integer); external;

implementation

{$I nccomctrls_imp.inc}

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
