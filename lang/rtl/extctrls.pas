unit ExtCtrls;
{ gxPascal's ExtCtrls: timers, images, picture boxes, shapes, paint boxes, lines,
  panels, radio groups, splitters, bevels, colour boxes and labeled edits: the
  components' classes (ncextctrls.inc, ncompgen's). A timer, a .nform's or one the
  program makes, ticks while Enabled with Interval more than 0, in the program's
  loop (Application.Run), on every system: its OnTimer each tick.
  A paint box and a picture box have a Canvas (Graphics'): in OnPaint it draws on the
  window, as Delphi's; elsewhere it keeps what it draws and shows it under OnPaint's
  drawing. A buttoned edit has buttons in it, at its ends (ImageIndex: a picture of
  Images); a link label's Caption has links in it (<a href="...">...</a>), OnLinkClick
  when one is clicked. A tray icon is Windows' alone: elsewhere there is none, and it
  is quiet. An image shows its Picture; its Canvas draws on the picture's bitmap (give
  the bitmap a size first, or load it from a file). A flow panel and a grid panel place
  what is in them (extpanels.inc). }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Types, Graphics, Controls, StdCtrls, Menus;

type
  TPanelBevel = TBevelCut;

{$DEFINE NC_OWN_TPanel}
{$DEFINE NC_OWN_TTimer}
{$DEFINE NC_OWN_TPaintBox}
{$DEFINE NC_OWN_TPictureBox}
{$DEFINE NC_OWN_TImage}
{$DEFINE NC_OWN_TRadioGroup}
{$DEFINE NC_OWN_TSplitter}
{$DEFINE NC_OWN_TShape}
{$DEFINE NC_OWN_TBevel}
{$DEFINE NC_OWN_TColorBox}
{$I ncextctrls.inc}

type
  TTimer = class(TCustomTimer)
  public
    { one the program makes ticks from now on (a form's: the form's) }
    constructor Create(AOwner: TComponent); override;
  end;

  { its Caption in its middle; two bevels, BorderWidth pixels between them; ParentBackground and FullRepaint are kept }
  TPanel = class(TCustomPanel)
  private
    function GetVerticalAlignment: TVerticalAlignment;
    procedure SetVerticalAlignment(Value: TVerticalAlignment);
    function GetBevelOuter: TPanelBevel;
    procedure SetBevelOuter(Value: TPanelBevel);
    function GetBevelInner: TPanelBevel;
    procedure SetBevelInner(Value: TPanelBevel);
    function GetBorderStyle: TBorderStyle;
    procedure SetBorderStyle(Value: TBorderStyle);
  public
    property Caption: string index nmCaption read NPStr write NPSetStr;
    property Alignment: TAlignment read NPAlignment write NPSetAlignment;
    property VerticalAlignment: TVerticalAlignment read GetVerticalAlignment write SetVerticalAlignment;
    property ShowCaption: Boolean index nmShowCaption read NPBool write NPSetBool;
    property BevelOuter: TPanelBevel read GetBevelOuter write SetBevelOuter;
    property BevelInner: TPanelBevel read GetBevelInner write SetBevelInner;
    property BevelWidth: TBevelWidth index nmBevelWidth read NPInt write NPSetInt;
    property BorderWidth: TBorderWidth index nmBorderWidth read NPInt write NPSetInt;
    property BorderStyle: TBorderStyle read GetBorderStyle write SetBorderStyle;
    property ParentBackground: Boolean index nmParentBackground read NPBool write NPSetBool;
    property FullRepaint: Boolean index nmFullRepaint read NPBool write NPSetBool;
  end;

  TRadioGroup = class(TCustomRadioGroup)
  private
    FItems: TStringList;
    function GetRadioItems: TStrings;
    procedure SetRadioItems(Value: TStrings);
    procedure ItemsChanged(Sender: TObject);
  public
    destructor Destroy; override;
    property Items: TStrings read GetRadioItems write SetRadioItems;
    { its buttons down the first, then the next }
    property Columns: Integer index nmColumns read NPInt write NPSetInt;
  end;

  TPaintBox = class(TCustomPaintBox)
  private
    FCanvas: TCanvas;
    FColor: TColor;
    FFont: TFont;
    procedure SetFont(Value: TFont);
  protected
    function GetColor: TColor; override;
    { its background (what raster operations take as under the drawing) }
    procedure SetColor(Value: TColor); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    { as Delphi's: the canvas's brush gets Color and its font Font, then OnPaint }
    procedure Paint; override;
    property Canvas: TCanvas read FCanvas;
    property Font: TFont read FFont write SetFont;
    property OnPaint: TNotifyEvent read FOnPaint write FOnPaint;
  end;

  TPictureBox = class(TCustomPictureBox)
  private
    FCanvas: TCanvas;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    procedure Paint; override;
    property Canvas: TCanvas read FCanvas;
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
    { AutoSize: as large as its picture; Proportional: made smaller (Stretch: or larger) with its shape kept; Transparent:
      the colour of its bottom left corner is seen through, in a picture with no transparency of its own;
      IncrementalDisplay is kept }
    property AutoSize: Boolean index nmAutoSize read NPBool write NPSetBool;
    property Center: Boolean index nmCenter read NPBool write NPSetBool;
    property Proportional: Boolean index nmProportional read NPBool write NPSetBool;
    property Transparent: Boolean index nmTransparent read NPBool write NPSetBool;
    property IncrementalDisplay: Boolean index nmIncrementalDisplay read NPBool write NPSetBool;
  end;

  TResizeStyle = (rsNone, rsLine, rsUpdate, rsPattern);
  TCanResizeEvent = procedure(Sender: TObject; var NewSize: Integer; var Accept: Boolean) of object;
  TShapeType = (stRectangle, stSquare, stRoundRect, stRoundSquare, stEllipse, stCircle);
  TBevelShape = (bsBox, bsFrame, bsTopLine, bsBottomLine, bsLeftLine, bsRightLine, bsSpacer);
  TBevelStyle = (bsLowered, bsRaised);
  TColorBoxStyles = (cbStandardColors, cbExtendedColors, cbSystemColors, cbIncludeNone, cbIncludeDefault, cbCustomColor,
    cbPrettyNames, cbCustomColors);
  TColorBoxStyle = set of TColorBoxStyles;

  TSplitter = class(TCustomSplitter)
  private
    FOnMoved: TNotifyEvent;
    FOnCanResize: TCanResizeEvent;
    function GetResizeStyle: TResizeStyle;
    procedure SetResizeStyle(Value: TResizeStyle);
  public
    procedure NPAttach(ABind: Pointer); override;
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
    function CanResize(var NewSize: Integer): Boolean; virtual;
    { the neighbour made another size; before it is: NewSize may be changed, Accept False: not }
    property OnMoved: TNotifyEvent read FOnMoved write FOnMoved;
    property OnCanResize: TCanResizeEvent read FOnCanResize write FOnCanResize;
    property Beveled: Boolean index nmBeveled read NPBool write NPSetBool;
    property MinSize: Integer index nmMinSize read NPInt write NPSetInt;
    property AutoSnap: Boolean index nmAutoSnap read NPBool write NPSetBool;
    property ResizeStyle: TResizeStyle read GetResizeStyle write SetResizeStyle;
  end;

  TShape = class(TCustomShape)
  private
    FPen: TPen;
    FBrush: TBrush;
    FReading: Boolean;
    function GetShape: TShapeType;
    procedure SetShape(Value: TShapeType);
    function GetPen: TPen;
    procedure SetPen(Value: TPen);
    function GetBrush: TBrush;
    procedure SetBrush(Value: TBrush);
    procedure Load;
  public
    destructor Destroy; override;
    property Shape: TShapeType read GetShape write SetShape;
    { they tell it of a change: a form file's are in them as they are first asked for }
    procedure StyleChanged(Sender: TObject);
    property Pen: TPen read GetPen write SetPen;
    { its Style: bsClear, or solid }
    property Brush: TBrush read GetBrush write SetBrush;

  end;

  TBevel = class(TCustomBevel)
  private
    function GetShape: TBevelShape;
    procedure SetShape(Value: TBevelShape);
    function GetStyle: TBevelStyle;
    procedure SetStyle(Value: TBevelStyle);
  public
    property Shape: TBevelShape read GetShape write SetShape;
    property Style: TBevelStyle read GetStyle write SetStyle;
  end;

  TColorBox = class(TCustomColorBox)
  private
    FStyle: TColorBoxStyle;
    procedure SetStyle(Value: TColorBoxStyle);
  public
    constructor Create(AOwner: TComponent); override;
    procedure NPAttach(ABind: Pointer); override;
    { cbExtendedColors: more of them; the others are kept }
    property Style: TColorBoxStyle read FStyle write SetStyle;
    property DropDownCount: Integer index nmDropDownCount read NPInt write NPSetInt;
  end;

  TCustomButtonedEdit = class;

  { a buttoned edit's button: a picture of its Images }
  TEditButton = class(TPersistent)
  private
    FEdit: TCustomButtonedEdit;
    FSide: Integer;
    FImageIndex, FDisabledImageIndex, FHotImageIndex, FPressedImageIndex: Integer;
    FEnabled, FVisible: Boolean;
    FHint: string;
    FDropDownMenu: TPopupMenu;
    procedure SetImageIndex(Value: Integer);
    procedure SetDisabledImageIndex(Value: Integer);
    procedure SetEnabled(Value: Boolean);
    procedure SetVisible(Value: Boolean);
    procedure Show;
  public
    constructor Create(AEdit: TCustomButtonedEdit; ASide: Integer);
    property ImageIndex: Integer read FImageIndex write SetImageIndex;
    property DisabledImageIndex: Integer read FDisabledImageIndex write SetDisabledImageIndex;
    { kept }
    property HotImageIndex: Integer read FHotImageIndex write FHotImageIndex;
    property PressedImageIndex: Integer read FPressedImageIndex write FPressedImageIndex;
    property Hint: string read FHint write FHint;
    property Enabled: Boolean read FEnabled write SetEnabled;
    property Visible: Boolean read FVisible write SetVisible;
    { shown under the edit as the button is clicked }
    property DropDownMenu: TPopupMenu read FDropDownMenu write FDropDownMenu;
  end;

  TCustomButtonedEdit = class(TEdit)
  private
    FImages: TImageList;
    FLeftButton, FRightButton: TEditButton;
    FAttached: Boolean;
    FOnLeftClick, FOnRightClick: TNotifyEvent;
    procedure SetImages(Value: TImageList);
    procedure SetLeftButton(Value: TEditButton);
    procedure SetRightButton(Value: TEditButton);
    procedure DropDown(Button: TEditButton);
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    procedure DoOther(Event: Integer); override;
    procedure LeftButtonClick; virtual;
    procedure RightButtonClick; virtual;
    property Images: TImageList read FImages write SetImages;
    property LeftButton: TEditButton read FLeftButton write SetLeftButton;
    property RightButton: TEditButton read FRightButton write SetRightButton;
    property OnLeftButtonClick: TNotifyEvent read FOnLeftClick write FOnLeftClick;
    property OnRightButtonClick: TNotifyEvent read FOnRightClick write FOnRightClick;
  end;

  TButtonedEdit = class(TCustomButtonedEdit)
  end;

  TSysLinkType = (sltURL, sltID);
  { Link: the link's href (sltURL) or its id (sltID) }
  TSysLinkEvent = procedure(Sender: TObject; const Link: string; LinkType: TSysLinkType) of object;

  TCustomLinkLabel = class(TCustomPanel)
  private
    FAutoSize: Boolean;
    FUseVisualStyle: Boolean;
    FOnLinkClick: TSysLinkEvent;
    function GetLinkText: string;
    procedure SetLinkText(const Value: string);
    procedure SetAutoSize(Value: Boolean);
  public
    constructor Create(AOwner: TComponent); override;
    procedure NPAttach(ABind: Pointer); override;
    function NPEvent(Event: Integer; Key: Pointer = nil): Integer; override;
    procedure DoOnLinkClick(const Link: string; LinkType: TSysLinkType); virtual;
    property Caption: string read GetLinkText write SetLinkText;
    { it has its text's size; else its lines end at its width }
    property AutoSize: Boolean read FAutoSize write SetAutoSize;
    { kept }
    property UseVisualStyle: Boolean read FUseVisualStyle write FUseVisualStyle;
    property OnLinkClick: TSysLinkEvent read FOnLinkClick write FOnLinkClick;
  end;

  TLinkLabel = class(TCustomLinkLabel)
  end;

  TBalloonFlags = (bfNone, bfInfo, bfWarning, bfError);

  { an icon in Windows' notification area: Visible says whether it is asked for }
  TCustomTrayIcon = class(TNPComponent)
  private
    FTray: Pointer;
    FVisible, FAnimate: Boolean;
    FIcon: TIcon;
    FIcons: TImageList;
    FIconIndex: Integer;
    FHint, FBalloonHint, FBalloonTitle: string;
    FBalloonFlags: TBalloonFlags;
    FBalloonTimeout: Integer;
    FTimer: TTimer;
    FInterval: Cardinal;
    FPopupMenu: TPopupMenu;
    FOnClick, FOnDblClick, FOnBalloonClick, FOnAnimate: TNotifyEvent;
    FOnMouseDown, FOnMouseUp: TMouseEvent;
    FOnMouseMove: TMouseMoveEvent;
    procedure SetVisible(Value: Boolean);
    procedure SetIcon(Value: TIcon);
    procedure SetIcons(Value: TImageList);
    procedure SetIconIndex(Value: Integer);
    procedure SetHint(const Value: string);
    procedure SetAnimate(Value: Boolean);
    procedure SetInterval(Value: Cardinal);
    procedure IconChanged(Sender: TObject);
    procedure Tick(Sender: TObject);
    procedure ShowPicture;
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    function NPEvent(Event: Integer; Key: Pointer): Integer; override;
    procedure Refresh;
    procedure SetDefaultIcon;
    procedure ShowBalloonHint; virtual;
    { empty: the program's own }
    property Icon: TIcon read FIcon write SetIcon;
    property Icons: TImageList read FIcons write SetIcons;
    property IconIndex: Integer read FIconIndex write SetIconIndex;
    property Visible: Boolean read FVisible write SetVisible;
    property Hint: string read FHint write SetHint;
    property PopupMenu: TPopupMenu read FPopupMenu write FPopupMenu;
    { Icons' pictures one after the other }
    property Animate: Boolean read FAnimate write SetAnimate;
    property AnimateInterval: Cardinal read FInterval write SetInterval;
    property BalloonHint: string read FBalloonHint write FBalloonHint;
    property BalloonTitle: string read FBalloonTitle write FBalloonTitle;
    property BalloonFlags: TBalloonFlags read FBalloonFlags write FBalloonFlags;
    property BalloonTimeout: Integer read FBalloonTimeout write FBalloonTimeout;
    property OnClick: TNotifyEvent read FOnClick write FOnClick;
    property OnDblClick: TNotifyEvent read FOnDblClick write FOnDblClick;
    property OnMouseDown: TMouseEvent read FOnMouseDown write FOnMouseDown;
    property OnMouseMove: TMouseMoveEvent read FOnMouseMove write FOnMouseMove;
    property OnMouseUp: TMouseEvent read FOnMouseUp write FOnMouseUp;
    property OnBalloonClick: TNotifyEvent read FOnBalloonClick write FOnBalloonClick;
    property OnAnimate: TNotifyEvent read FOnAnimate write FOnAnimate;
  end;

  TTrayIcon = class(TCustomTrayIcon)
  end;

{$I extpanels.inc}

implementation

const
  { gxpgui.h's NPG_E_, aesxcl.h's AX_EB and AX_TR }
  exButtonLeft = 116;
  exButtonRight = 117;
  exLink = 118;
  exTray = 119;
  ebNone = 0;
  ebImage = 4;
  trClick = 0;
  trDblClick = 1;
  trDown = 2;
  trUp = 3;
  trMove = 4;
  trBalloon = 5;

procedure ax_set_edit_button(Edit: Pointer; Side, Glyph: Integer); cdecl; external;
procedure ax_set_edit_button_image(Edit: Pointer; Side: Integer; Images: Pointer; Index: Integer); cdecl; external;
procedure ax_set_edit_button_enabled(Edit: Pointer; Side, Value: Integer); cdecl; external;
procedure npg_edge_events(Bind: Pointer); external;
procedure ax_link_label(Panel: Pointer); cdecl; external;
function ax_caption(C: Pointer): PAnsiChar; cdecl; external;
procedure ax_set_caption(C: Pointer; S: PAnsiChar); cdecl; external;
procedure ax_link_fit(C: Pointer; Value: Integer); cdecl; external;
procedure npg_link_events(Bind: Pointer); external;
function npg_tray_new(Obj: Pointer): Pointer; external;
procedure npg_tray_free(Tray: Pointer); external;
function npg_tray_show(Tray: Pointer; Value: Integer): Integer; external;
procedure npg_tray_hint(Tray: Pointer; const Hint: string); external;
procedure npg_tray_picture(Tray, Canvas, Images: Pointer; Index: Integer); external;
function npg_tray_balloon(Tray: Pointer; const Title, Text: string; Icon, MS: Integer): Integer; external;
procedure npg_tray_menu(Menu: Pointer; X, Y: Integer); external;

procedure npc_back(C: Pointer; Color, Control: Integer); external;

{$I ncextctrls_imp.inc}

{ TTimer }

constructor TTimer.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  NCBind;
end;

{ TRadioGroup: its buttons' captions }

function npg_prop_set(C: Pointer; const Name, Value: string): Integer; external;
function npg_prop(C: Pointer; const Name: string): string; external;

destructor TRadioGroup.Destroy;
begin
  FItems.Free;
  inherited Destroy;
end;

function TRadioGroup.GetRadioItems: TStrings;
begin
  if FItems = nil then
  begin
    FItems := TStringList.Create;
    FItems.Text := npg_prop(Handle, 'Items');
    FItems.OnChange := ItemsChanged;
  end;
  Result := FItems;
end;

procedure TRadioGroup.SetRadioItems(Value: TStrings);
begin
  Items.Assign(Value);
end;

procedure TRadioGroup.ItemsChanged(Sender: TObject);
var
  I: Integer;
  S: string;
begin
  S := '';
  for I := 0 to FItems.Count - 1 do
  begin
    if I > 0 then
      S := S + #10;
    S := S + FItems[I];
  end;
  I := ItemIndex;
  npg_prop_set(Handle, 'Items', S);
  if (I >= 0) and (I < FItems.Count) then
    ItemIndex := I;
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

function TPaintBox.GetColor: TColor;
begin
  Result := FColor;
end;

procedure TPaintBox.SetColor(Value: TColor);
begin
  FColor := Value;
  npc_back(FCanvas.Handle, Value, 1);
  Invalidate;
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

{ TPanel }

const
  AlignV: array[0..2] of TVerticalAlignment = (taAlignTop, taVerticalCenter, taAlignBottom);
  AlignN: array[TVerticalAlignment] of Integer = (0, 2, 1);

function TPanel.GetVerticalAlignment: TVerticalAlignment;
begin
  Result := AlignV[NPInt(nmVerticalAlignment)];
end;

procedure TPanel.SetVerticalAlignment(Value: TVerticalAlignment);
begin
  NPSetInt(nmVerticalAlignment, AlignN[Value]);
end;

function TPanel.GetBevelOuter: TPanelBevel;
begin
  Result := TPanelBevel(NPInt(nmBevelOuter));
end;

procedure TPanel.SetBevelOuter(Value: TPanelBevel);
begin
  NPSetInt(nmBevelOuter, Ord(Value));
end;

function TPanel.GetBevelInner: TPanelBevel;
begin
  Result := TPanelBevel(NPInt(nmBevelInner));
end;

procedure TPanel.SetBevelInner(Value: TPanelBevel);
begin
  NPSetInt(nmBevelInner, Ord(Value));
end;

function TPanel.GetBorderStyle: TBorderStyle;
begin
  Result := TBorderStyle(NPInt(nmBorderStyle));
end;

procedure TPanel.SetBorderStyle(Value: TBorderStyle);
begin
  NPSetInt(nmBorderStyle, Ord(Value));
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

{ TSplitter }

function TSplitter.GetResizeStyle: TResizeStyle;
begin
  Result := TResizeStyle(NPInt(nmResizeStyle));
end;

procedure TSplitter.SetResizeStyle(Value: TResizeStyle);
begin
  NPSetInt(nmResizeStyle, Ord(Value));
end;

procedure TSplitter.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  { Delphi's: smaller than MinSize it closes, unless the form file says not }
  if NPInt(nmAutoSnap) < 0 then
    AutoSnap := True;
end;

function TSplitter.CanResize(var NewSize: Integer): Boolean;
begin
  Result := True;
  if Assigned(FOnCanResize) then
    FOnCanResize(Self, NewSize, Result);
end;

function TSplitter.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
type
  TInt2 = array[0..1] of LongInt;
  PInt2 = ^TInt2;
var
  N: Integer;
begin
  Result := 1;
  if (Event = neCanResize) and (Key <> nil) then
  begin
    N := PInt2(Key)^[0];
    PInt2(Key)^[1] := Ord(CanResize(N));
    PInt2(Key)^[0] := N;
  end
  else if Event = neMoved then
  begin
    if Assigned(FOnMoved) then
      FOnMoved(Self);
  end
  else
    Result := inherited NPEvent(Event, Key);
end;

{ TShape }


{ AESXCL's order: a rectangle, a square, an oval, a circle, a round rectangle, a round square }
function TShape.GetShape: TShapeType;
const
  Types: array[0..5] of TShapeType = (stRectangle, stSquare, stEllipse, stCircle, stRoundRect, stRoundSquare);
begin
  Result := Types[NPInt(nmShape)];
end;

procedure TShape.SetShape(Value: TShapeType);
const
  Numbers: array[TShapeType] of Integer = (0, 1, 4, 5, 2, 3);
begin
  NPSetInt(nmShape, Numbers[Value]);
end;

destructor TShape.Destroy;
begin
  inherited Destroy;
  FPen.Free;
  FBrush.Free;
end;

procedure TShape.Load;
begin
  FReading := True;
  FPen := TPen.Create;
  FPen.Color := inherited Pen.Color;
  FPen.Width := inherited Pen.Width;
  FPen.Style := TPenStyle(NPInt(nmPenStyle));
  FPen.OnChange := StyleChanged;
  FBrush := TBrush.Create;
  FBrush.Color := inherited Brush.Color;
  FBrush.Style := TBrushStyle(NPInt(nmBrushStyle));
  FBrush.OnChange := StyleChanged;
  FReading := False;
end;

function TShape.GetPen: TPen;
begin
  if FPen = nil then
    Load;
  Result := FPen;
end;

procedure TShape.SetPen(Value: TPen);
begin
  Pen.Assign(Value);
end;

function TShape.GetBrush: TBrush;
begin
  if FBrush = nil then
    Load;
  Result := FBrush;
end;

procedure TShape.SetBrush(Value: TBrush);
begin
  Brush.Assign(Value);
end;

procedure TShape.StyleChanged(Sender: TObject);
begin
  if FReading then
    Exit;
  if Sender = FPen then
  begin
    inherited Pen.Color := FPen.Color;
    inherited Pen.Width := FPen.Width;
    NPSetInt(nmPenStyle, Ord(FPen.Style));
  end
  else
  begin
    inherited Brush.Color := FBrush.Color;
    NPSetInt(nmBrushStyle, Ord(FBrush.Style));
  end;
end;

{ TBevel }

function TBevel.GetShape: TBevelShape;
begin
  Result := TBevelShape(NPInt(nmShape));
end;

procedure TBevel.SetShape(Value: TBevelShape);
begin
  NPSetInt(nmShape, Ord(Value));
end;

function TBevel.GetStyle: TBevelStyle;
begin
  Result := TBevelStyle(NPInt(nmStyle));
end;

procedure TBevel.SetStyle(Value: TBevelStyle);
begin
  NPSetInt(nmStyle, Ord(Value));
end;


{ TColorBox }


constructor TColorBox.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FStyle := [cbStandardColors, cbExtendedColors, cbSystemColors];
end;

procedure TColorBox.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  if inherited Style = 'extended' then
    Include(FStyle, cbExtendedColors)
  else
    FStyle := [cbStandardColors];
end;

procedure TColorBox.SetStyle(Value: TColorBoxStyle);
begin
  if (cbExtendedColors in Value) <> (inherited Style = 'extended') then
    if cbExtendedColors in Value then
      inherited Style := 'extended'
    else
      inherited Style := 'standard';
  FStyle := Value;
end;

{ TEditButton }

constructor TEditButton.Create(AEdit: TCustomButtonedEdit; ASide: Integer);
begin
  inherited Create;
  FEdit := AEdit;
  FSide := ASide;
  FImageIndex := -1;
  FDisabledImageIndex := -1;
  FHotImageIndex := -1;
  FPressedImageIndex := -1;
  FEnabled := True;
end;

procedure TEditButton.Show;
var
  I: Integer;
  L: Pointer;
begin
  if not FEdit.FAttached then
    Exit;
  if not FVisible then
  begin
    ax_set_edit_button(FEdit.Handle, FSide, ebNone);
    Exit;
  end;
  I := FImageIndex;
  if not FEnabled and (FDisabledImageIndex >= 0) then
    I := FDisabledImageIndex;
  L := nil;
  if FEdit.FImages <> nil then
    L := FEdit.FImages.NPHandle;
  ax_set_edit_button(FEdit.Handle, FSide, ebImage);
  ax_set_edit_button_image(FEdit.Handle, FSide, L, I);
  ax_set_edit_button_enabled(FEdit.Handle, FSide, Ord(FEnabled));
end;

procedure TEditButton.SetImageIndex(Value: Integer);
begin
  FImageIndex := Value;
  Show;
end;

procedure TEditButton.SetDisabledImageIndex(Value: Integer);
begin
  FDisabledImageIndex := Value;
  Show;
end;

procedure TEditButton.SetEnabled(Value: Boolean);
begin
  FEnabled := Value;
  Show;
end;

procedure TEditButton.SetVisible(Value: Boolean);
begin
  FVisible := Value;
  Show;
end;

{ TCustomButtonedEdit }

constructor TCustomButtonedEdit.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FLeftButton := TEditButton.Create(Self, 0);
  FRightButton := TEditButton.Create(Self, 1);
end;

destructor TCustomButtonedEdit.Destroy;
begin
  inherited Destroy;
  FLeftButton.Free;
  FRightButton.Free;
end;

procedure TCustomButtonedEdit.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  npg_edge_events(ABind);
  FAttached := True;
  FLeftButton.Show;
  FRightButton.Show;
end;

procedure TCustomButtonedEdit.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if Operation <> opRemove then
    Exit;
  if AComponent = FImages then
    Images := nil;
  if (FLeftButton <> nil) and (AComponent = FLeftButton.FDropDownMenu) then
    FLeftButton.FDropDownMenu := nil;
  if (FRightButton <> nil) and (AComponent = FRightButton.FDropDownMenu) then
    FRightButton.FDropDownMenu := nil;
end;

procedure TCustomButtonedEdit.SetImages(Value: TImageList);
begin
  FImages := Value;
  if Value <> nil then
    Value.FreeNotification(Self);
  if csDestroying in ComponentState then
    Exit;
  FLeftButton.Show;
  FRightButton.Show;
end;

procedure TCustomButtonedEdit.SetLeftButton(Value: TEditButton);
begin
  FLeftButton.Assign(Value);
end;

procedure TCustomButtonedEdit.SetRightButton(Value: TEditButton);
begin
  FRightButton.Assign(Value);
end;

procedure TCustomButtonedEdit.DropDown(Button: TEditButton);
var
  P: TPoint;
begin
  if Button.FDropDownMenu = nil then
    Exit;
  P := ClientToScreen(Point(0, Height));
  Button.FDropDownMenu.PopupComponent := Self;
  Button.FDropDownMenu.Popup(P.X, P.Y);
end;

procedure TCustomButtonedEdit.DoOther(Event: Integer);
begin
  case Event of
    exButtonLeft: LeftButtonClick;
    exButtonRight: RightButtonClick;
  else
    inherited DoOther(Event);
  end;
end;

procedure TCustomButtonedEdit.LeftButtonClick;
begin
  if Assigned(FOnLeftClick) then
    FOnLeftClick(Self);
  DropDown(FLeftButton);
end;

procedure TCustomButtonedEdit.RightButtonClick;
begin
  if Assigned(FOnRightClick) then
    FOnRightClick(Self);
  DropDown(FRightButton);
end;

{ TCustomLinkLabel }

constructor TCustomLinkLabel.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FAutoSize := True;
  FUseVisualStyle := False;
end;

procedure TCustomLinkLabel.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  ax_link_label(npg_bind_control(ABind));
  npg_link_events(ABind);
end;

function TCustomLinkLabel.GetLinkText: string;
begin
  Result := npg_cstr(ax_caption(Handle));
end;

procedure TCustomLinkLabel.SetLinkText(const Value: string);
begin
  ax_set_caption(Handle, PAnsiChar(Value));
  if FAutoSize then
    ax_link_fit(Handle, 1);
end;

procedure TCustomLinkLabel.SetAutoSize(Value: Boolean);
begin
  FAutoSize := Value;
  ax_link_fit(Handle, Ord(Value));
end;

function TCustomLinkLabel.NPEvent(Event: Integer; Key: Pointer = nil): Integer;
type
  { gxpgui.h's NPGLink }
  TLink = record
    Ref: PAnsiChar;
    Id: Integer;
  end;
  PLink = ^TLink;
begin
  if Event <> exLink then
  begin
    Result := inherited NPEvent(Event, Key);
    Exit;
  end;
  Result := 1;
  if PLink(Key)^.Id <> 0 then
    DoOnLinkClick(npg_cstr(PLink(Key)^.Ref), sltID)
  else
    DoOnLinkClick(npg_cstr(PLink(Key)^.Ref), sltURL);
end;

procedure TCustomLinkLabel.DoOnLinkClick(const Link: string; LinkType: TSysLinkType);
begin
  if Assigned(FOnLinkClick) then
    FOnLinkClick(Self, Link, LinkType);
end;

{ TCustomTrayIcon }

constructor TCustomTrayIcon.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FIcon := TIcon.Create;
  FIcon.OnChange := IconChanged;
  FInterval := 1000;
  FBalloonTimeout := 10000;
  FTray := npg_tray_new(Self);
end;

destructor TCustomTrayIcon.Destroy;
begin
  npg_tray_free(FTray);
  FTray := nil;
  FTimer.Free;
  FTimer := nil;
  inherited Destroy;
  FIcon.Free;
end;

procedure TCustomTrayIcon.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if Operation <> opRemove then
    Exit;
  if AComponent = FPopupMenu then
    FPopupMenu := nil;
  if AComponent = FIcons then
    SetIcons(nil);
end;

procedure TCustomTrayIcon.ShowPicture;
var
  L: Pointer;
begin
  if FTray = nil then
    Exit;
  L := nil;
  if FIcons <> nil then
    L := FIcons.NPHandle;
  if FIcon.Empty then
    npg_tray_picture(FTray, nil, L, FIconIndex)
  else
    npg_tray_picture(FTray, FIcon.Canvas.Handle, L, FIconIndex);
end;

procedure TCustomTrayIcon.IconChanged(Sender: TObject);
begin
  ShowPicture;
end;

procedure TCustomTrayIcon.SetIcon(Value: TIcon);
begin
  FIcon.Assign(Value);
end;

procedure TCustomTrayIcon.SetIcons(Value: TImageList);
begin
  FIcons := Value;
  if Value <> nil then
    Value.FreeNotification(Self);
  ShowPicture;
end;

procedure TCustomTrayIcon.SetIconIndex(Value: Integer);
begin
  FIconIndex := Value;
  ShowPicture;
end;

procedure TCustomTrayIcon.SetDefaultIcon;
begin
  FIcon.SetSize(0, 0);
end;

procedure TCustomTrayIcon.Refresh;
begin
  ShowPicture;
end;

procedure TCustomTrayIcon.SetVisible(Value: Boolean);
begin
  if Value = FVisible then
    Exit;
  FVisible := Value;
  if Value then
    ShowPicture;
  npg_tray_show(FTray, Ord(Value));
end;

procedure TCustomTrayIcon.SetHint(const Value: string);
begin
  FHint := Value;
  npg_tray_hint(FTray, Value);
end;

procedure TCustomTrayIcon.SetAnimate(Value: Boolean);
begin
  FAnimate := Value;
  if Value and (FTimer = nil) then
  begin
    FTimer := TTimer.Create(nil);
    FTimer.OnTimer := Tick;
  end;
  if FTimer <> nil then
  begin
    FTimer.Interval := FInterval;
    FTimer.Enabled := Value;
  end;
end;

procedure TCustomTrayIcon.SetInterval(Value: Cardinal);
begin
  FInterval := Value;
  if FTimer <> nil then
    FTimer.Interval := Value;
end;

procedure TCustomTrayIcon.Tick(Sender: TObject);
begin
  if (FIcons <> nil) and (FIcons.Count > 0) then
    IconIndex := (FIconIndex + 1) mod FIcons.Count;
  if Assigned(FOnAnimate) then
    FOnAnimate(Self);
end;

procedure TCustomTrayIcon.ShowBalloonHint;
begin
  if FVisible then
    npg_tray_balloon(FTray, FBalloonTitle, FBalloonHint, Ord(FBalloonFlags), FBalloonTimeout);
end;

function TCustomTrayIcon.NPEvent(Event: Integer; Key: Pointer): Integer;
type
  { what, the button, x, y }
  TNews = array[0..3] of LongInt;
  PNews = ^TNews;
var
  N: TNews;
begin
  Result := 1;
  if (Event <> exTray) or (Key = nil) then
    Exit;
  N := PNews(Key)^;
  case N[0] of
    trClick:
      if Assigned(FOnClick) then
        FOnClick(Self);
    trDblClick:
      if Assigned(FOnDblClick) then
        FOnDblClick(Self);
    trDown:
      if Assigned(FOnMouseDown) then
        FOnMouseDown(Self, TMouseButton(N[1]), [], N[2], N[3]);
    trUp:
      begin
        if Assigned(FOnMouseUp) then
          FOnMouseUp(Self, TMouseButton(N[1]), [], N[2], N[3]);
        if (TMouseButton(N[1]) = mbRight) and (FPopupMenu <> nil) and FPopupMenu.AutoPopup then
        begin
          FPopupMenu.PopupComponent := Self;
          npg_tray_menu(FPopupMenu.NPHandle, N[2], N[3]);
        end;
      end;
    trMove:
      if Assigned(FOnMouseMove) then
        FOnMouseMove(Self, [], N[2], N[3]);
    trBalloon:
      if Assigned(FOnBalloonClick) then
        FOnBalloonClick(Self);
  end;
end;

{$I extpanels_imp.inc}

end.
