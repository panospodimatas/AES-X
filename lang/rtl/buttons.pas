unit Buttons;
{ gxPascal's Buttons: TBitBtn and TSpeedButton: buttons with a picture, their Glyph, or 2 to 4 of them side by side
  (NumGlyphs: up, disabled, clicked, down), where Layout, Margin and Spacing put it. A picture with no transparency of
  its own is seen through where it has its bottom left corner's colour. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Classes, Graphics, Controls;

{$DEFINE NC_OWN_TBitBtn}
{$DEFINE NC_OWN_TSpeedButton}
{$I ncbuttons.inc}

type
  TButtonLayout = (blGlyphLeft, blGlyphRight, blGlyphTop, blGlyphBottom);
  TNumGlyphs = 1..4;
  TBitBtnKind = (bkCustom, bkOK, bkCancel, bkHelp, bkYes, bkNo, bkClose, bkAbort, bkRetry, bkIgnore, bkAll);

  { Kind: its Caption, ModalResult, Default and Cancel, as Delphi's; bkClose closes the form }
  TBitBtn = class(TCustomBitBtn)
  private
    FGlyph: TBitmap;
    FModalResult: TModalResult;
    function GetGlyph: TBitmap;
    procedure SetGlyph(Value: TBitmap);
    procedure GlyphChanged(Sender: TObject);
    function GetKind: TBitBtnKind;
    procedure SetKind(Value: TBitBtnKind);
    function GetLayout: TButtonLayout;
    procedure SetLayout(Value: TButtonLayout);
    function GetModalResult: TModalResult;
    procedure SetModalResult(Value: TModalResult);
  public
    destructor Destroy; override;
    procedure Click; override;
    property ModalResult: TModalResult read GetModalResult write SetModalResult;
    property Glyph: TBitmap read GetGlyph write SetGlyph;
    property Kind: TBitBtnKind read GetKind write SetKind;
    property Default: Boolean index nmDefault read NPBool write NPSetBool;
    property Cancel: Boolean index nmCancel read NPBool write NPSetBool;
    property Layout: TButtonLayout read GetLayout write SetLayout;
    property Margin: Integer index nmMargin read NPInt write NPSetInt;
    property Spacing: Integer index nmSpacing read NPInt write NPSetInt;
    property NumGlyphs: TNumGlyphs index nmNumGlyphs read NPInt write NPSetInt;
  end;

  { GroupIndex not 0: one of the group is Down, a click changes which (AllowAllUp: or none is) }
  TSpeedButton = class(TCustomSpeedButton)
  private
    FGlyph: TBitmap;
    function GetGlyph: TBitmap;
    procedure SetGlyph(Value: TBitmap);
    procedure GlyphChanged(Sender: TObject);
    function GetLayout: TButtonLayout;
    procedure SetLayout(Value: TButtonLayout);
  public
    destructor Destroy; override;
    property Glyph: TBitmap read GetGlyph write SetGlyph;
    property Caption: string index nmCaption read NPStr write NPSetStr;
    property Down: Boolean index nmDown read NPBool write NPSetBool;
    property GroupIndex: Integer index nmGroupIndex read NPInt write NPSetInt;
    property AllowAllUp: Boolean index nmAllowAllUp read NPBool write NPSetBool;
    property Flat: Boolean index nmFlat read NPBool write NPSetBool;
    property Transparent: Boolean index nmTransparent read NPBool write NPSetBool;
    property Layout: TButtonLayout read GetLayout write SetLayout;
    property Margin: Integer index nmMargin read NPInt write NPSetInt;
    property Spacing: Integer index nmSpacing read NPInt write NPSetInt;
    property NumGlyphs: TNumGlyphs index nmNumGlyphs read NPInt write NPSetInt;
  end;


implementation

{$I ncbuttons_imp.inc}

{ the button's picture from the canvas (ASet 1), or into it }
procedure npg_glyph(Ctl, Canvas: Pointer; ASet: Integer); external;
function ax_modal_result(C: Pointer): Integer; cdecl; external;
procedure ax_set_modal_result(C: Pointer; R: Integer); cdecl; external;

{ TBitBtn }

destructor TBitBtn.Destroy;
begin
  FGlyph.Free;
  inherited Destroy;
end;

{ a form file's picture is in it as it is first asked for }
function TBitBtn.GetGlyph: TBitmap;
begin
  if FGlyph = nil then
  begin
    FGlyph := TBitmap.Create;
    npg_glyph(Handle, FGlyph.Canvas.Handle, 0);
    FGlyph.OnChange := GlyphChanged;
  end;
  Result := FGlyph;
end;

procedure TBitBtn.SetGlyph(Value: TBitmap);
begin
  GetGlyph.Assign(Value);
end;

procedure TBitBtn.GlyphChanged(Sender: TObject);
begin
  npg_glyph(Handle, FGlyph.Canvas.Handle, 1);
end;

function TBitBtn.GetKind: TBitBtnKind;
begin
  Result := TBitBtnKind(NPInt(nmKind));
end;

procedure TBitBtn.SetKind(Value: TBitBtnKind);
begin
  NPSetInt(nmKind, Ord(Value));
end;

function TBitBtn.GetLayout: TButtonLayout;
begin
  Result := TButtonLayout(NPInt(nmLayout));
end;

procedure TBitBtn.SetLayout(Value: TButtonLayout);
begin
  NPSetInt(nmLayout, Ord(Value));
end;

{ as TButton's }
procedure TBitBtn.Click;
begin
  if (FModalResult <> mrNone) and Assigned(NPModalHook) then
    NPModalHook(Owner, FModalResult);
  inherited Click;
end;

function TBitBtn.GetModalResult: TModalResult;
begin
  Result := FModalResult;
  if Result = mrNone then
    Result := ax_modal_result(Handle);
end;

procedure TBitBtn.SetModalResult(Value: TModalResult);
begin
  FModalResult := Value;
  ax_set_modal_result(Handle, mrNone);
end;

{ TSpeedButton }

destructor TSpeedButton.Destroy;
begin
  FGlyph.Free;
  inherited Destroy;
end;

{ a form file's picture is in it as it is first asked for }
function TSpeedButton.GetGlyph: TBitmap;
begin
  if FGlyph = nil then
  begin
    FGlyph := TBitmap.Create;
    npg_glyph(Handle, FGlyph.Canvas.Handle, 0);
    FGlyph.OnChange := GlyphChanged;
  end;
  Result := FGlyph;
end;

procedure TSpeedButton.SetGlyph(Value: TBitmap);
begin
  GetGlyph.Assign(Value);
end;

procedure TSpeedButton.GlyphChanged(Sender: TObject);
begin
  npg_glyph(Handle, FGlyph.Canvas.Handle, 1);
end;

function TSpeedButton.GetLayout: TButtonLayout;
begin
  Result := TButtonLayout(NPInt(nmLayout));
end;

procedure TSpeedButton.SetLayout(Value: TButtonLayout);
begin
  NPSetInt(nmLayout, Ord(Value));
end;

end.
