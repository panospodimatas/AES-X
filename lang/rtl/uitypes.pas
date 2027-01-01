unit UITypes;
{ gxPascal's own: the plain types windows, dialogs, fonts and pictures share, with no window behind them; Graphics, Controls,
  Dialogs, Forms and ComCtrls pass them on.  (made by a script: the colours are the web's, the keys Windows' numbers) }

{$MODE DELPHI}

interface

type
  TColor = Integer;
  PColor = ^TColor;
  TColorRef = LongWord;
  TAlphaColor = type LongWord;
  PAlphaColor = ^TAlphaColor;

  { a colour and its parts: $00BBGGRR }
  TColorRec = record
  private
    function GetPart(Index: Integer): Byte;
    procedure SetPart(Index: Integer; Value: Byte);
  public
    Color: TColor;
    class operator Implicit(AColor: TColor): TColorRec;
    class operator Implicit(const AColor: TColorRec): TColor;
    class function ColorToRGB(Color: TColor): LongInt; static;
    property R: Byte index 0 read GetPart write SetPart;
    property G: Byte index 8 read GetPart write SetPart;
    property B: Byte index 16 read GetPart write SetPart;
    property A: Byte index 24 read GetPart write SetPart;
  const
    SystemColor = $FF000000;
    AliceBlue = TColor($FFF8F0);
    AntiqueWhite = TColor($D7EBFA);
    Aqua = TColor($FFFF00);
    Aquamarine = TColor($D4FF7F);
    Azure = TColor($FFFFF0);
    Beige = TColor($DCF5F5);
    Bisque = TColor($C4E4FF);
    Black = TColor($000000);
    BlanchedAlmond = TColor($CDEBFF);
    Blue = TColor($FF0000);
    BlueViolet = TColor($E22B8A);
    Brown = TColor($2A2AA5);
    BurlyWood = TColor($87B8DE);
    CadetBlue = TColor($A09E5F);
    Chartreuse = TColor($00FF7F);
    Chocolate = TColor($1E69D2);
    Coral = TColor($507FFF);
    CornflowerBlue = TColor($ED9564);
    Cornsilk = TColor($DCF8FF);
    Crimson = TColor($3C14DC);
    Cyan = TColor($FFFF00);
    DarkBlue = TColor($8B0000);
    DarkCyan = TColor($8B8B00);
    DarkGoldenRod = TColor($0B86B8);
    DarkGray = TColor($A9A9A9);
    DarkGreen = TColor($006400);
    DarkGrey = TColor($A9A9A9);
    DarkKhaki = TColor($6BB7BD);
    DarkMagenta = TColor($8B008B);
    DarkOliveGreen = TColor($2F6B55);
    DarkOrange = TColor($008CFF);
    DarkOrchid = TColor($CC3299);
    DarkRed = TColor($00008B);
    DarkSalmon = TColor($7A96E9);
    DarkSeaGreen = TColor($8FBC8F);
    DarkSlateBlue = TColor($8B3D48);
    DarkSlateGray = TColor($4F4F2F);
    DarkSlateGrey = TColor($4F4F2F);
    DarkTurquoise = TColor($D1CE00);
    DarkViolet = TColor($D30094);
    DeepPink = TColor($9314FF);
    DeepSkyBlue = TColor($FFBF00);
    DimGray = TColor($696969);
    DimGrey = TColor($696969);
    DodgerBlue = TColor($FF901E);
    FireBrick = TColor($2222B2);
    FloralWhite = TColor($F0FAFF);
    ForestGreen = TColor($228B22);
    Fuchsia = TColor($FF00FF);
    Gainsboro = TColor($DCDCDC);
    GhostWhite = TColor($FFF8F8);
    Gold = TColor($00D7FF);
    GoldenRod = TColor($20A5DA);
    Gray = TColor($808080);
    Green = TColor($008000);
    GreenYellow = TColor($2FFFAD);
    Grey = TColor($808080);
    HoneyDew = TColor($F0FFF0);
    HotPink = TColor($B469FF);
    IndianRed = TColor($5C5CCD);
    Indigo = TColor($82004B);
    Ivory = TColor($F0FFFF);
    Khaki = TColor($8CE6F0);
    Lavender = TColor($FAE6E6);
    LavenderBlush = TColor($F5F0FF);
    LawnGreen = TColor($00FC7C);
    LemonChiffon = TColor($CDFAFF);
    LightBlue = TColor($E6D8AD);
    LightCoral = TColor($8080F0);
    LightCyan = TColor($FFFFE0);
    LightGoldenRodYellow = TColor($D2FAFA);
    LightGray = TColor($D3D3D3);
    LightGreen = TColor($90EE90);
    LightGrey = TColor($D3D3D3);
    LightPink = TColor($C1B6FF);
    LightSalmon = TColor($7AA0FF);
    LightSeaGreen = TColor($AAB220);
    LightSkyBlue = TColor($FACE87);
    LightSlateGray = TColor($998877);
    LightSlateGrey = TColor($998877);
    LightSteelBlue = TColor($DEC4B0);
    LightYellow = TColor($E0FFFF);
    Lime = TColor($00FF00);
    LimeGreen = TColor($32CD32);
    Linen = TColor($E6F0FA);
    Magenta = TColor($FF00FF);
    Maroon = TColor($000080);
    MediumAquaMarine = TColor($AACD66);
    MediumBlue = TColor($CD0000);
    MediumOrchid = TColor($D355BA);
    MediumPurple = TColor($DB7093);
    MediumSeaGreen = TColor($71B33C);
    MediumSlateBlue = TColor($EE687B);
    MediumSpringGreen = TColor($9AFA00);
    MediumTurquoise = TColor($CCD148);
    MediumVioletRed = TColor($8515C7);
    MidnightBlue = TColor($701919);
    MintCream = TColor($FAFFF5);
    MistyRose = TColor($E1E4FF);
    Moccasin = TColor($B5E4FF);
    NavajoWhite = TColor($ADDEFF);
    Navy = TColor($800000);
    OldLace = TColor($E6F5FD);
    Olive = TColor($008080);
    OliveDrab = TColor($238E6B);
    Orange = TColor($00A5FF);
    OrangeRed = TColor($0045FF);
    Orchid = TColor($D670DA);
    PaleGoldenRod = TColor($AAE8EE);
    PaleGreen = TColor($98FB98);
    PaleTurquoise = TColor($EEEEAF);
    PaleVioletRed = TColor($9370DB);
    PapayaWhip = TColor($D5EFFF);
    PeachPuff = TColor($B9DAFF);
    Peru = TColor($3F85CD);
    Pink = TColor($CBC0FF);
    Plum = TColor($DDA0DD);
    PowderBlue = TColor($E6E0B0);
    Purple = TColor($800080);
    RebeccaPurple = TColor($993366);
    Red = TColor($0000FF);
    RosyBrown = TColor($8F8FBC);
    RoyalBlue = TColor($E16941);
    SaddleBrown = TColor($13458B);
    Salmon = TColor($7280FA);
    SandyBrown = TColor($60A4F4);
    SeaGreen = TColor($578B2E);
    SeaShell = TColor($EEF5FF);
    Sienna = TColor($2D52A0);
    Silver = TColor($C0C0C0);
    SkyBlue = TColor($EBCE87);
    SlateBlue = TColor($CD5A6A);
    SlateGray = TColor($908070);
    SlateGrey = TColor($908070);
    Snow = TColor($FAFAFF);
    SpringGreen = TColor($7FFF00);
    SteelBlue = TColor($B48246);
    Tan = TColor($8CB4D2);
    Teal = TColor($808000);
    Thistle = TColor($D8BFD8);
    Tomato = TColor($4763FF);
    Turquoise = TColor($D0E040);
    Violet = TColor($EE82EE);
    Wheat = TColor($B3DEF5);
    White = TColor($FFFFFF);
    WhiteSmoke = TColor($F5F5F5);
    Yellow = TColor($00FFFF);
    YellowGreen = TColor($32CD9A);
    SysScrollBar = TColor($FF000000);
    SysBackground = TColor($FF000001);
    SysActiveCaption = TColor($FF000002);
    SysInactiveCaption = TColor($FF000003);
    SysMenu = TColor($FF000004);
    SysWindow = TColor($FF000005);
    SysWindowFrame = TColor($FF000006);
    SysMenuText = TColor($FF000007);
    SysWindowText = TColor($FF000008);
    SysCaptionText = TColor($FF000009);
    SysActiveBorder = TColor($FF00000A);
    SysInactiveBorder = TColor($FF00000B);
    SysAppWorkSpace = TColor($FF00000C);
    SysHighlight = TColor($FF00000D);
    SysHighlightText = TColor($FF00000E);
    SysBtnFace = TColor($FF00000F);
    SysBtnShadow = TColor($FF000010);
    SysGrayText = TColor($FF000011);
    SysBtnText = TColor($FF000012);
    SysInactiveCaptionText = TColor($FF000013);
    SysBtnHighlight = TColor($FF000014);
    Sys3DDkShadow = TColor($FF000015);
    Sys3DLight = TColor($FF000016);
    SysInfoText = TColor($FF000017);
    SysInfoBk = TColor($FF000018);
    SysHotLight = TColor($FF00001A);
    SysNone = TColor($1FFFFFFF);
    SysDefault = TColor($20000000);
  end;
  TColors = TColorRec;

  { a colour and how much it covers: $AARRGGBB }
  TAlphaColorRec = record
  private
    function GetPart(Index: Integer): Byte;
    procedure SetPart(Index: Integer; Value: Byte);
  public
    Color: TAlphaColor;
    constructor Create(const AColor: TAlphaColor);
    class operator Implicit(AColor: TAlphaColor): TAlphaColorRec;
    class operator Implicit(const AColor: TAlphaColorRec): TAlphaColor;
    property A: Byte index 24 read GetPart write SetPart;
    property R: Byte index 16 read GetPart write SetPart;
    property G: Byte index 8 read GetPart write SetPart;
    property B: Byte index 0 read GetPart write SetPart;
  const
    Alpha = TAlphaColor($FF000000);
    Null = TAlphaColor($00000000);
    AliceBlue = TAlphaColor($FFF0F8FF);
    AntiqueWhite = TAlphaColor($FFFAEBD7);
    Aqua = TAlphaColor($FF00FFFF);
    Aquamarine = TAlphaColor($FF7FFFD4);
    Azure = TAlphaColor($FFF0FFFF);
    Beige = TAlphaColor($FFF5F5DC);
    Bisque = TAlphaColor($FFFFE4C4);
    Black = TAlphaColor($FF000000);
    BlanchedAlmond = TAlphaColor($FFFFEBCD);
    Blue = TAlphaColor($FF0000FF);
    BlueViolet = TAlphaColor($FF8A2BE2);
    Brown = TAlphaColor($FFA52A2A);
    BurlyWood = TAlphaColor($FFDEB887);
    CadetBlue = TAlphaColor($FF5F9EA0);
    Chartreuse = TAlphaColor($FF7FFF00);
    Chocolate = TAlphaColor($FFD2691E);
    Coral = TAlphaColor($FFFF7F50);
    CornflowerBlue = TAlphaColor($FF6495ED);
    Cornsilk = TAlphaColor($FFFFF8DC);
    Crimson = TAlphaColor($FFDC143C);
    Cyan = TAlphaColor($FF00FFFF);
    DarkBlue = TAlphaColor($FF00008B);
    DarkCyan = TAlphaColor($FF008B8B);
    DarkGoldenRod = TAlphaColor($FFB8860B);
    DarkGray = TAlphaColor($FFA9A9A9);
    DarkGreen = TAlphaColor($FF006400);
    DarkGrey = TAlphaColor($FFA9A9A9);
    DarkKhaki = TAlphaColor($FFBDB76B);
    DarkMagenta = TAlphaColor($FF8B008B);
    DarkOliveGreen = TAlphaColor($FF556B2F);
    DarkOrange = TAlphaColor($FFFF8C00);
    DarkOrchid = TAlphaColor($FF9932CC);
    DarkRed = TAlphaColor($FF8B0000);
    DarkSalmon = TAlphaColor($FFE9967A);
    DarkSeaGreen = TAlphaColor($FF8FBC8F);
    DarkSlateBlue = TAlphaColor($FF483D8B);
    DarkSlateGray = TAlphaColor($FF2F4F4F);
    DarkSlateGrey = TAlphaColor($FF2F4F4F);
    DarkTurquoise = TAlphaColor($FF00CED1);
    DarkViolet = TAlphaColor($FF9400D3);
    DeepPink = TAlphaColor($FFFF1493);
    DeepSkyBlue = TAlphaColor($FF00BFFF);
    DimGray = TAlphaColor($FF696969);
    DimGrey = TAlphaColor($FF696969);
    DodgerBlue = TAlphaColor($FF1E90FF);
    FireBrick = TAlphaColor($FFB22222);
    FloralWhite = TAlphaColor($FFFFFAF0);
    ForestGreen = TAlphaColor($FF228B22);
    Fuchsia = TAlphaColor($FFFF00FF);
    Gainsboro = TAlphaColor($FFDCDCDC);
    GhostWhite = TAlphaColor($FFF8F8FF);
    Gold = TAlphaColor($FFFFD700);
    GoldenRod = TAlphaColor($FFDAA520);
    Gray = TAlphaColor($FF808080);
    Green = TAlphaColor($FF008000);
    GreenYellow = TAlphaColor($FFADFF2F);
    Grey = TAlphaColor($FF808080);
    HoneyDew = TAlphaColor($FFF0FFF0);
    HotPink = TAlphaColor($FFFF69B4);
    IndianRed = TAlphaColor($FFCD5C5C);
    Indigo = TAlphaColor($FF4B0082);
    Ivory = TAlphaColor($FFFFFFF0);
    Khaki = TAlphaColor($FFF0E68C);
    Lavender = TAlphaColor($FFE6E6FA);
    LavenderBlush = TAlphaColor($FFFFF0F5);
    LawnGreen = TAlphaColor($FF7CFC00);
    LemonChiffon = TAlphaColor($FFFFFACD);
    LightBlue = TAlphaColor($FFADD8E6);
    LightCoral = TAlphaColor($FFF08080);
    LightCyan = TAlphaColor($FFE0FFFF);
    LightGoldenRodYellow = TAlphaColor($FFFAFAD2);
    LightGray = TAlphaColor($FFD3D3D3);
    LightGreen = TAlphaColor($FF90EE90);
    LightGrey = TAlphaColor($FFD3D3D3);
    LightPink = TAlphaColor($FFFFB6C1);
    LightSalmon = TAlphaColor($FFFFA07A);
    LightSeaGreen = TAlphaColor($FF20B2AA);
    LightSkyBlue = TAlphaColor($FF87CEFA);
    LightSlateGray = TAlphaColor($FF778899);
    LightSlateGrey = TAlphaColor($FF778899);
    LightSteelBlue = TAlphaColor($FFB0C4DE);
    LightYellow = TAlphaColor($FFFFFFE0);
    Lime = TAlphaColor($FF00FF00);
    LimeGreen = TAlphaColor($FF32CD32);
    Linen = TAlphaColor($FFFAF0E6);
    Magenta = TAlphaColor($FFFF00FF);
    Maroon = TAlphaColor($FF800000);
    MediumAquaMarine = TAlphaColor($FF66CDAA);
    MediumBlue = TAlphaColor($FF0000CD);
    MediumOrchid = TAlphaColor($FFBA55D3);
    MediumPurple = TAlphaColor($FF9370DB);
    MediumSeaGreen = TAlphaColor($FF3CB371);
    MediumSlateBlue = TAlphaColor($FF7B68EE);
    MediumSpringGreen = TAlphaColor($FF00FA9A);
    MediumTurquoise = TAlphaColor($FF48D1CC);
    MediumVioletRed = TAlphaColor($FFC71585);
    MidnightBlue = TAlphaColor($FF191970);
    MintCream = TAlphaColor($FFF5FFFA);
    MistyRose = TAlphaColor($FFFFE4E1);
    Moccasin = TAlphaColor($FFFFE4B5);
    NavajoWhite = TAlphaColor($FFFFDEAD);
    Navy = TAlphaColor($FF000080);
    OldLace = TAlphaColor($FFFDF5E6);
    Olive = TAlphaColor($FF808000);
    OliveDrab = TAlphaColor($FF6B8E23);
    Orange = TAlphaColor($FFFFA500);
    OrangeRed = TAlphaColor($FFFF4500);
    Orchid = TAlphaColor($FFDA70D6);
    PaleGoldenRod = TAlphaColor($FFEEE8AA);
    PaleGreen = TAlphaColor($FF98FB98);
    PaleTurquoise = TAlphaColor($FFAFEEEE);
    PaleVioletRed = TAlphaColor($FFDB7093);
    PapayaWhip = TAlphaColor($FFFFEFD5);
    PeachPuff = TAlphaColor($FFFFDAB9);
    Peru = TAlphaColor($FFCD853F);
    Pink = TAlphaColor($FFFFC0CB);
    Plum = TAlphaColor($FFDDA0DD);
    PowderBlue = TAlphaColor($FFB0E0E6);
    Purple = TAlphaColor($FF800080);
    RebeccaPurple = TAlphaColor($FF663399);
    Red = TAlphaColor($FFFF0000);
    RosyBrown = TAlphaColor($FFBC8F8F);
    RoyalBlue = TAlphaColor($FF4169E1);
    SaddleBrown = TAlphaColor($FF8B4513);
    Salmon = TAlphaColor($FFFA8072);
    SandyBrown = TAlphaColor($FFF4A460);
    SeaGreen = TAlphaColor($FF2E8B57);
    SeaShell = TAlphaColor($FFFFF5EE);
    Sienna = TAlphaColor($FFA0522D);
    Silver = TAlphaColor($FFC0C0C0);
    SkyBlue = TAlphaColor($FF87CEEB);
    SlateBlue = TAlphaColor($FF6A5ACD);
    SlateGray = TAlphaColor($FF708090);
    SlateGrey = TAlphaColor($FF708090);
    Snow = TAlphaColor($FFFFFAFA);
    SpringGreen = TAlphaColor($FF00FF7F);
    SteelBlue = TAlphaColor($FF4682B4);
    Tan = TAlphaColor($FFD2B48C);
    Teal = TAlphaColor($FF008080);
    Thistle = TAlphaColor($FFD8BFD8);
    Tomato = TAlphaColor($FFFF6347);
    Turquoise = TAlphaColor($FF40E0D0);
    Violet = TAlphaColor($FFEE82EE);
    Wheat = TAlphaColor($FFF5DEB3);
    White = TAlphaColor($FFFFFFFF);
    WhiteSmoke = TAlphaColor($FFF5F5F5);
    Yellow = TAlphaColor($FFFFFF00);
    YellowGreen = TAlphaColor($FF9ACD32);
  end;
  TAlphaColors = TAlphaColorRec;

  TImageIndex = Integer;
  TCursor = -32768..32767;
  TTabOrder = -1..32767;
  TModalResult = Integer;
  PModalResult = ^TModalResult;
  THelpContext = -MaxLongint..MaxLongint;
  THelpType = (htKeyword, htContext);

  TFontName = type string;
  TFontCharset = 0..255;
  TFontPitch = (fpDefault, fpVariable, fpFixed);
  TFontQuality = (fqDefault, fqDraft, fqProof, fqNonAntialiased, fqAntialiased, fqClearType, fqClearTypeNatural);
  TFontStyle = (fsBold, fsItalic, fsUnderline, fsStrikeOut);
  TFontStyles = set of TFontStyle;

  TMouseButton = (mbLeft, mbRight, mbMiddle);
  TMouseActivate = (maDefault, maActivate, maActivateAndEat, maNoActivate, maNoActivateAndEat);
  TDragState = (dsDragEnter, dsDragLeave, dsDragMove);
  TDragMode = (dmManual, dmAutomatic);
  TDragKind = (dkDrag, dkDock);
  TScrollStyle = (ssNone, ssHorizontal, ssVertical, ssBoth);
  TFormBorderStyle = (bsNone, bsSingle, bsSizeable, bsDialog, bsToolWindow, bsSizeToolWin);
  TBorderStyle = bsNone..bsSingle;
  TCloseAction = (caNone, caHide, caFree, caMinimize);
  TWindowState = (wsNormal, wsMinimized, wsMaximized);
  TEdgeBorder = (ebLeft, ebTop, ebRight, ebBottom);
  TEdgeBorders = set of TEdgeBorder;

  TMsgDlgType = (mtWarning, mtError, mtInformation, mtConfirmation, mtCustom);
  TMsgDlgBtn = (mbYes, mbNo, mbOK, mbCancel, mbAbort, mbRetry, mbIgnore, mbAll, mbNoToAll, mbYesToAll, mbHelp, mbClose);
  TMsgDlgButtons = set of TMsgDlgBtn;
  TOpenOption = (ofReadOnly, ofOverwritePrompt, ofHideReadOnly, ofNoChangeDir, ofShowHelp, ofNoValidate,
    ofAllowMultiSelect, ofExtensionDifferent, ofPathMustExist, ofFileMustExist, ofCreatePrompt, ofShareAware,
    ofNoReadOnlyReturn, ofNoTestFileCreate, ofNoNetworkButton, ofNoLongNames, ofOldStyleDialog, ofNoDereferenceLinks,
    ofEnableIncludeNotify, ofEnableSizing, ofDontAddToRecent, ofForceShowHidden);
  TOpenOptions = set of TOpenOption;
  TPrintRange = (prAllPages, prSelection, prPageNums);

const
  mrNone = 0;
  mrOk = 1;
  mrCancel = 2;
  mrAbort = 3;
  mrRetry = 4;
  mrIgnore = 5;
  mrYes = 6;
  mrNo = 7;
  mrAll = 8;
  mrNoToAll = 9;
  mrYesToAll = 10;
  mrClose = 11;
  mrContinue = 12;
  mrTryAgain = 13;
  mrHelp = 14;

  crDefault = 0;
  crNone = -1;
  crArrow = -2;
  crCross = -3;
  crIBeam = -4;
  crSize = -22;
  crSizeNESW = -6;
  crSizeNS = -7;
  crSizeNWSE = -8;
  crSizeWE = -9;
  crUpArrow = -10;
  crHourGlass = -11;
  crDrag = -12;
  crNoDrop = -13;
  crHSplit = -14;
  crVSplit = -15;
  crMultiDrag = -16;
  crSQLWait = -17;
  crNo = -18;
  crAppStart = -19;
  crHelp = -20;
  crHandPoint = -21;
  crSizeAll = -22;

  { the keys }
  vkLButton = 1;
  vkRButton = 2;
  vkCancel = 3;
  vkMButton = 4;
  vkXButton1 = 5;
  vkXButton2 = 6;
  vkBack = 8;
  vkTab = 9;
  vkLineFeed = 10;
  vkClear = 12;
  vkReturn = 13;
  vkShift = 16;
  vkControl = 17;
  vkMenu = 18;
  vkPause = 19;
  vkCapital = 20;
  vkKana = 21;
  vkHangul = 21;
  vkJunja = 23;
  vkFinal = 24;
  vkHanja = 25;
  vkKanji = 25;
  vkConvert = 28;
  vkNonConvert = 29;
  vkAccept = 30;
  vkModeChange = 31;
  vkEscape = 27;
  vkSpace = 32;
  vkPrior = 33;
  vkNext = 34;
  vkEnd = 35;
  vkHome = 36;
  vkLeft = 37;
  vkUp = 38;
  vkRight = 39;
  vkDown = 40;
  vkSelect = 41;
  vkPrint = 42;
  vkExecute = 43;
  vkSnapshot = 44;
  vkInsert = 45;
  vkDelete = 46;
  vkHelp = 47;
  vk0 = 48;
  vk1 = 49;
  vk2 = 50;
  vk3 = 51;
  vk4 = 52;
  vk5 = 53;
  vk6 = 54;
  vk7 = 55;
  vk8 = 56;
  vk9 = 57;
  vkA = 65;
  vkB = 66;
  vkC = 67;
  vkD = 68;
  vkE = 69;
  vkF = 70;
  vkG = 71;
  vkH = 72;
  vkI = 73;
  vkJ = 74;
  vkK = 75;
  vkL = 76;
  vkM = 77;
  vkN = 78;
  vkO = 79;
  vkP = 80;
  vkQ = 81;
  vkR = 82;
  vkS = 83;
  vkT = 84;
  vkU = 85;
  vkV = 86;
  vkW = 87;
  vkX = 88;
  vkY = 89;
  vkZ = 90;
  vkLWin = 91;
  vkRWin = 92;
  vkApps = 93;
  vkSleep = 95;
  vkNumpad0 = 96;
  vkNumpad1 = 97;
  vkNumpad2 = 98;
  vkNumpad3 = 99;
  vkNumpad4 = 100;
  vkNumpad5 = 101;
  vkNumpad6 = 102;
  vkNumpad7 = 103;
  vkNumpad8 = 104;
  vkNumpad9 = 105;
  vkMultiply = 106;
  vkAdd = 107;
  vkSeparator = 108;
  vkSubtract = 109;
  vkDecimal = 110;
  vkDivide = 111;
  vkF1 = 112;
  vkF2 = 113;
  vkF3 = 114;
  vkF4 = 115;
  vkF5 = 116;
  vkF6 = 117;
  vkF7 = 118;
  vkF8 = 119;
  vkF9 = 120;
  vkF10 = 121;
  vkF11 = 122;
  vkF12 = 123;
  vkF13 = 124;
  vkF14 = 125;
  vkF15 = 126;
  vkF16 = 127;
  vkF17 = 128;
  vkF18 = 129;
  vkF19 = 130;
  vkF20 = 131;
  vkF21 = 132;
  vkF22 = 133;
  vkF23 = 134;
  vkF24 = 135;
  vkNumlock = 144;
  vkScroll = 145;
  vkLShift = 160;
  vkRShift = 161;
  vkLControl = 162;
  vkRControl = 163;
  vkLMenu = 164;
  vkRMenu = 165;
  vkVolumeMute = 173;
  vkVolumeDown = 174;
  vkVolumeUp = 175;
  vkMediaNextTrack = 176;
  vkMediaPrevTrack = 177;
  vkMediaStop = 178;
  vkMediaPlayPause = 179;
  vkSemicolon = 186;
  vkEqual = 187;
  vkComma = 188;
  vkMinus = 189;
  vkPeriod = 190;
  vkSlash = 191;
  vkTilde = 192;
  vkLeftBracket = 219;
  vkBackSlash = 220;
  vkRightBracket = 221;
  vkQuote = 222;
  vkPara = 223;
  vkOem102 = 226;

function IsPositiveResult(const AModalResult: TModalResult): Boolean;
function IsNegativeResult(const AModalResult: TModalResult): Boolean;
function IsAbortResult(const AModalResult: TModalResult): Boolean;
function IsAnAllResult(const AModalResult: TModalResult): Boolean;
function StripAllFromResult(const AModalResult: TModalResult): TModalResult;

implementation

class operator TColorRec.Implicit(AColor: TColor): TColorRec;
begin
  Result.Color := AColor;
end;

class operator TColorRec.Implicit(const AColor: TColorRec): TColor;
begin
  Result := AColor.Color;
end;

{ (a system's colour, clBtnFace, is Graphics' ColorToRGB's) }
class function TColorRec.ColorToRGB(Color: TColor): LongInt;
begin
  Result := Color and $FFFFFF;
end;

function TColorRec.GetPart(Index: Integer): Byte;
begin
  Result := (LongWord(Color) shr Index) and $FF;
end;

procedure TColorRec.SetPart(Index: Integer; Value: Byte);
begin
  Color := TColor((LongWord(Color) and not (LongWord($FF) shl Index)) or (LongWord(Value) shl Index));
end;

constructor TAlphaColorRec.Create(const AColor: TAlphaColor);
begin
  Color := AColor;
end;

class operator TAlphaColorRec.Implicit(AColor: TAlphaColor): TAlphaColorRec;
begin
  Result.Color := AColor;
end;

class operator TAlphaColorRec.Implicit(const AColor: TAlphaColorRec): TAlphaColor;
begin
  Result := AColor.Color;
end;

function TAlphaColorRec.GetPart(Index: Integer): Byte;
begin
  Result := (LongWord(Color) shr Index) and $FF;
end;

procedure TAlphaColorRec.SetPart(Index: Integer; Value: Byte);
begin
  Color := TAlphaColor((LongWord(Color) and not (LongWord($FF) shl Index)) or (LongWord(Value) shl Index));
end;

function IsPositiveResult(const AModalResult: TModalResult): Boolean;
begin
  Result := AModalResult in [mrOk, mrYes, mrAll, mrYesToAll, mrContinue];
end;

function IsNegativeResult(const AModalResult: TModalResult): Boolean;
begin
  Result := AModalResult in [mrNo, mrNoToAll, mrCancel, mrTryAgain];
end;

function IsAbortResult(const AModalResult: TModalResult): Boolean;
begin
  Result := AModalResult in [mrCancel, mrAbort];
end;

function IsAnAllResult(const AModalResult: TModalResult): Boolean;
begin
  Result := AModalResult in [mrAll, mrNoToAll, mrYesToAll];
end;

function StripAllFromResult(const AModalResult: TModalResult): TModalResult;
begin
  case AModalResult of
    mrAll: Result := mrOk;
    mrNoToAll: Result := mrNo;
    mrYesToAll: Result := mrYes;
  else
    Result := AModalResult;
  end;
end;

end.
