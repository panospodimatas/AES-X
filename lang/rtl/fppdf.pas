{
  gxPascal: the fpPDF unit (Free Pascal's names, our own code): makes PDF files -- text in the 14 standard fonts or in
  TrueType ones, lines, curves, shapes, pictures, links, outlines, and what PDF/A-1b asks for.

  A document: Infos and Options, then StartDocument, then a section (Sections.AddSection) with pages (Pages.AddPage,
  then the section's AddPage), fonts (AddFont) and pictures (Images), and at the end SaveToFile or SaveToStream. Text
  is UTF-8. With a standard font it is written in Windows's Western code page, a character that is not in it as '?'.
  Positions are in the page's UnitOfMeasure from its lower left corner, or with poPageOriginAtTop the upper left one.

  As Free Pascal's; better than there: underlined text needs no gTTFontCache; more than one section works without
  poOutLine, and one section with it; a link on a page does not mislead OpenAction and the outline; JPEG pictures
  taken as they are (poUseRawJPEG) may be grey or CMYK; a title or a name that a string cannot hold is in UTF-16; the
  Symbol and ZapfDingbats fonts keep their own characters; saving a second time writes the same document again.
}
unit fpPDF;

{$MODE OBJFPC}{$H+}

interface

uses
  Classes, SysUtils, contnrs, fpImage, fpReadJPEG, fpReadPNG, fpReadBMP, zstream, fpParseTTF, fpTTFSubsetter,
  fpFontTextMapping;

const
  { colours: $RRGGBB }
  clBlack = $000000;
  clWhite = $FFFFFF;
  clBlue = $0000FF;
  clGreen = $008000;
  clRed = $FF0000;
  clAqua = $00FFFF;
  clMagenta = $FF00FF;
  clYellow = $FFFF00;
  clLtGray = $C0C0C0;
  clMaroon = $800000;
  clOlive = $808000;
  clDkGray = $808080;
  clTeal = $008080;
  clNavy = $000080;
  clPurple = $800080;
  clLime = $00FF00;
  clWaterMark = $F0F0F0;

type
  TPDFPaperType = (ptCustom, ptA4, ptA5, ptLetter, ptLegal, ptExecutive, ptComm10, ptMonarch, ptDL, ptC5, ptB5);
  TPDFPaperOrientation = (ppoPortrait, ppoLandscape);
  TPDFPenStyle = (ppsSolid, ppsDash, ppsDot, ppsDashDot, ppsDashDotDot);
  TPDFLineCapStyle = (plcsButtCap, plcsRoundCap, plcsProjectingSquareCap);
  TPDFPageLayout = (lSingle, lTwo, lContinuous);
  TPDFUnitOfMeasure = (uomInches, uomMillimeters, uomCentimeters, uomPixels); { a pixel: a point, 1/72 inch }

  TPDFOption = (poOutLine, poCompressText, poCompressFonts, poCompressImages, poUseRawJPEG, poNoEmbeddedFonts,
    poPageOriginAtTop, poSubsetFont, poMetadataEntry, poNoTrailerID, poUseImageTransparency, poUTF16info);
  TPDFOptions = set of TPDFOption;

  EPDF = class(Exception);

  TPDFDocument = class;
  TPDFAnnotList = class;
  TPDFLineStyleDef = class;
  TPDFPage = class;

  TARGBColor = Cardinal;
  TPDFFloat = Single;

  TPDFDimensions = record
    T, L, R, B: TPDFFloat;
  end;

  TPDFPaper = record
    H, W: Integer; { in points }
    Printable: TPDFDimensions;
  end;

  TPDFCoord = record
    X, Y: TPDFFloat;
  end;
  TPDFCoordArray = array of TPDFCoord;

  { from a page's positions to the paper's: X * _00 + _20, Y * _11 + _21 }
  TPDFMatrix = object
    _00, _20, _11, _21: TPDFFloat;
    function Transform(APoint: TPDFCoord): TPDFCoord; overload;
    function Transform(X, Y: TPDFFloat): TPDFCoord; overload;
    function ReverseTransform(APoint: TPDFCoord): TPDFCoord;
    procedure SetXScalation(const AValue: TPDFFloat);
    procedure SetYScalation(const AValue: TPDFFloat);
    procedure SetXTranslation(const AValue: TPDFFloat);
    procedure SetYTranslation(const AValue: TPDFFloat);
  end;

  TPDFFontWidthArray = array[0..255] of Integer;

  { What a PDF file is made of: each object writes itself. }
  TPDFObject = class(TObject)
  protected
    class function FloatStr(F: TPDFFloat): string; { two decimals, or none }
    procedure Write(const AStream: TStream); virtual;
    class procedure WriteString(const AValue: RawByteString; AStream: TStream);
  public
    constructor Create(const ADocument: TPDFDocument); virtual; overload;
  end;

  TPDFDocumentObject = class(TPDFObject)
  private
    FDocument: TPDFDocument;
    FLineCapStyle: TPDFLineCapStyle;
    procedure Paint(AFill, AStroke: Boolean; AStream: TStream);
  public
    constructor Create(const ADocument: TPDFDocument); override; overload;
    { the pen's width, if it is not that already }
    procedure SetWidth(AWidth: TPDFFloat; AStream: TStream);
    property Document: TPDFDocument read FDocument;
  end;

  TPDFBoolean = class(TPDFDocumentObject)
  private
    FValue: Boolean;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AValue: Boolean); overload;
  end;

  TPDFMoveTo = class(TPDFDocumentObject)
  private
    FPos: TPDFCoord;
  protected
    procedure Write(const AStream: TStream); override;
  public
    class function Command(APos: TPDFCoord): string; overload;
    class function Command(AX, AY: TPDFFloat): string; overload;
    constructor Create(const ADocument: TPDFDocument; const AX, AY: TPDFFloat); overload;
    constructor Create(const ADocument: TPDFDocument; const APos: TPDFCoord); overload;
  end;

  TPDFResetPath = class(TPDFDocumentObject)
  protected
    procedure Write(const AStream: TStream); override;
  public
    class function Command: string;
  end;

  TPDFClosePath = class(TPDFDocumentObject)
  protected
    procedure Write(const AStream: TStream); override;
  public
    class function Command: string;
  end;

  TPDFStrokePath = class(TPDFDocumentObject)
  protected
    procedure Write(const AStream: TStream); override;
  public
    class function Command: string;
  end;

  TPDFClipPath = class(TPDFDocumentObject)
  protected
    procedure Write(const AStream: TStream); override;
  public
    class function Command: string;
  end;

  TPDFPushGraphicsStack = class(TPDFDocumentObject)
  protected
    procedure Write(const AStream: TStream); override;
  public
    class function Command: string;
  end;

  TPDFPopGraphicsStack = class(TPDFDocumentObject)
  protected
    procedure Write(const AStream: TStream); override;
  public
    class function Command: string;
  end;

  TPDFInteger = class(TPDFDocumentObject)
  private
    FInt: Integer;
  protected
    procedure Inc;
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AValue: Integer); overload;
    property Value: Integer read FInt write FInt;
  end;

  { another object of the file, by its number }
  TPDFReference = class(TPDFDocumentObject)
  private
    FValue: Integer;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AValue: Integer); overload;
    property Value: Integer read FValue write FValue;
  end;

  TPDFName = class(TPDFDocumentObject)
  private
    FName: string;
    FMustEscape: Boolean;
    function Escaped: string;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AValue: string; const AMustEscape: Boolean = True); overload;
    property Name: string read FName;
    property MustScape: Boolean read FMustEscape;
  end;

  TPDFAbstractString = class(TPDFDocumentObject)
  protected
    FFontIndex: Integer;
    { ( ) and \ with a \ before them }
    function InsertEscape(const AValue: string): string;
  public
    property FontIndex: Integer read FFontIndex;
  end;

  TPDFString = class(TPDFAbstractString)
  private
    FValue: AnsiString;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AValue: AnsiString); overload;
    property Value: AnsiString read FValue; { with its \ }
  end;

  TPDFUTF16String = class(TPDFAbstractString)
  private
    FValue: UnicodeString;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AValue: UnicodeString; const AFontIndex: Integer); overload;
    property Value: UnicodeString read FValue;
  end;

  TPDFRawHexString = class(TPDFDocumentObject)
  private
    FValue: string;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AValue: string); overload;
    property Value: string read FValue;
  end;

  { a text as the numbers of its glyphs in a TrueType font }
  TPDFUTF8String = class(TPDFAbstractString)
  private
    FValue: UTF8String;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AValue: UTF8String; const AFontIndex: Integer); overload;
    property Value: UTF8String read FValue;
  end;

  { anything, written as it is }
  TPDFFreeFormString = class(TPDFAbstractString)
  private
    FValue: string;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AValue: string); overload;
    property Value: string read FValue;
  end;

  TPDFArray = class(TPDFDocumentObject)
  private
    FArray: TFPObjectList;
  protected
    procedure Write(const AStream: TStream); override;
    procedure AddItem(const AValue: TPDFObject);
    procedure AddIntArray(S: string); { numbers with spaces between them }
    procedure AddFreeFormArrayValues(S: string);
  public
    constructor Create(const ADocument: TPDFDocument); override;
    destructor Destroy; override;
  end;

  TPDFStream = class(TPDFDocumentObject)
  private
    FCompressionProhibited: Boolean;
    FItems: TFPObjectList;
  protected
    procedure Write(const AStream: TStream); override;
    procedure AddItem(const AValue: TPDFObject);
  public
    constructor Create(const ADocument: TPDFDocument; OwnsObjects: Boolean = True); overload;
    destructor Destroy; override;
    property CompressionProhibited: Boolean read FCompressionProhibited write FCompressionProhibited;
  end;

  TPDFMemoryStream = class(TPDFDocumentObject)
  private
    FBuffer: TMemoryStream;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; AStream: TStream); overload; { a copy of it }
    destructor Destroy; override;
  end;

  TPDFEmbeddedFont = class(TPDFDocumentObject)
  private
    FTxtFont: Integer;
    FTxtSize: string;
    FPage: TPDFPage;
    function GetPointSize: Integer;
    class function WriteData(const ADocument: TPDFDocument; ASrc, AStream: TStream): Int64;
  protected
    procedure Write(const AStream: TStream); override;
    class function WriteEmbeddedFont(const ADocument: TPDFDocument; const Src: TMemoryStream;
      const AStream: TStream): Int64;
    class function WriteEmbeddedSubsetFont(const ADocument: TPDFDocument; const AFontNum: Integer;
      const AOutStream: TStream): Int64;
  public
    constructor Create(const ADocument: TPDFDocument; const APage: TPDFPage; const AFont: Integer;
      const ASize: string); overload;
    property FontIndex: Integer read FTxtFont;
    property PointSize: Integer read GetPointSize;
    property Page: TPDFPage read FPage;
  end;

  TPDFBaseText = class(TPDFDocumentObject)
  private
    FX, FY: TPDFFloat;
    FFont: TPDFEmbeddedFont;
    FDegrees: Single;
    FUnderline: Boolean;
    FColor: TARGBColor;
    FStrikeThrough: Boolean;
    procedure Place(const AX, AY: TPDFFloat; const AFont: TPDFEmbeddedFont; const ADegrees: Single;
      const AUnderline, AStrikethrough: Boolean);
    procedure WriteText(AString: TPDFObject; const AText: string; AStream: TStream);
  protected
    { the text's width and a capital's height, in points }
    procedure Measure(const AText: string; out AWidth, AHeight: Single); virtual;
  public
    constructor Create(const ADocument: TPDFDocument); override;
    property X: TPDFFloat read FX write FX;
    property Y: TPDFFloat read FY write FY;
    property Font: TPDFEmbeddedFont read FFont write FFont;
    property Degrees: Single read FDegrees write FDegrees;
    property Underline: Boolean read FUnderline write FUnderline;
    property Color: TARGBColor read FColor write FColor;
    property StrikeThrough: Boolean read FStrikeThrough write FStrikeThrough;
  end;

  { text in a standard font }
  TPDFText = class(TPDFBaseText)
  private
    FString: TPDFString;
    FText: string;
  protected
    procedure Write(const AStream: TStream); override;
    procedure Measure(const AText: string; out AWidth, AHeight: Single); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AX, AY: TPDFFloat; const AText: AnsiString;
      const AFont: TPDFEmbeddedFont; const ADegrees: Single; const AUnderline: Boolean;
      const AStrikethrough: Boolean); overload;
    destructor Destroy; override;
    property Text: TPDFString read FString;
  end;

  { and in a TrueType one }
  TPDFUTF8Text = class(TPDFBaseText)
  private
    FString: TPDFUTF8String;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AX, AY: TPDFFloat; const AText: UTF8String;
      const AFont: TPDFEmbeddedFont; const ADegrees: Single; const AUnderline: Boolean;
      const AStrikethrough: Boolean); overload;
    destructor Destroy; override;
    property Text: TPDFUTF8String read FString;
  end;

  TPDFUTF16Text = class(TPDFBaseText)
  private
    FString: TPDFUTF16String;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AX, AY: TPDFFloat; const AText: UnicodeString;
      const AFont: TPDFEmbeddedFont; const ADegrees: Single; const AUnderline: Boolean;
      const AStrikethrough: Boolean); overload;
    destructor Destroy; override;
    property Text: TPDFUTF16String read FString;
  end;

  { AStroke (here and below): draw it at once; if not, it is a part of the path that is being made }
  TPDFLineSegment = class(TPDFDocumentObject)
  private
    FWidth: TPDFFloat;
    FStroke: Boolean;
    P1, P2: TPDFCoord;
  protected
    procedure Write(const AStream: TStream); override;
  public
    class function Command(APos: TPDFCoord): string; overload;
    class function Command(x1, y1: TPDFFloat): string; overload;
    class function Command(APos1, APos2: TPDFCoord): string; overload;
    constructor Create(const ADocument: TPDFDocument; const AWidth, X1, Y1, X2, Y2: TPDFFloat;
      const AStroke: Boolean = True); overload;
  end;

  TPDFRectangle = class(TPDFDocumentObject)
  private
    FWidth: TPDFFloat;
    FCorner, FDimensions: TPDFCoord;
    FFill, FStroke: Boolean;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const APosX, APosY, AWidth, AHeight, ALineWidth: TPDFFloat;
      const AFill, AStroke: Boolean); overload;
  end;

  TPDFRoundedRectangle = class(TPDFDocumentObject)
  private
    FWidth, FRadius: TPDFFloat;
    FCorner, FDimensions: TPDFCoord;
    FFill, FStroke: Boolean;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const APosX, APosY, AWidth, AHeight, ARadius,
      ALineWidth: TPDFFloat; const AFill, AStroke: Boolean); overload;
  end;

  { a Bezier curve with two control points }
  TPDFCurveC = class(TPDFDocumentObject)
  private
    FCtrl1, FCtrl2, FTo: TPDFCoord;
    FWidth: TPDFFloat;
    FStroke: Boolean;
  protected
    procedure Write(const AStream: TStream); override;
  public
    class function Command(const xCtrl1, yCtrl1, xCtrl2, yCtrl2, xTo, yTo: TPDFFloat): string; overload;
    class function Command(const ACtrl1, ACtrl2, ATo3: TPDFCoord): string; overload;
    constructor Create(const ADocument: TPDFDocument; const xCtrl1, yCtrl1, xCtrl2, yCtrl2, xTo, yTo,
      AWidth: TPDFFloat; AStroke: Boolean = True); overload;
    constructor Create(const ADocument: TPDFDocument; const ACtrl1, ACtrl2, ATo3: TPDFCoord; AWidth: TPDFFloat;
      AStroke: Boolean = True); overload;
  end;

  { the first control point is where the path is }
  TPDFCurveV = class(TPDFDocumentObject)
  private
    FP2, FP3: TPDFCoord;
    FWidth: TPDFFloat;
    FStroke: Boolean;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const X2, Y2, X3, Y3, AWidth: TPDFFloat;
      AStroke: Boolean = True); overload;
    constructor Create(const ADocument: TPDFDocument; const AP2, AP3: TPDFCoord; AWidth: TPDFFloat;
      AStroke: Boolean = True); overload;
  end;

  { the second one is where the curve ends }
  TPDFCurveY = class(TPDFDocumentObject)
  private
    FP1, FP3: TPDFCoord;
    FWidth: TPDFFloat;
    FStroke: Boolean;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const X1, Y1, X3, Y3, AWidth: TPDFFloat;
      AStroke: Boolean = True); overload;
    constructor Create(const ADocument: TPDFDocument; const AP1, AP3: TPDFCoord; AWidth: TPDFFloat;
      AStroke: Boolean = True); overload;
  end;

  { in the rectangle whose lower left corner APosX and APosY are }
  TPDFEllipse = class(TPDFDocumentObject)
  private
    FCorner, FDimensions: TPDFCoord;
    FFill, FStroke: Boolean;
    FLineWidth: TPDFFloat;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const APosX, APosY, AWidth, AHeight, ALineWidth: TPDFFloat;
      const AFill: Boolean = True; AStroke: Boolean = True); overload;
  end;

  TPDFSurface = class(TPDFDocumentObject)
  private
    FPoints: TPDFCoordArray;
    FFill, FClose: Boolean;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const APoints: TPDFCoordArray; AClose: Boolean;
      AFill: Boolean = True); overload;
  end;

  { the document's picture ANumber }
  TPDFImage = class(TPDFDocumentObject)
  private
    FNumber: Integer;
    FPos, FSize: TPDFCoord;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const ALeft, ABottom, AWidth, AHeight: TPDFFloat;
      ANumber: Integer); overload;
  end;

  TPDFLineStyle = class(TPDFDocumentObject)
  private
    FStyle: TPDFPenStyle;
    FPhase: Integer;
    FLineWidth: TPDFFloat;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; AStyle: TPDFPenStyle; APhase: Integer;
      ALineWidth: TPDFFloat); overload;
  end;

  { AStroke: the pen's; not: what fills shapes, and the text's }
  TPDFColor = class(TPDFDocumentObject)
  private
    FStroke: Boolean;
    FColor: TARGBColor;
  protected
    procedure Write(const AStream: TStream); override;
  public
    class function Command(const AStroke: Boolean; const AColor: TARGBColor): string;
    constructor Create(const ADocument: TPDFDocument; const AStroke: Boolean; AColor: TARGBColor); overload;
    property Color: TARGBColor read FColor;
  end;

  TPDFDictionaryItem = class(TPDFDocumentObject)
  private
    FKey: TPDFName;
    FObj: TPDFObject;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AKey: string; const AValue: TPDFObject); overload;
    destructor Destroy; override;
    property Value: TPDFObject read FObj;
  end;

  TPDFDictionary = class(TPDFDocumentObject)
  private
    FElements: TFPObjectList;
    function GetE(AIndex: Integer): TPDFDictionaryItem;
    function GetEC: Integer;
    function GetV(AIndex: Integer): TPDFObject;
    procedure Put(const AKey: string; const AValue: TPDFObject);
  protected
    procedure AddElement(const AKey: string; const AValue: TPDFObject);
    procedure AddName(const AKey, AName: string; const AMustEscape: Boolean = True);
    procedure AddInteger(const AKey: string; AInteger: Integer);
    procedure AddReference(const AKey: string; AReference: Integer);
    procedure AddString(const AKey, AString: string);
    function IndexOfKey(const AValue: string): Integer;
    procedure Write(const AStream: TStream); override;
    procedure WriteDictionary(const AObject: Integer; const AStream: TStream);
  public
    constructor Create(const ADocument: TPDFDocument); override;
    destructor Destroy; override;
    function LastElement: TPDFDictionaryItem;
    function LastValue: TPDFObject;
    { not there: nil, or (ByName) an EPDF }
    function FindElement(const AKey: string): TPDFDictionaryItem;
    function FindValue(const AKey: string): TPDFObject;
    function ElementByName(const AKey: string): TPDFDictionaryItem;
    function ValueByName(const AKey: string): TPDFObject;
    property Elements[AIndex: Integer]: TPDFDictionaryItem read GetE;
    property Values[AIndex: Integer]: TPDFObject read GetV;
    property ElementCount: Integer read GetEC;
  end;

  { One of the file's numbered objects: a dictionary, and for some a stream of data after it. }
  TPDFXRef = class(TPDFDocumentObject)
  private type
    TData = (xdStream, xdImage, xdMask, xdFont);
  private
    FOffset: Integer;
    FDict: TPDFDictionary;
    FStream: TPDFStream;
    FData: TData; { the data: FStream's, or the picture's, its mask's or the font's file, number FNumber }
    FNumber: Integer;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument); override;
    destructor Destroy; override;
    property Offset: Integer read FOffset write FOffset;
    property Dict: TPDFDictionary read FDict;
  end;

  { about the document; to be set before StartDocument }
  TPDFInfos = class(TPersistent)
  private
    FApplicationName, FAuthor, FProducer, FTitle, FKeywords: string;
    FCreationDate: TDateTime;
  public
    constructor Create; virtual;
    procedure Assign(Source: TPersistent); override;
    property Author: string read FAuthor write FAuthor;
    property Title: string read FTitle write FTitle;
    property ApplicationName: string read FApplicationName write FApplicationName;
    property Producer: string read FProducer write FProducer;
    property CreationDate: TDateTime read FCreationDate write FCreationDate;
    property Keywords: string read FKeywords write FKeywords;
  end;

  TPDFPage = class(TPDFDocumentObject)
  private
    FObjects: TObjectList;
    FOrientation: TPDFPaperOrientation;
    FPaper: TPDFPaper;
    FPaperType: TPDFPaperType;
    FUnitOfMeasure: TPDFUnitOfMeasure;
    FMatrix: TPDFMatrix;
    FAnnots: TPDFAnnotList;
    FLastFont: TPDFEmbeddedFont;
    FLastFontColor: TARGBColor;
    procedure CalcPaperSize;
    function GetO(AIndex: Integer): TPDFObject;
    function GetObjectCount: Integer;
    function CreateAnnotList: TPDFAnnotList; virtual;
    procedure SetOrientation(AValue: TPDFPaperOrientation);
    procedure SetPaper(const AValue: TPDFPaper);
    procedure SetPaperType(AValue: TPDFPaperType);
    procedure SetUnitOfMeasure(AValue: TPDFUnitOfMeasure);
    function Place(X, Y: TPDFFloat): TPDFCoord;
    function Extent(W, H: TPDFFloat): TPDFCoord;
    function Turn(const ADegrees: Single; var APos: TPDFCoord): Boolean;
    procedure AddTurned(AObject: TPDFObject; ATurned: Boolean);
  protected
    procedure AdjustMatrix; virtual;
    procedure DoUnitConversion(var APoint: TPDFCoord); virtual;
    procedure CreateStdFontText(X, Y: TPDFFloat; AText: AnsiString; const AFont: TPDFEmbeddedFont;
      const ADegrees: Single; const AUnderline: Boolean; const AStrikethrough: Boolean); virtual;
    procedure CreateTTFFontText(X, Y: TPDFFloat; AText: UTF8String; const AFont: TPDFEmbeddedFont;
      const ADegrees: Single; const AUnderline: Boolean; const AStrikethrough: Boolean); virtual;
  public
    constructor Create(const ADocument: TPDFDocument); override;
    destructor Destroy; override;
    procedure AddObject(AObject: TPDFObject); { then the page's }
    { the font, colours and pen of what comes after }
    procedure SetFont(AFontIndex: Integer; AFontSize: Integer); virtual;
    procedure SetColor(AColor: TARGBColor; AStroke: Boolean = True); virtual;
    procedure SetPenStyle(AStyle: TPDFPenStyle; const ALineWidth: TPDFFloat = 1.0); virtual;
    procedure SetLineStyle(AIndex: Integer; AStroke: Boolean = True); overload;
    procedure SetLineStyle(S: TPDFLineStyleDef; AStroke: Boolean = True); overload;
    { X, Y: the start of the text's base line; ADegrees: turned to the left }
    procedure WriteText(X, Y: TPDFFloat; AText: UTF8String; const ADegrees: Single = 0.0;
      const AUnderline: Boolean = False; const AStrikethrough: Boolean = False); overload;
    procedure WriteText(APos: TPDFCoord; AText: UTF8String; const ADegrees: Single = 0.0;
      const AUnderline: Boolean = False; const AStrikethrough: Boolean = False); overload;
    { line widths are in points }
    procedure DrawLine(X1, Y1, X2, Y2, ALineWidth: TPDFFloat; const AStroke: Boolean = True); overload;
    procedure DrawLine(APos1, APos2: TPDFCoord; ALineWidth: TPDFFloat; const AStroke: Boolean = True); overload;
    procedure DrawLineStyle(X1, Y1, X2, Y2: TPDFFloat; AStyle: Integer); overload;
    procedure DrawLineStyle(APos1, APos2: TPDFCoord; AStyle: Integer); overload;
    { shapes and pictures: X, Y is their lower left corner }
    procedure DrawRect(const X, Y, W, H, ALineWidth: TPDFFloat; const AFill, AStroke: Boolean;
      const ADegrees: Single = 0.0); overload;
    procedure DrawRect(const APos: TPDFCoord; const W, H, ALineWidth: TPDFFloat; const AFill, AStroke: Boolean;
      const ADegrees: Single = 0.0); overload;
    procedure DrawRoundedRect(const X, Y, W, H, ARadius, ALineWidth: TPDFFloat; const AFill, AStroke: Boolean;
      const ADegrees: Single = 0.0);
    { a picture in a size of points, or of the page's units }
    procedure DrawImageRawSize(const X, Y: TPDFFloat; const APixelWidth, APixelHeight, ANumber: Integer;
      const ADegrees: Single = 0.0); overload;
    procedure DrawImageRawSize(const APos: TPDFCoord; const APixelWidth, APixelHeight, ANumber: Integer;
      const ADegrees: Single = 0.0); overload;
    procedure DrawImage(const X, Y: TPDFFloat; const AWidth, AHeight: TPDFFloat; const ANumber: Integer;
      const ADegrees: Single = 0.0); overload;
    procedure DrawImage(const APos: TPDFCoord; const AWidth, AHeight: TPDFFloat; const ANumber: Integer;
      const ADegrees: Single = 0.0); overload;
    procedure DrawEllipse(const APosX, APosY, AWidth, AHeight, ALineWidth: TPDFFloat; const AFill: Boolean = True;
      AStroke: Boolean = True; const ADegrees: Single = 0.0); overload;
    procedure DrawEllipse(const APos: TPDFCoord; const AWidth, AHeight, ALineWidth: TPDFFloat;
      const AFill: Boolean = True; AStroke: Boolean = True; const ADegrees: Single = 0.0); overload;
    { paths: what these two and the next ones make is drawn by StrokePath, FillStrokePath ... }
    procedure DrawPolygon(const APoints: array of TPDFCoord; const ALineWidth: TPDFFloat);
    procedure DrawPolyLine(const APoints: array of TPDFCoord; const ALineWidth: TPDFFloat);
    procedure ResetPath;
    procedure ClipPath;
    procedure ClosePath;
    procedure ClosePathStroke;
    procedure StrokePath;
    procedure FillStrokePath;
    procedure FillEvenOddStrokePath;
    { puts the colours, the pen, the clipping away, and gets them back }
    procedure PushGraphicsStack;
    procedure PopGraphicsStack;
    procedure MoveTo(x, y: TPDFFloat); overload;
    procedure MoveTo(APos: TPDFCoord); overload;
    { Bezier curves from where the path is; V, Y: see TPDFCurveV, TPDFCurveY }
    procedure CubicCurveTo(const xCtrl1, yCtrl1, xCtrl2, yCtrl2, xTo, yTo, ALineWidth: TPDFFloat;
      AStroke: Boolean = True); overload;
    procedure CubicCurveTo(ACtrl1, ACtrl2, ATo: TPDFCoord; const ALineWidth: TPDFFloat;
      AStroke: Boolean = True); overload;
    procedure CubicCurveToV(xCtrl2, yCtrl2, xTo, yTo: TPDFFloat; const ALineWidth: TPDFFloat;
      AStroke: Boolean = True); overload;
    procedure CubicCurveToV(ACtrl2, ATo: TPDFCoord; const ALineWidth: TPDFFloat; AStroke: Boolean = True); overload;
    procedure CubicCurveToY(xCtrl1, yCtrl1, xTo, yTo: TPDFFloat; const ALineWidth: TPDFFloat;
      AStroke: Boolean = True); overload;
    procedure CubicCurveToY(ACtrl1, ATo: TPDFCoord; const ALineWidth: TPDFFloat; AStroke: Boolean = True); overload;
    { a part of the page that opens AURI when it is clicked }
    procedure AddExternalLink(const APosX, APosY, AWidth, AHeight: TPDFFloat; const AURI: string;
      ABorder: Boolean = False);
    function GetPaperHeight: TPDFFloat; { in the page's units }
    function HasImages: Boolean;
    property PaperType: TPDFPaperType read FPaperType write SetPaperType default ptA4;
    property Orientation: TPDFPaperOrientation read FOrientation write SetOrientation;
    property Paper: TPDFPaper read FPaper write SetPaper; { with PaperType ptCustom }
    property UnitOfMeasure: TPDFUnitOfMeasure read FUnitOfMeasure write SetUnitOfMeasure default uomMillimeters;
    property ObjectCount: Integer read GetObjectCount;
    property Objects[AIndex: Integer]: TPDFObject read GetO; default;
    property LastFont: TPDFEmbeddedFont read FLastFont;
    property Matrix: TPDFMatrix read FMatrix write FMatrix;
    property Annots: TPDFAnnotList read FAnnots;
  end;
  TPDFPageClass = class of TPDFPage;

  { some of the document's pages, in the order they are to have }
  TPDFSection = class(TCollectionItem)
  private
    FTitle: string;
    FPages: TFPList;
    function GetP(AIndex: Integer): TPDFPage;
    function GetPC: Integer;
  public
    destructor Destroy; override;
    procedure AddPage(APage: TPDFPage);
    property Title: string read FTitle write FTitle;
    property Pages[AIndex: Integer]: TPDFPage read GetP;
    property PageCount: Integer read GetPC;
  end;

  TPDFSectionList = class(TCollection)
  private
    function GetS(AIndex: Integer): TPDFSection;
  public
    function AddSection: TPDFSection;
    property Section[AIndex: Integer]: TPDFSection read GetS; default;
  end;

  TPDFFont = class(TCollectionItem)
  private
    FIsStdFont: Boolean;
    FName: string;
    FFontFilename: string;
    FTrueTypeFile: TTFFileInfo;
    FTextMappingList: TTextMappingList;
    FSubsetFont: TStream;
    procedure SetFontFilename(AValue: string);
    procedure GenerateSubsetFont;
  public
    destructor Destroy; override;
    { the numbers of the text's glyphs, four hexadecimal digits each }
    function GetGlyphIndices(const AText: UnicodeString): AnsiString;
    procedure AddTextToMappingList(const AText: UnicodeString);
    property FontFile: string read FFontFilename write SetFontFilename;
    property Name: string read FName write FName;
    property TextMapping: TTextMappingList read FTextMappingList; { the characters used }
    property IsStdFont: Boolean read FIsStdFont write FIsStdFont;
    property SubsetFont: TStream read FSubsetFont;
  end;

  TPDFTrueTypeCharWidths = class(TPDFDocumentObject)
  private
    FEmbeddedFontNum: Integer;
    FFontIndex: Integer;
  protected
    procedure Write(const AStream: TStream); override;
  public
    constructor Create(const ADocument: TPDFDocument; const AEmbeddedFontNum: Integer); overload;
    property EmbeddedFontNum: Integer read FEmbeddedFontNum;
    property FontIndex: Integer read FFontIndex write FFontIndex;
  end;

  TPDFFontDefs = class(TCollection)
  private
    function GetF(AIndex: Integer): TPDFFont;
  public
    function FindFont(const AName: string): Integer; { -1: none }
    function AddFontDef: TPDFFont;
    property FontDefs[AIndex: Integer]: TPDFFont read GetF; default;
  end;

  TPDFPages = class(TPDFDocumentObject)
  private
    FList: TFPObjectList;
    FPageClass: TPDFPageClass;
    function GetP(AIndex: Integer): TPDFPage;
    function GetPageCount: Integer;
  public
    constructor Create(const ADocument: TPDFDocument); override; overload;
    destructor Destroy; override;
    function AddPage: TPDFPage;
    procedure Add(APage: TPDFPage);
    property Count: Integer read GetPageCount;
    property Pages[AIndex: Integer]: TPDFPage read GetP; default;
    property PageClass: TPDFPageClass read FPageClass write FPageClass;
  end;

  TPDFAnnot = class(TPDFObject)
  private
    FLeft, FBottom, FWidth, FHeight: TPDFFloat;
    FURI: string;
    FBorder: Boolean;
  public
    constructor Create(const ADocument: TPDFDocument); override; overload;
    constructor Create(const ADocument: TPDFDocument; const ALeft, ABottom, AWidth, AHeight: TPDFFloat;
      const AURI: string; const ABorder: Boolean = False); overload;
  end;

  TPDFAnnotList = class(TPDFDocumentObject)
  private
    FList: TFPObjectList;
    function GetAnnot(AIndex: Integer): TPDFAnnot;
  public
    destructor Destroy; override;
    function AddAnnot: TPDFAnnot;
    function Count: Integer;
    procedure Add(AAnnot: TPDFAnnot);
    property Annots[AIndex: Integer]: TPDFAnnot read GetAnnot; default;
  end;

  TPDFImageCompression = (icNone, icDeflate, icJPEG);
  TPDFImageStreamOption = (isoCompressed, isoTransparent);
  TPDFImageStreamOptions = set of TPDFImageStreamOption;

  { A picture: its pixels three bytes each, or a JPEG file; and its mask, one byte a pixel. }
  TPDFImageItem = class(TCollectionItem)
  private
    FImage: TFPCustomImage;
    FOwnsImage: Boolean;
    FStreamed, FStreamedMask: TBytes;
    FCompression, FCompressionMask: TPDFImageCompression;
    FWidth, FHeight: Integer;
    FColors: Integer; { a JPEG's: 1 grey, 4 CMYK, -4 the same with the most ink 0 }
    function GetHasMask: Boolean;
    function GetHeight: Integer;
    function GetStreamed: TBytes;
    function GetStreamedMask: TBytes;
    function GetWidth: Integer;
    procedure SetImage(AValue: TFPCustomImage);
    procedure SetStreamed(AValue: TBytes);
  protected
    function WriteStream(const AStreamedData: TBytes; AStream: TStream): Int64; virtual;
  public
    destructor Destroy; override;
    procedure CreateStreamedData(AUseCompression: Boolean); overload;
    procedure CreateStreamedData(aOptions: TPDFImageStreamOptions); overload;
    procedure DetachImage;
    procedure SetStreamedMask(const AValue: TBytes; const ACompression: TPDFImageCompression);
    function WriteImageStream(AStream: TStream): Int64;
    function WriteMaskStream(AStream: TStream): Int64;
    function Equals(AImage: TFPCustomImage): Boolean; reintroduce;
    property Image: TFPCustomImage read FImage write SetImage;
    property StreamedData: TBytes read GetStreamed write SetStreamed;
    property StreamedMask: TBytes read GetStreamedMask;
    property OwnsImage: Boolean read FOwnsImage write FOwnsImage;
    property Width: Integer read GetWidth;
    property Height: Integer read GetHeight;
    property HasMask: Boolean read GetHasMask;
  end;

  TPDFImages = class(TCollection)
  private
    FOwner: TPDFDocument;
    function GetI(AIndex: Integer): TPDFImageItem;
  protected
    function GetOwner: TPersistent; override;
  public
    constructor Create(AOwner: TPDFDocument; AItemClass: TCollectionItemClass);
    function AddImageItem: TPDFImageItem;
    { these three: the picture's number }
    function AddJPEGStream(const AStream: TStream; Width, Height: Integer): Integer;
    function AddFromStream(const AStream: TStream; Handler: TFPCustomImageReaderClass;
      KeepImage: Boolean = False): Integer;
    function AddFromFile(const AFileName: string; KeepImage: Boolean = False): Integer;
    property Images[AIndex: Integer]: TPDFImageItem read GetI; default;
    property Owner: TPDFDocument read FOwner;
  end;

  { the document's properties in XML }
  TXMPStream = class(TPDFDocumentObject)
  protected
    procedure Write(const AStream: TStream); override;
  end;

  TPDFFontNumBaseObject = class(TPDFDocumentObject)
  protected
    FFontNum: Integer;
  public
    constructor Create(const ADocument: TPDFDocument; const AFontNum: Integer); overload;
    property FontNum: Integer read FFontNum;
  end;

  { which character each glyph of a font is, for searching and copying }
  TPDFToUnicode = class(TPDFFontNumBaseObject)
  protected
    procedure Write(const AStream: TStream); override;
  end;

  { a glyph's number in the subset }
  TCIDToGIDMap = class(TPDFFontNumBaseObject)
  protected
    procedure Write(const AStream: TStream); override;
  end;

  { the glyphs a subset has, a bit for each }
  TPDFCIDSet = class(TPDFFontNumBaseObject)
  protected
    procedure Write(const AStream: TStream); override;
  end;

  TPDFLineStyleDef = class(TCollectionItem)
  private
    FColor: TARGBColor;
    FLineWidth: TPDFFloat;
    FPenStyle: TPDFPenStyle;
  public
    procedure Assign(Source: TPersistent); override;
  published
    property LineWidth: TPDFFloat read FLineWidth write FLineWidth;
    property Color: TARGBColor read FColor write FColor default clBlack;
    property PenStyle: TPDFPenStyle read FPenStyle write FPenStyle default ppsSolid;
  end;

  TPDFLineStyleDefs = class(TCollection)
  private
    function GetI(AIndex: Integer): TPDFLineStyleDef;
  public
    function AddLineStyleDef: TPDFLineStyleDef;
    property Defs[AIndex: Integer]: TPDFLineStyleDef read GetI; default;
  end;

  TPDFDocument = class(TComponent)
  private
    FCatalogue: Integer;
    FCurrentColor: string;
    FCurrentWidth: string;
    FLineCapStyle: TPDFLineCapStyle;
    FDefaultOrientation: TPDFPaperOrientation;
    FDefaultPaperType: TPDFPaperType;
    FFontDirectory: string;
    FFontFiles: TStrings;
    FFonts: TPDFFontDefs;
    FImages: TPDFImages;
    FInfos: TPDFInfos;
    FLineStyleDefs: TPDFLineStyleDefs;
    FObjectCount: Integer;
    FOptions: TPDFOptions;
    FPages: TPDFPages;
    FPageLayout: TPDFPageLayout;
    FSections: TPDFSectionList;
    FTrailer: TPDFDictionary;
    FGlobalXRefs: TFPObjectList;
    FUnitOfMeasure: TPDFUnitOfMeasure;
    FPageRefs: array of Integer; { the numbers of the pages' objects, the last one made last }
    FBuilt: Boolean;             { SaveToStream has made all objects }
    FFixed: Integer;             { how many there were before }
    FAnnotCount: Integer;
    function GetX(AIndex: Integer): TPDFXRef;
    function GetXC: Integer;
    function GetTotalAnnotsCount: Integer;
    function GetFontNamePrefix(const AFontNum: Integer): string;
    function FontBaseName(AFontNum: Integer): string;
    procedure AddToPages(const ADictionary, AName: string; ANum: Integer);
    procedure WriteData(AXRef: TPDFXRef; const AStream: TStream);
    procedure ClearObjects;
    procedure SetFontFiles(AValue: TStrings);
    procedure SetFonts(AValue: TPDFFontDefs);
    procedure SetInfos(AValue: TPDFInfos);
    procedure SetLineStyles(AValue: TPDFLineStyleDefs);
    procedure SetOptions(aValue: TPDFOptions);
  protected
    { a descendant may make its own kinds of these }
    function CreatePDFPages: TPDFPages; virtual;
    function CreateLineStyles: TPDFLineStyleDefs; virtual;
    function CreateFontDefs: TPDFFontDefs; virtual;
    function CreatePDFImages: TPDFImages; virtual;
    function CreatePDFInfos: TPDFInfos; virtual;
    function CreateSectionList: TPDFSectionList; virtual;
    { The file's objects; the functions return an object's number. NextSect and PrevSect, NextOutline and PrevOutLine
      are the entry before this one (whose Next, and this one's Prev, are to be set). }
    function CreateSectionOutLine(const SectionIndex, OutLineRoot, ParentOutLine, NextSect,
      PrevSect: Integer): Integer; virtual;
    function CreateSectionsOutLine: Integer; virtual;
    function CreateSectionPageOutLine(const S: TPDFSection; const PageOutLine, PageIndex, NewPage, ParentOutline,
      NextOutline, PrevOutLine: Integer): Integer; virtual;
    procedure AddFontNameToPages(const AName: string; ANum: Integer);
    procedure WriteXRefTable(const AStream: TStream);
    procedure WriteObject(const AObject: Integer; const AStream: TStream);
    procedure CreateRefTable; virtual;
    procedure CreateTrailer; virtual;
    procedure CreateFontEntries; virtual;
    procedure CreateImageEntries; virtual;
    procedure CreateAnnotEntries(const APageNum: Integer; const APageDict: TPDFDictionary); virtual;
    function CreateContentsEntry(const APageNum: Integer): Integer; virtual;
    function CreateCatalogEntry: Integer; virtual;
    procedure CreateInfoEntry(UseUTF16: Boolean); virtual;
    procedure CreateMetadataEntry; virtual;
    procedure CreateTrailerID; virtual;
    procedure CreatePreferencesEntry; virtual;
    function CreatePagesEntry(Parent: Integer): Integer; virtual;
    function CreatePageEntry(Parent, PageNum: Integer): Integer; virtual;
    function CreateOutlines: Integer; virtual;
    function CreateOutlineEntry(Parent, SectNo, PageNo: Integer; ATitle: string): Integer; virtual;
    function LoadFont(AFont: TPDFFont): Boolean;
    procedure CreateStdFont(EmbeddedFontName: string; EmbeddedFontNum: Integer); virtual;
    procedure CreateTTFFont(const EmbeddedFontNum: Integer); virtual;
    procedure CreateTTFDescendantFont(const EmbeddedFontNum: Integer); virtual;
    procedure CreateTTFCIDSystemInfo; virtual;
    procedure CreateTp1Font(const EmbeddedFontNum: Integer); virtual;
    procedure CreateFontDescriptor(const EmbeddedFontNum: Integer); virtual;
    procedure CreateToUnicode(const AFontNum: Integer); virtual;
    procedure CreateFontFileEntry(const AFontNum: Integer); virtual;
    procedure CreateCIDSet(const AFontNum: Integer); virtual;
    procedure CreateImageEntry(ImgWidth, ImgHeight, NumImg: Integer; out ImageDict: TPDFDictionary); virtual;
    procedure CreateImageMaskEntry(ImgWidth, ImgHeight, NumImg: Integer; ImageDict: TPDFDictionary); virtual;
    function CreateAnnotEntry(const APageNum, AnnotNum: Integer): Integer; virtual;
    function CreateCIDToGIDMap(const AFontNum: Integer): Integer; virtual;
    procedure CreatePageStream(APage: TPDFPage; PageNum: Integer);
    function CreateString(const AValue: string): TPDFString;
    function CreateUTF16String(const AValue: UnicodeString; const AFontIndex: Integer): TPDFUTF16String;
    function CreateUTF8String(const AValue: UTF8String; const AFontIndex: Integer): TPDFUTF8String;
    function CreateGlobalXRef: TPDFXRef;
    function AddGlobalXRef(AXRef: TPDFXRef): Integer;
    { by the name that is a dictionary's first value: 'Catalog' }
    function IndexOfGlobalXRef(const AValue: string): Integer;
    function FindGlobalXRef(const AName: string): TPDFXRef;
    function GlobalXRefByName(const AName: string): TPDFXRef;
    property GlobalXRefs[AIndex: Integer]: TPDFXRef read GetX;
    property GlobalXRefCount: Integer read GetXC;
    property CurrentColor: string read FCurrentColor write FCurrentColor;
    property CurrentWidth: string read FCurrentWidth write FCurrentWidth;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure StartDocument;
    procedure Reset; { no pages, sections, fonts, pictures, line styles }
    procedure SaveToStream(const AStream: TStream); virtual;
    procedure SaveToFile(const AFileName: string);
    function IsStandardPDFFont(AFontName: string): Boolean;
    function CreateEmbeddedFont(const APage: TPDFPage; AFontIndex, AFontSize: Integer): TPDFEmbeddedFont;
    function CreateText(X, Y: TPDFFloat; AText: AnsiString; const AFont: TPDFEmbeddedFont; const ADegrees: Single;
      const AUnderline: Boolean; const AStrikethrough: Boolean): TPDFText; overload;
    function CreateText(X, Y: TPDFFloat; AText: UTF8String; const AFont: TPDFEmbeddedFont; const ADegrees: Single;
      const AUnderline: Boolean; const AStrikethrough: Boolean): TPDFUTF8Text; overload;
    function CreateRectangle(const X, Y, W, H, ALineWidth: TPDFFloat; const AFill, AStroke: Boolean): TPDFRectangle;
    function CreateRoundedRectangle(const X, Y, W, H, ARadius, ALineWidth: TPDFFloat;
      const AFill, AStroke: Boolean): TPDFRoundedRectangle;
    function CreateColor(AColor: TARGBColor; AStroke: Boolean): TPDFColor;
    function CreateBoolean(AValue: Boolean): TPDFBoolean;
    function CreateInteger(AValue: Integer): TPDFInteger;
    function CreateReference(AValue: Integer): TPDFReference;
    function CreateLineStyle(APenStyle: TPDFPenStyle; const ALineWidth: TPDFFloat): TPDFLineStyle;
    function CreateName(AValue: string; const AMustEscape: Boolean = True): TPDFName;
    function CreateStream(OwnsObjects: Boolean = True): TPDFStream;
    function CreateDictionary: TPDFDictionary;
    function CreateXRef: TPDFXRef;
    function CreateArray: TPDFArray;
    function CreateImage(const ALeft, ABottom, AWidth, AHeight: TPDFFloat; ANumber: Integer): TPDFImage;
    { a standard font; a TrueType font's file, whose folder is FontDirectory if it says none. The font's number; a
      font of that name that is there already is that one }
    function AddFont(AName: string): Integer; overload;
    function AddFont(AFontFile: string; AName: string): Integer; overload;
    function AddLineStyleDef(ALineWidth: TPDFFloat; AColor: TARGBColor = clBlack;
      APenStyle: TPDFPenStyle = ppsSolid): Integer;
    { the colour profile the document is made for; sRGB, as PDF/A asks }
    procedure AddOutputIntent(const Subtype, OutputConditionIdentifier, Info: string; ICCProfile: TStream);
    procedure AddPDFA1sRGBOutputIntent; virtual;
    property Fonts: TPDFFontDefs read FFonts write SetFonts;
    property Pages: TPDFPages read FPages;
    property Images: TPDFImages read FImages;
    function ImageStreamOptions: TPDFImageStreamOptions;
    property Catalogue: Integer read FCatalogue;
    property Trailer: TPDFDictionary read FTrailer;
    property FontFiles: TStrings read FFontFiles write SetFontFiles;
    property FontDirectory: string read FFontDirectory write FFontDirectory;
    property Sections: TPDFSectionList read FSections;
    property ObjectCount: Integer read FObjectCount;
    property LineCapStyle: TPDFLineCapStyle read FLineCapStyle write FLineCapStyle;
  published
    property Options: TPDFOptions read FOptions write SetOptions;
    property LineStyles: TPDFLineStyleDefs read FLineStyleDefs write SetLineStyles;
    property PageLayout: TPDFPageLayout read FPageLayout write FPageLayout default lSingle;
    property Infos: TPDFInfos read FInfos write SetInfos;
    property DefaultPaperType: TPDFPaperType read FDefaultPaperType write FDefaultPaperType;
    property DefaultOrientation: TPDFPaperOrientation read FDefaultOrientation write FDefaultOrientation;
    property DefaultUnitOfMeasure: TPDFUnitOfMeasure read FUnitOfMeasure write FUnitOfMeasure default uomMillimeters;
  end;

const
  CRLF = #13#10;
  PDF_VERSION = '%PDF-1.3';
  PDF_BINARY_BLOB = '%'#$C3#$A4#$C3#$BC#$C3#$B6#$C3#$9F; { so that it is taken for a binary file }
  PDF_FILE_END = '%%EOF';
  PDF_MAX_GEN_NUM = 65535;
  PDF_UNICODE_HEADER = 'FEFF001B%s001B';
  PDF_LANG_STRING = 'en';
  PDF_NUMBER_MASK = '0.####';

  { height and width, in points }
  PDFPaperSizes: array[TPDFPaperType, 0..1] of Integer = ((0, 0), (842, 595), (595, 420), (792, 612), (1008, 612),
    (756, 522), (684, 297), (540, 279), (624, 312), (649, 459), (709, 499));

  { top, left, right, bottom }
  PDFPaperPrintables: array[TPDFPaperType, 0..3] of Integer = ((0, 0, 0, 0), (10, 11, 586, 822), (10, 11, 407, 588),
    (13, 13, 599, 780), (13, 13, 599, 996), (14, 13, 508, 744), (13, 13, 284, 672), (13, 13, 266, 528),
    (14, 13, 297, 611), (13, 13, 446, 637), (14, 13, 485, 696));

  PageLayoutNames: array[TPDFPageLayout] of string = ('SinglePage', 'TwoColumnLeft', 'OneColumn');

{ all of AFrom, from its beginning }
procedure CompressStream(AFrom: TStream; ATo: TStream; ACompressLevel: TCompressionLevel = clDefault;
  ASkipHeader: Boolean = False);
procedure CompressString(const AFrom: string; var ATo: string);
procedure DecompressStream(AFrom: TStream; ATo: TStream);

{ to points and back }
function mmToPDF(mm: Single): TPDFFloat;
function PDFTomm(APixels: TPDFFloat): Single;
function cmToPDF(cm: Single): TPDFFloat;
function PDFtoCM(APixels: TPDFFloat): Single;
function InchesToPDF(Inches: Single): TPDFFloat;
function PDFtoInches(APixels: TPDFFloat): Single;

function PDFCoord(x, y: TPDFFloat): TPDFCoord;

implementation

uses
  Math, base64, md5, fpTTFEncodings;

resourcestring
  SNoFontFile = 'Font File "%s" does not exist.';
  SNoElement = 'Error: Dictionary element "%s" not found.';
  SBadSectionPage = 'Error: Invalid section page index.';
  SNoObject = 'Error: no global XRef named "%s".';
  SBadPage = 'Invalid page index: %d';
  SBadAnnot = 'Invalid annot index: %d';
  SNoFont = 'No Font was set - please use SetFont() first.';
  SNoReader = 'Unsupported image format - no image reader available.';
  SNoStdFont = 'Unknown standard PDF font name <%s>.';
  SNoSubset = 'The font <%s> has no subset.';
  SNotStarted = 'StartDocument must be called first.';
  SPageNotInDocument = 'A page of the section "%s" is not in the document''s Pages.';

{$I pdfwidths.inc}
{$I pdficc.inc}

type
  TFontInfoAccess = class(TTFFileInfo); { its protected methods }

var
  Dots: TFormatSettings; { a dot in numbers, whatever the country }

{$I pdfobjs.inc}
{$I pdfpage.inc}
{$I pdfdoc.inc}

initialization
  Dots := DefaultFormatSettings;
  Dots.DecimalSeparator := '.';
  Dots.ThousandSeparator := ',';
  Dots.DateSeparator := '/';
  Dots.TimeSeparator := ':';
end.
