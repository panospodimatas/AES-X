unit Spin;
{ gxPascal's Spin: a whole number to type, with two arrows at its right that change it
  (and the keys Up and Down), as Delphi's TSpinEdit. From MinValue to MaxValue (the same:
  no limits); what was typed outside them is put right as the focus goes. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Controls, StdCtrls;

type
  TSpinEdit = class(TEdit)
  private
    FMinValue, FMaxValue, FIncrement: LongInt;
    FEditorEnabled: Boolean;
    FStarting: Boolean;
    procedure Limits;
    function GetValue: LongInt;
    procedure SetValue(NewValue: LongInt);
    procedure SetMinValue(NewValue: LongInt);
    procedure SetMaxValue(NewValue: LongInt);
    procedure SetIncrement(NewValue: LongInt);
    procedure SetEditorEnabled(NewValue: Boolean);
  public
    constructor Create(AOwner: TComponent); override;
    procedure NPAttach(ABind: Pointer); override;
    procedure Change; override;
    property Value: LongInt read GetValue write SetValue;
    property MinValue: LongInt read FMinValue write SetMinValue;
    property MaxValue: LongInt read FMaxValue write SetMaxValue;
    property Increment: LongInt read FIncrement write SetIncrement;
    { False: the arrows alone change it }
    property EditorEnabled: Boolean read FEditorEnabled write SetEditorEnabled;
  end;

implementation

procedure ax_set_spin(Edit: Pointer; Min, Max, Increment: Integer); cdecl; external;
function ax_spin_value(Edit: Pointer): Integer; cdecl; external;
procedure ax_set_spin_value(Edit: Pointer; Value: Integer); cdecl; external;
procedure ax_set_spin_typing(Edit: Pointer; Value: Integer); cdecl; external;

constructor TSpinEdit.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FIncrement := 1;
  FEditorEnabled := True;
end;

procedure TSpinEdit.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  Limits;
  if Text = '' then
  begin
    FStarting := True;
    ax_set_spin_value(Handle, 0);
    FStarting := False;
    Modified := False;
  end;
end;

procedure TSpinEdit.Limits;
begin
  ax_set_spin(Handle, FMinValue, FMaxValue, FIncrement);
end;

procedure TSpinEdit.Change;
begin
  if not FStarting then
    inherited Change;
end;

function TSpinEdit.GetValue: LongInt;
begin
  Result := ax_spin_value(Handle);
end;

procedure TSpinEdit.SetValue(NewValue: LongInt);
begin
  ax_set_spin_value(Handle, NewValue);
end;

procedure TSpinEdit.SetMinValue(NewValue: LongInt);
begin
  FMinValue := NewValue;
  Limits;
end;

procedure TSpinEdit.SetMaxValue(NewValue: LongInt);
begin
  FMaxValue := NewValue;
  Limits;
end;

procedure TSpinEdit.SetIncrement(NewValue: LongInt);
begin
  FIncrement := NewValue;
  Limits;
end;

procedure TSpinEdit.SetEditorEnabled(NewValue: Boolean);
begin
  FEditorEnabled := NewValue;
  ax_set_spin_typing(Handle, Ord(NewValue));
end;

end.
