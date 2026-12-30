unit WinXCtrls;
{ gxPascal's WinXCtrls: Delphi's TSearchBox, an edit with a button to search at its
  right. OnInvokeSearch: the button was clicked, or Return pressed in it. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Classes, Controls, StdCtrls;

type
  TSearchBoxIndicator = (sbiText, sbiAudio);

  TSearchBox = class(TEdit)
  private
    FIndicator: TSearchBoxIndicator;
    FButtonWidth: Integer;
    FOnInvokeSearch: TNotifyEvent;
  public
    constructor Create(AOwner: TComponent); override;
    procedure NPAttach(ABind: Pointer); override;
    procedure DoOther(Event: Integer); override;
    procedure KeyPress(var Key: Char); override;
    procedure InvokeSearch; virtual;
    { kept: the button is a glass, as wide as the edit is high }
    property SearchIndicator: TSearchBoxIndicator read FIndicator write FIndicator;
    property ButtonWidth: Integer read FButtonWidth write FButtonWidth;
    property OnInvokeSearch: TNotifyEvent read FOnInvokeSearch write FOnInvokeSearch;
  end;

implementation

const
  { aesxcl.h's AX_EB, gxpgui.h's NPG_E_ }
  ebRight = 1;
  ebSearch = 1;
  exButtonRight = 117;

procedure ax_set_edit_button(Edit: Pointer; Side, Glyph: Integer); cdecl; external;
procedure npg_edge_events(Bind: Pointer); external;

constructor TSearchBox.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FButtonWidth := 24;
end;

procedure TSearchBox.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  npg_edge_events(ABind);
  ax_set_edit_button(npg_bind_control(ABind), ebRight, ebSearch);
end;

procedure TSearchBox.DoOther(Event: Integer);
begin
  if Event = exButtonRight then
    InvokeSearch
  else
    inherited DoOther(Event);
end;

procedure TSearchBox.KeyPress(var Key: Char);
begin
  inherited KeyPress(Key);
  if Key = #13 then
  begin
    Key := #0;
    InvokeSearch;
  end;
end;

procedure TSearchBox.InvokeSearch;
begin
  if Assigned(FOnInvokeSearch) then
    FOnInvokeSearch(Self);
end;

end.
