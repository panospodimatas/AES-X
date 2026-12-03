{
  AESBuilder
  Graph: Turbo Pascal's and Free Pascal's Graph unit (the Borland Graphics Interface),
  on libbgi (src/bgi: the drawing GemX's BGI's; C's <graphics.h> is the same library).

  InitGraph opens a window of its own -- VGA's 640 by 480 in 16 colours for Detect, or
  the mode asked for: VGA, EGA, CGA, MCGA, IBM8514, HercMono, and Free Pascal's D1bit..D8bit
  with m320x200..m2048x1536 -- which shows the picture as it is drawn. While it is open, Crt's
  ReadKey and KeyPressed, Keyboard's and Mouse's take its keys and its mouse (in pixels);
  Write and WriteLn still go to the console. Its close box ends the program (Halt). The
  fonts are built in (DefaultFont 8 by 8, the stroked ones Hershey's): no .BGI or .CHR
  files. The types are Free Pascal's: PaletteType holds colours (RGBRec, 0..255 each), as
  SetRGBPalette takes them; SetPalette(N, Color) takes the default palette's colour Color
  (0..15), or the EGA's 16..63.
}
unit Graph;

{$MODE FPC}

interface

const
  { drivers }
  CurrentDriver = -128;
  Detect = 0;
  CGA = 1;
  MCGA = 2;
  EGA = 3;
  EGA64 = 4;
  EGAMono = 5;
  IBM8514 = 6;
  HercMono = 7;
  ATT400 = 8;
  VGA = 9;
  PC3270 = 10;
  D1bit = 11;
  D2bit = 12;
  D4bit = 13;
  D6bit = 14;
  D8bit = 15;
  D12bit = 16;
  D15bit = 17;
  D16bit = 18;
  D24bit = 19;
  D32bit = 20;
  D64bit = 21;
  lowNewDriver = 11;
  highNewDriver = 21;

  { modes }
  CGAC0 = 0; CGAC1 = 1; CGAC2 = 2; CGAC3 = 3; CGAHi = 4;
  MCGAC0 = 0; MCGAC1 = 1; MCGAC2 = 2; MCGAC3 = 3; MCGAMed = 4; MCGAHi = 5;
  EGALo = 0; EGAHi = 1; EGA64Lo = 0; EGA64Hi = 1; EGAMonoHi = 0;
  HercMonoHi = 0;
  ATT400C0 = 0; ATT400C1 = 1; ATT400C2 = 2; ATT400C3 = 3; ATT400Med = 4; ATT400Hi = 5;
  VGALo = 0; VGAMed = 1; VGAHi = 2;
  PC3270Hi = 0;
  IBM8514LO = 0; IBM8514HI = 1;
  detectMode = 30000;
  m320x200 = 30001;
  m320x256 = 30002;
  m320x400 = 30003;
  m512x384 = 30004;
  m640x200 = 30005;
  m640x256 = 30006;
  m640x350 = 30007;
  m640x400 = 30008;
  m640x480 = 30009;
  m800x600 = 30010;
  m832x624 = 30011;
  m1024x768 = 30012;
  m1280x1024 = 30013;
  m1600x1200 = 30014;
  m2048x1536 = 30015;
  lowNewMode = 30001;
  highNewMode = 30015;

  { errors }
  grOk = 0;
  grNoInitGraph = -1;
  grNotDetected = -2;
  grFileNotFound = -3;
  grInvalidDriver = -4;
  grNoLoadMem = -5;
  grNoScanMem = -6;
  grNoFloodMem = -7;
  grFontNotFound = -8;
  grNoFontMem = -9;
  grInvalidMode = -10;
  grError = -11;
  grIOerror = -12;
  grInvalidFont = -13;
  grInvalidFontNum = -14;
  grInvalidVersion = -18;

  { colours }
  Black = 0;
  Blue = 1;
  Green = 2;
  Cyan = 3;
  Red = 4;
  Magenta = 5;
  Brown = 6;
  LightGray = 7;
  DarkGray = 8;
  LightBlue = 9;
  LightGreen = 10;
  LightCyan = 11;
  LightRed = 12;
  LightMagenta = 13;
  Yellow = 14;
  White = 15;
  EGABlack = 0; EGABlue = 1; EGAGreen = 2; EGACyan = 3; EGARed = 4; EGAMagenta = 5;
  EGABrown = 20; EGALightgray = 7; EGADarkgray = 56; EGALightblue = 57; EGALightgreen = 58;
  EGALightcyan = 59; EGALightred = 60; EGALightmagenta = 61; EGAYellow = 62; EGAWhite = 63;
  MaxColors = 255;

  { lines }
  SolidLn = 0;
  DottedLn = 1;
  CenterLn = 2;
  DashedLn = 3;
  UserBitLn = 4;
  NormWidth = 1;
  ThickWidth = 3;

  { fills }
  EmptyFill = 0;
  SolidFill = 1;
  LineFill = 2;
  LtSlashFill = 3;
  SlashFill = 4;
  BkSlashFill = 5;
  LtBkSlashFill = 6;
  HatchFill = 7;
  XHatchFill = 8;
  InterleaveFill = 9;
  WideDotFill = 10;
  CloseDotFill = 11;
  UserFill = 12;

  { PutImage and SetWriteMode }
  NormalPut = 0;
  CopyPut = 0;
  XORPut = 1;
  OrPut = 2;
  AndPut = 3;
  NotPut = 4;

  { text }
  DefaultFont = 0;
  TriplexFont = 1;
  SmallFont = 2;
  SansSerifFont = 3;
  GothicFont = 4;
  ScriptFont = 5;
  SimpleFont = 6;
  TSCRFont = 7;
  LCOMFont = 8;
  EuroFont = 9;
  BoldFont = 10;
  HorizDir = 0;
  VertDir = 1;
  UserCharSize = 0;
  LeftText = 0;
  CenterText = 1;
  RightText = 2;
  BottomText = 0;
  TopText = 2;

  ClipOn = True;
  ClipOff = False;
  TopOn = True;
  TopOff = False;

type
  PointType = record
    X, Y: SmallInt;
  end;
  PPointType = ^PointType;

  ViewPortType = record
    X1, Y1, X2, Y2: SmallInt;
    Clip: Boolean;
  end;

  LineSettingsType = record
    LineStyle: Word;
    Pattern: Word;
    Thickness: Word;
  end;

  TextSettingsType = record
    Font: Word;
    Direction: Word;
    CharSize: Word;
    Horiz: Word;
    Vert: Word;
  end;

  FillSettingsType = record
    Pattern: Word;
    Color: Word;
  end;

  FillPatternType = array[1..8] of Byte;

  RGBRec = packed record
    Red: SmallInt;
    Green: SmallInt;
    Blue: SmallInt;
  end;

  PaletteType = record
    Size: LongInt;
    Colors: array[0..MaxColors] of RGBRec;
  end;

  ArcCoordsType = record
    X, Y: SmallInt;
    XStart, YStart: SmallInt;
    XEnd, YEnd: SmallInt;
  end;

procedure InitGraph(var GraphDriver, GraphMode: SmallInt; const PathToDriver: String);
procedure InitGraph(var GraphDriver, GraphMode: LongInt; const PathToDriver: String);
procedure DetectGraph(var GraphDriver, GraphMode: SmallInt);
procedure DetectGraph(var GraphDriver, GraphMode: LongInt);
procedure CloseGraph;
function GraphResult: SmallInt;
function GraphErrorMsg(ErrorCode: SmallInt): String;
procedure GraphDefaults;
procedure RestoreCrtMode;
procedure SetGraphMode(Mode: SmallInt);
function GetGraphMode: SmallInt;
function GetMaxMode: SmallInt;
procedure GetModeRange(GraphDriver: SmallInt; var LoMode, HiMode: SmallInt);
procedure GetModeRange(GraphDriver: SmallInt; var LoMode, HiMode: LongInt);
function GetModeName(ModeNumber: SmallInt): String;
function GetDriverName: String;
function InstallUserDriver(Name: String; AutoDetectPtr: Pointer): SmallInt;
function InstallUserFont(const FontFileName: String): SmallInt;
function RegisterBGIDriver(Driver: Pointer): SmallInt;
function RegisterBGIFont(Font: Pointer): SmallInt;
procedure SetGraphBufSize(BufSize: Word);

function GetMaxX: SmallInt;
function GetMaxY: SmallInt;
function GetMaxColor: Word;
function GetX: SmallInt;
function GetY: SmallInt;
procedure GetAspectRatio(var Xasp, Yasp: Word);
procedure SetAspectRatio(Xasp, Yasp: Word);
procedure SetActivePage(Page: Word);
procedure SetVisualPage(Page: Word);
procedure SetWriteMode(WriteMode: SmallInt);

procedure SetColor(Color: Word);
function GetColor: Word;
procedure SetBkColor(ColorNum: Word);
function GetBkColor: Word;
procedure SetPalette(ColorNum: Word; Color: ShortInt);
procedure SetAllPalette(var Palette);
procedure SetRGBPalette(ColorNum, RedValue, GreenValue, BlueValue: SmallInt);
procedure GetRGBPalette(ColorNum: SmallInt; var RedValue, GreenValue, BlueValue: SmallInt);
procedure GetPalette(var Palette: PaletteType);
procedure GetDefaultPalette(var Palette: PaletteType);
function GetPaletteSize: SmallInt;

procedure SetViewPort(X1, Y1, X2, Y2: SmallInt; Clip: Boolean);
procedure GetViewSettings(var ViewPort: ViewPortType);
procedure ClearViewPort;
procedure ClearDevice;

procedure PutPixel(X, Y: SmallInt; Color: Word);
function GetPixel(X, Y: SmallInt): Word;
procedure MoveTo(X, Y: SmallInt);
procedure MoveRel(Dx, Dy: SmallInt);
procedure Line(X1, Y1, X2, Y2: SmallInt);
procedure LineTo(X, Y: SmallInt);
procedure LineRel(Dx, Dy: SmallInt);
procedure HLine(X1, X2, Y: SmallInt);
procedure VLine(X, Y1, Y2: SmallInt);
procedure Rectangle(X1, Y1, X2, Y2: SmallInt);
procedure DrawPoly(NumPoints: Word; var PolyPoints);
procedure SetLineStyle(LineStyle, Pattern, Thickness: Word);
procedure GetLineSettings(var LineInfo: LineSettingsType);

procedure Arc(X, Y: SmallInt; StAngle, EndAngle, Radius: Word);
procedure Circle(X, Y: SmallInt; Radius: Word);
procedure Ellipse(X, Y: SmallInt; StAngle, EndAngle: Word; XRadius, YRadius: Word);
procedure GetArcCoords(var ArcCoords: ArcCoordsType);

procedure SetFillStyle(Pattern: Word; Color: Word);
procedure SetFillPattern(Pattern: FillPatternType; Color: Word);
procedure GetFillPattern(var FillPattern: FillPatternType);
procedure GetFillSettings(var FillInfo: FillSettingsType);
procedure Bar(X1, Y1, X2, Y2: SmallInt);
procedure Bar3D(X1, Y1, X2, Y2: SmallInt; Depth: Word; Top: Boolean);
procedure FillPoly(NumPoints: Word; var PolyPoints);
procedure FillEllipse(X, Y: SmallInt; XRadius, YRadius: Word);
procedure PieSlice(X, Y: SmallInt; StAngle, EndAngle, Radius: Word);
procedure Sector(X, Y: SmallInt; StAngle, EndAngle, XRadius, YRadius: Word);
procedure FloodFill(X, Y: SmallInt; Border: Word);

function ImageSize(X1, Y1, X2, Y2: SmallInt): LongInt;
procedure GetImage(X1, Y1, X2, Y2: SmallInt; var Bitmap);
procedure PutImage(X, Y: SmallInt; var Bitmap; BitBlt: Word);

procedure SetTextStyle(Font, Direction: Word; CharSize: Word);
procedure SetTextJustify(Horiz, Vert: Word);
procedure SetUserCharSize(MultX, DivX, MultY, DivY: Word);
procedure GetTextSettings(var TextInfo: TextSettingsType);
function TextHeight(const TextString: String): Word;
function TextWidth(const TextString: String): Word;
procedure OutText(const TextString: String);
procedure OutTextXY(X, Y: SmallInt; const TextString: String);

implementation

type
  TCView = record
    Left, Top, Right, Bottom, Clip: LongInt;
  end;
  TCLine = record
    LineStyle: LongInt;
    Pattern: LongWord;
    Thickness: LongInt;
  end;
  TCText = record
    Font, Direction, CharSize, Horiz, Vert: LongInt;
  end;
  TCFill = record
    Pattern, Color: LongInt;
  end;
  TCArc = record
    X, Y, XStart, YStart, XEnd, YEnd: LongInt;
  end;
  TRGBs = array[0..255] of LongWord;

procedure bgi_initgraph(var Driver, Mode: LongInt; Path: PChar); external name 'bgi_initgraph';
procedure bgi_detectgraph(var Driver, Mode: LongInt); external name 'bgi_detectgraph';
procedure bgi_closegraph; external name 'bgi_closegraph';
function bgi_graphresult: LongInt; external name 'bgi_graphresult';
function bgi_grapherrormsg(E: LongInt): PChar; external name 'bgi_grapherrormsg';
procedure bgi_graphdefaults; external name 'bgi_graphdefaults';
procedure bgi_restorecrtmode; external name 'bgi_restorecrtmode';
procedure bgi_setgraphmode(Mode: LongInt); external name 'bgi_setgraphmode';
function bgi_getgraphmode: LongInt; external name 'bgi_getgraphmode';
function bgi_getmaxmode: LongInt; external name 'bgi_getmaxmode';
procedure bgi_getmoderange(Driver: LongInt; var Lo, Hi: LongInt); external name 'bgi_getmoderange';
function bgi_getmodename(Mode: LongInt): PChar; external name 'bgi_getmodename';
function bgi_getdrivername: PChar; external name 'bgi_getdrivername';
function bgi_getmaxx: LongInt; external name 'bgi_getmaxx';
function bgi_getmaxy: LongInt; external name 'bgi_getmaxy';
function bgi_getmaxcolor: LongInt; external name 'bgi_getmaxcolor';
function bgi_getx: LongInt; external name 'bgi_getx';
function bgi_gety: LongInt; external name 'bgi_gety';
procedure bgi_getaspectratio(var X, Y: LongInt); external name 'bgi_getaspectratio';
procedure bgi_setaspectratio(X, Y: LongInt); external name 'bgi_setaspectratio';
procedure bgi_setactivepage(Page: LongInt); external name 'bgi_setactivepage';
procedure bgi_setvisualpage(Page: LongInt); external name 'bgi_setvisualpage';
procedure bgi_setwritemode(Mode: LongInt); external name 'bgi_setwritemode';
procedure bgi_setcolor(C: LongInt); external name 'bgi_setcolor';
function bgi_getcolor: LongInt; external name 'bgi_getcolor';
procedure bgi_setbkcolor(C: LongInt); external name 'bgi_setbkcolor';
function bgi_getbkcolor: LongInt; external name 'bgi_getbkcolor';
procedure bgi_setpalette(I, C: LongInt); external name 'bgi_setpalette';
procedure bgi_setrgbpalette(I, R, G, B: LongInt); external name 'bgi_setrgbpalette';
procedure bgi_getrgbpalette(I: LongInt; var R, G, B: LongInt); external name 'bgi_getrgbpalette';
procedure bgi_getdefaultrgb(var Pal: TRGBs); external name 'bgi_getdefaultrgb';
function bgi_getpalettesize: LongInt; external name 'bgi_getpalettesize';
procedure bgi_setviewport(L, T, R, B, Clip: LongInt); external name 'bgi_setviewport';
procedure bgi_getviewsettings(var V: TCView); external name 'bgi_getviewsettings';
procedure bgi_clearviewport; external name 'bgi_clearviewport';
procedure bgi_cleardevice; external name 'bgi_cleardevice';
procedure bgi_putpixel(X, Y, C: LongInt); external name 'bgi_putpixel';
function bgi_getpixel(X, Y: LongInt): LongWord; external name 'bgi_getpixel';
procedure bgi_moveto(X, Y: LongInt); external name 'bgi_moveto';
procedure bgi_moverel(X, Y: LongInt); external name 'bgi_moverel';
procedure bgi_line(X1, Y1, X2, Y2: LongInt); external name 'bgi_line';
procedure bgi_lineto(X, Y: LongInt); external name 'bgi_lineto';
procedure bgi_linerel(X, Y: LongInt); external name 'bgi_linerel';
procedure bgi_hline(X1, X2, Y: LongInt); external name 'bgi_hline';
procedure bgi_vline(X, Y1, Y2: LongInt); external name 'bgi_vline';
procedure bgi_rectangle(X1, Y1, X2, Y2: LongInt); external name 'bgi_rectangle';
procedure bgi_drawpoly16(N: LongInt; P: Pointer); external name 'bgi_drawpoly16';
procedure bgi_fillpoly16(N: LongInt; P: Pointer); external name 'bgi_fillpoly16';
procedure bgi_setlinestyle(Style: LongInt; Pattern: LongWord; Thickness: LongInt); external name 'bgi_setlinestyle';
procedure bgi_getlinesettings(var L: TCLine); external name 'bgi_getlinesettings';
procedure bgi_arc(X, Y, S, E, R: LongInt); external name 'bgi_arc';
procedure bgi_circle(X, Y, R: LongInt); external name 'bgi_circle';
procedure bgi_ellipse(X, Y, S, E, RX, RY: LongInt); external name 'bgi_ellipse';
procedure bgi_getarccoords(var A: TCArc); external name 'bgi_getarccoords';
procedure bgi_setfillstyle(Pattern, Color: LongInt); external name 'bgi_setfillstyle';
procedure bgi_setfillpattern(P: Pointer; Color: LongInt); external name 'bgi_setfillpattern';
procedure bgi_getfillpattern(P: Pointer); external name 'bgi_getfillpattern';
procedure bgi_getfillsettings(var F: TCFill); external name 'bgi_getfillsettings';
procedure bgi_bar(X1, Y1, X2, Y2: LongInt); external name 'bgi_bar';
procedure bgi_bar3d(X1, Y1, X2, Y2, Depth, Top: LongInt); external name 'bgi_bar3d';
procedure bgi_fillellipse(X, Y, RX, RY: LongInt); external name 'bgi_fillellipse';
procedure bgi_pieslice(X, Y, S, E, R: LongInt); external name 'bgi_pieslice';
procedure bgi_sector(X, Y, S, E, RX, RY: LongInt); external name 'bgi_sector';
procedure bgi_floodfill(X, Y, Border: LongInt); external name 'bgi_floodfill';
function bgi_imagesize(X1, Y1, X2, Y2: LongInt): LongWord; external name 'bgi_imagesize';
procedure bgi_getimage(X1, Y1, X2, Y2: LongInt; P: Pointer); external name 'bgi_getimage';
procedure bgi_putimage(X, Y: LongInt; P: Pointer; Op: LongInt); external name 'bgi_putimage';
procedure bgi_settextstyle(Font, Direction, CharSize: LongInt); external name 'bgi_settextstyle';
procedure bgi_settextjustify(H, V: LongInt); external name 'bgi_settextjustify';
procedure bgi_setusercharsize(MX, DX, MY, DY: LongInt); external name 'bgi_setusercharsize';
procedure bgi_gettextsettings(var T: TCText); external name 'bgi_gettextsettings';
function bgi_textheight(S: PChar): LongInt; external name 'bgi_textheight';
function bgi_textwidth(S: PChar): LongInt; external name 'bgi_textwidth';
procedure bgi_outtext(S: PChar); external name 'bgi_outtext';
procedure bgi_outtextxy(X, Y: LongInt; S: PChar); external name 'bgi_outtextxy';
procedure bgi_set_onclose(Fn: Pointer); external name 'bgi_set_onclose';
function bgi_con_key(Wait: LongInt): LongWord; external name 'bgi_con_key';
function bgi_con_peekkey: LongWord; external name 'bgi_con_peekkey';
function bgi_con_mouse(var X, Y, Buttons, Action: LongInt; Take: LongInt): LongInt; external name 'bgi_con_mouse';
function bgi_con_mousestate(var X, Y, Buttons: LongInt): LongInt; external name 'bgi_con_mousestate';
function bgi_con_dump: LongInt; external name 'bgi_con_dump';
procedure np_con_hook(Key, Peek, Mouse, MouseState, Dump: Pointer); external name 'np_con_hook';

var
  CBuf: array[0..256] of Char;

{ A string for C: its characters and a #0 }
function CStr(const S: String): PChar;
var
  N: LongInt;
begin
  N := Length(S);
  if N > 0 then
    Move(S[1], CBuf[0], N);
  CBuf[N] := #0;
  CStr := @CBuf[0];
end;

function PasStr(P: PChar): String;
var
  S: String;
  N: LongInt;
begin
  S := '';
  N := 0;
  while (P[N] <> #0) and (N < 255) do
  begin
    S := S + P[N];
    Inc(N);
  end;
  PasStr := S;
end;

{ The window's close box: the program ends }
procedure GraphClosed;
begin
  Halt(0);
end;

procedure InitGraph(var GraphDriver, GraphMode: LongInt; const PathToDriver: String);
begin
  bgi_initgraph(GraphDriver, GraphMode, CStr(PathToDriver));
end;

procedure InitGraph(var GraphDriver, GraphMode: SmallInt; const PathToDriver: String);
var
  D, M: LongInt;
begin
  D := GraphDriver;
  M := GraphMode;
  InitGraph(D, M, PathToDriver);
  GraphDriver := D;
  GraphMode := M;
end;

procedure DetectGraph(var GraphDriver, GraphMode: LongInt);
begin
  bgi_detectgraph(GraphDriver, GraphMode);
end;

procedure DetectGraph(var GraphDriver, GraphMode: SmallInt);
var
  D, M: LongInt;
begin
  bgi_detectgraph(D, M);
  GraphDriver := D;
  GraphMode := M;
end;

procedure CloseGraph;
begin
  bgi_closegraph;
end;

function GraphResult: SmallInt;
begin
  GraphResult := bgi_graphresult;
end;

function GraphErrorMsg(ErrorCode: SmallInt): String;
begin
  GraphErrorMsg := PasStr(bgi_grapherrormsg(ErrorCode));
end;

procedure GraphDefaults;
begin
  bgi_graphdefaults;
end;

procedure RestoreCrtMode;
begin
  bgi_restorecrtmode;
end;

procedure SetGraphMode(Mode: SmallInt);
begin
  bgi_setgraphmode(Mode);
end;

function GetGraphMode: SmallInt;
begin
  GetGraphMode := bgi_getgraphmode;
end;

function GetMaxMode: SmallInt;
begin
  GetMaxMode := bgi_getmaxmode;
end;

procedure GetModeRange(GraphDriver: SmallInt; var LoMode, HiMode: LongInt);
begin
  bgi_getmoderange(GraphDriver, LoMode, HiMode);
end;

procedure GetModeRange(GraphDriver: SmallInt; var LoMode, HiMode: SmallInt);
var
  L, H: LongInt;
begin
  bgi_getmoderange(GraphDriver, L, H);
  LoMode := L;
  HiMode := H;
end;

function GetModeName(ModeNumber: SmallInt): String;
begin
  GetModeName := PasStr(bgi_getmodename(ModeNumber));
end;

function GetDriverName: String;
begin
  GetDriverName := PasStr(bgi_getdrivername);
end;

function InstallUserDriver(Name: String; AutoDetectPtr: Pointer): SmallInt;
begin
  InstallUserDriver := grError;
end;

function InstallUserFont(const FontFileName: String): SmallInt;
begin
  InstallUserFont := DefaultFont;
end;

function RegisterBGIDriver(Driver: Pointer): SmallInt;
begin
  RegisterBGIDriver := VGA;
end;

function RegisterBGIFont(Font: Pointer): SmallInt;
begin
  RegisterBGIFont := 1;
end;

procedure SetGraphBufSize(BufSize: Word);
begin
end;

function GetMaxX: SmallInt;
begin
  GetMaxX := bgi_getmaxx;
end;

function GetMaxY: SmallInt;
begin
  GetMaxY := bgi_getmaxy;
end;

function GetMaxColor: Word;
begin
  GetMaxColor := bgi_getmaxcolor;
end;

function GetX: SmallInt;
begin
  GetX := bgi_getx;
end;

function GetY: SmallInt;
begin
  GetY := bgi_gety;
end;

procedure GetAspectRatio(var Xasp, Yasp: Word);
var
  X, Y: LongInt;
begin
  bgi_getaspectratio(X, Y);
  Xasp := X;
  Yasp := Y;
end;

procedure SetAspectRatio(Xasp, Yasp: Word);
begin
  bgi_setaspectratio(Xasp, Yasp);
end;

procedure SetActivePage(Page: Word);
begin
  bgi_setactivepage(Page);
end;

procedure SetVisualPage(Page: Word);
begin
  bgi_setvisualpage(Page);
end;

procedure SetWriteMode(WriteMode: SmallInt);
begin
  bgi_setwritemode(WriteMode);
end;

procedure SetColor(Color: Word);
begin
  bgi_setcolor(Color);
end;

function GetColor: Word;
begin
  GetColor := bgi_getcolor;
end;

procedure SetBkColor(ColorNum: Word);
begin
  bgi_setbkcolor(ColorNum);
end;

function GetBkColor: Word;
begin
  GetBkColor := bgi_getbkcolor;
end;

procedure SetPalette(ColorNum: Word; Color: ShortInt);
begin
  bgi_setpalette(ColorNum, Color);
end;

procedure SetAllPalette(var Palette);
var
  P: PaletteType absolute Palette;
  I: LongInt;
begin
  for I := 0 to P.Size - 1 do
    if (I <= MaxColors) and (P.Colors[I].Red <> -1) then
      bgi_setrgbpalette(I, P.Colors[I].Red, P.Colors[I].Green, P.Colors[I].Blue);
end;

procedure SetRGBPalette(ColorNum, RedValue, GreenValue, BlueValue: SmallInt);
begin
  bgi_setrgbpalette(ColorNum, RedValue, GreenValue, BlueValue);
end;

procedure GetRGBPalette(ColorNum: SmallInt; var RedValue, GreenValue, BlueValue: SmallInt);
var
  R, G, B: LongInt;
begin
  bgi_getrgbpalette(ColorNum, R, G, B);
  RedValue := R;
  GreenValue := G;
  BlueValue := B;
end;

procedure GetPalette(var Palette: PaletteType);
var
  I, R, G, B: LongInt;
begin
  Palette.Size := bgi_getmaxcolor + 1;
  for I := 0 to MaxColors do
  begin
    bgi_getrgbpalette(I, R, G, B);
    Palette.Colors[I].Red := R;
    Palette.Colors[I].Green := G;
    Palette.Colors[I].Blue := B;
  end;
end;

procedure GetDefaultPalette(var Palette: PaletteType);
var
  Pal: TRGBs;
  I: LongInt;
begin
  bgi_getdefaultrgb(Pal);
  Palette.Size := bgi_getmaxcolor + 1;
  for I := 0 to MaxColors do
  begin
    Palette.Colors[I].Red := (Pal[I] shr 16) and 255;
    Palette.Colors[I].Green := (Pal[I] shr 8) and 255;
    Palette.Colors[I].Blue := Pal[I] and 255;
  end;
end;

function GetPaletteSize: SmallInt;
begin
  GetPaletteSize := bgi_getpalettesize;
end;

procedure SetViewPort(X1, Y1, X2, Y2: SmallInt; Clip: Boolean);
begin
  bgi_setviewport(X1, Y1, X2, Y2, Ord(Clip));
end;

procedure GetViewSettings(var ViewPort: ViewPortType);
var
  V: TCView;
begin
  bgi_getviewsettings(V);
  ViewPort.X1 := V.Left;
  ViewPort.Y1 := V.Top;
  ViewPort.X2 := V.Right;
  ViewPort.Y2 := V.Bottom;
  ViewPort.Clip := V.Clip <> 0;
end;

procedure ClearViewPort;
begin
  bgi_clearviewport;
end;

procedure ClearDevice;
begin
  bgi_cleardevice;
end;

procedure PutPixel(X, Y: SmallInt; Color: Word);
begin
  bgi_putpixel(X, Y, Color);
end;

function GetPixel(X, Y: SmallInt): Word;
begin
  GetPixel := bgi_getpixel(X, Y);
end;

procedure MoveTo(X, Y: SmallInt);
begin
  bgi_moveto(X, Y);
end;

procedure MoveRel(Dx, Dy: SmallInt);
begin
  bgi_moverel(Dx, Dy);
end;

procedure Line(X1, Y1, X2, Y2: SmallInt);
begin
  bgi_line(X1, Y1, X2, Y2);
end;

procedure LineTo(X, Y: SmallInt);
begin
  bgi_lineto(X, Y);
end;

procedure LineRel(Dx, Dy: SmallInt);
begin
  bgi_linerel(Dx, Dy);
end;

procedure HLine(X1, X2, Y: SmallInt);
begin
  bgi_hline(X1, X2, Y);
end;

procedure VLine(X, Y1, Y2: SmallInt);
begin
  bgi_vline(X, Y1, Y2);
end;

procedure Rectangle(X1, Y1, X2, Y2: SmallInt);
begin
  bgi_rectangle(X1, Y1, X2, Y2);
end;

procedure DrawPoly(NumPoints: Word; var PolyPoints);
begin
  bgi_drawpoly16(NumPoints, @PolyPoints);
end;

procedure SetLineStyle(LineStyle, Pattern, Thickness: Word);
begin
  bgi_setlinestyle(LineStyle, Pattern, Thickness);
end;

procedure GetLineSettings(var LineInfo: LineSettingsType);
var
  L: TCLine;
begin
  bgi_getlinesettings(L);
  LineInfo.LineStyle := L.LineStyle;
  LineInfo.Pattern := L.Pattern;
  LineInfo.Thickness := L.Thickness;
end;

procedure Arc(X, Y: SmallInt; StAngle, EndAngle, Radius: Word);
begin
  bgi_arc(X, Y, StAngle, EndAngle, Radius);
end;

procedure Circle(X, Y: SmallInt; Radius: Word);
begin
  bgi_circle(X, Y, Radius);
end;

procedure Ellipse(X, Y: SmallInt; StAngle, EndAngle: Word; XRadius, YRadius: Word);
begin
  bgi_ellipse(X, Y, StAngle, EndAngle, XRadius, YRadius);
end;

procedure GetArcCoords(var ArcCoords: ArcCoordsType);
var
  A: TCArc;
begin
  bgi_getarccoords(A);
  ArcCoords.X := A.X;
  ArcCoords.Y := A.Y;
  ArcCoords.XStart := A.XStart;
  ArcCoords.YStart := A.YStart;
  ArcCoords.XEnd := A.XEnd;
  ArcCoords.YEnd := A.YEnd;
end;

procedure SetFillStyle(Pattern: Word; Color: Word);
begin
  bgi_setfillstyle(Pattern, Color);
end;

procedure SetFillPattern(Pattern: FillPatternType; Color: Word);
begin
  bgi_setfillpattern(@Pattern, Color);
end;

procedure GetFillPattern(var FillPattern: FillPatternType);
begin
  bgi_getfillpattern(@FillPattern);
end;

procedure GetFillSettings(var FillInfo: FillSettingsType);
var
  F: TCFill;
begin
  bgi_getfillsettings(F);
  FillInfo.Pattern := F.Pattern;
  FillInfo.Color := F.Color;
end;

procedure Bar(X1, Y1, X2, Y2: SmallInt);
begin
  bgi_bar(X1, Y1, X2, Y2);
end;

procedure Bar3D(X1, Y1, X2, Y2: SmallInt; Depth: Word; Top: Boolean);
begin
  bgi_bar3d(X1, Y1, X2, Y2, Depth, Ord(Top));
end;

procedure FillPoly(NumPoints: Word; var PolyPoints);
begin
  bgi_fillpoly16(NumPoints, @PolyPoints);
end;

procedure FillEllipse(X, Y: SmallInt; XRadius, YRadius: Word);
begin
  bgi_fillellipse(X, Y, XRadius, YRadius);
end;

procedure PieSlice(X, Y: SmallInt; StAngle, EndAngle, Radius: Word);
begin
  bgi_pieslice(X, Y, StAngle, EndAngle, Radius);
end;

procedure Sector(X, Y: SmallInt; StAngle, EndAngle, XRadius, YRadius: Word);
begin
  bgi_sector(X, Y, StAngle, EndAngle, XRadius, YRadius);
end;

procedure FloodFill(X, Y: SmallInt; Border: Word);
begin
  bgi_floodfill(X, Y, Border);
end;

function ImageSize(X1, Y1, X2, Y2: SmallInt): LongInt;
begin
  ImageSize := bgi_imagesize(X1, Y1, X2, Y2);
end;

procedure GetImage(X1, Y1, X2, Y2: SmallInt; var Bitmap);
begin
  bgi_getimage(X1, Y1, X2, Y2, @Bitmap);
end;

procedure PutImage(X, Y: SmallInt; var Bitmap; BitBlt: Word);
begin
  bgi_putimage(X, Y, @Bitmap, BitBlt);
end;

procedure SetTextStyle(Font, Direction: Word; CharSize: Word);
begin
  bgi_settextstyle(Font, Direction, CharSize);
end;

procedure SetTextJustify(Horiz, Vert: Word);
begin
  bgi_settextjustify(Horiz, Vert);
end;

procedure SetUserCharSize(MultX, DivX, MultY, DivY: Word);
begin
  bgi_setusercharsize(MultX, DivX, MultY, DivY);
end;

procedure GetTextSettings(var TextInfo: TextSettingsType);
var
  T: TCText;
begin
  bgi_gettextsettings(T);
  TextInfo.Font := T.Font;
  TextInfo.Direction := T.Direction;
  TextInfo.CharSize := T.CharSize;
  TextInfo.Horiz := T.Horiz;
  TextInfo.Vert := T.Vert;
end;

function TextHeight(const TextString: String): Word;
begin
  TextHeight := bgi_textheight(CStr(TextString));
end;

function TextWidth(const TextString: String): Word;
begin
  TextWidth := bgi_textwidth(CStr(TextString));
end;

procedure OutText(const TextString: String);
begin
  bgi_outtext(CStr(TextString));
end;

procedure OutTextXY(X, Y: SmallInt; const TextString: String);
begin
  bgi_outtextxy(X, Y, CStr(TextString));
end;

initialization
  bgi_set_onclose(@GraphClosed);
  np_con_hook(@bgi_con_key, @bgi_con_peekkey, @bgi_con_mouse, @bgi_con_mousestate, @bgi_con_dump);
finalization
  bgi_closegraph;
end.
