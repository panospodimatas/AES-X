unit GIFImg;
{ gxPascal's own: GIF pictures, by the names of Delphi's unit: TGIFImage, all its frames, moving or not.

  In a program that uses this unit, a picture loads a .gif file as a TGIFImage:
    Image1.Picture.LoadFromFile('globe.gif');
    (Image1.Picture.Graphic as TGIFImage).Animate := True;
  Without it a .gif file's first frame is a bitmap as any other.  A program makes a GIF file of bitmaps with Add,
  each bitmap a frame; a picture of more than 256 colours gets the 256 nearest to them. }

{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Types, Graphics, ExtCtrls;

type
  EGIFException = class(EInvalidGraphic);

  TGIFVersion = (gvUnknown, gv87a, gv89a);
  TGIFAnimationLoop = (glEnabled, glDisabled, glContinously);
  TDisposalMethod = (dmNone, dmNoDisposal, dmBackground, dmPrevious);

var
  { a frame's time when it says none, in hundredths of a second; less than GIFMinimumDelay counts as none }
  GIFDefaultDelay: Word = 10;
  GIFMinimumDelay: Word = 2;

type
  TGIFImage = class;
  TGIFFrame = class;

  TGIFExtension = class(TPersistent)
  private
    FFrame: TGIFFrame;
  public
    { made for a frame, which keeps and frees it }
    constructor Create(AFrame: TGIFFrame); virtual;
    property Frame: TGIFFrame read FFrame;
  end;

  { how long a frame shows, and what is done with it then }
  TGIFGraphicControlExtension = class(TGIFExtension)
  private
    FDelay: Word;
    FDisposal: TDisposalMethod;
    FUserInput: Boolean;
    function GetTransparent: Boolean;
    procedure SetTransparent(Value: Boolean);
    function GetTransparentColorIndex: Byte;
    procedure SetTransparentColorIndex(Value: Byte);
    function GetTransparentColor: TColor;
  public
    constructor Create(AFrame: TGIFFrame); override;
    procedure Assign(Source: TPersistent); override;
    { hundredths of a second }
    property Delay: Word read FDelay write FDelay;
    property Disposal: TDisposalMethod read FDisposal write FDisposal;
    property Transparent: Boolean read GetTransparent write SetTransparent;
    property TransparentColorIndex: Byte read GetTransparentColorIndex write SetTransparentColorIndex;
    property TransparentColor: TColor read GetTransparentColor;
    property UserInput: Boolean read FUserInput write FUserInput;
  end;

  { how many times the frames are shown again: 0 for ever }
  TGIFAppExtNSLoop = class(TGIFExtension)
  private
    FLoops: Word;
  public
    constructor Create(AFrame: TGIFFrame); override;
    property Loops: Word read FLoops write FLoops;
  end;

  TGIFColorMap = class(TPersistent)
  private
    FColors: array of LongWord;
    function GetColor(Index: Integer): TColor;
    procedure SetColor(Index: Integer; Value: TColor);
    function GetCount: Integer;
  public
    procedure Assign(Source: TPersistent); override;
    procedure Clear;
    { its number }
    function Add(Color: TColor): Integer;
    function IndexOf(Color: TColor): Integer;
    property Colors[Index: Integer]: TColor read GetColor write SetColor; default;
    property Count: Integer read GetCount;
  end;

  TGIFFrame = class(TPersistent)
  private
    FImage: TGIFImage;
    FLeft, FTop, FWidth, FHeight: Integer;
    FPixels: array of Byte;
    FColorMap: TGIFColorMap;
    FInterlaced: Boolean;
    FTransparent: Integer;
    FGCE: TGIFGraphicControlExtension;
    FLoop: TGIFAppExtNSLoop;
    FBitmap: TBitmap;
    function GetEmpty: Boolean;
    function GetBitmap: TBitmap;
    procedure SetBitmap(Value: TBitmap);
    function GetPixel(X, Y: Integer): Byte;
    function GetIsTransparent: Boolean;
    function GetBoundsRect: TRect;
    function GetActiveColorMap: TGIFColorMap;
    function TimeToShow: Integer;
    procedure FromBitmap(Source: TBitmap);
    procedure DrawOn(Into: PLongWord; W, H: Integer);
    procedure WriteTo(Stream: TStream);
  public
    constructor Create(AImage: TGIFImage);
    destructor Destroy; override;
    procedure Assign(Source: TPersistent); override;
    procedure Clear;
    property Left: Integer read FLeft write FLeft;
    property Top: Integer read FTop write FTop;
    property Width: Integer read FWidth;
    property Height: Integer read FHeight;
    property BoundsRect: TRect read GetBoundsRect;
    property Empty: Boolean read GetEmpty;
    property Interlaced: Boolean read FInterlaced write FInterlaced;
    property Transparent: Boolean read GetIsTransparent;
    { the frame by itself }
    property Bitmap: TBitmap read GetBitmap write SetBitmap;
    { its colours' numbers }
    property Pixels[X, Y: Integer]: Byte read GetPixel;
    property ColorMap: TGIFColorMap read FColorMap;
    property ActiveColorMap: TGIFColorMap read GetActiveColorMap;
    property GraphicControlExtension: TGIFGraphicControlExtension read FGCE;
    property Image: TGIFImage read FImage;
  end;

  TGIFImageList = class(TPersistent)
  private
    FList: TList;
    function GetCount: Integer;
    function GetFrame(Index: Integer): TGIFFrame;
  public
    constructor Create;
    destructor Destroy; override;
    procedure Clear;
    procedure Delete(Index: Integer);
    procedure Exchange(Index1, Index2: Integer);
    procedure Move(CurIndex, NewIndex: Integer);
    function IndexOf(Frame: TGIFFrame): Integer;
    property Count: Integer read GetCount;
    property Frames[Index: Integer]: TGIFFrame read GetFrame; default;
  end;

  { shows the frames one after the other: each over what the one before left }
  TGIFRenderer = class(TPersistent)
  private
    FImage: TGIFImage;
    FIndex, FRound: Integer;
    FSpeed: Integer;
    FScreen, FBefore: array of LongWord;
    FBitmap: TBitmap;
    function GetFrame: TGIFFrame;
    function GetFrameDelay: Integer;
    function GetBitmap: TBitmap;
    procedure SetFrameIndex(Value: Integer);
    procedure ShowFrame;
  public
    constructor Create(AImage: TGIFImage);
    destructor Destroy; override;
    { the first frame again }
    procedure Reset;
    { after the last one the first }
    procedure NextFrame;
    procedure Draw(ACanvas: TCanvas; const Rect: TRect);
    property Bitmap: TBitmap read GetBitmap;
    property Frame: TGIFFrame read GetFrame;
    { milliseconds, by Speed (per cent) }
    property FrameDelay: Integer read GetFrameDelay;
    property FrameIndex: Integer read FIndex write SetFrameIndex;
    property Speed: Integer read FSpeed write FSpeed;
    property Image: TGIFImage read FImage;
  end;

  TGIFImage = class(TBitmap)
  private
    FImages: TGIFImageList;
    FGlobal: TGIFColorMap;
    FRenderer: TGIFRenderer;
    FTimer: TTimer;
    FScreenWidth, FScreenHeight, FBackground: Integer;
    FVersion: TGIFVersion;
    FAnimate, FTransparent: Boolean;
    FLoop: TGIFAnimationLoop;
    FSpeed: Integer;
    FOnLoop, FOnAnimate: TNotifyEvent;
    procedure SetAnimate(Value: Boolean);
    procedure SetSpeed(Value: Integer);
    procedure SetAnimateLoop(Value: TGIFAnimationLoop);
    procedure SetTransparent(Value: Boolean);
    function GetBackgroundColor: TColor;
    function GetIsTransparent: Boolean;
    function LoopsLeft: Boolean;
    procedure Tick(Sender: TObject);
    procedure Time;
    procedure Show;
    procedure Forget;
    procedure Read(const D: TBytes);
  protected
    function GetEmpty: Boolean; override;
  public
    constructor Create; override;
    destructor Destroy; override;
    { a GIF's frames; another picture as the only one }
    procedure Assign(Source: TPersistent); override;
    procedure LoadFromFile(const FileName: string); override;
    procedure LoadFromStream(Stream: TStream); override;
    procedure SaveToFile(const FileName: string); override;
    procedure SaveToStream(Stream: TStream); override;
    class function CanLoadFromStream(Stream: TStream): Boolean; override;
    { a frame more, of a picture or of another GIF's frame }
    function Add(Source: TPersistent): TGIFFrame;
    procedure Clear;
    property Images: TGIFImageList read FImages;
    property GlobalColorMap: TGIFColorMap read FGlobal;
    property Version: TGIFVersion read FVersion;
    property BackgroundColor: TColor read GetBackgroundColor;
    property IsTransparent: Boolean read GetIsTransparent;
    { it moves, in the program's loop }
    property Animate: Boolean read FAnimate write SetAnimate;
    { as many times as the file says, once, for ever }
    property AnimateLoop: TGIFAnimationLoop read FLoop write SetAnimateLoop;
    { per cent: 200 twice as fast }
    property AnimationSpeed: Integer read FSpeed write SetSpeed;
    property AnimationRenderer: TGIFRenderer read FRenderer;
    { False: what shows through it is white }
    property Transparent: Boolean read FTransparent write SetTransparent;
    { each time the last frame has been shown; each frame }
    property OnLoop: TNotifyEvent read FOnLoop write FOnLoop;
    property OnAnimate: TNotifyEvent read FOnAnimate write FOnAnimate;
  end;

implementation

const
  SGIFBad = 'Invalid GIF data';
  SGIFEmpty = 'The GIF image is empty';
  SGIFBig = 'The GIF image is too large';

  MaxSide = 65535;
  MaxPixels = 1 shl 28;

function npc_pixels(C: Pointer; var W, H: Integer): Pointer; external;
function npc_put_pixels(C, Pixels: Pointer; W, H: Integer): Integer; external;

{ A TColor as a pixel, and back }
function PixelOf(C: TColor): LongWord;
begin
  C := ColorToRGB(C);
  Result := $FF000000 or LongWord((C and $FF) shl 16) or LongWord(C and $FF00) or LongWord((C shr 16) and $FF);
end;

function ColorOf(P: LongWord): TColor;
begin
  Result := TColor(((P and $FF) shl 16) or (P and $FF00) or ((P shr 16) and $FF));
end;

{ --- the extensions --- }

constructor TGIFExtension.Create(AFrame: TGIFFrame);
begin
  inherited Create;
  FFrame := AFrame;
end;

constructor TGIFGraphicControlExtension.Create(AFrame: TGIFFrame);
begin
  inherited Create(AFrame);
  if AFrame.FGCE <> nil then
  begin
    FDelay := AFrame.FGCE.FDelay;
    FDisposal := AFrame.FGCE.FDisposal;
    AFrame.FGCE.Free;
  end;
  AFrame.FGCE := Self;
end;

procedure TGIFGraphicControlExtension.Assign(Source: TPersistent);
begin
  if Source is TGIFGraphicControlExtension then
  begin
    FDelay := TGIFGraphicControlExtension(Source).FDelay;
    FDisposal := TGIFGraphicControlExtension(Source).FDisposal;
    FUserInput := TGIFGraphicControlExtension(Source).FUserInput;
  end
  else
    inherited Assign(Source);
end;

function TGIFGraphicControlExtension.GetTransparent: Boolean;
begin
  Result := FFrame.FTransparent >= 0;
end;

procedure TGIFGraphicControlExtension.SetTransparent(Value: Boolean);
begin
  if not Value then
    FFrame.FTransparent := -1
  else if FFrame.FTransparent < 0 then
    FFrame.FTransparent := 0;
end;

function TGIFGraphicControlExtension.GetTransparentColorIndex: Byte;
begin
  Result := 0;
  if FFrame.FTransparent >= 0 then
    Result := FFrame.FTransparent;
end;

procedure TGIFGraphicControlExtension.SetTransparentColorIndex(Value: Byte);
begin
  FFrame.FTransparent := Value;
end;

function TGIFGraphicControlExtension.GetTransparentColor: TColor;
begin
  Result := clNone;
  if (FFrame.FTransparent >= 0) and (FFrame.FTransparent < FFrame.ActiveColorMap.Count) then
    Result := FFrame.ActiveColorMap[FFrame.FTransparent];
end;

constructor TGIFAppExtNSLoop.Create(AFrame: TGIFFrame);
begin
  inherited Create(AFrame);
  AFrame.FLoop.Free;
  AFrame.FLoop := Self;
end;

{ --- the colours --- }

function TGIFColorMap.GetCount: Integer;
begin
  Result := Length(FColors);
end;

function TGIFColorMap.GetColor(Index: Integer): TColor;
begin
  if (Index < 0) or (Index >= Length(FColors)) then
    raise EGIFException.CreateFmt('Color index out of range (%d)', [Index]);
  Result := ColorOf(FColors[Index]);
end;

procedure TGIFColorMap.SetColor(Index: Integer; Value: TColor);
begin
  if (Index < 0) or (Index >= Length(FColors)) then
    raise EGIFException.CreateFmt('Color index out of range (%d)', [Index]);
  FColors[Index] := PixelOf(Value);
end;

procedure TGIFColorMap.Assign(Source: TPersistent);
begin
  if Source is TGIFColorMap then
    FColors := Copy(TGIFColorMap(Source).FColors, 0, Length(TGIFColorMap(Source).FColors))
  else
    inherited Assign(Source);
end;

procedure TGIFColorMap.Clear;
begin
  FColors := nil;
end;

function TGIFColorMap.Add(Color: TColor): Integer;
begin
  Result := Length(FColors);
  if Result >= 256 then
    raise EGIFException.Create('Color table overflow');
  SetLength(FColors, Result + 1);
  FColors[Result] := PixelOf(Color);
end;

function TGIFColorMap.IndexOf(Color: TColor): Integer;
var
  P: LongWord;
begin
  P := PixelOf(Color);
  for Result := 0 to High(FColors) do
    if FColors[Result] = P then
      Exit;
  Result := -1;
end;

{ --- a picture's 256 colours --- }

type
  { a part of the colours' cube: from First on, Count of the colours that there are }
  TColorBox = record
    First, Count: Integer;
    Weight: Int64;
    { the side it is longest on, and how long }
    Side, Long: Integer;
  end;

  TColorUse = record
    { red, green, blue, each of 5 bits }
    C: array[0..2] of Byte;
    N: Integer;
  end;
  TColorUses = array of TColorUse;

procedure Measure(var B: TColorBox; const U: TColorUses);
var
  I, K: Integer;
  Low, High: array[0..2] of Integer;
begin
  for K := 0 to 2 do
  begin
    Low[K] := 255;
    High[K] := 0;
  end;
  B.Weight := 0;
  for I := B.First to B.First + B.Count - 1 do
  begin
    Inc(B.Weight, U[I].N);
    for K := 0 to 2 do
    begin
      if U[I].C[K] < Low[K] then
        Low[K] := U[I].C[K];
      if U[I].C[K] > High[K] then
        High[K] := U[I].C[K];
    end;
  end;
  B.Side := 0;
  for K := 1 to 2 do
    if High[K] - Low[K] > High[B.Side] - Low[B.Side] then
      B.Side := K;
  B.Long := High[B.Side] - Low[B.Side];
end;

procedure SortBy(var U: TColorUses; Side, First, Last: Integer);
var
  I, J: Integer;
  M: Byte;
  T: TColorUse;
begin
  while First < Last do
  begin
    I := First;
    J := Last;
    M := U[(First + Last) div 2].C[Side];
    repeat
      while U[I].C[Side] < M do
        Inc(I);
      while U[J].C[Side] > M do
        Dec(J);
      if I <= J then
      begin
        T := U[I];
        U[I] := U[J];
        U[J] := T;
        Inc(I);
        Dec(J);
      end;
    until I > J;
    if J - First < Last - I then
    begin
      SortBy(U, Side, First, J);
      First := I;
    end
    else
    begin
      SortBy(U, Side, I, Last);
      Last := J;
    end;
  end;
end;

{ The pixels as numbers in Map, of Most colours at the most: the picture's own when they are so few, else the
  averages of its colours' cube cut Most times in half }
procedure Reduce(P: PLongWord; Count, Most: Integer; Map: TGIFColorMap; var Into: array of Byte; Clear: Integer);
const
  HashSize = 1024;
var
  Keys: array[0..HashSize - 1] of LongWord;
  Numbers: array[0..HashSize - 1] of SmallInt;
  Uses_: array of Integer;
  U: TColorUses;
  Box: array of TColorBox;
  Number: array of SmallInt;
  Sum: array[0..255, 0..3] of Int64;
  I, K, N, H, Boxes, Best, Cut: Integer;
  C: LongWord;
  Half: Int64;
  Few: Boolean;
begin
  Map.Clear;
  for I := 0 to HashSize - 1 do
    Numbers[I] := -1;
  N := 0;
  Few := True;
  for I := 0 to Count - 1 do
  begin
    C := P[I];
    if C shr 24 < 128 then
    begin
      Into[I] := Clear;
      Continue;
    end;
    C := C or $FF000000;
    H := ((C xor (C shr 9) xor (C shr 17)) * 7) and (HashSize - 1);
    while (Numbers[H] >= 0) and (Keys[H] <> C) do
      H := (H + 1) and (HashSize - 1);
    if Numbers[H] < 0 then
    begin
      if N = Most then
      begin
        Few := False;
        Break;
      end;
      Keys[H] := C;
      Numbers[H] := N;
      Map.Add(ColorOf(C));
      Inc(N);
    end;
    Into[I] := Numbers[H];
  end;
  if Few then
    Exit;

  SetLength(Uses_, 32768);
  for I := 0 to Count - 1 do
    if P[I] shr 24 >= 128 then
      Inc(Uses_[((P[I] shr 9) and $7C00) or ((P[I] shr 6) and $3E0) or ((P[I] shr 3) and $1F)]);
  N := 0;
  for I := 0 to 32767 do
    if Uses_[I] > 0 then
      Inc(N);
  SetLength(U, N);
  N := 0;
  for I := 0 to 32767 do
    if Uses_[I] > 0 then
    begin
      U[N].C[0] := I shr 10;
      U[N].C[1] := (I shr 5) and 31;
      U[N].C[2] := I and 31;
      U[N].N := Uses_[I];
      Inc(N);
    end;
  SetLength(Box, Most);
  Box[0].First := 0;
  Box[0].Count := N;
  Measure(Box[0], U);
  Boxes := 1;
  while Boxes < Most do
  begin
    { the one with most in it, its length counted }
    Best := -1;
    for I := 0 to Boxes - 1 do
      if (Box[I].Count > 1) and ((Best < 0) or (Box[I].Weight * Box[I].Long > Box[Best].Weight * Box[Best].Long)) then
        Best := I;
    if Best < 0 then
      Break;
    SortBy(U, Box[Best].Side, Box[Best].First, Box[Best].First + Box[Best].Count - 1);
    Half := 0;
    Cut := 0;
    repeat
      Inc(Half, U[Box[Best].First + Cut].N);
      Inc(Cut);
    until (Cut = Box[Best].Count - 1) or (Half * 2 >= Box[Best].Weight);
    Box[Boxes].First := Box[Best].First + Cut;
    Box[Boxes].Count := Box[Best].Count - Cut;
    Box[Best].Count := Cut;
    Measure(Box[Best], U);
    Measure(Box[Boxes], U);
    Inc(Boxes);
  end;
  SetLength(Number, 32768);
  for I := 0 to Boxes - 1 do
    for K := Box[I].First to Box[I].First + Box[I].Count - 1 do
      Number[(Integer(U[K].C[0]) shl 10) or (Integer(U[K].C[1]) shl 5) or U[K].C[2]] := I;
  FillChar(Sum, SizeOf(Sum), 0);
  for I := 0 to Count - 1 do
  begin
    C := P[I];
    if C shr 24 < 128 then
    begin
      Into[I] := Clear;
      Continue;
    end;
    K := Number[((C shr 9) and $7C00) or ((C shr 6) and $3E0) or ((C shr 3) and $1F)];
    Into[I] := K;
    Inc(Sum[K, 0], (C shr 16) and 255);
    Inc(Sum[K, 1], (C shr 8) and 255);
    Inc(Sum[K, 2], C and 255);
    Inc(Sum[K, 3]);
  end;
  Map.Clear;
  for I := 0 to Boxes - 1 do
    Map.Add(TColor((Sum[I, 0] + Sum[I, 3] div 2) div Sum[I, 3] or
      ((Sum[I, 1] + Sum[I, 3] div 2) div Sum[I, 3]) shl 8 or
      ((Sum[I, 2] + Sum[I, 3] div 2) div Sum[I, 3]) shl 16));
end;

{ --- a frame --- }

constructor TGIFFrame.Create(AImage: TGIFImage);
begin
  inherited Create;
  FImage := AImage;
  FTransparent := -1;
  FColorMap := TGIFColorMap.Create;
end;

destructor TGIFFrame.Destroy;
begin
  FBitmap.Free;
  FGCE.Free;
  FLoop.Free;
  FColorMap.Free;
  inherited Destroy;
end;

procedure TGIFFrame.Clear;
begin
  FPixels := nil;
  FWidth := 0;
  FHeight := 0;
  FColorMap.Clear;
  FreeAndNil(FBitmap);
end;

procedure TGIFFrame.Assign(Source: TPersistent);
var
  S: TGIFFrame;
  B: TBitmap;
begin
  if Source is TGIFFrame then
  begin
    S := TGIFFrame(Source);
    Clear;
    FLeft := S.FLeft;
    FTop := S.FTop;
    FWidth := S.FWidth;
    FHeight := S.FHeight;
    FInterlaced := S.FInterlaced;
    FTransparent := S.FTransparent;
    FPixels := Copy(S.FPixels, 0, Length(S.FPixels));
    FColorMap.Assign(S.ActiveColorMap);
    FreeAndNil(FGCE);
    if S.FGCE <> nil then
      TGIFGraphicControlExtension.Create(Self).Assign(S.FGCE);
    FreeAndNil(FLoop);
    if S.FLoop <> nil then
      TGIFAppExtNSLoop.Create(Self).Loops := S.FLoop.Loops;
  end
  else if Source is TBitmap then
    FromBitmap(TBitmap(Source))
  else if Source is TPicture then
    FromBitmap(TPicture(Source).Bitmap)
  else if Source is TGraphic then
  begin
    B := TBitmap.Create;
    try
      B.SetSize(TGraphic(Source).Width, TGraphic(Source).Height);
      B.Canvas.Draw(0, 0, TGraphic(Source));
      FromBitmap(B);
    finally
      B.Free;
    end;
  end
  else
    inherited Assign(Source);
end;

procedure TGIFFrame.FromBitmap(Source: TBitmap);
var
  P: PLongWord;
  I, W, H: Integer;
  Through: Boolean;
begin
  P := npc_pixels(Source.Canvas.Handle, W, H);
  if (P = nil) or (W <= 0) or (H <= 0) then
    raise EGIFException.Create(SGIFEmpty);
  if (W > MaxSide) or (H > MaxSide) then
    raise EGIFException.Create(SGIFBig);
  Clear;
  FWidth := W;
  FHeight := H;
  SetLength(FPixels, W * H);
  Through := False;
  for I := 0 to W * H - 1 do
    if P[I] shr 24 < 128 then
    begin
      Through := True;
      Break;
    end;
  FTransparent := -1;
  if Through then
  begin
    Reduce(P, W * H, 255, FColorMap, FPixels, 255);
    { the last colour is what shows through }
    while FColorMap.Count < 256 do
      FColorMap.Add(clWhite);
    FTransparent := 255;
    if FGCE = nil then
      TGIFGraphicControlExtension.Create(Self);
  end
  else
    Reduce(P, W * H, 256, FColorMap, FPixels, 0);
end;

function TGIFFrame.GetEmpty: Boolean;
begin
  Result := (FWidth = 0) or (FHeight = 0);
end;

function TGIFFrame.GetIsTransparent: Boolean;
begin
  Result := FTransparent >= 0;
end;

function TGIFFrame.GetBoundsRect: TRect;
begin
  Result := Rect(FLeft, FTop, FLeft + FWidth, FTop + FHeight);
end;

function TGIFFrame.GetActiveColorMap: TGIFColorMap;
begin
  Result := FColorMap;
  if (Result.Count = 0) and (FImage <> nil) then
    Result := FImage.FGlobal;
end;

function TGIFFrame.GetPixel(X, Y: Integer): Byte;
begin
  if (X < 0) or (Y < 0) or (X >= FWidth) or (Y >= FHeight) then
    raise EGIFException.Create('Pixel coordinates are out of bounds');
  Result := FPixels[Y * FWidth + X];
end;

function TGIFFrame.GetBitmap: TBitmap;
var
  P: array of LongWord;
  L, T: Integer;
begin
  if (FBitmap = nil) and not Empty then
  begin
    SetLength(P, FWidth * FHeight);
    { as if it began at 0, 0 }
    L := FLeft;
    T := FTop;
    FLeft := 0;
    FTop := 0;
    DrawOn(@P[0], FWidth, FHeight);
    FLeft := L;
    FTop := T;
    FBitmap := TBitmap.Create;
    npc_put_pixels(FBitmap.Canvas.Handle, @P[0], FWidth, FHeight);
  end
  else if FBitmap = nil then
    FBitmap := TBitmap.Create;
  Result := FBitmap;
end;

procedure TGIFFrame.SetBitmap(Value: TBitmap);
begin
  FromBitmap(Value);
  if FImage <> nil then
    FImage.Show;
end;

{ Its time in milliseconds }
function TGIFFrame.TimeToShow: Integer;
begin
  Result := 0;
  if FGCE <> nil then
    Result := FGCE.Delay;
  if Result < GIFMinimumDelay then
    Result := GIFDefaultDelay;
  Result := Result * 10;
end;

{ Its pixels over those of a screen W x H; what shows through it stays }
procedure TGIFFrame.DrawOn(Into: PLongWord; W, H: Integer);
var
  X, Y, N, Last: Integer;
  Map: TGIFColorMap;
begin
  Map := ActiveColorMap;
  Last := FWidth - 1;
  if FLeft + Last >= W then
    Last := W - 1 - FLeft;
  for Y := 0 to FHeight - 1 do
  begin
    if FTop + Y >= H then
      Break;
    for X := 0 to Last do
    begin
      N := FPixels[Y * FWidth + X];
      if (N <> FTransparent) and (N < Length(Map.FColors)) then
        Into[(FTop + Y) * W + FLeft + X] := Map.FColors[N];
    end;
  end;
end;

{ --- the codes: LZW, as GIF has it --- }

type
  TCodeReader = record
    D: PByte;
    Size, At: Integer;
    { in the block that is being read }
    Left: Integer;
    Bits: LongWord;
    Count: Integer;
    function Get(Width: Integer): Integer;
  end;

{ The next code; -1: no more }
function TCodeReader.Get(Width: Integer): Integer;
begin
  while Count < Width do
  begin
    if Left = 0 then
    begin
      if At >= Size then
        Exit(-1);
      Left := D[At];
      Inc(At);
      if Left = 0 then
      begin
        { the block that ends them: it stays }
        Dec(At);
        Exit(-1);
      end;
    end;
    if At >= Size then
      Exit(-1);
    Bits := Bits or (LongWord(D[At]) shl Count);
    Inc(At);
    Dec(Left);
    Inc(Count, 8);
  end;
  Result := Bits and ((1 shl Width) - 1);
  Bits := Bits shr Width;
  Dec(Count, Width);
end;

{ Count pixels from the codes at At, which is after them then; a file that is cut off leaves the rest as it is }
procedure Decode(D: PByte; Size: Integer; var At: Integer; Into: PByte; Count: Integer);
var
  R: TCodeReader;
  Before: array[0..4095] of SmallInt;
  Last, First: array[0..4095] of Byte;
  Long: array[0..4095] of Word;
  Least, Width, Clear, Next, Old, Code, N, I, K, P: Integer;
begin
  if At >= Size then
    raise EGIFException.Create(SGIFBad);
  Least := D[At];
  Inc(At);
  if (Least < 1) or (Least > 11) then
    raise EGIFException.Create(SGIFBad);
  R.D := D;
  R.Size := Size;
  R.At := At;
  R.Left := 0;
  R.Bits := 0;
  R.Count := 0;
  Clear := 1 shl Least;
  for I := 0 to Clear - 1 do
  begin
    Before[I] := -1;
    Last[I] := I;
    First[I] := I;
    Long[I] := 1;
  end;
  Width := Least + 1;
  Next := Clear + 2;
  Old := -1;
  P := 0;
  while P < Count do
  begin
    Code := R.Get(Width);
    if (Code < 0) or (Code = Clear + 1) then
      Break;
    if Code = Clear then
    begin
      Width := Least + 1;
      Next := Clear + 2;
      Old := -1;
      Continue;
    end;
    if Old < 0 then
    begin
      if Code >= Clear then
        raise EGIFException.Create(SGIFBad);
      Into[P] := Code;
      Inc(P);
      Old := Code;
      Continue;
    end;
    if Code > Next then
      raise EGIFException.Create(SGIFBad);
    if Next < 4096 then
    begin
      Before[Next] := Old;
      First[Next] := First[Old];
      Long[Next] := Long[Old] + 1;
      { the code that is being made now ends as it begins }
      if Code = Next then
        Last[Next] := First[Old]
      else
        Last[Next] := First[Code];
      Inc(Next);
    end
    else if Code >= Next then
      raise EGIFException.Create(SGIFBad);
    { from its end to its beginning }
    N := Long[Code];
    K := Code;
    for I := P + N - 1 downto P do
    begin
      if I < Count then
        Into[I] := Last[K];
      K := Before[K];
    end;
    Inc(P, N);
    Old := Code;
    if (Next = 1 shl Width) and (Width < 12) then
      Inc(Width);
  end;
  { the blocks that are left }
  At := R.At + R.Left;
  while (At < Size) and (D[At] <> 0) do
    Inc(At, D[At] + 1);
  Inc(At);
end;

type
  TCodeWriter = record
    Into: TStream;
    Block: array[0..255] of Byte;
    Bits: LongWord;
    Count: Integer;
    procedure PutByte(B: Byte);
    procedure Put(Code, Width: Integer);
    procedure Flush;
  end;

procedure TCodeWriter.PutByte(B: Byte);
begin
  Inc(Block[0]);
  Block[Block[0]] := B;
  if Block[0] = 255 then
  begin
    Into.WriteBuffer(Block, 256);
    Block[0] := 0;
  end;
end;

procedure TCodeWriter.Put(Code, Width: Integer);
begin
  Bits := Bits or (LongWord(Code) shl Count);
  Inc(Count, Width);
  while Count >= 8 do
  begin
    PutByte(Bits and 255);
    Bits := Bits shr 8;
    Dec(Count, 8);
  end;
end;

procedure TCodeWriter.Flush;
begin
  if Count > 0 then
    PutByte(Bits and 255);
  if Block[0] > 0 then
    Into.WriteBuffer(Block, Block[0] + 1);
  Block[0] := 0;
  Into.WriteBuffer(Block, 1);
end;

procedure Encode(Stream: TStream; P: PByte; Count, Least: Integer);
const
  HashSize = 8192;
var
  W: TCodeWriter;
  Keys: array of Integer;
  Codes: array of SmallInt;
  Clear, Next, Width, Now, I, H, Key: Integer;

  procedure Start;
  var
    K: Integer;
  begin
    for K := 0 to HashSize - 1 do
      Codes[K] := -1;
    Next := Clear + 2;
    W.Put(Clear, Width);
    Width := Least + 1;
  end;

begin
  SetLength(Keys, HashSize);
  SetLength(Codes, HashSize);
  W.Into := Stream;
  W.Block[0] := 0;
  W.Bits := 0;
  W.Count := 0;
  Clear := 1 shl Least;
  Width := Least + 1;
  Stream.WriteByte(Least);
  Start;
  Now := P[0];
  for I := 1 to Count - 1 do
  begin
    Key := (Now shl 8) or P[I];
    H := ((Key shr 4) xor (Key * 5)) and (HashSize - 1);
    while (Codes[H] >= 0) and (Keys[H] <> Key) do
      H := (H + 1) and (HashSize - 1);
    if Codes[H] >= 0 then
    begin
      Now := Codes[H];
      Continue;
    end;
    W.Put(Now, Width);
    Now := P[I];
    if Next < 4096 then
    begin
      { the reader is one code behind: the width grows once this one has been used }
      if (Next = 1 shl Width) and (Width < 12) then
        Inc(Width);
      Keys[H] := Key;
      Codes[H] := Next;
      Inc(Next);
    end
    else
      Start;
  end;
  W.Put(Now, Width);
  if (Next = 1 shl Width) and (Width < 12) then
    Inc(Width);
  W.Put(Clear + 1, Width);
  W.Flush;
end;

{ --- a frame in the file --- }

{ How many bits a colour's number has, of a map of Count colours }
function BitsOf(Count: Integer): Integer;
begin
  Result := 1;
  while 1 shl Result < Count do
    Inc(Result);
end;

procedure WriteMap(Stream: TStream; Map: TGIFColorMap);
var
  I: Integer;
  C: LongWord;
begin
  for I := 0 to 1 shl BitsOf(Map.Count) - 1 do
  begin
    C := 0;
    if I < Map.Count then
      C := Map.FColors[I];
    Stream.WriteByte((C shr 16) and 255);
    Stream.WriteByte((C shr 8) and 255);
    Stream.WriteByte(C and 255);
  end;
end;

{ The row that comes Nth in an interlaced picture }
function Interlace(N, Height: Integer): Integer;
var
  Rows: Integer;
begin
  Rows := (Height + 7) div 8;
  if N < Rows then
    Exit(N * 8);
  Dec(N, Rows);
  Rows := (Height + 3) div 8;
  if N < Rows then
    Exit(N * 8 + 4);
  Dec(N, Rows);
  Rows := (Height + 1) div 4;
  if N < Rows then
    Exit(N * 4 + 2);
  Dec(N, Rows);
  Result := N * 2 + 1;
end;

procedure TGIFFrame.WriteTo(Stream: TStream);
var
  B: Byte;
  Turned: array of Byte;
  P: PByte;
  Y, Least: Integer;
begin
  if FLoop <> nil then
  begin
    Stream.WriteByte($21);
    Stream.WriteByte($FF);
    Stream.WriteByte(11);
    Stream.WriteBuffer(PAnsiChar('NETSCAPE2.0')^, 11);
    Stream.WriteByte(3);
    Stream.WriteByte(1);
    Stream.WriteWord(NtoLE(FLoop.Loops));
    Stream.WriteByte(0);
  end;
  if (FGCE <> nil) or (FTransparent >= 0) then
  begin
    Stream.WriteByte($21);
    Stream.WriteByte($F9);
    Stream.WriteByte(4);
    B := 0;
    if FTransparent >= 0 then
      B := 1;
    if FGCE <> nil then
    begin
      B := B or (Ord(FGCE.Disposal) shl 2) or (Ord(FGCE.UserInput) shl 1);
      Stream.WriteByte(B);
      Stream.WriteWord(NtoLE(FGCE.Delay));
    end
    else
    begin
      Stream.WriteByte(B);
      Stream.WriteWord(0);
    end;
    if FTransparent >= 0 then
      Stream.WriteByte(FTransparent)
    else
      Stream.WriteByte(0);
    Stream.WriteByte(0);
  end;
  Stream.WriteByte($2C);
  Stream.WriteWord(NtoLE(Word(FLeft)));
  Stream.WriteWord(NtoLE(Word(FTop)));
  Stream.WriteWord(NtoLE(Word(FWidth)));
  Stream.WriteWord(NtoLE(Word(FHeight)));
  B := 0;
  if FColorMap.Count > 0 then
    B := $80 or (BitsOf(FColorMap.Count) - 1);
  if FInterlaced then
    B := B or $40;
  Stream.WriteByte(B);
  if FColorMap.Count > 0 then
    WriteMap(Stream, FColorMap);
  P := @FPixels[0];
  if FInterlaced then
  begin
    SetLength(Turned, Length(FPixels));
    for Y := 0 to FHeight - 1 do
      Move(FPixels[Interlace(Y, FHeight) * FWidth], Turned[Y * FWidth], FWidth);
    P := @Turned[0];
  end;
  Least := BitsOf(ActiveColorMap.Count);
  if Least < 2 then
    Least := 2;
  Encode(Stream, P, FWidth * FHeight, Least);
end;

{ --- the frames --- }

constructor TGIFImageList.Create;
begin
  inherited Create;
  FList := TList.Create;
end;

destructor TGIFImageList.Destroy;
begin
  Clear;
  FList.Free;
  inherited Destroy;
end;

procedure TGIFImageList.Clear;
var
  I: Integer;
begin
  for I := FList.Count - 1 downto 0 do
    TGIFFrame(FList[I]).Free;
  FList.Clear;
end;

function TGIFImageList.GetCount: Integer;
begin
  Result := FList.Count;
end;

function TGIFImageList.GetFrame(Index: Integer): TGIFFrame;
begin
  Result := TGIFFrame(FList[Index]);
end;

procedure TGIFImageList.Delete(Index: Integer);
begin
  TGIFFrame(FList[Index]).Free;
  FList.Delete(Index);
end;

procedure TGIFImageList.Exchange(Index1, Index2: Integer);
begin
  FList.Exchange(Index1, Index2);
end;

procedure TGIFImageList.Move(CurIndex, NewIndex: Integer);
begin
  FList.Move(CurIndex, NewIndex);
end;

function TGIFImageList.IndexOf(Frame: TGIFFrame): Integer;
begin
  Result := FList.IndexOf(Frame);
end;

{ --- one frame after the other --- }

constructor TGIFRenderer.Create(AImage: TGIFImage);
begin
  inherited Create;
  FImage := AImage;
  FSpeed := 100;
  FBitmap := TBitmap.Create;
  Reset;
end;

destructor TGIFRenderer.Destroy;
begin
  FBitmap.Free;
  inherited Destroy;
end;

procedure TGIFRenderer.Reset;
begin
  FIndex := 0;
  FRound := 0;
  FBefore := nil;
  FScreen := nil;
  SetLength(FScreen, FImage.FScreenWidth * FImage.FScreenHeight);
  ShowFrame;
end;

function TGIFRenderer.GetFrame: TGIFFrame;
begin
  Result := nil;
  if FIndex < FImage.Images.Count then
    Result := FImage.Images[FIndex];
end;

function TGIFRenderer.GetFrameDelay: Integer;
begin
  Result := 0;
  if Frame <> nil then
    Result := Frame.TimeToShow;
  if FSpeed > 0 then
    Result := Result * 100 div FSpeed;
end;

{ The frame over the screen; what was there is kept when it has to come back }
procedure TGIFRenderer.ShowFrame;
var
  F: TGIFFrame;
begin
  F := Frame;
  if (F = nil) or (Length(FScreen) = 0) then
    Exit;
  if (F.FGCE <> nil) and (F.FGCE.Disposal = dmPrevious) then
    FBefore := Copy(FScreen, 0, Length(FScreen));
  F.DrawOn(@FScreen[0], FImage.FScreenWidth, FImage.FScreenHeight);
end;

procedure TGIFRenderer.NextFrame;
var
  F: TGIFFrame;
  Y, W, L: Integer;
begin
  F := Frame;
  if F = nil then
    Exit;
  if FIndex = FImage.Images.Count - 1 then
  begin
    { from a clear screen again }
    Inc(FRound);
    FIndex := 0;
    FillChar(FScreen[0], Length(FScreen) * 4, 0);
    FBefore := nil;
    ShowFrame;
    Exit;
  end;
  if F.FGCE <> nil then
    case F.FGCE.Disposal of
      dmBackground:
        begin
          L := F.Width;
          if F.Left + L > FImage.FScreenWidth then
            L := FImage.FScreenWidth - F.Left;
          for Y := F.Top to F.Top + F.Height - 1 do
            if (Y < FImage.FScreenHeight) and (L > 0) then
              FillChar(FScreen[Y * FImage.FScreenWidth + F.Left], L * 4, 0);
        end;
      dmPrevious:
        if Length(FBefore) = Length(FScreen) then
          Move(FBefore[0], FScreen[0], Length(FScreen) * 4);
    end;
  Inc(FIndex);
  ShowFrame;
end;

procedure TGIFRenderer.SetFrameIndex(Value: Integer);
var
  Round: Integer;
begin
  if (Value < 0) or (Value >= FImage.Images.Count) then
    raise EGIFException.CreateFmt('Frame index out of range (%d)', [Value]);
  Round := FRound;
  if Value < FIndex then
    Reset;
  while FIndex < Value do
    NextFrame;
  FRound := Round;
end;

function TGIFRenderer.GetBitmap: TBitmap;
begin
  if Length(FScreen) > 0 then
    npc_put_pixels(FBitmap.Canvas.Handle, @FScreen[0], FImage.FScreenWidth, FImage.FScreenHeight);
  Result := FBitmap;
end;

procedure TGIFRenderer.Draw(ACanvas: TCanvas; const Rect: TRect);
begin
  if Frame <> nil then
    ACanvas.StretchDraw(Rect, Bitmap);
end;

{ --- the picture --- }

constructor TGIFImage.Create;
begin
  inherited Create;
  FImages := TGIFImageList.Create;
  FGlobal := TGIFColorMap.Create;
  FTransparent := True;
  FSpeed := 100;
  FVersion := gv89a;
  FRenderer := TGIFRenderer.Create(Self);
end;

destructor TGIFImage.Destroy;
begin
  OnChange := nil;
  FTimer.Free;
  FRenderer.Free;
  FImages.Free;
  FGlobal.Free;
  inherited Destroy;
end;

function TGIFImage.GetEmpty: Boolean;
begin
  Result := (FImages = nil) or (FImages.Count = 0);
end;

{ No frames }
procedure TGIFImage.Forget;
begin
  if FTimer <> nil then
    FTimer.Enabled := False;
  FImages.Clear;
  FGlobal.Clear;
  FScreenWidth := 0;
  FScreenHeight := 0;
  FBackground := 0;
  FVersion := gv89a;
  FRenderer.Reset;
end;

procedure TGIFImage.Clear;
begin
  Forget;
  Show;
end;

{ The bitmap is what the renderer has }
procedure TGIFImage.Show;
var
  I: Integer;
  P: array of LongWord;
begin
  if FImages.Count = 0 then
  begin
    SetSize(0, 0);
    Exit;
  end;
  if Length(FRenderer.FScreen) <> FScreenWidth * FScreenHeight then
    FRenderer.Reset;
  if FTransparent then
    npc_put_pixels(Canvas.Handle, @FRenderer.FScreen[0], FScreenWidth, FScreenHeight)
  else
  begin
    P := Copy(FRenderer.FScreen, 0, Length(FRenderer.FScreen));
    for I := 0 to High(P) do
      if P[I] = 0 then
        P[I] := $FFFFFFFF;
    npc_put_pixels(Canvas.Handle, @P[0], FScreenWidth, FScreenHeight);
  end;
  Changed(Self);
end;

procedure TGIFImage.Assign(Source: TPersistent);
var
  S: TGIFImage;
  I: Integer;
  F: TGIFFrame;
begin
  if Source = Self then
    Exit;
  if Source = nil then
  begin
    Clear;
    Exit;
  end;
  if Source is TGIFImage then
  begin
    S := TGIFImage(Source);
    Forget;
    FVersion := S.FVersion;
    FScreenWidth := S.FScreenWidth;
    FScreenHeight := S.FScreenHeight;
    FBackground := S.FBackground;
    FGlobal.Assign(S.FGlobal);
    FTransparent := S.FTransparent;
    FLoop := S.FLoop;
    FSpeed := S.FSpeed;
    FRenderer.Speed := FSpeed;
    for I := 0 to S.Images.Count - 1 do
    begin
      F := TGIFFrame.Create(Self);
      FImages.FList.Add(F);
      F.Assign(S.Images[I]);
    end;
    FRenderer.Reset;
    Show;
    Animate := S.Animate;
  end
  else if (Source is TGraphic) or (Source is TPicture) or (Source is TGIFFrame) then
  begin
    Forget;
    Add(Source);
  end
  else
    inherited Assign(Source);
end;

function TGIFImage.Add(Source: TPersistent): TGIFFrame;
begin
  Result := TGIFFrame.Create(Self);
  try
    Result.Assign(Source);
  except
    Result.Free;
    raise;
  end;
  FImages.FList.Add(Result);
  if Result.Left + Result.Width > FScreenWidth then
    FScreenWidth := Result.Left + Result.Width;
  if Result.Top + Result.Height > FScreenHeight then
    FScreenHeight := Result.Top + Result.Height;
  FRenderer.Reset;
  Show;
  Time;
end;

function TGIFImage.GetBackgroundColor: TColor;
begin
  Result := clNone;
  if FBackground < FGlobal.Count then
    Result := FGlobal[FBackground];
end;

function TGIFImage.GetIsTransparent: Boolean;
var
  I: Integer;
begin
  Result := True;
  for I := 0 to FImages.Count - 1 do
    if FImages[I].Transparent then
      Exit;
  Result := False;
end;

procedure TGIFImage.SetTransparent(Value: Boolean);
begin
  if Value = FTransparent then
    Exit;
  FTransparent := Value;
  Show;
end;

{ --- it moves --- }

procedure TGIFImage.SetAnimate(Value: Boolean);
begin
  if Value = FAnimate then
    Exit;
  FAnimate := Value;
  if Value then
  begin
    FRenderer.Reset;
    Show;
  end;
  Time;
end;

procedure TGIFImage.SetAnimateLoop(Value: TGIFAnimationLoop);
begin
  FLoop := Value;
  Time;
end;

procedure TGIFImage.SetSpeed(Value: Integer);
begin
  if Value < 0 then
    Value := 0
  else if Value > 1000 then
    Value := 1000;
  FSpeed := Value;
  FRenderer.Speed := Value;
  Time;
end;

{ The last frame isn't the end }
function TGIFImage.LoopsLeft: Boolean;
var
  L: TGIFAppExtNSLoop;
begin
  Result := FLoop = glContinously;
  if FLoop <> glEnabled then
    Exit;
  L := FImages[0].FLoop;
  Result := (L <> nil) and ((L.Loops = 0) or (FRenderer.FRound < L.Loops));
end;

{ The timer for the frame that shows }
procedure TGIFImage.Time;
var
  On_: Boolean;
begin
  On_ := FAnimate and (FSpeed > 0) and (FImages.Count > 1) and
    ((FRenderer.FrameIndex < FImages.Count - 1) or LoopsLeft);
  if FTimer = nil then
  begin
    if not On_ then
      Exit;
    FTimer := TTimer.Create(nil);
    FTimer.Enabled := False;
    FTimer.OnTimer := Tick;
  end;
  if On_ and (FTimer.Interval <> FRenderer.FrameDelay) then
    FTimer.Interval := FRenderer.FrameDelay;
  if FTimer.Enabled <> On_ then
    FTimer.Enabled := On_;
end;

procedure TGIFImage.Tick(Sender: TObject);
begin
  FRenderer.NextFrame;
  Show;
  if Assigned(FOnAnimate) then
    FOnAnimate(Self);
  if (FRenderer.FrameIndex = FImages.Count - 1) and Assigned(FOnLoop) then
    FOnLoop(Self);
  Time;
end;

{ --- the file --- }

class function TGIFImage.CanLoadFromStream(Stream: TStream): Boolean;
var
  Head: array[0..5] of AnsiChar;
  At: Int64;
begin
  At := Stream.Position;
  Result := (Stream.Read(Head, 6) = 6) and (Head[0] = 'G') and (Head[1] = 'I') and (Head[2] = 'F') and
    (Head[3] = '8') and (Head[4] in ['7', '9']) and (Head[5] = 'a');
  Stream.Position := At;
end;

procedure TGIFImage.Read(const D: TBytes);
var
  At, Size, Loops, I, N: Integer;
  F: TGIFFrame;
  G: array[0..3] of Byte;
  HasG: Boolean;
  Turned: array of Byte;

  function Get: Integer;
  begin
    if At >= Size then
      raise EGIFException.Create(SGIFBad);
    Result := D[At];
    Inc(At);
  end;

  function GetWord: Integer;
  begin
    Result := Get;
    Result := Result or (Get shl 8);
  end;

  procedure GetMap(Map: TGIFColorMap; Count: Integer);
  var
    K: Integer;
  begin
    if At + Count * 3 > Size then
      raise EGIFException.Create(SGIFBad);
    SetLength(Map.FColors, Count);
    for K := 0 to Count - 1 do
    begin
      Map.FColors[K] := $FF000000 or (LongWord(D[At]) shl 16) or (LongWord(D[At + 1]) shl 8) or D[At + 2];
      Inc(At, 3);
    end;
  end;

  procedure SkipBlocks;
  var
    K: Integer;
  begin
    repeat
      K := Get;
      Inc(At, K);
    until K = 0;
  end;

begin
  Size := Length(D);
  if (Size < 13) or (D[0] <> Ord('G')) or (D[1] <> Ord('I')) or (D[2] <> Ord('F')) then
    raise EGIFException.Create(SGIFBad);
  FVersion := gv89a;
  if D[4] = Ord('7') then
    FVersion := gv87a;
  At := 6;
  FScreenWidth := GetWord;
  FScreenHeight := GetWord;
  N := Get;
  FBackground := Get;
  Get;
  if N and $80 <> 0 then
    GetMap(FGlobal, 2 shl (N and 7));
  HasG := False;
  Loops := -1;
  while At < Size do
    case Get of
      $3B: Break;
      $21:
        case Get of
          $F9:
            begin
              if Get <> 4 then
                raise EGIFException.Create(SGIFBad);
              for I := 0 to 3 do
                G[I] := Get;
              HasG := True;
              SkipBlocks;
            end;
          $FF:
            begin
              N := Get;
              if (N = 11) and (At + 16 <= Size) and ((CompareMem(@D[At], PAnsiChar('NETSCAPE2.0'), 11)) or
                (CompareMem(@D[At], PAnsiChar('ANIMEXTS1.0'), 11))) and (D[At + 11] = 3) and (D[At + 12] = 1) then
                Loops := D[At + 13] or (D[At + 14] shl 8);
              Inc(At, N);
              SkipBlocks;
            end;
        else
          SkipBlocks;
        end;
      $2C:
        begin
          F := TGIFFrame.Create(Self);
          FImages.FList.Add(F);
          F.FLeft := GetWord;
          F.FTop := GetWord;
          F.FWidth := GetWord;
          F.FHeight := GetWord;
          N := Get;
          F.FInterlaced := N and $40 <> 0;
          if N and $80 <> 0 then
            GetMap(F.FColorMap, 2 shl (N and 7));
          if Int64(F.FWidth) * F.FHeight > MaxPixels then
            raise EGIFException.Create(SGIFBig);
          if HasG then
            with TGIFGraphicControlExtension.Create(F) do
            begin
              Delay := G[1] or (G[2] shl 8);
              if (G[0] shr 2) and 7 <= 3 then
                Disposal := TDisposalMethod((G[0] shr 2) and 7);
              UserInput := G[0] and 2 <> 0;
              if G[0] and 1 <> 0 then
                F.FTransparent := G[3];
            end;
          HasG := False;
          if (Loops >= 0) and (FImages.Count = 1) then
            TGIFAppExtNSLoop.Create(F).Loops := Loops;
          SetLength(F.FPixels, F.FWidth * F.FHeight);
          { what a file that is cut off doesn't have shows through }
          if (F.FTransparent >= 0) and (Length(F.FPixels) > 0) then
            FillChar(F.FPixels[0], Length(F.FPixels), F.FTransparent);
          if F.Empty then
          begin
            Inc(At);
            SkipBlocks;
          end
          else
            Decode(@D[0], Size, At, @F.FPixels[0], Length(F.FPixels));
          if F.FInterlaced and not F.Empty then
          begin
            Turned := Copy(F.FPixels, 0, Length(F.FPixels));
            for I := 0 to F.FHeight - 1 do
              Move(Turned[I * F.FWidth], F.FPixels[Interlace(I, F.FHeight) * F.FWidth], F.FWidth);
          end;
        end;
      0: ;
    else
      raise EGIFException.Create(SGIFBad);
    end;
  if FImages.Count = 0 then
    raise EGIFException.Create(SGIFEmpty);
  { a loop that came after the first frame }
  if (Loops >= 0) and (FImages[0].FLoop = nil) then
    TGIFAppExtNSLoop.Create(FImages[0]).Loops := Loops;
  if (FScreenWidth = 0) or (FScreenHeight = 0) then
  begin
    FScreenWidth := FImages[0].Width;
    FScreenHeight := FImages[0].Height;
  end;
  if Int64(FScreenWidth) * FScreenHeight > MaxPixels then
    raise EGIFException.Create(SGIFBig);
end;

procedure TGIFImage.LoadFromStream(Stream: TStream);
var
  D: TBytes;
  N: Integer;
begin
  N := Stream.Size - Stream.Position;
  SetLength(D, N);
  if N > 0 then
    Stream.ReadBuffer(D[0], N);
  Forget;
  try
    Read(D);
  except
    Clear;
    raise;
  end;
  FRenderer.Reset;
  Show;
  Time;
end;

procedure TGIFImage.LoadFromFile(const FileName: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(FileName, fmOpenRead or fmShareDenyWrite);
  try
    LoadFromStream(F);
  finally
    F.Free;
  end;
end;

procedure TGIFImage.SaveToStream(Stream: TStream);
var
  I: Integer;
  Head: string;
begin
  if Empty then
    raise EGIFException.Create(SGIFEmpty);
  Head := 'GIF89a';
  Stream.WriteBuffer(Head[1], 6);
  Stream.WriteWord(NtoLE(Word(FScreenWidth)));
  Stream.WriteWord(NtoLE(Word(FScreenHeight)));
  if FGlobal.Count > 0 then
    Stream.WriteByte($F0 or (BitsOf(FGlobal.Count) - 1))
  else
    Stream.WriteByte($70);
  Stream.WriteByte(FBackground);
  Stream.WriteByte(0);
  if FGlobal.Count > 0 then
    WriteMap(Stream, FGlobal);
  for I := 0 to FImages.Count - 1 do
    if not FImages[I].Empty then
      FImages[I].WriteTo(Stream);
  Stream.WriteByte($3B);
end;

procedure TGIFImage.SaveToFile(const FileName: string);
var
  F: TFileStream;
begin
  F := TFileStream.Create(FileName, fmCreate);
  try
    SaveToStream(F);
  finally
    F.Free;
  end;
end;

initialization
  TPicture.RegisterFileFormat('gif', 'CompuServe GIF Image', TGIFImage);

finalization
  TPicture.UnregisterGraphicClass(TGIFImage);
end.
