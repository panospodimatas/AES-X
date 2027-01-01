unit Graphics;
{ gxPascal's Graphics: Delphi's colours, fonts, pens, brushes, canvases, bitmaps and
  pictures, on NAppGUI's drawing (the npgui library's canvases, npcanvas.c).

  A TCanvas draws on its own picture (a TBitmap's, which keeps what is drawn), or on a
  window while a control lends it one: a paint box's or a picture box's OnPaint, a draw
  grid's OnDrawCell (what is drawn there is not kept, as Delphi's). A paint box's canvas
  outside OnPaint keeps what it draws and shows it under OnPaint's drawing. Coordinates
  are pixels; a rectangle's Right and Bottom are outside it. Colours are $00BBGGRR; the
  system's (clBtnFace ...) a light theme's. A new bitmap is white. A bitmap loads and
  saves PNG, JPEG, GIF and BMP files (by the name's extension). Not here: a form's own
  canvas, copy modes, regions and clipping, fonts' character sets. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Types, UITypes;

const
  { UITypes' values }
  fsBold = UITypes.fsBold;
  fsItalic = UITypes.fsItalic;
  fsUnderline = UITypes.fsUnderline;
  fsStrikeOut = UITypes.fsStrikeOut;

type
  TColor = Integer;

const
  clBlack = TColor($000000);
  clMaroon = TColor($000080);
  clGreen = TColor($008000);
  clOlive = TColor($008080);
  clNavy = TColor($800000);
  clPurple = TColor($800080);
  clTeal = TColor($808000);
  clGray = TColor($808080);
  clSilver = TColor($C0C0C0);
  clRed = TColor($0000FF);
  clLime = TColor($00FF00);
  clYellow = TColor($00FFFF);
  clBlue = TColor($FF0000);
  clFuchsia = TColor($FF00FF);
  clAqua = TColor($FFFF00);
  clWhite = TColor($FFFFFF);
  clLtGray = TColor($C0C0C0);
  clDkGray = TColor($808080);
  clMoneyGreen = TColor($C0DCC0);
  clSkyBlue = TColor($F0CAA6);
  clCream = TColor($F0FBFF);
  clMedGray = TColor($A4A0A0);
  clNone = TColor($1FFFFFFF);
  clDefault = TColor($20000000);
  { the system's }
  clScrollBar = TColor($FF000000);
  clBackground = TColor($FF000001);
  clActiveCaption = TColor($FF000002);
  clWindow = TColor($FF000005);
  clWindowFrame = TColor($FF000006);
  clMenu = TColor($FF000004);
  clWindowText = TColor($FF000008);
  clBtnFace = TColor($FF00000F);
  clHighlight = TColor($FF00000D);
  clHighlightText = TColor($FF00000E);
  clBtnShadow = TColor($FF000010);
  clGrayText = TColor($FF000011);
  clBtnText = TColor($FF000012);
  clBtnHighlight = TColor($FF000014);
  clInactiveCaption = TColor($FF000003);
  clMenuText = TColor($FF000007);
  clCaptionText = TColor($FF000009);
  clActiveBorder = TColor($FF00000A);
  clInactiveBorder = TColor($FF00000B);
  clAppWorkSpace = TColor($FF00000C);
  clInactiveCaptionText = TColor($FF000013);
  cl3DDkShadow = TColor($FF000015);
  cl3DLight = TColor($FF000016);
  clInfoText = TColor($FF000017);
  clInfoBk = TColor($FF000018);
  clHotLight = TColor($FF00001A);
  clGradientActiveCaption = TColor($FF00001B);
  clGradientInactiveCaption = TColor($FF00001C);
  clMenuHighlight = TColor($FF00001D);
  clMenuBar = TColor($FF00001E);
  { the web's }
  clWebAliceBlue = TColor($FFF8F0);
  clWebAntiqueWhite = TColor($D7EBFA);
  clWebAqua = TColor($FFFF00);
  clWebAquamarine = TColor($D4FF7F);
  clWebAzure = TColor($FFFFF0);
  clWebBeige = TColor($DCF5F5);
  clWebBisque = TColor($C4E4FF);
  clWebBlack = TColor($000000);
  clWebBlanchedAlmond = TColor($CDEBFF);
  clWebBlue = TColor($FF0000);
  clWebBlueViolet = TColor($E22B8A);
  clWebBrown = TColor($2A2AA5);
  clWebBurlyWood = TColor($87B8DE);
  clWebCadetBlue = TColor($A09E5F);
  clWebChartreuse = TColor($00FF7F);
  clWebChocolate = TColor($1E69D2);
  clWebCoral = TColor($507FFF);
  clWebCornflowerBlue = TColor($ED9564);
  clWebCornsilk = TColor($DCF8FF);
  clWebCrimson = TColor($3C14DC);
  clWebCyan = TColor($FFFF00);
  clWebDarkBlue = TColor($8B0000);
  clWebDarkCyan = TColor($8B8B00);
  clWebDarkGoldenRod = TColor($0B86B8);
  clWebDarkGray = TColor($A9A9A9);
  clWebDarkGreen = TColor($006400);
  clWebDarkGrey = TColor($A9A9A9);
  clWebDarkKhaki = TColor($6BB7BD);
  clWebDarkMagenta = TColor($8B008B);
  clWebDarkOliveGreen = TColor($2F6B55);
  clWebDarkOrange = TColor($008CFF);
  clWebDarkOrchid = TColor($CC3299);
  clWebDarkRed = TColor($00008B);
  clWebDarkSalmon = TColor($7A96E9);
  clWebDarkSeaGreen = TColor($8FBC8F);
  clWebDarkSlateBlue = TColor($8B3D48);
  clWebDarkSlateGray = TColor($4F4F2F);
  clWebDarkSlateGrey = TColor($4F4F2F);
  clWebDarkTurquoise = TColor($D1CE00);
  clWebDarkViolet = TColor($D30094);
  clWebDeepPink = TColor($9314FF);
  clWebDeepSkyBlue = TColor($FFBF00);
  clWebDimGray = TColor($696969);
  clWebDimGrey = TColor($696969);
  clWebDodgerBlue = TColor($FF901E);
  clWebFireBrick = TColor($2222B2);
  clWebFloralWhite = TColor($F0FAFF);
  clWebForestGreen = TColor($228B22);
  clWebFuchsia = TColor($FF00FF);
  clWebGainsboro = TColor($DCDCDC);
  clWebGhostWhite = TColor($FFF8F8);
  clWebGold = TColor($00D7FF);
  clWebGoldenRod = TColor($20A5DA);
  clWebGray = TColor($808080);
  clWebGreen = TColor($008000);
  clWebGreenYellow = TColor($2FFFAD);
  clWebGrey = TColor($808080);
  clWebHoneyDew = TColor($F0FFF0);
  clWebHotPink = TColor($B469FF);
  clWebIndianRed = TColor($5C5CCD);
  clWebIndigo = TColor($82004B);
  clWebIvory = TColor($F0FFFF);
  clWebKhaki = TColor($8CE6F0);
  clWebLavender = TColor($FAE6E6);
  clWebLavenderBlush = TColor($F5F0FF);
  clWebLawnGreen = TColor($00FC7C);
  clWebLemonChiffon = TColor($CDFAFF);
  clWebLightBlue = TColor($E6D8AD);
  clWebLightCoral = TColor($8080F0);
  clWebLightCyan = TColor($FFFFE0);
  clWebLightGoldenRodYellow = TColor($D2FAFA);
  clWebLightGray = TColor($D3D3D3);
  clWebLightGreen = TColor($90EE90);
  clWebLightGrey = TColor($D3D3D3);
  clWebLightPink = TColor($C1B6FF);
  clWebLightSalmon = TColor($7AA0FF);
  clWebLightSeaGreen = TColor($AAB220);
  clWebLightSkyBlue = TColor($FACE87);
  clWebLightSlateGray = TColor($998877);
  clWebLightSlateGrey = TColor($998877);
  clWebLightSteelBlue = TColor($DEC4B0);
  clWebLightYellow = TColor($E0FFFF);
  clWebLime = TColor($00FF00);
  clWebLimeGreen = TColor($32CD32);
  clWebLinen = TColor($E6F0FA);
  clWebMagenta = TColor($FF00FF);
  clWebMaroon = TColor($000080);
  clWebMediumAquaMarine = TColor($AACD66);
  clWebMediumBlue = TColor($CD0000);
  clWebMediumOrchid = TColor($D355BA);
  clWebMediumPurple = TColor($DB7093);
  clWebMediumSeaGreen = TColor($71B33C);
  clWebMediumSlateBlue = TColor($EE687B);
  clWebMediumSpringGreen = TColor($9AFA00);
  clWebMediumTurquoise = TColor($CCD148);
  clWebMediumVioletRed = TColor($8515C7);
  clWebMidnightBlue = TColor($701919);
  clWebMintCream = TColor($FAFFF5);
  clWebMistyRose = TColor($E1E4FF);
  clWebMoccasin = TColor($B5E4FF);
  clWebNavajoWhite = TColor($ADDEFF);
  clWebNavy = TColor($800000);
  clWebOldLace = TColor($E6F5FD);
  clWebOlive = TColor($008080);
  clWebOliveDrab = TColor($238E6B);
  clWebOrange = TColor($00A5FF);
  clWebOrangeRed = TColor($0045FF);
  clWebOrchid = TColor($D670DA);
  clWebPaleGoldenRod = TColor($AAE8EE);
  clWebPaleGreen = TColor($98FB98);
  clWebPaleTurquoise = TColor($EEEEAF);
  clWebPaleVioletRed = TColor($9370DB);
  clWebPapayaWhip = TColor($D5EFFF);
  clWebPeachPuff = TColor($B9DAFF);
  clWebPeru = TColor($3F85CD);
  clWebPink = TColor($CBC0FF);
  clWebPlum = TColor($DDA0DD);
  clWebPowderBlue = TColor($E6E0B0);
  clWebPurple = TColor($800080);
  clWebRebeccaPurple = TColor($993366);
  clWebRed = TColor($0000FF);
  clWebRosyBrown = TColor($8F8FBC);
  clWebRoyalBlue = TColor($E16941);
  clWebSaddleBrown = TColor($13458B);
  clWebSalmon = TColor($7280FA);
  clWebSandyBrown = TColor($60A4F4);
  clWebSeaGreen = TColor($578B2E);
  clWebSeaShell = TColor($EEF5FF);
  clWebSienna = TColor($2D52A0);
  clWebSilver = TColor($C0C0C0);
  clWebSkyBlue = TColor($EBCE87);
  clWebSlateBlue = TColor($CD5A6A);
  clWebSlateGray = TColor($908070);
  clWebSlateGrey = TColor($908070);
  clWebSnow = TColor($FAFAFF);
  clWebSpringGreen = TColor($7FFF00);
  clWebSteelBlue = TColor($B48246);
  clWebTan = TColor($8CB4D2);
  clWebTeal = TColor($808000);
  clWebThistle = TColor($D8BFD8);
  clWebTomato = TColor($4763FF);
  clWebTurquoise = TColor($D0E040);
  clWebViolet = TColor($EE82EE);
  clWebWheat = TColor($B3DEF5);
  clWebWhite = TColor($FFFFFF);
  clWebWhiteSmoke = TColor($F5F5F5);
  clWebYellow = TColor($00FFFF);
  clWebYellowGreen = TColor($32CD9A);

  { CopyMode's: GDI's raster operations (source, brush, what is there) }
  cmBlackness = $00000042;
  cmDstInvert = $00550009;
  cmMergeCopy = $00C000CA;
  cmMergePaint = $00BB0226;
  cmNotSrcCopy = $00330008;
  cmNotSrcErase = $001100A6;
  cmPatCopy = $00F00021;
  cmPatInvert = $005A0049;
  cmPatPaint = $00FB0A09;
  cmSrcAnd = $008800C6;
  cmSrcCopy = $00CC0020;
  cmSrcErase = $00440328;
  cmSrcInvert = $00660046;
  cmSrcPaint = $00EE0086;
  cmWhiteness = $00FF0062;

type
  TFontStyle = UITypes.TFontStyle;
  TFontStyles = set of TFontStyle;
  TFontName = string;
  TPenStyle = (psSolid, psDash, psDot, psDashDot, psDashDotDot, psClear, psInsideFrame);
  TPenMode = (pmBlack, pmWhite, pmNop, pmNot, pmCopy, pmNotCopy, pmMergePenNot, pmMaskPenNot, pmMergeNotPen, pmMaskNotPen, pmMerge, pmNotMerge, pmMask, pmNotMask, pmXor, pmNotXor);
  TBrushStyle = (bsSolid, bsClear, bsHorizontal, bsVertical, bsFDiagonal, bsBDiagonal, bsCross, bsDiagCross);
  TCopyMode = Longint;
  TPixelFormat = (pfDevice, pf1bit, pf4bit, pf8bit, pf15bit, pf16bit, pf24bit, pf32bit, pfCustom);

  { what a canvas draws with: a change tells its owner }
  TGraphicsObject = class(TPersistent)
  private
    FOnChange: TNotifyEvent;
  protected
    procedure Changed; virtual;
  public
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

  TFont = class(TGraphicsObject)
  private
    FName: TFontName;
    FSize: Integer;
    FColor: TColor;
    FStyle: TFontStyles;
    FPixelsPerInch: Integer;
    procedure SetName(const Value: TFontName);
    procedure SetSize(Value: Integer);
    procedure SetColor(Value: TColor);
    procedure SetStyle(Value: TFontStyles);
    function GetHeight: Integer;
    procedure SetHeight(Value: Integer);
  public
    constructor Create;
    procedure Assign(Source: TPersistent); override;
    property Name: TFontName read FName write SetName;
    property Size: Integer read FSize write SetSize;
    { pixels, negative as Delphi's (PixelsPerInch of them an inch) }
    property Height: Integer read GetHeight write SetHeight;
    { 96; the printer's own for Printer.Canvas.Font }
    property PixelsPerInch: Integer read FPixelsPerInch write FPixelsPerInch;
    property Color: TColor read FColor write SetColor;
    property Style: TFontStyles read FStyle write SetStyle;
  end;

  TPen = class(TGraphicsObject)
  private
    FColor: TColor;
    FWidth: Integer;
    FStyle: TPenStyle;
    FMode: TPenMode;
    procedure SetColor(Value: TColor);
    procedure SetWidth(Value: Integer);
    procedure SetStyle(Value: TPenStyle);
  public
    constructor Create;
    procedure Assign(Source: TPersistent); override;
    property Color: TColor read FColor write SetColor;
    property Width: Integer read FWidth write SetWidth;
    property Style: TPenStyle read FStyle write SetStyle;
    property Mode: TPenMode read FMode write FMode;
  end;

  TBrush = class(TGraphicsObject)
  private
    FColor: TColor;
    FStyle: TBrushStyle;
    procedure SetColor(Value: TColor);
    procedure SetStyle(Value: TBrushStyle);
  public
    constructor Create;
    procedure Assign(Source: TPersistent); override;
    property Color: TColor read FColor write SetColor;
    property Style: TBrushStyle read FStyle write SetStyle;
  end;

  TGraphic = class;

  TCanvas = class(TPersistent)
  private
    FHandle: Pointer;
    FOwnsHandle: Boolean;
    FFont: TFont;
    FPen: TPen;
    FBrush: TBrush;
    FPenPos: TPoint;
    FCopyMode: TCopyMode;
    FClip: TRect;
    FHasClip: Boolean;
    FSavedPen: TPen;
    FSavedBrush: TBrush;
    FSavedFont: TFont;
    FSavedPos: TPoint;
    FSavedCopyMode: TCopyMode;
    FOnChange: TNotifyEvent;
    procedure Sync;
    procedure SetFont(Value: TFont);
    procedure SetPen(Value: TPen);
    procedure SetBrush(Value: TBrush);
    function GetPixel(X, Y: Integer): TColor;
    procedure SetPixel(X, Y: Integer; Value: TColor);
    function GetClipRect: TRect;
  protected
    procedure Changed; virtual;
  public
    constructor Create;
    destructor Destroy; override;
    procedure MoveTo(X, Y: Integer);
    procedure LineTo(X, Y: Integer);
    procedure Rectangle(X1, Y1, X2, Y2: Integer); overload;
    procedure Rectangle(const R: TRect); overload;
    procedure Ellipse(X1, Y1, X2, Y2: Integer); overload;
    procedure Ellipse(const R: TRect); overload;
    procedure RoundRect(X1, Y1, X2, Y2, X3, Y3: Integer);
    procedure FillRect(const R: TRect);
    procedure FrameRect(const R: TRect);
    procedure Polygon(const Points: array of TPoint);
    procedure Polyline(const Points: array of TPoint);
    procedure Arc(X1, Y1, X2, Y2, X3, Y3, X4, Y4: Integer);
    procedure Pie(X1, Y1, X2, Y2, X3, Y3, X4, Y4: Integer);
    procedure Chord(X1, Y1, X2, Y2, X3, Y3, X4, Y4: Integer);
    procedure TextOut(X, Y: Integer; const Text: string);
    procedure TextRect(const R: TRect; X, Y: Integer; const Text: string);
    function TextExtent(const Text: string): TSize;
    function TextWidth(const Text: string): Integer;
    function TextHeight(const Text: string): Integer;
    procedure Draw(X, Y: Integer; Graphic: TGraphic);
    procedure StretchDraw(const R: TRect; Graphic: TGraphic);
    { a part of another canvas's picture (a bitmap's, this one's), stretched, by CopyMode }
    procedure CopyRect(const Dest: TRect; Canvas: TCanvas; const Source: TRect);
    { Delphi's, for a canvas several threads draw on: nothing to do here }
    procedure Lock;
    procedure Unlock;
    procedure Refresh;
    { a control's, while it paints: ClipRect is this (a draw grid's cell) }
    procedure NPSetClip(const R: TRect; On: Boolean);
    { a control's paint (OnPaint) between these leaves Pen, Brush, Font, PenPos and CopyMode
      as they were: it runs far more often than Delphi's (after each drawing outside it) }
    procedure NPSave;
    procedure NPRestore;
    { npcanvas.c's canvas }
    property Handle: Pointer read FHandle;
    property Font: TFont read FFont write SetFont;
    property Pen: TPen read FPen write SetPen;
    property Brush: TBrush read FBrush write SetBrush;
    property PenPos: TPoint read FPenPos write FPenPos;
    property Pixels[X, Y: Integer]: TColor read GetPixel write SetPixel;
    property ClipRect: TRect read GetClipRect;
    { Draw, StretchDraw and CopyRect's raster operation (Pen.Mode is lines' and shapes') }
    property CopyMode: TCopyMode read FCopyMode write FCopyMode;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

  TGraphic = class(TPersistent)
  private
    FOnChange: TNotifyEvent;
  protected
    { a class of the program's own that is no bitmap draws itself (TCanvas.Draw, StretchDraw) }
    procedure Draw(ACanvas: TCanvas; const Rect: TRect); virtual;
    { OnChange }
    procedure Changed(Sender: TObject); virtual;
    function GetWidth: Integer; virtual; abstract;
    function GetHeight: Integer; virtual; abstract;
    procedure SetWidth(Value: Integer); virtual; abstract;
    procedure SetHeight(Value: Integer); virtual; abstract;
    function GetEmpty: Boolean; virtual;
  public
    constructor Create; virtual;
    { the stream's picture, from its place on, is one of this class: for a class that is registered (TPicture) }
    class function CanLoadFromStream(Stream: TStream): Boolean; virtual;
    procedure LoadFromFile(const FileName: string); virtual; abstract;
    procedure SaveToFile(const FileName: string); virtual; abstract;
    { from the stream's place to its end }
    procedure LoadFromStream(Stream: TStream); virtual; abstract;
    procedure SaveToStream(Stream: TStream); virtual; abstract;
    { the program's ($R x.rc): a BITMAP, for TIcon an ICON, for TCursorImage a CURSOR, or a picture's file as RCDATA }
    procedure LoadFromResourceName(Instance: THandle; const ResName: string);
    procedure LoadFromResourceID(Instance: THandle; ResID: Integer);
    property Width: Integer read GetWidth write SetWidth;
    property Height: Integer read GetHeight write SetHeight;
    property Empty: Boolean read GetEmpty;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

  TGraphicClass = class of TGraphic;


  TBitmap = class(TGraphic)
  private
    FCanvas: TCanvas;
    FPixelFormat: TPixelFormat;
    procedure CanvasChanged(Sender: TObject);
  protected
    function GetWidth: Integer; override;
    function GetHeight: Integer; override;
    procedure SetWidth(Value: Integer); override;
    procedure SetHeight(Value: Integer); override;
    procedure Draw(ACanvas: TCanvas; const Rect: TRect); override;
  public
    constructor Create; override;
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    procedure SetSize(AWidth, AHeight: Integer);
    procedure LoadFromFile(const FileName: string); override;
    procedure SaveToFile(const FileName: string); override;
    { any picture LoadFromFile reads (PNG, JPEG, GIF, BMP); saved as a BMP }
    procedure LoadFromStream(Stream: TStream); override;
    procedure SaveToStream(Stream: TStream); override;
    property Canvas: TCanvas read FCanvas;
    property PixelFormat: TPixelFormat read FPixelFormat write FPixelFormat;
  end;

  { Graphics' picture files: a bitmap of their pixels }
  TPngImage = class(TBitmap);
  TJPEGImage = class(TBitmap);

  { an icon: an .ico file's picture, its largest, with what shows through it (or any picture's) }
  TIcon = class(TBitmap)
  public
    { it is read only }
    procedure SaveToFile(const FileName: string); override;
    procedure SaveToStream(Stream: TStream); override;
  end;

  { a mouse pointer, a .cur file's or any small picture's, for Screen.Cursors: its Handle is one of Windows' there; on
    GEM a pointer has 16 x 16 pixels, black and white, as GEM's own }
  TCursorImage = class(TBitmap)
  private
    FHotSpot: TPoint;
    FHandle: Pointer;
    function GetHandle: THandle;
    procedure SetHotSpot(const Value: TPoint);
  public
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    procedure LoadFromFile(const FileName: string); override;
    procedure LoadFromStream(Stream: TStream); override;
    { the caller's from now on: another Handle is another pointer }
    function ReleaseHandle: THandle;
    property Handle: THandle read GetHandle;
    { the pixel that points: a .cur file has its own }
    property HotSpot: TPoint read FHotSpot write SetHotSpot;
  end;

  TPicture = class(TPersistent)
  private
    { what is shown; the graphic it shows when that is of a class that is registered }
    FBitmap: TBitmap;
    FGraphic: TGraphic;
    FCopying: Boolean;
    FOnChange: TNotifyEvent;
    function GetWidth: Integer;
    function GetHeight: Integer;
    function GetGraphic: TGraphic;
    procedure SetGraphic(Value: TGraphic);
    procedure SetBitmap(Value: TBitmap);
    procedure BitmapChanged(Sender: TObject);
    procedure GraphicChanged(Sender: TObject);
    procedure Forget;
    procedure Keep(Value: TGraphic);
    procedure LoadAs(AClass: TGraphicClass; Stream: TStream);
  public
    constructor Create;
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    procedure LoadFromFile(const FileName: string);
    procedure SaveToFile(const FileName: string);
    procedure LoadFromStream(Stream: TStream);
    procedure SaveToStream(Stream: TStream);
    procedure LoadFromResourceName(Instance: THandle; const ResName: string);
    procedure LoadFromResourceID(Instance: THandle; ResID: Integer);
    { graphic classes besides the bitmaps: a file of that extension, a stream whose picture is one
      (CanLoadFromStream) makes a graphic of the class, Graphic (unit GIFImg registers TGIFImage) }
    class procedure RegisterFileFormat(const AExtension, ADescription: string; AGraphicClass: TGraphicClass);
    class procedure UnregisterGraphicClass(AClass: TGraphicClass);
    { what shows; drawing on it makes the picture a bitmap }
    property Bitmap: TBitmap read FBitmap write SetBitmap;
    property Graphic: TGraphic read GetGraphic write SetGraphic;
    property Width: Integer read GetWidth;
    property Height: Integer read GetHeight;
    property OnChange: TNotifyEvent read FOnChange write FOnChange;
  end;

  EInvalidGraphic = class(Exception);

procedure NPIconData(Icon: TIcon; const Hex: string; Last: Boolean);
procedure NPPictureData(Picture: TPicture; const Hex: string; Last: Boolean);

function RGB(R, G, B: Byte): TColor;
function GetRValue(Color: TColor): Byte;
function GetGValue(Color: TColor): Byte;
function GetBValue(Color: TColor): Byte;
function ColorToRGB(Color: TColor): Longint;

{ npgui's canvases }
function npc_new: Pointer; external;
procedure npc_free(C: Pointer); external;
procedure npc_state(C: Pointer; PenColor, PenWidth, PenStyle, BrushColor, BrushStyle: Integer; const FontName: string; FontSize: Double; FontStyle, FontColor: Integer); external;
procedure npc_size(C: Pointer; W, H: Integer); external;
function npc_width(C: Pointer): Integer; external;
function npc_height(C: Pointer): Integer; external;
procedure npc_line(C: Pointer; X1, Y1, X2, Y2: Integer); external;
procedure npc_shape(C: Pointer; Shape, X1, Y1, X2, Y2, RX, RY, Fill, Frame: Integer); external;
procedure npc_poly(C: Pointer; XY: Pointer; N, Closed: Integer); external;
procedure npc_arc(C: Pointer; Kind, X1, Y1, X2, Y2, X3, Y3, X4, Y4: Integer); external;
procedure npc_text(C: Pointer; X, Y: Integer; const Text: string); external;
procedure npc_extent(C: Pointer; const Text: string; var W, H: Integer); external;
procedure npc_draw(C: Pointer; X, Y, W, H: Integer; Source: Pointer); external;
function npc_pixel(C: Pointer; X, Y: Integer): Integer; external;
procedure npc_set_pixel(C: Pointer; X, Y, Color: Integer); external;
function npc_load(C: Pointer; const Path: string): Integer; external;
function npc_load_memory(C, Data: Pointer; Size: Integer): Integer; external;
function npc_save(C: Pointer; const Path: string): Integer; external;
procedure npc_assign(C, Source: Pointer); external;
procedure npc_modes(C: Pointer; PenMode, CopyMode: Integer); external;
procedure npc_copy(C: Pointer; DX1, DY1, DX2, DY2: Integer; Source: Pointer; SX1, SY1, SX2, SY2: Integer); external;

implementation

function RGB(R, G, B: Byte): TColor;
begin
  Result := R or (G shl 8) or (B shl 16);
end;

function GetRValue(Color: TColor): Byte;
begin
  Result := Color and $FF;
end;

function GetGValue(Color: TColor): Byte;
begin
  Result := (Color shr 8) and $FF;
end;

function GetBValue(Color: TColor): Byte;
begin
  Result := (Color shr 16) and $FF;
end;

function ColorToRGB(Color: TColor): Longint;
begin
  if (Color and $FF000000) = $FF000000 then
    case Color and $FF of
      5, 14, 20: Result := $FFFFFF;
      1, 6, 7, 8, 9, 18, 19, 23: Result := $000000;
      2: Result := $D1B499;
      3: Result := $DBCDBF;
      10: Result := $B4B4B4;
      12: Result := $ABABAB;
      13, 29: Result := $D77800;
      21: Result := $696969;
      22: Result := $E3E3E3;
      24: Result := $E1FFFF;
      26: Result := $CC6600;
      27: Result := $EAD1B9;
      28: Result := $F2E4D7;
      16: Result := $A0A0A0;
      17: Result := $6D6D6D;
    else
      Result := $F0F0F0;
    end
  else
    Result := Color and $FFFFFF;
end;

{ TGraphicsObject }

procedure TGraphicsObject.Changed;
begin
  if Assigned(FOnChange) then
    FOnChange(Self);
end;

{ TFont }

constructor TFont.Create;
begin
  inherited Create;
  FName := 'default';
  FSize := 9;
  FColor := clWindowText;
  FPixelsPerInch := 96;
end;

procedure TFont.Assign(Source: TPersistent);
begin
  if Source is TFont then
  begin
    FName := TFont(Source).FName;
    FSize := TFont(Source).FSize;
    FColor := TFont(Source).FColor;
    FStyle := TFont(Source).FStyle;
    Changed;
  end
  else
    inherited Assign(Source);
end;

procedure TFont.SetName(const Value: TFontName);
begin
  FName := Value;
  Changed;
end;

procedure TFont.SetSize(Value: Integer);
begin
  FSize := Value;
  Changed;
end;

procedure TFont.SetColor(Value: TColor);
begin
  FColor := Value;
  Changed;
end;

procedure TFont.SetStyle(Value: TFontStyles);
begin
  FStyle := Value;
  Changed;
end;

function TFont.GetHeight: Integer;
begin
  Result := -((FSize * FPixelsPerInch + 36) div 72);
end;

procedure TFont.SetHeight(Value: Integer);
begin
  if Value < 0 then
    Value := -Value;
  FSize := (Value * 72 + FPixelsPerInch div 2) div FPixelsPerInch;
  Changed;
end;

{ TPen }

constructor TPen.Create;
begin
  inherited Create;
  FColor := clBlack;
  FWidth := 1;
  FMode := pmCopy;
end;

procedure TPen.Assign(Source: TPersistent);
begin
  if Source is TPen then
  begin
    FColor := TPen(Source).FColor;
    FWidth := TPen(Source).FWidth;
    FStyle := TPen(Source).FStyle;
    FMode := TPen(Source).FMode;
    Changed;
  end
  else
    inherited Assign(Source);
end;

procedure TPen.SetColor(Value: TColor);
begin
  FColor := Value;
  Changed;
end;

procedure TPen.SetWidth(Value: Integer);
begin
  FWidth := Value;
  Changed;
end;

procedure TPen.SetStyle(Value: TPenStyle);
begin
  FStyle := Value;
  Changed;
end;

{ TBrush }

constructor TBrush.Create;
begin
  inherited Create;
  FColor := clWhite;
end;

procedure TBrush.Assign(Source: TPersistent);
begin
  if Source is TBrush then
  begin
    FColor := TBrush(Source).FColor;
    FStyle := TBrush(Source).FStyle;
    Changed;
  end
  else
    inherited Assign(Source);
end;

procedure TBrush.SetColor(Value: TColor);
begin
  FColor := Value;
  if FStyle = bsClear then
    FStyle := bsSolid;
  Changed;
end;

procedure TBrush.SetStyle(Value: TBrushStyle);
begin
  FStyle := Value;
  Changed;
end;

{ TCanvas }

constructor TCanvas.Create;
begin
  inherited Create;
  FHandle := npc_new;
  FOwnsHandle := True;
  FCopyMode := cmSrcCopy;
  FFont := TFont.Create;
  FPen := TPen.Create;
  FBrush := TBrush.Create;
end;

destructor TCanvas.Destroy;
begin
  FFont.Free;
  FPen.Free;
  FBrush.Free;
  FSavedPen.Free;
  FSavedBrush.Free;
  FSavedFont.Free;
  if FOwnsHandle then
    npc_free(FHandle);
  inherited Destroy;
end;

procedure TCanvas.Changed;
begin
  if Assigned(FOnChange) then
    FOnChange(Self);
end;

{ Pen, Brush and Font to npgui's canvas, before each drawing }
procedure TCanvas.Sync;
var
  FS, PS, BS: Integer;
begin
  FS := 0;
  if fsBold in FFont.Style then FS := FS or 1;
  if fsItalic in FFont.Style then FS := FS or 2;
  if fsUnderline in FFont.Style then FS := FS or 4;
  if fsStrikeOut in FFont.Style then FS := FS or 8;
  case FPen.Style of
    psDash: PS := 1;
    psDot: PS := 2;
    psDashDot: PS := 3;
    psDashDotDot: PS := 4;
    psClear: PS := 5;
  else
    PS := 0;
  end;
  if FBrush.Style = bsClear then
    BS := 1
  else
    BS := 0;
  npc_state(FHandle, FPen.Color, FPen.Width, PS, FBrush.Color, BS, FFont.Name, FFont.Size, FS, FFont.Color);
  npc_modes(FHandle, Ord(FPen.Mode), FCopyMode);
end;

procedure TCanvas.SetFont(Value: TFont);
begin
  FFont.Assign(Value);
end;

procedure TCanvas.SetPen(Value: TPen);
begin
  FPen.Assign(Value);
end;

procedure TCanvas.SetBrush(Value: TBrush);
begin
  FBrush.Assign(Value);
end;

procedure TCanvas.MoveTo(X, Y: Integer);
begin
  FPenPos := Point(X, Y);
end;

procedure TCanvas.LineTo(X, Y: Integer);
begin
  Sync;
  npc_line(FHandle, FPenPos.X, FPenPos.Y, X, Y);
  FPenPos := Point(X, Y);
  Changed;
end;

procedure TCanvas.Rectangle(X1, Y1, X2, Y2: Integer);
begin
  Sync;
  npc_shape(FHandle, 0, X1, Y1, X2, Y2, 0, 0, 1, 1);
  Changed;
end;

procedure TCanvas.Rectangle(const R: TRect);
begin
  Rectangle(R.Left, R.Top, R.Right, R.Bottom);
end;

procedure TCanvas.Ellipse(X1, Y1, X2, Y2: Integer);
begin
  Sync;
  npc_shape(FHandle, 1, X1, Y1, X2, Y2, 0, 0, 1, 1);
  Changed;
end;

procedure TCanvas.Ellipse(const R: TRect);
begin
  Ellipse(R.Left, R.Top, R.Right, R.Bottom);
end;

procedure TCanvas.RoundRect(X1, Y1, X2, Y2, X3, Y3: Integer);
begin
  Sync;
  npc_shape(FHandle, 2, X1, Y1, X2, Y2, X3, Y3, 1, 1);
  Changed;
end;

procedure TCanvas.FillRect(const R: TRect);
begin
  Sync;
  npc_shape(FHandle, 0, R.Left, R.Top, R.Right, R.Bottom, 0, 0, 1, 0);
  Changed;
end;

{ a frame of Brush's colour, one pixel wide }
procedure TCanvas.FrameRect(const R: TRect);
var
  P: TPen;
begin
  P := TPen.Create;
  try
    P.Assign(FPen);
    FPen.Color := FBrush.Color;
    FPen.Width := 1;
    FPen.Style := psSolid;
    Sync;
    npc_shape(FHandle, 0, R.Left, R.Top, R.Right, R.Bottom, 0, 0, 0, 1);
    FPen.Assign(P);
  finally
    P.Free;
  end;
  Changed;
end;

procedure TCanvas.Polygon(const Points: array of TPoint);
begin
  if Length(Points) = 0 then
    Exit;
  Sync;
  npc_poly(FHandle, @Points[0], Length(Points), 1);
  Changed;
end;

procedure TCanvas.Polyline(const Points: array of TPoint);
begin
  if Length(Points) = 0 then
    Exit;
  Sync;
  npc_poly(FHandle, @Points[0], Length(Points), 0);
  FPenPos := Points[High(Points)];
  Changed;
end;

procedure TCanvas.Arc(X1, Y1, X2, Y2, X3, Y3, X4, Y4: Integer);
begin
  Sync;
  npc_arc(FHandle, 0, X1, Y1, X2, Y2, X3, Y3, X4, Y4);
  Changed;
end;

procedure TCanvas.Pie(X1, Y1, X2, Y2, X3, Y3, X4, Y4: Integer);
begin
  Sync;
  npc_arc(FHandle, 1, X1, Y1, X2, Y2, X3, Y3, X4, Y4);
  Changed;
end;

procedure TCanvas.Chord(X1, Y1, X2, Y2, X3, Y3, X4, Y4: Integer);
begin
  Sync;
  npc_arc(FHandle, 2, X1, Y1, X2, Y2, X3, Y3, X4, Y4);
  Changed;
end;

procedure TCanvas.TextOut(X, Y: Integer; const Text: string);
var
  W, H: Integer;
begin
  Sync;
  npc_text(FHandle, X, Y, Text);
  npc_extent(FHandle, Text, W, H);
  FPenPos := Point(X + W, Y);
  Changed;
end;

{ the text in R only as far as it fits: what is drawn of it is clipped by R's width }
procedure TCanvas.TextRect(const R: TRect; X, Y: Integer; const Text: string);
var
  S: string;
begin
  if FBrush.Style <> bsClear then
    FillRect(R);
  S := Text;
  while (Length(S) > 0) and (X + TextWidth(S) > R.Right) do
    SetLength(S, Length(S) - 1);
  Sync;
  npc_text(FHandle, X, Y, S);
  Changed;
end;

function TCanvas.TextExtent(const Text: string): TSize;
var
  W, H: Integer;
begin
  Sync;
  npc_extent(FHandle, Text, W, H);
  Result.cx := W;
  Result.cy := H;
end;

function TCanvas.TextWidth(const Text: string): Integer;
begin
  Result := TextExtent(Text).cx;
end;

function TCanvas.TextHeight(const Text: string): Integer;
begin
  Result := TextExtent(Text).cy;
end;

procedure TCanvas.Draw(X, Y: Integer; Graphic: TGraphic);
begin
  if (Graphic is TBitmap) and not Graphic.Empty then
  begin
    Sync;
    npc_draw(FHandle, X, Y, 0, 0, TBitmap(Graphic).Canvas.Handle);
    Changed;
  end
  else if (Graphic <> nil) and not (Graphic is TBitmap) and not Graphic.Empty then
    Graphic.Draw(Self, Rect(X, Y, X + Graphic.Width, Y + Graphic.Height));
end;

procedure TCanvas.StretchDraw(const R: TRect; Graphic: TGraphic);
begin
  if (Graphic is TBitmap) and not Graphic.Empty and (R.Right > R.Left) and (R.Bottom > R.Top) then
  begin
    Sync;
    npc_draw(FHandle, R.Left, R.Top, R.Right - R.Left, R.Bottom - R.Top, TBitmap(Graphic).Canvas.Handle);
    Changed;
  end
  else if (Graphic <> nil) and not (Graphic is TBitmap) and not Graphic.Empty then
    Graphic.Draw(Self, R);
end;

function TCanvas.GetPixel(X, Y: Integer): TColor;
begin
  Result := npc_pixel(FHandle, X, Y);
end;

procedure TCanvas.SetPixel(X, Y: Integer; Value: TColor);
begin
  npc_set_pixel(FHandle, X, Y, Value);
  Changed;
end;

procedure TCanvas.CopyRect(const Dest: TRect; Canvas: TCanvas; const Source: TRect);
begin
  if Canvas = nil then
    Exit;
  Sync;
  npc_copy(FHandle, Dest.Left, Dest.Top, Dest.Right, Dest.Bottom, Canvas.Handle, Source.Left, Source.Top, Source.Right, Source.Bottom);
  Changed;
end;

procedure TCanvas.Lock;
begin
end;

procedure TCanvas.Unlock;
begin
end;

procedure TCanvas.Refresh;
begin
end;

procedure TCanvas.NPSave;
begin
  if FSavedPen = nil then
  begin
    FSavedPen := TPen.Create;
    FSavedBrush := TBrush.Create;
    FSavedFont := TFont.Create;
  end;
  FSavedPen.Assign(FPen);
  FSavedBrush.Assign(FBrush);
  FSavedFont.Assign(FFont);
  FSavedPos := FPenPos;
  FSavedCopyMode := FCopyMode;
end;

procedure TCanvas.NPRestore;
begin
  if FSavedPen = nil then
    Exit;
  FPen.Assign(FSavedPen);
  FBrush.Assign(FSavedBrush);
  FFont.Assign(FSavedFont);
  FPenPos := FSavedPos;
  FCopyMode := FSavedCopyMode;
end;

procedure TCanvas.NPSetClip(const R: TRect; On: Boolean);
begin
  FClip := R;
  FHasClip := On;
end;

function TCanvas.GetClipRect: TRect;
begin
  if FHasClip then
  begin
    Result := FClip;
    Exit;
  end;
  Result := Rect(0, 0, npc_width(FHandle), npc_height(FHandle));
end;

{ TGraphic }

function TGraphic.GetEmpty: Boolean;
begin
  Result := (Width = 0) or (Height = 0);
end;

{ a resource's bytes at the stream's end; False: there is none }
function AddResource(Stream: TMemoryStream; Instance: THandle; Name, ResType: PChar; Skip: Integer = 0): Boolean;
var
  H: THandle;
  N: Integer;
begin
  H := FindResource(Instance, Name, ResType);
  Result := H <> 0;
  if not Result then
    Exit;
  N := Integer(SizeofResource(Instance, H)) - Skip;
  if N > 0 then
    Stream.WriteBuffer(PByte(LockResource(LoadResource(Instance, H)))[Skip], N);
end;

{ a number in a file, a PC's order of bytes }
function FileNumber(P: PByte; Bytes: Integer): Integer;
var
  I: Integer;
begin
  Result := 0;
  for I := Bytes - 1 downto 0 do
    Result := Result shl 8 or P[I];
end;

procedure PutNumber(Stream: TStream; Value, Bytes: Integer);
begin
  while Bytes > 0 do
  begin
    Stream.WriteByte(Byte(Value and 255));
    Value := Value shr 8;
    Dec(Bytes);
  end;
end;

{ a picture of the program's as the file it was; Want RT_GROUP_ICON, RT_GROUP_CURSOR: that kind first }
function ResourceFile(Instance: THandle; Name, Want: PChar; const Shown: string): TMemoryStream;
var
  Head, Dest: TMemoryStream;
  P, E: PByte;
  N, I, At, Colors, Size: Integer;
  Cursor: Boolean;
  Part: THandle;

  function Group(Kind: PChar): Boolean;
  begin
    Result := AddResource(Head, Instance, Name, Kind);
    if not Result then
      Exit;
    Cursor := Kind = RT_GROUP_CURSOR;
    P := Head.Memory;
    N := FileNumber(@P[4], 2);
    Head.SaveToStream(Dest);
    Dest.Size := 6;
    Dest.Position := 6;
    At := 6 + 16 * N;
    for I := 0 to N - 1 do
    begin
      E := @P[6 + 14 * I];
      Size := FileNumber(@E[8], 4);
      if Cursor then
      begin
        Part := FindResource(Instance, PChar(PtrUInt(FileNumber(@E[12], 2))), RT_CURSOR);
        PutNumber(Dest, E[0], 1);
        PutNumber(Dest, FileNumber(@E[2], 2) div 2, 1);
        PutNumber(Dest, 0, 2);
        if Part <> 0 then
          Dest.WriteBuffer(PByte(LockResource(LoadResource(Instance, Part)))^, 4)
        else
          PutNumber(Dest, 0, 4);
        Dec(Size, 4);
      end
      else
        Dest.WriteBuffer(E^, 8);
      PutNumber(Dest, Size, 4);
      PutNumber(Dest, At, 4);
      Inc(At, Size);
    end;
    for I := 0 to N - 1 do
    begin
      E := @P[6 + 14 * I];
      if Cursor then
        AddResource(Dest, Instance, PChar(PtrUInt(FileNumber(@E[12], 2))), RT_CURSOR, 4)
      else
        AddResource(Dest, Instance, PChar(PtrUInt(FileNumber(@E[12], 2))), RT_ICON);
    end;
  end;

  function Bits: Boolean;
  begin
    Result := AddResource(Head, Instance, Name, RT_BITMAP) and (Head.Size > 16);
    if not Result then
      Exit;
    P := Head.Memory;
    Size := FileNumber(P, 4);
    if Size = 12 then
    begin
      N := FileNumber(@P[10], 2);
      Colors := 0;
      if N <= 8 then
        Colors := (1 shl N) * 3;
    end
    else
    begin
      N := FileNumber(@P[14], 2);
      Colors := FileNumber(@P[32], 4);
      if (Colors = 0) and (N <= 8) then
        Colors := 1 shl N;
      Colors := Colors * 4;
      if (Size = 40) and (FileNumber(@P[16], 4) = 3) then
        Inc(Colors, 12);
    end;
    PutNumber(Dest, Ord('B') + Ord('M') shl 8, 2);
    PutNumber(Dest, 14 + Head.Size, 4);
    PutNumber(Dest, 0, 4);
    PutNumber(Dest, 14 + Size + Colors, 4);
    Head.SaveToStream(Dest);
  end;

begin
  Result := TMemoryStream.Create;
  Dest := Result;
  Head := TMemoryStream.Create;
  try
    if not (((Want <> nil) and Group(Want)) or Bits or AddResource(Result, Instance, Name, RT_RCDATA) or
      ((Want = nil) and Group(RT_GROUP_ICON))) then
    begin
      Result.Free;
      Result := nil;
    end
    else
      Result.Position := 0;
  finally
    Head.Free;
  end;
  if Result = nil then
    raise EResNotFound.CreateFmt('Resource %s not found', [Shown]);
end;

procedure LoadResourceTo(Graphic: TGraphic; Instance: THandle; Name: PChar; const Shown: string);
var
  F: TMemoryStream;
  Want: PChar;
begin
  Want := nil;
  if Graphic is TIcon then
    Want := RT_GROUP_ICON
  else if Graphic is TCursorImage then
    Want := RT_GROUP_CURSOR;
  F := ResourceFile(Instance, Name, Want, Shown);
  try
    Graphic.LoadFromStream(F);
  finally
    F.Free;
  end;
end;

constructor TGraphic.Create;
begin
  inherited Create;
end;

procedure TGraphic.Draw(ACanvas: TCanvas; const Rect: TRect);
begin
end;

procedure TGraphic.Changed(Sender: TObject);
begin
  if Assigned(FOnChange) then
    FOnChange(Self);
end;

class function TGraphic.CanLoadFromStream(Stream: TStream): Boolean;
begin
  Result := False;
end;

procedure TGraphic.LoadFromResourceName(Instance: THandle; const ResName: string);
begin
  LoadResourceTo(Self, Instance, PChar(ResName), ResName);
end;

procedure TGraphic.LoadFromResourceID(Instance: THandle; ResID: Integer);
begin
  LoadResourceTo(Self, Instance, PChar(PtrUInt(ResID and $FFFF)), '#' + IntToStr(ResID and $FFFF));
end;

{ TBitmap }

constructor TBitmap.Create;
begin
  inherited Create;
  FCanvas := TCanvas.Create;
  FCanvas.OnChange := CanvasChanged;
  FPixelFormat := pf32bit;
end;

destructor TBitmap.Destroy;
begin
  FCanvas.Free;
  inherited Destroy;
end;

procedure TBitmap.CanvasChanged(Sender: TObject);
begin
  Changed(Self);
end;

procedure TBitmap.Draw(ACanvas: TCanvas; const Rect: TRect);
begin
  ACanvas.StretchDraw(Rect, Self);
end;

function TBitmap.GetWidth: Integer;
begin
  Result := npc_width(FCanvas.Handle);
end;

function TBitmap.GetHeight: Integer;
begin
  Result := npc_height(FCanvas.Handle);
end;

procedure TBitmap.SetWidth(Value: Integer);
begin
  SetSize(Value, Height);
end;

procedure TBitmap.SetHeight(Value: Integer);
begin
  SetSize(Width, Value);
end;

procedure TBitmap.SetSize(AWidth, AHeight: Integer);
begin
  npc_size(FCanvas.Handle, AWidth, AHeight);
  CanvasChanged(Self);
end;

procedure TBitmap.Assign(Source: TPersistent);
begin
  if Source is TBitmap then
  begin
    npc_assign(FCanvas.Handle, TBitmap(Source).Canvas.Handle);
    CanvasChanged(Self);
  end
  else if Source = nil then
    SetSize(0, 0)
  else
    inherited Assign(Source);
end;

procedure TBitmap.LoadFromFile(const FileName: string);
begin
  if npc_load(FCanvas.Handle, FileName) = 0 then
    raise EInvalidGraphic.CreateFmt('Cannot load the picture %s', [FileName]);
  CanvasChanged(Self);
end;

procedure TBitmap.LoadFromStream(Stream: TStream);
var
  Data: array of Byte;
  N: Integer;
begin
  N := Stream.Size - Stream.Position;
  SetLength(Data, N + 1);
  if N > 0 then
    Stream.ReadBuffer(Data[0], N);
  if npc_load_memory(FCanvas.Handle, @Data[0], N) = 0 then
    raise EInvalidGraphic.Create('Bitmap image is not valid');
  CanvasChanged(Self);
end;

{ 24 bits a pixel, the rows from the bottom }
procedure TBitmap.SaveToStream(Stream: TStream);
var
  Row: array of Byte;
  Head: array[0..53] of Byte;
  X, Y, W, H, Size: Integer;
  C: TColor;

  procedure Put(At, Value: Integer);
  begin
    Head[At] := Value and 255;
    Head[At + 1] := (Value shr 8) and 255;
    Head[At + 2] := (Value shr 16) and 255;
    Head[At + 3] := (Value shr 24) and 255;
  end;

begin
  W := Width;
  H := Height;
  Size := (W * 3 + 3) and not 3;
  FillChar(Head, SizeOf(Head), 0);
  Head[0] := Ord('B');
  Head[1] := Ord('M');
  Put(2, 54 + Size * H);
  Put(10, 54);
  Put(14, 40);
  Put(18, W);
  Put(22, H);
  Head[26] := 1;
  Head[28] := 24;
  Put(34, Size * H);
  Stream.WriteBuffer(Head, SizeOf(Head));
  SetLength(Row, Size + 1);
  for Y := H - 1 downto 0 do
  begin
    for X := 0 to W - 1 do
    begin
      C := FCanvas.Pixels[X, Y];
      Row[X * 3] := (C shr 16) and 255;
      Row[X * 3 + 1] := (C shr 8) and 255;
      Row[X * 3 + 2] := C and 255;
    end;
    if Size > 0 then
      Stream.WriteBuffer(Row[0], Size);
  end;
end;

procedure TBitmap.SaveToFile(const FileName: string);
begin
  if npc_save(FCanvas.Handle, FileName) = 0 then
    raise EInvalidGraphic.CreateFmt('Cannot save the picture %s', [FileName]);
end;

{ TIcon }

procedure TIcon.SaveToFile(const FileName: string);
begin
  raise EInvalidGraphic.Create('gxPascal writes no icon files');
end;

procedure TIcon.SaveToStream(Stream: TStream);
begin
  raise EInvalidGraphic.Create('gxPascal writes no icon files');
end;

{ TCursorImage }

function npg_cursor_new(Canvas: Pointer; HotX, HotY: Integer): Pointer; external;
procedure npg_cursor_free(Shape: Pointer); external;
function ax_decode_hot_spot(Data: Pointer; Size: Integer; var X, Y: Integer): Integer; cdecl; external;

destructor TCursorImage.Destroy;
begin
  if FHandle <> nil then
    npg_cursor_free(FHandle);
  inherited Destroy;
end;

procedure TCursorImage.Assign(Source: TPersistent);
begin
  inherited Assign(Source);
  if Source is TCursorImage then
    HotSpot := TCursorImage(Source).HotSpot
  else
    HotSpot := Point(0, 0);
end;

procedure TCursorImage.LoadFromFile(const FileName: string);
var
  S: TFileStream;
begin
  S := TFileStream.Create(FileName, fmOpenRead or fmShareDenyWrite);
  try
    LoadFromStream(S);
  finally
    S.Free;
  end;
end;

procedure TCursorImage.LoadFromStream(Stream: TStream);
var
  Data: array of Byte;
  At: Int64;
  N: Integer;
  P: TPoint;
begin
  At := Stream.Position;
  N := Stream.Size - At;
  SetLength(Data, N + 1);
  if N > 0 then
    Stream.ReadBuffer(Data[0], N);
  Stream.Position := At;
  inherited LoadFromStream(Stream);
  P := Point(0, 0);
  ax_decode_hot_spot(@Data[0], N, P.X, P.Y);
  HotSpot := P;
end;

procedure TCursorImage.SetHotSpot(const Value: TPoint);
begin
  FHotSpot := Value;
  if FHandle <> nil then
    npg_cursor_free(FHandle);
  FHandle := nil;
end;

function TCursorImage.GetHandle: THandle;
begin
  if (FHandle = nil) and (Width > 0) and (Height > 0) then
    FHandle := npg_cursor_new(Canvas.Handle, FHotSpot.X, FHotSpot.Y);
  Result := THandle(FHandle);
end;

function TCursorImage.ReleaseHandle: THandle;
begin
  Result := GetHandle;
  FHandle := nil;
end;

{ a form file's Icon.Data, a piece at a time, in hexadecimal digits }
var
  IconData: string;

procedure NPPictureData(Picture: TPicture; const Hex: string; Last: Boolean);
var
  S: TMemoryStream;
  I: Integer;
  B: Byte;
begin
  IconData := IconData + Hex;
  if not Last then
    Exit;
  S := TMemoryStream.Create;
  try
    { after the class's name }
    for I := StrToInt('$' + Copy(IconData, 1, 2)) + 2 to Length(IconData) div 2 do
    begin
      B := StrToInt('$' + Copy(IconData, 2 * I - 1, 2));
      S.WriteBuffer(B, 1);
    end;
    IconData := '';
    S.Position := 0;
    Picture.LoadFromStream(S);
  finally
    S.Free;
  end;
end;

procedure NPIconData(Icon: TIcon; const Hex: string; Last: Boolean);
var
  S: TMemoryStream;
  I: Integer;
  B: Byte;
begin
  IconData := IconData + Hex;
  if not Last then
    Exit;
  S := TMemoryStream.Create;
  try
    for I := 1 to Length(IconData) div 2 do
    begin
      B := StrToInt('$' + Copy(IconData, 2 * I - 1, 2));
      S.WriteBuffer(B, 1);
    end;
    IconData := '';
    S.Position := 0;
    if S.Size > 0 then
      Icon.LoadFromStream(S);
  finally
    S.Free;
  end;
end;

{ TPicture }

procedure TPicture.LoadFromResourceName(Instance: THandle; const ResName: string);
var
  F: TMemoryStream;
begin
  F := ResourceFile(Instance, PChar(ResName), nil, ResName);
  try
    LoadFromStream(F);
  finally
    F.Free;
  end;
end;

procedure TPicture.LoadFromResourceID(Instance: THandle; ResID: Integer);
var
  F: TMemoryStream;
begin
  F := ResourceFile(Instance, PChar(PtrUInt(ResID and $FFFF)), nil, '#' + IntToStr(ResID and $FFFF));
  try
    LoadFromStream(F);
  finally
    F.Free;
  end;
end;

type
  TFileFormat = record
    Extension, Description: string;
    GraphicClass: TGraphicClass;
  end;

var
  Formats: array of TFileFormat;

class procedure TPicture.RegisterFileFormat(const AExtension, ADescription: string; AGraphicClass: TGraphicClass);
var
  N: Integer;
begin
  N := Length(Formats);
  SetLength(Formats, N + 1);
  Formats[N].Extension := LowerCase(AExtension);
  Formats[N].Description := ADescription;
  Formats[N].GraphicClass := AGraphicClass;
end;

class procedure TPicture.UnregisterGraphicClass(AClass: TGraphicClass);
var
  I, N: Integer;
begin
  N := 0;
  for I := 0 to High(Formats) do
    if Formats[I].GraphicClass <> AClass then
    begin
      Formats[N] := Formats[I];
      Inc(N);
    end;
  SetLength(Formats, N);
end;

{ the class of an extension, without its dot; nil: none }
function ClassOfExtension(Ext: string): TGraphicClass;
var
  I: Integer;
begin
  Result := nil;
  Ext := LowerCase(Ext);
  for I := High(Formats) downto 0 do
    if Formats[I].Extension = Ext then
      Exit(Formats[I].GraphicClass);
end;

function ClassOfStream(Stream: TStream): TGraphicClass;
var
  I: Integer;
begin
  Result := nil;
  for I := High(Formats) downto 0 do
    if Formats[I].GraphicClass.CanLoadFromStream(Stream) then
      Exit(Formats[I].GraphicClass);
end;

{ a graphic of a class that is registered, or that comes from one }
function Registered(Graphic: TObject): Boolean;
var
  I: Integer;
begin
  Result := True;
  for I := High(Formats) downto 0 do
    if Graphic is Formats[I].GraphicClass then
      Exit;
  Result := False;
end;

constructor TPicture.Create;
begin
  inherited Create;
  FBitmap := TBitmap.Create;
  FBitmap.OnChange := BitmapChanged;
end;

destructor TPicture.Destroy;
begin
  Forget;
  FBitmap.Free;
  inherited Destroy;
end;

{ the picture is its bitmap from now on }
procedure TPicture.Forget;
var
  G: TGraphic;
begin
  G := FGraphic;
  FGraphic := nil;
  if G <> nil then
  begin
    G.OnChange := nil;
    G.Free;
  end;
end;

{ Value, which is the picture's own from now on }
procedure TPicture.Keep(Value: TGraphic);
begin
  Forget;
  FGraphic := Value;
  Value.OnChange := GraphicChanged;
  GraphicChanged(Value);
end;

procedure TPicture.GraphicChanged(Sender: TObject);
begin
  FCopying := True;
  try
    if FGraphic is TBitmap then
      npc_assign(FBitmap.Canvas.Handle, TBitmap(FGraphic).Canvas.Handle)
    else if FGraphic.Empty then
      FBitmap.SetSize(0, 0)
    else
    begin
      FBitmap.SetSize(0, 0);
      FBitmap.SetSize(FGraphic.Width, FGraphic.Height);
      FGraphic.Draw(FBitmap.Canvas, Rect(0, 0, FGraphic.Width, FGraphic.Height));
    end;
  finally
    FCopying := False;
  end;
  if Assigned(FOnChange) then
    FOnChange(Self);
end;

procedure TPicture.BitmapChanged(Sender: TObject);
begin
  if FCopying then
    Exit;
  Forget;
  if Assigned(FOnChange) then
    FOnChange(Self);
end;

function TPicture.GetWidth: Integer;
begin
  Result := FBitmap.Width;
end;

function TPicture.GetHeight: Integer;
begin
  Result := FBitmap.Height;
end;

function TPicture.GetGraphic: TGraphic;
begin
  if FGraphic <> nil then
    Result := FGraphic
  else if FBitmap.Empty then
    Result := nil
  else
    Result := FBitmap;
end;

procedure TPicture.SetGraphic(Value: TGraphic);
var
  G: TGraphic;
begin
  if (Value <> nil) and ((Value = FGraphic) or (Value = FBitmap)) then
    Exit;
  if (Value <> nil) and Registered(Value) then
  begin
    G := TGraphicClass(Value.ClassType).Create;
    try
      G.Assign(Value);
    except
      G.Free;
      raise;
    end;
    Keep(G);
  end
  else if (Value is TBitmap) or (Value = nil) then
    FBitmap.Assign(Value);
end;

procedure TPicture.SetBitmap(Value: TBitmap);
begin
  FBitmap.Assign(Value);
end;

procedure TPicture.Assign(Source: TPersistent);
begin
  if Source is TPicture then
  begin
    if Source <> Self then
      SetGraphic(TPicture(Source).Graphic);
  end
  else if (Source is TBitmap) or (Source = nil) or Registered(Source) then
    SetGraphic(TGraphic(Source))
  else
    inherited Assign(Source);
end;

procedure TPicture.LoadAs(AClass: TGraphicClass; Stream: TStream);
var
  G: TGraphic;
begin
  G := AClass.Create;
  try
    G.LoadFromStream(Stream);
  except
    G.Free;
    raise;
  end;
  Keep(G);
end;

procedure TPicture.LoadFromFile(const FileName: string);
var
  C: TGraphicClass;
  G: TGraphic;
begin
  C := ClassOfExtension(Copy(ExtractFileExt(FileName), 2, MaxInt));
  if C = nil then
  begin
    FBitmap.LoadFromFile(FileName);
    Exit;
  end;
  G := C.Create;
  try
    G.LoadFromFile(FileName);
  except
    G.Free;
    raise;
  end;
  Keep(G);
end;

procedure TPicture.LoadFromStream(Stream: TStream);
var
  C: TGraphicClass;
begin
  C := ClassOfStream(Stream);
  if C <> nil then
    LoadAs(C, Stream)
  else
    FBitmap.LoadFromStream(Stream);
end;

procedure TPicture.SaveToStream(Stream: TStream);
begin
  if FGraphic <> nil then
    FGraphic.SaveToStream(Stream)
  else
    FBitmap.SaveToStream(Stream);
end;

procedure TPicture.SaveToFile(const FileName: string);
begin
  if FGraphic <> nil then
    FGraphic.SaveToFile(FileName)
  else
    FBitmap.SaveToFile(FileName);
end;

end.
