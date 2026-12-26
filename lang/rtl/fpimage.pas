{
  gxPascal: the FPImage unit (Free Pascal's names, our own code): images in memory, and the registry of the units
  that read and write them (FPReadPNG, FPWritePNG, FPReadJPEG, FPWriteJPEG ...).

  A colour is four 16-bit values. TFPMemoryImage keeps a colour for each pixel, or with UsePalette an index into
  its Palette; the TFPCompactImg... classes keep less (8 bits, grey, no alpha).

  An image that is made larger or smaller keeps the pixels that fit, and new ones are transparent black.
}
unit FPImage;

{$MODE OBJFPC}{$H+}

interface

uses
  SysUtils, Classes;

type
  TFPCustomImageReader = class;
  TFPCustomImageReaderClass = class of TFPCustomImageReader;
  TFPCustomImageWriter = class;
  TFPCustomImageWriterClass = class of TFPCustomImageWriter;
  TIHData = class;
  TFPCustomImage = class;

  FPImageException = class(Exception);

  TFPColor = record
    Red, Green, Blue, Alpha: Word;
  end;
  PFPColor = ^TFPColor;

  TColorFormat = (cfMono, cfGray2, cfGray4, cfGray8, cfGray16, cfGray24, cfGrayA8, cfGrayA16, cfGrayA32,
    cfRGB15, cfRGB16, cfRGB24, cfRGB32, cfRGB48, cfRGBA8, cfRGBA16, cfRGBA32, cfRGBA64,
    cfBGR15, cfBGR16, cfBGR24, cfBGR32, cfBGR48, cfABGR8, cfABGR16, cfABGR32, cfABGR64);
  TColorData = QWord;
  PColorData = ^TColorData;

  TDeviceColor = record
    Fmt: TColorFormat;
    Data: TColorData;
  end;

  TFPColorArray = array[0..268435454] of TFPColor;
  PFPColorArray = ^TFPColorArray;

  TFPImgProgressStage = (psStarting, psRunning, psEnding);
  TFPImgProgressEvent = procedure(Sender: TObject; Stage: TFPImgProgressStage; PercentDone: Byte; RedrawNow: Boolean;
    const R: TRect; const Msg: AnsiString; var Continue: Boolean) of object;
  TProgressStage = TFPImgProgressStage;
  TProgressEvent = TFPImgProgressEvent;

  TFPPalette = class
  protected
    FData: PFPColorArray;
    FCount, FCapacity: Integer;
    procedure SetCount(Value: Integer); virtual;
    function GetCount: Integer;
    procedure SetColor(Index: Integer; const Value: TFPColor); virtual;
    function GetColor(Index: Integer): TFPColor;
    procedure SetCapacity(Ind: Integer);
    procedure CheckIndex(Index: Integer); virtual;
    procedure EnlargeData; virtual;
  public
    constructor Create(ACount: Integer);
    destructor Destroy; override;
    procedure Build(Img: TFPCustomImage); virtual;
    procedure Copy(APalette: TFPPalette); virtual;
    procedure Merge(Pal: TFPPalette); virtual;
    function IndexOf(const AColor: TFPColor): Integer; virtual;   { adds a colour it does not have }
    function Add(const Value: TFPColor): Integer; virtual;
    procedure Clear; virtual;
    property Color[Index: Integer]: TFPColor read GetColor write SetColor; default;
    property Count: Integer read GetCount write SetCount;
    property Capacity: Integer read FCapacity write SetCapacity;
  end;

  TFPCustomImage = class(TPersistent)
  private
    FOnProgress: TFPImgProgressEvent;
    FExtra: TStringList;
    FPalette: TFPPalette;
    FHeight, FWidth: Integer;
    procedure SetHeight(Value: Integer);
    procedure SetWidth(Value: Integer);
    procedure SetExtra(const Key: string; const AValue: string);
    function GetExtra(const Key: string): string;
    procedure SetExtraValue(Index: Integer; const AValue: string);
    function GetExtraValue(Index: Integer): string;
    procedure SetExtraKey(Index: Integer; const AValue: string);
    function GetExtraKey(Index: Integer): string;
    procedure CheckIndex(X, Y: Integer);
    procedure CheckPaletteIndex(PalIndex: Integer);
    procedure SetColor(X, Y: Integer; const Value: TFPColor);
    function GetColor(X, Y: Integer): TFPColor;
    procedure SetPixel(X, Y: Integer; Value: Integer);
    function GetPixel(X, Y: Integer): Integer;
    function GetUsePalette: Boolean;
  protected
    procedure SetInternalColor(X, Y: Integer; const Value: TFPColor); virtual;
    function GetInternalColor(X, Y: Integer): TFPColor; virtual;
    procedure SetInternalPixel(X, Y: Integer; Value: Integer); virtual; abstract;
    function GetInternalPixel(X, Y: Integer): Integer; virtual; abstract;
    procedure SetUsePalette(Value: Boolean); virtual;
    procedure Progress(Sender: TObject; Stage: TProgressStage; PercentDone: Byte; RedrawNow: Boolean; const R: TRect;
      const Msg: AnsiString; var Continue: Boolean); virtual;
  public
    constructor Create(AWidth, AHeight: Integer); virtual;
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    { who reads and writes what }
    class function FindHandlerFromStream(Str: TStream): TIHData;
    class function FindReaderFromStream(Str: TStream): TFPCustomImageReaderClass;
    class function FindHandlerFromExtension(Extension: string): TIHData;
    class function FindReaderFromFileName(const FileName: string): TFPCustomImageReaderClass;
    class function FindReaderFromExtension(const Extension: string): TFPCustomImageReaderClass;
    class function FindWriterFromFileName(const FileName: string): TFPCustomImageWriterClass;
    class function FindWriterFromExtension(const Extension: string): TFPCustomImageWriterClass;
    { files and streams }
    procedure LoadFromStream(Str: TStream; Handler: TFPCustomImageReader); overload;
    procedure LoadFromStream(Str: TStream); overload;
    procedure LoadFromFile(const FileName: string; Handler: TFPCustomImageReader); overload;
    function LoadFromFile(const FileName: string): Boolean; overload;
    procedure SaveToStream(Str: TStream; Handler: TFPCustomImageWriter);
    procedure SaveToFile(const FileName: string; Handler: TFPCustomImageWriter); overload;
    function SaveToFile(const FileName: string): Boolean; overload;
    { size and pixels }
    procedure SetSize(AWidth, AHeight: Integer); virtual;
    property Height: Integer read FHeight write SetHeight;
    property Width: Integer read FWidth write SetWidth;
    property Colors[X, Y: Integer]: TFPColor read GetColor write SetColor; default;
    property UsePalette: Boolean read GetUsePalette write SetUsePalette;
    property Palette: TFPPalette read FPalette;
    property Pixels[X, Y: Integer]: Integer read GetPixel write SetPixel;
    { texts that go with the image }
    property Extra[const Key: string]: string read GetExtra write SetExtra;
    property ExtraValue[Index: Integer]: string read GetExtraValue write SetExtraValue;
    property ExtraKey[Index: Integer]: string read GetExtraKey write SetExtraKey;
    procedure RemoveExtra(const Key: string);
    function ExtraCount: Integer;
    property OnProgress: TFPImgProgressEvent read FOnProgress write FOnProgress;
  end;
  TFPCustomImageClass = class of TFPCustomImage;

  TFPIntegerArray = array[0..536870910] of Integer;
  PFPIntegerArray = ^TFPIntegerArray;

  TFPMemoryImage = class(TFPCustomImage)
  protected
    FData: PFPIntegerArray;   { a TFPColor for each pixel, or with a palette an Integer }
    function GetInternalColor(X, Y: Integer): TFPColor; override;
    procedure SetInternalColor(X, Y: Integer; const Value: TFPColor); override;
    procedure SetUsePalette(Value: Boolean); override;
    procedure SetInternalPixel(X, Y: Integer; Value: Integer); override;
    function GetInternalPixel(X, Y: Integer): Integer; override;
  public
    constructor Create(AWidth, AHeight: Integer); override;
    destructor Destroy; override;
    procedure SetSize(AWidth, AHeight: Integer); override;
  end;

  TFPCustomImageHandler = class
  private
    FOnProgress: TFPImgProgressEvent;
    FStream: TStream;
    FImage: TFPCustomImage;
  protected
    procedure Progress(Stage: TProgressStage; PercentDone: Byte; RedrawNow: Boolean; const R: TRect;
      const Msg: AnsiString; var Continue: Boolean); virtual;
    property TheStream: TStream read FStream;
    property TheImage: TFPCustomImage read FImage;
  public
    constructor Create; virtual;
    property OnProgress: TFPImgProgressEvent read FOnProgress write FOnProgress;
  end;

  TFPCustomImageReader = class(TFPCustomImageHandler)
  private
    FDefImageClass: TFPCustomImageClass;
  protected
    procedure InternalRead(Str: TStream; Img: TFPCustomImage); virtual; abstract;
    function InternalCheck(Str: TStream): Boolean; virtual; abstract;
    class function InternalSize(Str: TStream): TPoint; virtual;
  public
    constructor Create; override;
    function ImageRead(Str: TStream; Img: TFPCustomImage): TFPCustomImage;
    function CheckContents(Str: TStream): Boolean;
    class function ImageSize(Str: TStream): TPoint;   { without reading it; (-1, -1): cannot tell }
    property DefaultImageClass: TFPCustomImageClass read FDefImageClass write FDefImageClass;
  end;

  TFPCustomImageWriter = class(TFPCustomImageHandler)
  protected
    procedure InternalWrite(Str: TStream; Img: TFPCustomImage); virtual; abstract;
  public
    procedure ImageWrite(Str: TStream; Img: TFPCustomImage);
  end;

  TIHData = class
  private
    FExtension, FTypeName, FDefaultExt: string;
    FReader: TFPCustomImageReaderClass;
    FWriter: TFPCustomImageWriterClass;
  public
    property Extension: string read FExtension;
    property TypeName: string read FTypeName;
    property DefaultExt: string read FDefaultExt;
    property Reader: TFPCustomImageReaderClass read FReader;
    property Writer: TFPCustomImageWriterClass read FWriter;
  end;

  TImageHandlersManager = class
  private
    FData: TList;
    function GetReader(const TypeName: string): TFPCustomImageReaderClass;
    function GetWriter(const TypeName: string): TFPCustomImageWriterClass;
    function GetExt(const TypeName: string): string;
    function GetDefExt(const TypeName: string): string;
    function GetTypeName(Index: Integer): string;
    function GetData(const ATypeName: string): TIHData; overload;
    function GetData(Index: Integer): TIHData; overload;
    function GetCount: Integer;
    function NewData(const ATypeName, TheExtensions: string): TIHData;
  public
    constructor Create;
    destructor Destroy; override;
    procedure RegisterImageHandlers(const ATypeName, TheExtensions: string; AReader: TFPCustomImageReaderClass;
      AWriter: TFPCustomImageWriterClass);
    procedure RegisterImageReader(const ATypeName, TheExtensions: string; AReader: TFPCustomImageReaderClass);
    procedure RegisterImageWriter(const ATypeName, TheExtensions: string; AWriter: TFPCustomImageWriterClass);
    procedure UnregisterImageHandlers(const ATypeName: string; ARemoveReader: Boolean = True;
      ARemoveWriter: Boolean = True);
    property Count: Integer read GetCount;
    property ImageReader[const TypeName: string]: TFPCustomImageReaderClass read GetReader;
    property ImageWriter[const TypeName: string]: TFPCustomImageWriterClass read GetWriter;
    property Extensions[const TypeName: string]: string read GetExt;
    property DefaultExtension[const TypeName: string]: string read GetDefExt;
    property TypeNames[Index: Integer]: string read GetTypeName;
  end;

function CalculateGray(const From: TFPColor): Word;
function AlphaBlend(const Color1, Color2: TFPColor): TFPColor;

function FPColor(R, G, B, A: Word): TFPColor; overload;
function FPColor(R, G, B: Word): TFPColor; overload;

operator = (const C, D: TFPColor): Boolean;
operator or (const C, D: TFPColor): TFPColor;
operator and (const C, D: TFPColor): TFPColor;
operator xor (const C, D: TFPColor): TFPColor;
function CompareColors(const Color1, Color2: TFPColor): Integer;

var
  ImageHandlers: TImageHandlersManager;

type
  TErrorTextIndices = (StrInvalidIndex, StrNoImageToWrite, StrNoFile, StrNoStream, StrPalette, StrImageX, StrImageY,
    StrImageExtra, StrTypeAlreadyExist, StrTypeReaderAlreadyExist, StrTypeWriterAlreadyExist, StrCantDetermineType,
    StrNoCorrectReaderFound, StrReadWithError, StrWriteWithError, StrNoPaletteAvailable, StrInvalidHTMLColor);

const
  ErrorText: array[TErrorTextIndices] of string = (
    'Invalid %s index %d',
    'No image to write',
    'File "%s" does not exist',
    'No stream to write to',
    'palette',
    'horizontal pixel',
    'vertical pixel',
    'extra',
    'Image type "%s" already exists',
    'Image type "%s" already has a reader class',
    'Image type "%s" already has a writer class',
    'Error while determining image type of stream: %s',
    'Can''t determine image type of stream',
    'Error while reading stream: %s',
    'Error while writing stream: %s',
    'No palette available',
    'Invalid HTML color : %s');

  BytesNeeded: array[TColorFormat] of Byte =
    (1, 1, 1, 1, 2, 3, 1, 2, 4, 2, 2, 3, 4, 6, 1, 2, 4, 8, 2, 2, 3, 4, 6, 1, 2, 4, 8);

  alphaTransparent = $0000;
  alphaOpaque = $FFFF;
  colTransparent: TFPColor = (Red: $0000; Green: $0000; Blue: $0000; Alpha: alphaTransparent);
  colBlack: TFPColor = (Red: $0000; Green: $0000; Blue: $0000; Alpha: alphaOpaque);
  colBlue: TFPColor = (Red: $0000; Green: $0000; Blue: $FFFF; Alpha: alphaOpaque);
  colGreen: TFPColor = (Red: $0000; Green: $FFFF; Blue: $0000; Alpha: alphaOpaque);
  colCyan: TFPColor = (Red: $0000; Green: $FFFF; Blue: $FFFF; Alpha: alphaOpaque);
  colRed: TFPColor = (Red: $FFFF; Green: $0000; Blue: $0000; Alpha: alphaOpaque);
  colMagenta: TFPColor = (Red: $FFFF; Green: $0000; Blue: $FFFF; Alpha: alphaOpaque);
  colYellow: TFPColor = (Red: $FFFF; Green: $FFFF; Blue: $0000; Alpha: alphaOpaque);
  colWhite: TFPColor = (Red: $FFFF; Green: $FFFF; Blue: $FFFF; Alpha: alphaOpaque);
  colGray: TFPColor = (Red: $8000; Green: $8000; Blue: $8000; Alpha: alphaOpaque);
  colLtGray: TFPColor = (Red: $C000; Green: $C000; Blue: $C000; Alpha: alphaOpaque);
  colDkGray: TFPColor = (Red: $4000; Green: $4000; Blue: $4000; Alpha: alphaOpaque);
  colDkBlue: TFPColor = (Red: $0000; Green: $0000; Blue: $8000; Alpha: alphaOpaque);
  colDkGreen: TFPColor = (Red: $0000; Green: $8000; Blue: $0000; Alpha: alphaOpaque);
  colDkCyan: TFPColor = (Red: $0000; Green: $8000; Blue: $8000; Alpha: alphaOpaque);
  colDkRed: TFPColor = (Red: $8000; Green: $0000; Blue: $0000; Alpha: alphaOpaque);
  colDkMagenta: TFPColor = (Red: $8000; Green: $0000; Blue: $8000; Alpha: alphaOpaque);
  colDkYellow: TFPColor = (Red: $8000; Green: $8000; Blue: $0000; Alpha: alphaOpaque);
  colMaroon: TFPColor = (Red: $8000; Green: $0000; Blue: $0000; Alpha: alphaOpaque);
  colLtGreen: TFPColor = (Red: $0000; Green: $8000; Blue: $0000; Alpha: alphaOpaque);
  colOlive: TFPColor = (Red: $8000; Green: $8000; Blue: $0000; Alpha: alphaOpaque);
  colNavy: TFPColor = (Red: $0000; Green: $0000; Blue: $8000; Alpha: alphaOpaque);
  colPurple: TFPColor = (Red: $8000; Green: $0000; Blue: $8000; Alpha: alphaOpaque);
  colTeal: TFPColor = (Red: $0000; Green: $8000; Blue: $8000; Alpha: alphaOpaque);
  colSilver: TFPColor = (Red: $C000; Green: $C000; Blue: $C000; Alpha: alphaOpaque);
  colLime: TFPColor = (Red: $BFBF; Green: $FFFF; Blue: $0000; Alpha: alphaOpaque);
  colFuchsia: TFPColor = (Red: $FFFF; Green: $0000; Blue: $FFFF; Alpha: alphaOpaque);
  colAqua: TFPColor = (Red: $0000; Green: $FFFF; Blue: $FFFF; Alpha: alphaOpaque);

type
  TGrayConvMatrix = record
    Red, Green, Blue: Single;
  end;

var
  GrayConvMatrix: TGrayConvMatrix;

const
  GCM_NTSC: TGrayConvMatrix = (Red: 0.299; Green: 0.587; Blue: 0.114);
  GCM_JPEG: TGrayConvMatrix = (Red: 0.299; Green: 0.587; Blue: 0.114);
  GCM_Mathematical: TGrayConvMatrix = (Red: 0.334; Green: 0.333; Blue: 0.333);
  GCM_Photoshop: TGrayConvMatrix = (Red: 0.213; Green: 0.715; Blue: 0.072);

function CreateBlackAndWhitePalette: TFPPalette;
function CreateWebSafePalette: TFPPalette;
function CreateGrayScalePalette: TFPPalette;
function CreateVGAPalette: TFPPalette;

type
  TFPCompactImgDesc = record
    Gray: Boolean;       { red = green = blue }
    Depth: Word;         { 8 or 16 bits }
    HasAlpha: Boolean;
  end;

  TFPCompactImgBase = class(TFPCustomImage)
  private
    FDesc: TFPCompactImgDesc;
  public
    property Desc: TFPCompactImgDesc read FDesc;
  end;
  TFPCompactImgBaseClass = class of TFPCompactImgBase;

  TFPCompactImgGray16Bit = class(TFPCompactImgBase)
  protected
    FData: PWord;
    function GetInternalColor(X, Y: Integer): TFPColor; override;
    function GetInternalPixel(X, Y: Integer): Integer; override;
    procedure SetInternalColor(X, Y: Integer; const Value: TFPColor); override;
    procedure SetInternalPixel(X, Y: Integer; Value: Integer); override;
  public
    constructor Create(AWidth, AHeight: Integer); override;
    destructor Destroy; override;
    procedure SetSize(AWidth, AHeight: Integer); override;
  end;

  TFPCompactImgGrayAlpha16BitValue = packed record
    G, A: Word;
  end;
  PFPCompactImgGrayAlpha16BitValue = ^TFPCompactImgGrayAlpha16BitValue;

  TFPCompactImgGrayAlpha16Bit = class(TFPCompactImgBase)
  protected
    FData: PFPCompactImgGrayAlpha16BitValue;
    function GetInternalColor(X, Y: Integer): TFPColor; override;
    function GetInternalPixel(X, Y: Integer): Integer; override;
    procedure SetInternalColor(X, Y: Integer; const Value: TFPColor); override;
    procedure SetInternalPixel(X, Y: Integer; Value: Integer); override;
  public
    constructor Create(AWidth, AHeight: Integer); override;
    destructor Destroy; override;
    procedure SetSize(AWidth, AHeight: Integer); override;
  end;

  TFPCompactImgGray8Bit = class(TFPCompactImgBase)
  protected
    FData: PByte;
    function GetInternalColor(X, Y: Integer): TFPColor; override;
    function GetInternalPixel(X, Y: Integer): Integer; override;
    procedure SetInternalColor(X, Y: Integer; const Value: TFPColor); override;
    procedure SetInternalPixel(X, Y: Integer; Value: Integer); override;
  public
    constructor Create(AWidth, AHeight: Integer); override;
    destructor Destroy; override;
    procedure SetSize(AWidth, AHeight: Integer); override;
  end;

  TFPCompactImgGrayAlpha8BitValue = packed record
    G, A: Byte;
  end;
  PFPCompactImgGrayAlpha8BitValue = ^TFPCompactImgGrayAlpha8BitValue;

  TFPCompactImgGrayAlpha8Bit = class(TFPCompactImgBase)
  protected
    FData: PFPCompactImgGrayAlpha8BitValue;
    function GetInternalColor(X, Y: Integer): TFPColor; override;
    function GetInternalPixel(X, Y: Integer): Integer; override;
    procedure SetInternalColor(X, Y: Integer; const Value: TFPColor); override;
    procedure SetInternalPixel(X, Y: Integer; Value: Integer); override;
  public
    constructor Create(AWidth, AHeight: Integer); override;
    destructor Destroy; override;
    procedure SetSize(AWidth, AHeight: Integer); override;
  end;

  TFPCompactImgRGBA8BitValue = packed record
    R, G, B, A: Byte;
  end;
  PFPCompactImgRGBA8BitValue = ^TFPCompactImgRGBA8BitValue;

  TFPCompactImgRGBA8Bit = class(TFPCompactImgBase)
  protected
    FData: PFPCompactImgRGBA8BitValue;
    function GetInternalColor(X, Y: Integer): TFPColor; override;
    function GetInternalPixel(X, Y: Integer): Integer; override;
    procedure SetInternalColor(X, Y: Integer; const Value: TFPColor); override;
    procedure SetInternalPixel(X, Y: Integer; Value: Integer); override;
  public
    constructor Create(AWidth, AHeight: Integer); override;
    destructor Destroy; override;
    procedure SetSize(AWidth, AHeight: Integer); override;
  end;

  TFPCompactImgRGB8BitValue = packed record
    R, G, B: Byte;
  end;
  PFPCompactImgRGB8BitValue = ^TFPCompactImgRGB8BitValue;

  TFPCompactImgRGB8Bit = class(TFPCompactImgBase)
  protected
    FData: PFPCompactImgRGB8BitValue;
    function GetInternalColor(X, Y: Integer): TFPColor; override;
    function GetInternalPixel(X, Y: Integer): Integer; override;
    procedure SetInternalColor(X, Y: Integer; const Value: TFPColor); override;
    procedure SetInternalPixel(X, Y: Integer; Value: Integer); override;
  public
    constructor Create(AWidth, AHeight: Integer); override;
    destructor Destroy; override;
    procedure SetSize(AWidth, AHeight: Integer); override;
  end;

  TFPCompactImgRGB16BitValue = packed record
    R, G, B: Word;
  end;
  PFPCompactImgRGB16BitValue = ^TFPCompactImgRGB16BitValue;

  TFPCompactImgRGB16Bit = class(TFPCompactImgBase)
  protected
    FData: PFPCompactImgRGB16BitValue;
    function GetInternalColor(X, Y: Integer): TFPColor; override;
    function GetInternalPixel(X, Y: Integer): Integer; override;
    procedure SetInternalColor(X, Y: Integer; const Value: TFPColor); override;
    procedure SetInternalPixel(X, Y: Integer; Value: Integer); override;
  public
    constructor Create(AWidth, AHeight: Integer); override;
    destructor Destroy; override;
    procedure SetSize(AWidth, AHeight: Integer); override;
  end;

  TFPCompactImgRGBA16Bit = class(TFPCompactImgBase)
  protected
    FData: PFPColor;
    function GetInternalColor(X, Y: Integer): TFPColor; override;
    function GetInternalPixel(X, Y: Integer): Integer; override;
    procedure SetInternalColor(X, Y: Integer; const Value: TFPColor); override;
    procedure SetInternalPixel(X, Y: Integer; Value: Integer); override;
  public
    constructor Create(AWidth, AHeight: Integer); override;
    destructor Destroy; override;
    procedure SetSize(AWidth, AHeight: Integer); override;
  end;

function GetFPCompactImgDesc(Gray: Boolean; Depth: Word; HasAlpha: Boolean): TFPCompactImgDesc;
function GetFPCompactImgClass(const Desc: TFPCompactImgDesc): TFPCompactImgBaseClass;
function CreateFPCompactImg(const Desc: TFPCompactImgDesc; Width, Height: Integer): TFPCustomImage;
function CreateCompatibleFPCompactImg(Img: TFPCustomImage; Width, Height: Integer): TFPCustomImage;
function CreateCompatibleFPCompactImgWithAlpha(Img: TFPCustomImage; Width, Height: Integer): TFPCustomImage;
{ the least that holds Img; the lowest FuzzyDepth bits do not count }
function GetMinimumPTDesc(Img: TFPCustomImage; FuzzyDepth: Word = 4): TFPCompactImgDesc;
function GetMinimumFPCompactImg(Img: TFPCustomImage; FreeImg: Boolean; FuzzyDepth: Word = 4): TFPCustomImage;

{ #rgb, #rrggbb or one of the W3C's sixteen names }
function TryHtmlToFPColor(const S: string; out FPColor: TFPColor): Boolean;
function HtmlToFPColorDef(const S: string; out FPColor: TFPColor; const Def: TFPColor): TFPColor;
function HtmlToFPColor(const S: string): TFPColor;

implementation

procedure FPImgError(Fmt: TErrorTextIndices; const Data: array of const);
begin
  raise FPImageException.CreateFmt(ErrorText[Fmt], Data);
end;

{ room for the pixels, all of it zero; nil for an image without any }
function NewPixels(W, H, Size: Integer): Pointer;
begin
  Result := nil;
  if (W <= 0) or (H <= 0) then
    Exit;
  if (Int64(W) * H > MaxInt) or (Int64(W) * H * Size > High(PtrInt)) then
    raise FPImageException.CreateFmt('An image of %d x %d pixels is too large', [W, H]);
  Result := AllocMem(PtrInt(W) * H * Size);
end;

{ colours }

function FPColor(R, G, B, A: Word): TFPColor;
begin
  Result.Red := R;
  Result.Green := G;
  Result.Blue := B;
  Result.Alpha := A;
end;

function FPColor(R, G, B: Word): TFPColor;
begin
  Result := FPColor(R, G, B, alphaOpaque);
end;

operator = (const C, D: TFPColor): Boolean;
begin
  Result := (C.Red = D.Red) and (C.Green = D.Green) and (C.Blue = D.Blue) and (C.Alpha = D.Alpha);
end;

operator or (const C, D: TFPColor): TFPColor;
begin
  Result := FPColor(C.Red or D.Red, C.Green or D.Green, C.Blue or D.Blue, C.Alpha or D.Alpha);
end;

operator and (const C, D: TFPColor): TFPColor;
begin
  Result := FPColor(C.Red and D.Red, C.Green and D.Green, C.Blue and D.Blue, C.Alpha and D.Alpha);
end;

operator xor (const C, D: TFPColor): TFPColor;
begin
  Result := FPColor(C.Red xor D.Red, C.Green xor D.Green, C.Blue xor D.Blue, C.Alpha xor D.Alpha);
end;

function CompareColors(const Color1, Color2: TFPColor): Integer;
begin
  Result := Integer(Color1.Red) - Color2.Red;
  if Result = 0 then
    Result := Integer(Color1.Green) - Color2.Green;
  if Result = 0 then
    Result := Integer(Color1.Blue) - Color2.Blue;
  if Result = 0 then
    Result := Integer(Color1.Alpha) - Color2.Alpha;
end;

{ A * X + B * Y + C * Z, each step in single precision: Free Pascal's (64-bit) sums, whatever the processor }
function Weigh(A: Single; X: Word; B: Single; Y: Word; C: Single = 0; Z: Word = 0): Int64;
var
  S, T: Single;
begin
  S := A * X;
  T := B * Y;
  S := S + T;
  if Z <> 0 then
  begin
    T := C * Z;
    S := S + T;
  end;
  Result := Round(S);
end;

function CalculateGray(const From: TFPColor): Word;
var
  V: Int64;
begin
  V := Weigh(GrayConvMatrix.Red, From.Red, GrayConvMatrix.Green, From.Green, GrayConvMatrix.Blue, From.Blue);
  if V > $FFFF then
    V := $FFFF;
  Result := V;
end;

function AlphaBlend(const Color1, Color2: TFPColor): TFPColor;
var
  Under, Over: Single;
begin
  if (Color2.Alpha = alphaOpaque) or ((Color1.Alpha = alphaTransparent) and (Color2.Alpha <> alphaTransparent)) then
    Exit(Color2);
  if Color2.Alpha = alphaTransparent then
    Exit(Color1);
  Over := Color2.Alpha / $FFFF;
  Under := (Color1.Alpha / $FFFF) * (1 - Color2.Alpha / $FFFF);
  Result.Red := Weigh(Under, Color1.Red, Over, Color2.Red);
  Result.Green := Weigh(Under, Color1.Green, Over, Color2.Green);
  Result.Blue := Weigh(Under, Color1.Blue, Over, Color2.Blue);
  Result.Alpha := Weigh(Under, $FFFF, 1, Color2.Alpha);
end;

const
  HtmlNames: array[0..15] of string = ('white', 'silver', 'gray', 'black', 'red', 'maroon', 'yellow', 'olive', 'lime',
    'green', 'aqua', 'teal', 'blue', 'navy', 'fuchsia', 'purple');
  HtmlValues: array[0..15] of LongWord = ($FFFFFF, $C0C0C0, $808080, $000000, $FF0000, $800000, $FFFF00, $808000,
    $00FF00, $008000, $00FFFF, $008080, $0000FF, $000080, $FF00FF, $800080);

function FromRGB(V: LongWord): TFPColor;
begin
  Result := FPColor(((V shr 16) and $FF) * $101, ((V shr 8) and $FF) * $101, (V and $FF) * $101);
end;

function TryHtmlToFPColor(const S: string; out FPColor: TFPColor): Boolean;
var
  I, D: Integer;
  V: LongWord;
begin
  FPColor := colBlack;
  Result := False;
  if (S <> '') and (S[1] = '#') then
  begin
    if (Length(S) <> 4) and (Length(S) <> 7) then
      Exit;
    V := 0;
    for I := 2 to Length(S) do
    begin
      case S[I] of
        '0'..'9': D := Ord(S[I]) - Ord('0');
        'a'..'f': D := Ord(S[I]) - Ord('a') + 10;
        'A'..'F': D := Ord(S[I]) - Ord('A') + 10;
      else
        Exit;
      end;
      V := V shl 4 or LongWord(D);
      if Length(S) = 4 then
        V := V shl 4 or LongWord(D);
    end;
    FPColor := FromRGB(V);
    Exit(True);
  end;
  for I := 0 to High(HtmlNames) do
    if CompareText(S, HtmlNames[I]) = 0 then
    begin
      FPColor := FromRGB(HtmlValues[I]);
      Exit(True);
    end;
end;

function HtmlToFPColorDef(const S: string; out FPColor: TFPColor; const Def: TFPColor): TFPColor;
begin
  if not TryHtmlToFPColor(S, Result) then
    Result := Def;
  FPColor := Result;
end;

function HtmlToFPColor(const S: string): TFPColor;
begin
  if not TryHtmlToFPColor(S, Result) then
    raise EConvertError.CreateFmt(ErrorText[StrInvalidHTMLColor], [S]);
end;

{ TFPPalette }

constructor TFPPalette.Create(ACount: Integer);
begin
  inherited Create;
  if ACount > 0 then
    FData := AllocMem(ACount * SizeOf(TFPColor));
  FCapacity := ACount;
end;

destructor TFPPalette.Destroy;
begin
  FreeMem(FData);
  inherited Destroy;
end;

procedure TFPPalette.CheckIndex(Index: Integer);
begin
  if (Index < 0) or (Index >= FCount) then
    FPImgError(StrInvalidIndex, [ErrorText[StrPalette], Index]);
end;

function TFPPalette.GetCount: Integer;
begin
  Result := FCount;
end;

function TFPPalette.GetColor(Index: Integer): TFPColor;
begin
  CheckIndex(Index);
  Result := FData^[Index];
end;

procedure TFPPalette.SetColor(Index: Integer; const Value: TFPColor);
begin
  if Index = FCount then
    Add(Value)
  else
  begin
    CheckIndex(Index);
    FData^[Index] := Value;
  end;
end;

procedure TFPPalette.SetCapacity(Ind: Integer);
begin
  if Ind < FCount then
    Ind := FCount;
  if Ind <> FCapacity then
  begin
    ReallocMem(FData, Ind * SizeOf(TFPColor));
    FCapacity := Ind;
  end;
end;

procedure TFPPalette.EnlargeData;
begin
  if FCapacity <= 16 then
    FCapacity := 32
  else if FCapacity <= 128 then
    FCapacity := 256
  else
    FCapacity := FCapacity * 2;
  ReallocMem(FData, FCapacity * SizeOf(TFPColor));
end;

procedure TFPPalette.SetCount(Value: Integer);
var
  I: Integer;
begin
  if Value > FCapacity then
  begin
    FCapacity := Value + 8;
    ReallocMem(FData, FCapacity * SizeOf(TFPColor));
  end;
  for I := FCount to Value - 1 do
    FData^[I] := colBlack;
  FCount := Value;
end;

procedure TFPPalette.Clear;
begin
  SetCount(0);
end;

function TFPPalette.Add(const Value: TFPColor): Integer;
var
  C: TFPColor;
begin
  C := Value;   { (it may be one of ours) }
  if FCount = FCapacity then
    EnlargeData;
  Result := FCount;
  FData^[Result] := C;
  Inc(FCount);
end;

function TFPPalette.IndexOf(const AColor: TFPColor): Integer;
begin
  for Result := FCount - 1 downto 0 do
    if FData^[Result] = AColor then
      Exit;
  Result := Add(AColor);
end;

procedure TFPPalette.Build(Img: TFPCustomImage);
var
  X, Y: Integer;
begin
  if Img.Palette = Self then
    Exit;
  Count := 0;
  for X := 0 to Img.Width - 1 do
    for Y := 0 to Img.Height - 1 do
      IndexOf(Img[X, Y]);
end;

procedure TFPPalette.Copy(APalette: TFPPalette);
var
  I: Integer;
begin
  if APalette = Self then
    Exit;
  Clear;
  for I := 0 to APalette.Count - 1 do
    Add(APalette[I]);
end;

procedure TFPPalette.Merge(Pal: TFPPalette);
var
  I: Integer;
begin
  for I := 0 to Pal.Count - 1 do
    IndexOf(Pal[I]);
end;

{ the usual palettes }

function CreateBlackAndWhitePalette: TFPPalette;
begin
  Result := TFPPalette.Create(2);
  Result.Add(colWhite);
  Result.Add(colBlack);
end;

function CreateWebSafePalette: TFPPalette;
var
  R, G, B: Integer;
begin
  Result := TFPPalette.Create(216);
  for R := 5 downto 0 do
    for G := 5 downto 0 do
      for B := 5 downto 0 do
        Result.Add(FPColor(R * $3333, G * $3333, B * $3333));
end;

function CreateGrayScalePalette: TFPPalette;
var
  I: Integer;
begin
  Result := TFPPalette.Create(256);
  for I := 0 to 255 do
    Result.Add(FPColor(I * $101, I * $101, I * $101));
end;

function CreateVGAPalette: TFPPalette;
begin
  Result := TFPPalette.Create(16);
  Result.Add(colBlack);
  Result.Add(colNavy);
  Result.Add(colBlue);
  Result.Add(colMaroon);
  Result.Add(colPurple);
  Result.Add(colDkGreen);
  Result.Add(colRed);
  Result.Add(colTeal);
  Result.Add(colFuchsia);
  Result.Add(colOlive);
  Result.Add(colGray);
  Result.Add(colLime);
  Result.Add(colAqua);
  Result.Add(colSilver);
  Result.Add(colYellow);
  Result.Add(colWhite);
end;

{ TFPCustomImage }

constructor TFPCustomImage.Create(AWidth, AHeight: Integer);
begin
  inherited Create;
  FExtra := TStringList.Create;
  SetSize(AWidth, AHeight);
end;

destructor TFPCustomImage.Destroy;
begin
  FExtra.Free;
  FPalette.Free;
  inherited Destroy;
end;

procedure TFPCustomImage.SetSize(AWidth, AHeight: Integer);
begin
  FWidth := AWidth;
  FHeight := AHeight;
end;

procedure TFPCustomImage.SetWidth(Value: Integer);
begin
  if Value <> FWidth then
    SetSize(Value, FHeight);
end;

procedure TFPCustomImage.SetHeight(Value: Integer);
begin
  if Value <> FHeight then
    SetSize(FWidth, Value);
end;

procedure TFPCustomImage.CheckIndex(X, Y: Integer);
begin
  if (X < 0) or (X >= FWidth) then
    FPImgError(StrInvalidIndex, [ErrorText[StrImageX], X]);
  if (Y < 0) or (Y >= FHeight) then
    FPImgError(StrInvalidIndex, [ErrorText[StrImageY], Y]);
end;

procedure TFPCustomImage.CheckPaletteIndex(PalIndex: Integer);
begin
  if FPalette = nil then
    FPImgError(StrNoPaletteAvailable, []);
  if (PalIndex < -1) or (PalIndex >= FPalette.Count) then
    FPImgError(StrInvalidIndex, [ErrorText[StrPalette], PalIndex]);
end;

procedure TFPCustomImage.SetColor(X, Y: Integer; const Value: TFPColor);
begin
  CheckIndex(X, Y);
  SetInternalColor(X, Y, Value);
end;

function TFPCustomImage.GetColor(X, Y: Integer): TFPColor;
begin
  CheckIndex(X, Y);
  Result := GetInternalColor(X, Y);
end;

procedure TFPCustomImage.SetPixel(X, Y: Integer; Value: Integer);
begin
  CheckPaletteIndex(Value);
  CheckIndex(X, Y);
  SetInternalPixel(X, Y, Value);
end;

function TFPCustomImage.GetPixel(X, Y: Integer): Integer;
begin
  CheckIndex(X, Y);
  Result := GetInternalPixel(X, Y);
end;

procedure TFPCustomImage.SetInternalColor(X, Y: Integer; const Value: TFPColor);
begin
  SetInternalPixel(X, Y, FPalette.IndexOf(Value));
end;

function TFPCustomImage.GetInternalColor(X, Y: Integer): TFPColor;
begin
  Result := FPalette.Color[GetInternalPixel(X, Y)];
end;

function TFPCustomImage.GetUsePalette: Boolean;
begin
  Result := FPalette <> nil;
end;

procedure TFPCustomImage.SetUsePalette(Value: Boolean);
begin
  if Value = (FPalette <> nil) then
    Exit;
  if Value then
    FPalette := TFPPalette.Create(0)
  else
    FreeAndNil(FPalette);
end;

procedure TFPCustomImage.Progress(Sender: TObject; Stage: TProgressStage; PercentDone: Byte; RedrawNow: Boolean;
  const R: TRect; const Msg: AnsiString; var Continue: Boolean);
begin
  if Assigned(FOnProgress) then
    FOnProgress(Sender, Stage, PercentDone, RedrawNow, R, Msg, Continue);
end;

procedure TFPCustomImage.Assign(Source: TPersistent);
var
  From: TFPCustomImage;
  X, Y: Integer;
begin
  if not (Source is TFPCustomImage) then
  begin
    inherited Assign(Source);
    Exit;
  end;
  From := TFPCustomImage(Source);
  FExtra.Assign(From.FExtra);
  SetSize(0, 0);
  UsePalette := From.UsePalette;
  if UsePalette then
    Palette.Copy(From.Palette);
  SetSize(From.Width, From.Height);
  for Y := 0 to From.Height - 1 do
    for X := 0 to From.Width - 1 do
      if UsePalette then
        Pixels[X, Y] := From.Pixels[X, Y]
      else
        Colors[X, Y] := From.Colors[X, Y];
end;

{ the texts: lines "key=value" }

procedure TFPCustomImage.SetExtra(const Key: string; const AValue: string);
begin
  FExtra.Values[Key] := AValue;
end;

function TFPCustomImage.GetExtra(const Key: string): string;
begin
  Result := FExtra.Values[Key];
end;

procedure TFPCustomImage.SetExtraValue(Index: Integer; const AValue: string);
var
  P: Integer;
begin
  P := Pos('=', FExtra[Index]);
  if P = 0 then
    FPImgError(StrInvalidIndex, [ErrorText[StrImageExtra], Index]);
  FExtra[Index] := Copy(FExtra[Index], 1, P) + AValue;
end;

function TFPCustomImage.GetExtraValue(Index: Integer): string;
var
  P: Integer;
begin
  P := Pos('=', FExtra[Index]);
  if P = 0 then
    Result := ''
  else
    Result := Copy(FExtra[Index], P + 1, MaxInt);
end;

procedure TFPCustomImage.SetExtraKey(Index: Integer; const AValue: string);
var
  P: Integer;
begin
  P := Pos('=', FExtra[Index]);
  if P = 0 then
    FExtra[Index] := AValue
  else
    FExtra[Index] := AValue + Copy(FExtra[Index], P, MaxInt);
end;

function TFPCustomImage.GetExtraKey(Index: Integer): string;
begin
  Result := FExtra.Names[Index];
end;

procedure TFPCustomImage.RemoveExtra(const Key: string);
var
  I: Integer;
begin
  I := FExtra.IndexOfName(Key);
  if I >= 0 then
    FExtra.Delete(I);
end;

function TFPCustomImage.ExtraCount: Integer;
begin
  Result := FExtra.Count;
end;

{ who reads and writes what: the last one registered comes first }

class function TFPCustomImage.FindHandlerFromExtension(Extension: string): TIHData;
var
  I: Integer;
begin
  Result := nil;
  if Extension = '' then
    Exit;
  Extension := LowerCase(Extension);
  if Extension[1] = '.' then
    Delete(Extension, 1, 1);
  for I := ImageHandlers.Count - 1 downto 0 do
    if Pos(';' + Extension + ';', ';' + ImageHandlers.GetData(I).FExtension + ';') > 0 then
      Exit(ImageHandlers.GetData(I));
end;

class function TFPCustomImage.FindReaderFromExtension(const Extension: string): TFPCustomImageReaderClass;
var
  D: TIHData;
begin
  D := FindHandlerFromExtension(Extension);
  if D = nil then
    Result := nil
  else
    Result := D.FReader;
end;

class function TFPCustomImage.FindWriterFromExtension(const Extension: string): TFPCustomImageWriterClass;
var
  D: TIHData;
begin
  D := FindHandlerFromExtension(Extension);
  if D = nil then
    Result := nil
  else
    Result := D.FWriter;
end;

class function TFPCustomImage.FindReaderFromFileName(const FileName: string): TFPCustomImageReaderClass;
begin
  Result := FindReaderFromExtension(ExtractFileExt(FileName));
end;

class function TFPCustomImage.FindWriterFromFileName(const FileName: string): TFPCustomImageWriterClass;
begin
  Result := FindWriterFromExtension(ExtractFileExt(FileName));
end;

class function TFPCustomImage.FindHandlerFromStream(Str: TStream): TIHData;
var
  I: Integer;
  Start: Int64;
  Reader: TFPCustomImageReader;
  Known: Boolean;
begin
  Start := Str.Position;
  for I := ImageHandlers.Count - 1 downto 0 do
  begin
    Result := ImageHandlers.GetData(I);
    if Result.FReader = nil then
      Continue;
    Reader := Result.FReader.Create;
    try
      Known := Reader.CheckContents(Str);
    finally
      Reader.Free;
      Str.Position := Start;
    end;
    if Known then
      Exit;
  end;
  Result := nil;
end;

class function TFPCustomImage.FindReaderFromStream(Str: TStream): TFPCustomImageReaderClass;
var
  D: TIHData;
begin
  D := FindHandlerFromStream(Str);
  if D = nil then
    Result := nil
  else
    Result := D.FReader;
end;

{ files and streams }

procedure TFPCustomImage.LoadFromStream(Str: TStream; Handler: TFPCustomImageReader);
begin
  Handler.ImageRead(Str, Self);
end;

{ every reader that knows the contents may try; the stream is left where it was }
procedure TFPCustomImage.LoadFromStream(Str: TStream);
var
  I: Integer;
  Start: Int64;
  Reader: TFPCustomImageReader;
  Known, Done: Boolean;
  Why, Doubt: string;
begin
  Start := Str.Position;
  Why := '';
  for I := ImageHandlers.Count - 1 downto 0 do
  begin
    if ImageHandlers.GetData(I).FReader = nil then
      Continue;
    Reader := ImageHandlers.GetData(I).FReader.Create;
    Known := False;
    Done := False;
    Doubt := '';
    try
      try
        Known := Reader.CheckContents(Str);
      except
        on E: Exception do
          Doubt := E.Message;
      end;
      if Known then
        try
          Reader.FStream := Str;
          Reader.FImage := Self;
          Reader.InternalRead(Str, Self);
          Done := True;
        except
          on E: Exception do
            Why := E.Message;
        end;
    finally
      Reader.Free;
      Str.Position := Start;
    end;
    if Doubt <> '' then
      FPImgError(StrCantDetermineType, [Doubt]);
    if Done then
      Exit;
  end;
  if Why = '' then
    FPImgError(StrNoCorrectReaderFound, [])
  else
    FPImgError(StrReadWithError, [Why]);
end;

procedure TFPCustomImage.LoadFromFile(const FileName: string; Handler: TFPCustomImageReader);
var
  F: TFileStream;
begin
  if not FileExists(FileName) then
    FPImgError(StrNoFile, [FileName]);
  F := TFileStream.Create(FileName, fmOpenRead);
  try
    LoadFromStream(F, Handler);
  finally
    F.Free;
  end;
end;

{ False: its name did not tell what it is, so its contents had to }
function TFPCustomImage.LoadFromFile(const FileName: string): Boolean;
var
  C: TFPCustomImageReaderClass;
  Reader: TFPCustomImageReader;
  F: TFileStream;
  Why: string;
begin
  C := FindReaderFromFileName(FileName);
  Result := C <> nil;
  if Result then
  begin
    Why := '';
    Reader := C.Create;
    try
      LoadFromFile(FileName, Reader);
    except
      on E: Exception do
        Why := E.Message;
    end;
    Reader.Free;
    if Why <> '' then
      FPImgError(StrReadWithError, [Why]);
    Exit;
  end;
  F := TFileStream.Create(FileName, fmOpenRead);
  try
    LoadFromStream(F);
  finally
    F.Free;
  end;
end;

procedure TFPCustomImage.SaveToStream(Str: TStream; Handler: TFPCustomImageWriter);
begin
  Handler.ImageWrite(Str, Self);
end;

procedure TFPCustomImage.SaveToFile(const FileName: string; Handler: TFPCustomImageWriter);
var
  F: TFileStream;
begin
  F := TFileStream.Create(FileName, fmCreate);
  try
    SaveToStream(F, Handler);
  finally
    F.Free;
  end;
end;

function TFPCustomImage.SaveToFile(const FileName: string): Boolean;
var
  C: TFPCustomImageWriterClass;
  Writer: TFPCustomImageWriter;
  Why: string;
begin
  C := FindWriterFromFileName(FileName);
  Result := C <> nil;
  if not Result then
    Exit;
  Why := '';
  Writer := C.Create;
  try
    SaveToFile(FileName, Writer);
  except
    on E: Exception do
      Why := E.Message;
  end;
  Writer.Free;
  if Why <> '' then
    FPImgError(StrWriteWithError, [Why]);
end;

{ TFPMemoryImage }

constructor TFPMemoryImage.Create(AWidth, AHeight: Integer);
begin
  inherited Create(AWidth, AHeight);
end;

destructor TFPMemoryImage.Destroy;
begin
  FreeMem(FData);
  inherited Destroy;
end;

procedure TFPMemoryImage.SetSize(AWidth, AHeight: Integer);
var
  New: Pointer;
  Y, W, H, Size: Integer;
begin
  if (AWidth = Width) and (AHeight = Height) then
    Exit;
  if FPalette = nil then
    Size := SizeOf(TFPColor)
  else
    Size := SizeOf(Integer);
  New := NewPixels(AWidth, AHeight, Size);
  if (New <> nil) and (FData <> nil) then
  begin
    W := Width;
    if AWidth < W then
      W := AWidth;
    H := Height;
    if AHeight < H then
      H := AHeight;
    for Y := 0 to H - 1 do
      Move((PByte(FData) + PtrInt(Y) * Width * Size)^, (PByte(New) + PtrInt(Y) * AWidth * Size)^, W * Size);
  end;
  FreeMem(FData);
  FData := New;
  inherited SetSize(AWidth, AHeight);
end;

function TFPMemoryImage.GetInternalColor(X, Y: Integer): TFPColor;
begin
  if FPalette = nil then
    Result := PFPColorArray(FData)^[Y * FWidth + X]
  else
    Result := FPalette.Color[FData^[Y * FWidth + X]];
end;

procedure TFPMemoryImage.SetInternalColor(X, Y: Integer; const Value: TFPColor);
begin
  if FPalette = nil then
    PFPColorArray(FData)^[Y * FWidth + X] := Value
  else
    FData^[Y * FWidth + X] := FPalette.IndexOf(Value);
end;

function TFPMemoryImage.GetInternalPixel(X, Y: Integer): Integer;
begin
  Result := FData^[Y * FWidth + X];
end;

procedure TFPMemoryImage.SetInternalPixel(X, Y: Integer; Value: Integer);
begin
  FData^[Y * FWidth + X] := Value;
end;

procedure TFPMemoryImage.SetUsePalette(Value: Boolean);
var
  Old: PFPIntegerArray;
  I: Integer;
begin
  if Value = (FPalette <> nil) then
    Exit;
  Old := FData;
  if Value then
  begin
    FPalette := TFPPalette.Create(0);
    FData := NewPixels(FWidth, FHeight, SizeOf(Integer));
    if FData <> nil then
      for I := 0 to FWidth * FHeight - 1 do
        FData^[I] := FPalette.IndexOf(PFPColorArray(Old)^[I]);
  end
  else
  begin
    FData := NewPixels(FWidth, FHeight, SizeOf(TFPColor));
    if FData <> nil then
      for I := 0 to FWidth * FHeight - 1 do
        PFPColorArray(FData)^[I] := FPalette.Color[Old^[I]];
    FreeAndNil(FPalette);
  end;
  FreeMem(Old);
end;

{ TFPCustomImageHandler }

constructor TFPCustomImageHandler.Create;
begin
  inherited Create;
end;

procedure TFPCustomImageHandler.Progress(Stage: TProgressStage; PercentDone: Byte; RedrawNow: Boolean; const R: TRect;
  const Msg: AnsiString; var Continue: Boolean);
begin
  if Assigned(FOnProgress) then
    FOnProgress(Self, Stage, PercentDone, RedrawNow, R, Msg, Continue)
  else if FImage <> nil then
    FImage.Progress(Self, Stage, PercentDone, RedrawNow, R, Msg, Continue);
end;

{ TFPCustomImageReader }

constructor TFPCustomImageReader.Create;
begin
  inherited Create;
  FDefImageClass := TFPMemoryImage;
end;

function TFPCustomImageReader.ImageRead(Str: TStream; Img: TFPCustomImage): TFPCustomImage;
begin
  if Str = nil then
    FPImgError(StrNoStream, []);
  Result := Img;
  if Result = nil then
    Result := FDefImageClass.Create(0, 0);
  try
    FStream := Str;
    FImage := Result;
    try
      if Result.UsePalette then
        Result.Palette.Clear;
      if not CheckContents(Str) then
        raise FPImageException.Create('Wrong image format');
      InternalRead(Str, Result);
    finally
      FStream := nil;
      FImage := nil;
    end;
  except
    if Img = nil then
      Result.Free;
    raise;
  end;
end;

function TFPCustomImageReader.CheckContents(Str: TStream): Boolean;
var
  Before: TStream;
begin
  if Str = nil then
    FPImgError(StrNoStream, []);
  Before := FStream;
  FStream := Str;
  try
    Result := InternalCheck(Str);
  finally
    FStream := Before;
  end;
end;

class function TFPCustomImageReader.InternalSize(Str: TStream): TPoint;
begin
  Result.X := -1;
  Result.Y := -1;
end;

class function TFPCustomImageReader.ImageSize(Str: TStream): TPoint;
var
  Start: Int64;
begin
  Start := Str.Position;
  Result := InternalSize(Str);
  Str.Position := Start;
end;

{ TFPCustomImageWriter }

procedure TFPCustomImageWriter.ImageWrite(Str: TStream; Img: TFPCustomImage);
begin
  if Img = nil then
    FPImgError(StrNoImageToWrite, []);
  if Str = nil then
    FPImgError(StrNoStream, []);
  FStream := Str;
  FImage := Img;
  try
    Str.Position := 0;
    Str.Size := 0;
    InternalWrite(Str, Img);
  finally
    FStream := nil;
    FImage := nil;
  end;
end;

{ TImageHandlersManager }

constructor TImageHandlersManager.Create;
begin
  inherited Create;
  FData := TList.Create;
end;

destructor TImageHandlersManager.Destroy;
var
  I: Integer;
begin
  for I := 0 to FData.Count - 1 do
    TIHData(FData[I]).Free;
  FData.Free;
  inherited Destroy;
end;

function TImageHandlersManager.GetCount: Integer;
begin
  Result := FData.Count;
end;

function TImageHandlersManager.GetData(Index: Integer): TIHData;
begin
  if (Index < 0) or (Index >= FData.Count) then
    Result := nil
  else
    Result := TIHData(FData[Index]);
end;

function TImageHandlersManager.GetData(const ATypeName: string): TIHData;
var
  I: Integer;
begin
  for I := FData.Count - 1 downto 0 do
    if CompareText(TIHData(FData[I]).FTypeName, ATypeName) = 0 then
      Exit(TIHData(FData[I]));
  Result := nil;
end;

function TImageHandlersManager.NewData(const ATypeName, TheExtensions: string): TIHData;
begin
  Result := TIHData.Create;
  Result.FTypeName := ATypeName;
  Result.FExtension := LowerCase(TheExtensions);
  Result.FDefaultExt := Copy(TheExtensions, 1, Pos(';', TheExtensions + ';') - 1);
  FData.Add(Result);
end;

procedure TImageHandlersManager.RegisterImageHandlers(const ATypeName, TheExtensions: string;
  AReader: TFPCustomImageReaderClass; AWriter: TFPCustomImageWriterClass);
var
  D: TIHData;
begin
  if GetData(ATypeName) <> nil then
    FPImgError(StrTypeAlreadyExist, [ATypeName]);
  D := NewData(ATypeName, TheExtensions);
  D.FReader := AReader;
  D.FWriter := AWriter;
end;

procedure TImageHandlersManager.RegisterImageReader(const ATypeName, TheExtensions: string;
  AReader: TFPCustomImageReaderClass);
var
  D: TIHData;
begin
  D := GetData(ATypeName);
  if D = nil then
    D := NewData(ATypeName, TheExtensions)
  else if D.FReader <> nil then
    FPImgError(StrTypeReaderAlreadyExist, [ATypeName]);
  D.FReader := AReader;
end;

procedure TImageHandlersManager.RegisterImageWriter(const ATypeName, TheExtensions: string;
  AWriter: TFPCustomImageWriterClass);
var
  D: TIHData;
begin
  D := GetData(ATypeName);
  if D = nil then
    D := NewData(ATypeName, TheExtensions)
  else if D.FWriter <> nil then
    FPImgError(StrTypeWriterAlreadyExist, [ATypeName]);
  D.FWriter := AWriter;
end;

procedure TImageHandlersManager.UnregisterImageHandlers(const ATypeName: string; ARemoveReader: Boolean;
  ARemoveWriter: Boolean);
var
  D: TIHData;
begin
  D := GetData(ATypeName);
  if (D = nil) or not (ARemoveReader or ARemoveWriter) then
    Exit;
  if ARemoveReader then
    D.FReader := nil;
  if ARemoveWriter then
    D.FWriter := nil;
  if (D.FReader = nil) and (D.FWriter = nil) then
  begin
    FData.Remove(D);
    D.Free;
  end;
end;

function TImageHandlersManager.GetTypeName(Index: Integer): string;
begin
  Result := TIHData(FData[Index]).FTypeName;
end;

function TImageHandlersManager.GetReader(const TypeName: string): TFPCustomImageReaderClass;
var
  D: TIHData;
begin
  D := GetData(TypeName);
  if D = nil then
    Result := nil
  else
    Result := D.FReader;
end;

function TImageHandlersManager.GetWriter(const TypeName: string): TFPCustomImageWriterClass;
var
  D: TIHData;
begin
  D := GetData(TypeName);
  if D = nil then
    Result := nil
  else
    Result := D.FWriter;
end;

function TImageHandlersManager.GetExt(const TypeName: string): string;
var
  D: TIHData;
begin
  D := GetData(TypeName);
  if D = nil then
    Result := ''
  else
    Result := D.FExtension;
end;

function TImageHandlersManager.GetDefExt(const TypeName: string): string;
var
  D: TIHData;
begin
  D := GetData(TypeName);
  if D = nil then
    Result := ''
  else
    Result := D.FDefaultExt;
end;

{ the compact images }

function Widen(V: Byte): Word;
begin
  Result := V * $101;
end;

function GetFPCompactImgDesc(Gray: Boolean; Depth: Word; HasAlpha: Boolean): TFPCompactImgDesc;
begin
  Result.Gray := Gray;
  Result.Depth := Depth;
  Result.HasAlpha := HasAlpha;
end;

{ TFPCompactImgGray16Bit }

constructor TFPCompactImgGray16Bit.Create(AWidth, AHeight: Integer);
begin
  FDesc := GetFPCompactImgDesc(True, 16, False);
  inherited Create(AWidth, AHeight);
end;

destructor TFPCompactImgGray16Bit.Destroy;
begin
  FreeMem(FData);
  inherited Destroy;
end;

procedure TFPCompactImgGray16Bit.SetSize(AWidth, AHeight: Integer);
begin
  if (AWidth = Width) and (AHeight = Height) then
    Exit;
  FreeMem(FData);
  FData := NewPixels(AWidth, AHeight, SizeOf(Word));
  inherited SetSize(AWidth, AHeight);
end;

function TFPCompactImgGray16Bit.GetInternalColor(X, Y: Integer): TFPColor;
begin
  Result := FPColor(FData[X + Y * Width], 0, 0);
  Result.Green := Result.Red;
  Result.Blue := Result.Red;
end;

procedure TFPCompactImgGray16Bit.SetInternalColor(X, Y: Integer; const Value: TFPColor);
begin
  FData[X + Y * Width] := Value.Red;
end;

function TFPCompactImgGray16Bit.GetInternalPixel(X, Y: Integer): Integer;
begin
  Result := 0;
end;

procedure TFPCompactImgGray16Bit.SetInternalPixel(X, Y: Integer; Value: Integer);
begin
end;

{ TFPCompactImgGrayAlpha16Bit }

constructor TFPCompactImgGrayAlpha16Bit.Create(AWidth, AHeight: Integer);
begin
  FDesc := GetFPCompactImgDesc(True, 16, True);
  inherited Create(AWidth, AHeight);
end;

destructor TFPCompactImgGrayAlpha16Bit.Destroy;
begin
  FreeMem(FData);
  inherited Destroy;
end;

procedure TFPCompactImgGrayAlpha16Bit.SetSize(AWidth, AHeight: Integer);
begin
  if (AWidth = Width) and (AHeight = Height) then
    Exit;
  FreeMem(FData);
  FData := NewPixels(AWidth, AHeight, SizeOf(TFPCompactImgGrayAlpha16BitValue));
  inherited SetSize(AWidth, AHeight);
end;

function TFPCompactImgGrayAlpha16Bit.GetInternalColor(X, Y: Integer): TFPColor;
begin
  with FData[X + Y * Width] do
    Result := FPColor(G, G, G, A);
end;

procedure TFPCompactImgGrayAlpha16Bit.SetInternalColor(X, Y: Integer; const Value: TFPColor);
var
  V: ^TFPCompactImgGrayAlpha16BitValue;
begin
  V := @FData[X + Y * Width];
  V^.G := Value.Red;
  V^.A := Value.Alpha;
end;

function TFPCompactImgGrayAlpha16Bit.GetInternalPixel(X, Y: Integer): Integer;
begin
  Result := 0;
end;

procedure TFPCompactImgGrayAlpha16Bit.SetInternalPixel(X, Y: Integer; Value: Integer);
begin
end;

{ TFPCompactImgGray8Bit }

constructor TFPCompactImgGray8Bit.Create(AWidth, AHeight: Integer);
begin
  FDesc := GetFPCompactImgDesc(True, 8, False);
  inherited Create(AWidth, AHeight);
end;

destructor TFPCompactImgGray8Bit.Destroy;
begin
  FreeMem(FData);
  inherited Destroy;
end;

procedure TFPCompactImgGray8Bit.SetSize(AWidth, AHeight: Integer);
begin
  if (AWidth = Width) and (AHeight = Height) then
    Exit;
  FreeMem(FData);
  FData := NewPixels(AWidth, AHeight, SizeOf(Byte));
  inherited SetSize(AWidth, AHeight);
end;

function TFPCompactImgGray8Bit.GetInternalColor(X, Y: Integer): TFPColor;
begin
  Result := FPColor(Widen(FData[X + Y * Width]), 0, 0);
  Result.Green := Result.Red;
  Result.Blue := Result.Red;
end;

procedure TFPCompactImgGray8Bit.SetInternalColor(X, Y: Integer; const Value: TFPColor);
begin
  FData[X + Y * Width] := Value.Red shr 8;
end;

function TFPCompactImgGray8Bit.GetInternalPixel(X, Y: Integer): Integer;
begin
  Result := 0;
end;

procedure TFPCompactImgGray8Bit.SetInternalPixel(X, Y: Integer; Value: Integer);
begin
end;

{ TFPCompactImgGrayAlpha8Bit }

constructor TFPCompactImgGrayAlpha8Bit.Create(AWidth, AHeight: Integer);
begin
  FDesc := GetFPCompactImgDesc(True, 8, True);
  inherited Create(AWidth, AHeight);
end;

destructor TFPCompactImgGrayAlpha8Bit.Destroy;
begin
  FreeMem(FData);
  inherited Destroy;
end;

procedure TFPCompactImgGrayAlpha8Bit.SetSize(AWidth, AHeight: Integer);
begin
  if (AWidth = Width) and (AHeight = Height) then
    Exit;
  FreeMem(FData);
  FData := NewPixels(AWidth, AHeight, SizeOf(TFPCompactImgGrayAlpha8BitValue));
  inherited SetSize(AWidth, AHeight);
end;

function TFPCompactImgGrayAlpha8Bit.GetInternalColor(X, Y: Integer): TFPColor;
begin
  with FData[X + Y * Width] do
    Result := FPColor(Widen(G), Widen(G), Widen(G), Widen(A));
end;

procedure TFPCompactImgGrayAlpha8Bit.SetInternalColor(X, Y: Integer; const Value: TFPColor);
var
  V: ^TFPCompactImgGrayAlpha8BitValue;
begin
  V := @FData[X + Y * Width];
  V^.G := Value.Red shr 8;
  V^.A := Value.Alpha shr 8;
end;

function TFPCompactImgGrayAlpha8Bit.GetInternalPixel(X, Y: Integer): Integer;
begin
  Result := 0;
end;

procedure TFPCompactImgGrayAlpha8Bit.SetInternalPixel(X, Y: Integer; Value: Integer);
begin
end;

{ TFPCompactImgRGBA8Bit }

constructor TFPCompactImgRGBA8Bit.Create(AWidth, AHeight: Integer);
begin
  FDesc := GetFPCompactImgDesc(False, 8, True);
  inherited Create(AWidth, AHeight);
end;

destructor TFPCompactImgRGBA8Bit.Destroy;
begin
  FreeMem(FData);
  inherited Destroy;
end;

procedure TFPCompactImgRGBA8Bit.SetSize(AWidth, AHeight: Integer);
begin
  if (AWidth = Width) and (AHeight = Height) then
    Exit;
  FreeMem(FData);
  FData := NewPixels(AWidth, AHeight, SizeOf(TFPCompactImgRGBA8BitValue));
  inherited SetSize(AWidth, AHeight);
end;

function TFPCompactImgRGBA8Bit.GetInternalColor(X, Y: Integer): TFPColor;
begin
  with FData[X + Y * Width] do
    Result := FPColor(Widen(R), Widen(G), Widen(B), Widen(A));
end;

procedure TFPCompactImgRGBA8Bit.SetInternalColor(X, Y: Integer; const Value: TFPColor);
var
  V: ^TFPCompactImgRGBA8BitValue;
begin
  V := @FData[X + Y * Width];
  V^.R := Value.Red shr 8;
  V^.G := Value.Green shr 8;
  V^.B := Value.Blue shr 8;
  V^.A := Value.Alpha shr 8;
end;

function TFPCompactImgRGBA8Bit.GetInternalPixel(X, Y: Integer): Integer;
begin
  Result := 0;
end;

procedure TFPCompactImgRGBA8Bit.SetInternalPixel(X, Y: Integer; Value: Integer);
begin
end;

{ TFPCompactImgRGB8Bit }

constructor TFPCompactImgRGB8Bit.Create(AWidth, AHeight: Integer);
begin
  FDesc := GetFPCompactImgDesc(False, 8, False);
  inherited Create(AWidth, AHeight);
end;

destructor TFPCompactImgRGB8Bit.Destroy;
begin
  FreeMem(FData);
  inherited Destroy;
end;

procedure TFPCompactImgRGB8Bit.SetSize(AWidth, AHeight: Integer);
begin
  if (AWidth = Width) and (AHeight = Height) then
    Exit;
  FreeMem(FData);
  FData := NewPixels(AWidth, AHeight, SizeOf(TFPCompactImgRGB8BitValue));
  inherited SetSize(AWidth, AHeight);
end;

function TFPCompactImgRGB8Bit.GetInternalColor(X, Y: Integer): TFPColor;
begin
  with FData[X + Y * Width] do
    Result := FPColor(Widen(R), Widen(G), Widen(B));
end;

procedure TFPCompactImgRGB8Bit.SetInternalColor(X, Y: Integer; const Value: TFPColor);
var
  V: ^TFPCompactImgRGB8BitValue;
begin
  V := @FData[X + Y * Width];
  V^.R := Value.Red shr 8;
  V^.G := Value.Green shr 8;
  V^.B := Value.Blue shr 8;
end;

function TFPCompactImgRGB8Bit.GetInternalPixel(X, Y: Integer): Integer;
begin
  Result := 0;
end;

procedure TFPCompactImgRGB8Bit.SetInternalPixel(X, Y: Integer; Value: Integer);
begin
end;

{ TFPCompactImgRGB16Bit }

constructor TFPCompactImgRGB16Bit.Create(AWidth, AHeight: Integer);
begin
  FDesc := GetFPCompactImgDesc(False, 16, False);
  inherited Create(AWidth, AHeight);
end;

destructor TFPCompactImgRGB16Bit.Destroy;
begin
  FreeMem(FData);
  inherited Destroy;
end;

procedure TFPCompactImgRGB16Bit.SetSize(AWidth, AHeight: Integer);
begin
  if (AWidth = Width) and (AHeight = Height) then
    Exit;
  FreeMem(FData);
  FData := NewPixels(AWidth, AHeight, SizeOf(TFPCompactImgRGB16BitValue));
  inherited SetSize(AWidth, AHeight);
end;

function TFPCompactImgRGB16Bit.GetInternalColor(X, Y: Integer): TFPColor;
begin
  with FData[X + Y * Width] do
    Result := FPColor(R, G, B);
end;

procedure TFPCompactImgRGB16Bit.SetInternalColor(X, Y: Integer; const Value: TFPColor);
var
  V: ^TFPCompactImgRGB16BitValue;
begin
  V := @FData[X + Y * Width];
  V^.R := Value.Red;
  V^.G := Value.Green;
  V^.B := Value.Blue;
end;

function TFPCompactImgRGB16Bit.GetInternalPixel(X, Y: Integer): Integer;
begin
  Result := 0;
end;

procedure TFPCompactImgRGB16Bit.SetInternalPixel(X, Y: Integer; Value: Integer);
begin
end;

{ TFPCompactImgRGBA16Bit }

constructor TFPCompactImgRGBA16Bit.Create(AWidth, AHeight: Integer);
begin
  FDesc := GetFPCompactImgDesc(False, 16, True);
  inherited Create(AWidth, AHeight);
end;

destructor TFPCompactImgRGBA16Bit.Destroy;
begin
  FreeMem(FData);
  inherited Destroy;
end;

procedure TFPCompactImgRGBA16Bit.SetSize(AWidth, AHeight: Integer);
begin
  if (AWidth = Width) and (AHeight = Height) then
    Exit;
  FreeMem(FData);
  FData := NewPixels(AWidth, AHeight, SizeOf(TFPColor));
  inherited SetSize(AWidth, AHeight);
end;

function TFPCompactImgRGBA16Bit.GetInternalColor(X, Y: Integer): TFPColor;
begin
  Result := FData[X + Y * Width];
end;

procedure TFPCompactImgRGBA16Bit.SetInternalColor(X, Y: Integer; const Value: TFPColor);
begin
  FData[X + Y * Width] := Value;
end;

function TFPCompactImgRGBA16Bit.GetInternalPixel(X, Y: Integer): Integer;
begin
  Result := 0;
end;

procedure TFPCompactImgRGBA16Bit.SetInternalPixel(X, Y: Integer; Value: Integer);
begin
end;

function GetFPCompactImgClass(const Desc: TFPCompactImgDesc): TFPCompactImgBaseClass;
const
  Kinds: array[0..7] of TFPCompactImgBaseClass = (TFPCompactImgRGB8Bit, TFPCompactImgRGBA8Bit, TFPCompactImgRGB16Bit,
    TFPCompactImgRGBA16Bit, TFPCompactImgGray8Bit, TFPCompactImgGrayAlpha8Bit, TFPCompactImgGray16Bit,
    TFPCompactImgGrayAlpha16Bit);
begin
  Result := Kinds[Ord(Desc.Gray) * 4 + Ord(Desc.Depth > 8) * 2 + Ord(Desc.HasAlpha)];
end;

function CreateFPCompactImg(const Desc: TFPCompactImgDesc; Width, Height: Integer): TFPCustomImage;
begin
  Result := GetFPCompactImgClass(Desc).Create(Width, Height);
end;

function DescOf(Img: TFPCustomImage): TFPCompactImgDesc;
begin
  if Img is TFPCompactImgBase then
    Result := TFPCompactImgBase(Img).Desc
  else
    Result := GetMinimumPTDesc(Img);
end;

function CreateCompatibleFPCompactImg(Img: TFPCustomImage; Width, Height: Integer): TFPCustomImage;
begin
  Result := CreateFPCompactImg(DescOf(Img), Width, Height);
end;

function CreateCompatibleFPCompactImgWithAlpha(Img: TFPCustomImage; Width, Height: Integer): TFPCustomImage;
var
  Desc: TFPCompactImgDesc;
begin
  Desc := DescOf(Img);
  Desc.HasAlpha := True;
  Result := CreateFPCompactImg(Desc, Width, Height);
end;

function GetMinimumPTDesc(Img: TFPCustomImage; FuzzyDepth: Word): TFPCompactImgDesc;
var
  Most: TFPCompactImgDesc;   { what Img could need }
  LowZero, LowSame: Boolean;
  Mask, Mask8: Word;
  C: TFPColor;
  X, Y: Integer;

  procedure Look(V: Word);
  begin
    V := V and Mask8;
    LowZero := LowZero and (Lo(V) = 0);
    LowSame := LowSame and (Lo(V) = Hi(V));
  end;

begin
  Most := GetFPCompactImgDesc(False, 16, True);
  if Img is TFPCompactImgBase then
    Most := TFPCompactImgBase(Img).Desc;
  if FuzzyDepth >= 8 then
    Most.Depth := 8;
  Result := GetFPCompactImgDesc(True, 8, False);
  Mask := Word($FFFF shl FuzzyDepth);
  Mask8 := Lo(Mask) * $101;
  LowZero := True;
  LowSame := True;
  for Y := 0 to Img.Height - 1 do
    for X := 0 to Img.Width - 1 do
    begin
      if (Result.Gray = Most.Gray) and (Result.HasAlpha = Most.HasAlpha) and (Result.Depth = Most.Depth) then
        Exit;
      C := Img.Colors[X, Y];
      if (C.Alpha and Mask) <> (alphaOpaque and Mask) then
        Result.HasAlpha := Most.HasAlpha;
      if ((C.Red xor C.Green) and Mask <> 0) or ((C.Red xor C.Blue) and Mask <> 0) then
        Result.Gray := False;
      if Result.Depth < Most.Depth then
      begin
        Look(C.Red);
        Look(C.Green);
        Look(C.Blue);
        Look(C.Alpha);
        if not (LowZero or LowSame) then
          Result.Depth := 16;
      end;
    end;
end;

function GetMinimumFPCompactImg(Img: TFPCustomImage; FreeImg: Boolean; FuzzyDepth: Word): TFPCustomImage;
var
  Desc: TFPCompactImgDesc;
  X, Y: Integer;
begin
  Desc := GetMinimumPTDesc(Img, FuzzyDepth);
  if Img.ClassType = GetFPCompactImgClass(Desc) then
    Exit(Img);
  Result := CreateFPCompactImg(Desc, Img.Width, Img.Height);
  for Y := 0 to Img.Height - 1 do
    for X := 0 to Img.Width - 1 do
      Result.Colors[X, Y] := Img.Colors[X, Y];
  if FreeImg then
    Img.Free;
end;

initialization
  ImageHandlers := TImageHandlersManager.Create;
  GrayConvMatrix := GCM_JPEG;

finalization
  FreeAndNil(ImageHandlers);

end.
