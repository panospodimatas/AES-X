unit CheckLst;
{ gxPascal's CheckLst: TCheckListBox, a TListBox with a check box on each item: Checked, State and ItemEnabled by the
  item's number, OnClickCheck as the user changes one }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Classes, Graphics, Controls, StdCtrls;

type
  TCheckListBox = class(TListBox)
  private
    FOnClickCheck: TNotifyEvent;
    function GetChecked(Index: Integer): Boolean;
    procedure SetChecked(Index: Integer; Value: Boolean);
    procedure Need(Index: Integer);
    function GetState(Index: Integer): TCheckBoxState;
    procedure SetState(Index: Integer; Value: TCheckBoxState);
    function GetItemEnabled(Index: Integer): Boolean;
    procedure SetItemEnabled(Index: Integer; Value: Boolean);
    function GetHeader(Index: Integer): Boolean;
    procedure SetHeader(Index: Integer; Value: Boolean);
    function GetAllowGrayed: Boolean;
    procedure SetAllowGrayed(Value: Boolean);
  protected
    procedure ClickCheck; virtual;
  public
    class function NCWord: string; override;
    procedure DoOther(Event: Integer); override;
    { every item's }
    procedure CheckAll(AState: TCheckBoxState; AllowGrayed: Boolean = True; AllowDisabled: Boolean = True);
    property Checked[Index: Integer]: Boolean read GetChecked write SetChecked;
    property State[Index: Integer]: TCheckBoxState read GetState write SetState;
    { one that is not is grey, and its box stays as it is }
    property ItemEnabled[Index: Integer]: Boolean read GetItemEnabled write SetItemEnabled;
    { a title over others: it has no box }
    property Header[Index: Integer]: Boolean read GetHeader write SetHeader;
    { a click goes on from checked to grayed }
    property AllowGrayed: Boolean read GetAllowGrayed write SetAllowGrayed;
    property OnClickCheck: TNotifyEvent read FOnClickCheck write FOnClickCheck;
  end;

implementation

function ax_item_state(C: Pointer; I: Integer): Integer; cdecl; external;
procedure ax_set_item_state(C: Pointer; I, S: Integer); cdecl; external;
function ax_item_enabled(C: Pointer; I: Integer): Integer; cdecl; external;
procedure ax_set_item_enabled(C: Pointer; I, AOn: Integer); cdecl; external;
function ax_item_header(C: Pointer; I: Integer): Integer; cdecl; external;
procedure ax_set_item_header(C: Pointer; I, AOn: Integer); cdecl; external;
function ax_allow_grayed(C: Pointer): Integer; cdecl; external;
procedure ax_set_allow_grayed(C: Pointer; AOn: Integer); cdecl; external;

const
  neChecked = 106;

class function TCheckListBox.NCWord: string;
begin
  Result := 'checklistbox';
end;

procedure TCheckListBox.DoOther(Event: Integer);
begin
  if Event = neChecked then
    ClickCheck
  else
    inherited DoOther(Event);
end;

procedure TCheckListBox.ClickCheck;
begin
  if Assigned(FOnClickCheck) then
    FOnClickCheck(Self);
end;

procedure TCheckListBox.Need(Index: Integer);
begin
  if (Index < 0) or (Index >= Count) then
    raise EListError.CreateFmt('List index out of bounds (%d)', [Index]);
end;

function TCheckListBox.GetChecked(Index: Integer): Boolean;
begin
  Result := GetState(Index) = cbChecked;
end;

procedure TCheckListBox.SetChecked(Index: Integer; Value: Boolean);
begin
  if Value then
    SetState(Index, cbChecked)
  else
    SetState(Index, cbUnchecked);
end;

function TCheckListBox.GetState(Index: Integer): TCheckBoxState;
begin
  Need(Index);
  Result := TCheckBoxState(ax_item_state(Handle, Index));
end;

procedure TCheckListBox.SetState(Index: Integer; Value: TCheckBoxState);
begin
  Need(Index);
  ax_set_item_state(Handle, Index, Ord(Value));
end;

function TCheckListBox.GetItemEnabled(Index: Integer): Boolean;
begin
  Need(Index);
  Result := ax_item_enabled(Handle, Index) <> 0;
end;

procedure TCheckListBox.SetItemEnabled(Index: Integer; Value: Boolean);
begin
  Need(Index);
  ax_set_item_enabled(Handle, Index, Ord(Value));
end;

function TCheckListBox.GetHeader(Index: Integer): Boolean;
begin
  Need(Index);
  Result := ax_item_header(Handle, Index) <> 0;
end;

procedure TCheckListBox.SetHeader(Index: Integer; Value: Boolean);
begin
  Need(Index);
  ax_set_item_header(Handle, Index, Ord(Value));
end;

function TCheckListBox.GetAllowGrayed: Boolean;
begin
  Result := ax_allow_grayed(Handle) <> 0;
end;

procedure TCheckListBox.SetAllowGrayed(Value: Boolean);
begin
  ax_set_allow_grayed(Handle, Ord(Value));
end;

procedure TCheckListBox.CheckAll(AState: TCheckBoxState; AllowGrayed: Boolean = True; AllowDisabled: Boolean = True);
var
  I: Integer;
begin
  for I := 0 to Count - 1 do
    if not Header[I] and (AllowGrayed or (State[I] <> cbGrayed)) and (AllowDisabled or ItemEnabled[I]) then
      State[I] := AState;
end;

end.
