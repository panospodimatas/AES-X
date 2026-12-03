unit ExtCtrls;
{ gxPascal's ExtCtrls: timers, images, picture boxes, shapes, paint boxes, lines,
  panels, radio groups, splitters, bevels, colour boxes and labeled edits: the
  components' classes (ncextctrls.inc, ncompgen's). A timer, a .nform's or one the
  program makes, ticks while Enabled with Interval more than 0, in the program's
  loop (Application.Run), on every system: its OnTimer each tick.
  A paint box and a picture box have a Canvas (Graphics'): in OnPaint it draws on the
  window, as Delphi's; elsewhere it keeps what it draws and shows it under OnPaint's
  drawing. An image shows its Picture; its Canvas draws on the picture's bitmap (give
  the bitmap a size first, or load it from a file). }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Classes, Graphics, Controls;

{$DEFINE NC_OWN_TTimer}
{$DEFINE NC_OWN_TPaintBox}
{$DEFINE NC_OWN_TPictureBox}
{$DEFINE NC_OWN_TImage}
{$I ncextctrls.inc}

type
  TTimer = class(TCustomTimer)
  public
    { one the program makes ticks from now on (a form's: the form's) }
    constructor Create(AOwner: TComponent); override;
  end;

  TPaintBox = class(TCustomPaintBox)
  private
    FCanvas: TCanvas;
    FColor: TColor;
    FFont: TFont;
    procedure SetFont(Value: TFont);
    procedure SetColor(Value: TColor);
    function GetWidth: Integer;
    function GetHeight: Integer;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    { as Delphi's: the canvas's brush gets Color and its font Font, then OnPaint }
    procedure Paint; override;
    property Canvas: TCanvas read FCanvas;
    { its background (what raster operations take as under the drawing) }
    property Color: TColor read FColor write SetColor;
    property Font: TFont read FFont write SetFont;
    { its size as the form lays it out (0 before it is shown) }
    property Width: Integer read GetWidth;
    property Height: Integer read GetHeight;
    property ClientWidth: Integer read GetWidth;
    property ClientHeight: Integer read GetHeight;
    property OnPaint: TNotifyEvent read FOnPaint write FOnPaint;
  end;

  TPictureBox = class(TCustomPictureBox)
  private
    FCanvas: TCanvas;
    function GetWidth: Integer;
    function GetHeight: Integer;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    procedure Paint; override;
    property Canvas: TCanvas read FCanvas;
    property Width: Integer read GetWidth;
    property Height: Integer read GetHeight;
    property ClientWidth: Integer read GetWidth;
    property ClientHeight: Integer read GetHeight;
  end;

  TImage = class(TCustomImage)
  private
    FPicture: TPicture;
    procedure SetPicture(Value: TPicture);
    function GetCanvas: TCanvas;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    property Picture: TPicture read FPicture write SetPicture;
    property Canvas: TCanvas read GetCanvas;
  end;

implementation

uses
  Types;

procedure npc_back(C: Pointer; Color, Control: Integer); external;

{$I ncextctrls_imp.inc}

{ TTimer }

constructor TTimer.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  NCBind;
end;

{ TPaintBox }

constructor TPaintBox.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FCanvas := TCanvas.Create;
  FColor := clBtnFace;
  FFont := TFont.Create;
end;

destructor TPaintBox.Destroy;
begin
  inherited Destroy;
  FCanvas.Free;
  FFont.Free;
end;

procedure TPaintBox.SetFont(Value: TFont);
begin
  FFont.Assign(Value);
end;

procedure TPaintBox.SetColor(Value: TColor);
begin
  FColor := Value;
  npc_back(FCanvas.Handle, Value, 1);
  Invalidate;
end;

function TPaintBox.GetWidth: Integer;
var
  W, H: Integer;
begin
  npg_view_size(NCBind, W, H);
  Result := W;
end;

function TPaintBox.GetHeight: Integer;
var
  W, H: Integer;
begin
  npg_view_size(NCBind, W, H);
  Result := H;
end;

procedure TPaintBox.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  npg_canvas_attach(ABind, FCanvas.Handle);
end;

procedure TPaintBox.Paint;
begin
  if npg_canvas_begin(NCBind, nil, nil, nil) = 0 then
  begin
    inherited Paint;
    Exit;
  end;
  FCanvas.NPSave;
  try
    FCanvas.Font := FFont;
    FCanvas.Brush.Color := FColor;
    FCanvas.NPSetClip(Rect(0, 0, Width, Height), True);
    inherited Paint;
  finally
    FCanvas.NPSetClip(Rect(0, 0, 0, 0), False);
    npg_canvas_end(NCBind);
    FCanvas.NPRestore;
  end;
end;

{ TPictureBox }

constructor TPictureBox.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FCanvas := TCanvas.Create;
end;

destructor TPictureBox.Destroy;
begin
  inherited Destroy;
  FCanvas.Free;
end;

procedure TPictureBox.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  npg_canvas_attach(ABind, FCanvas.Handle);
end;

procedure TPictureBox.Paint;
begin
  if npg_canvas_begin(NCBind, nil, nil, nil) = 0 then
  begin
    inherited Paint;
    Exit;
  end;
  FCanvas.NPSave;
  try
    npc_back(FCanvas.Handle, Color, 1);
    FCanvas.NPSetClip(Rect(0, 0, Width, Height), True);
    inherited Paint;
  finally
    FCanvas.NPSetClip(Rect(0, 0, 0, 0), False);
    npg_canvas_end(NCBind);
    FCanvas.NPRestore;
  end;
end;

function TPictureBox.GetWidth: Integer;
var
  W, H: Integer;
begin
  npg_view_size(NCBind, W, H);
  Result := W;
end;

function TPictureBox.GetHeight: Integer;
var
  W, H: Integer;
begin
  npg_view_size(NCBind, W, H);
  Result := H;
end;

{ TImage }

constructor TImage.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FPicture := TPicture.Create;
end;

destructor TImage.Destroy;
begin
  inherited Destroy;
  FPicture.Free;
end;

procedure TImage.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  npg_canvas_attach(ABind, FPicture.Bitmap.Canvas.Handle);
end;

procedure TImage.SetPicture(Value: TPicture);
begin
  FPicture.Assign(Value);
end;

function TImage.GetCanvas: TCanvas;
begin
  Result := FPicture.Bitmap.Canvas;
end;

end.
