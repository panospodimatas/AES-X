unit TeEngine;
{ gxPascal's own: charts, by the names that TeeChart (Delphi's TChart) has: lines, areas, points, bars, pies.

    Chart1.AddSeries(TBarSeries.Create(Self));
    Chart1[0].Title := 'Apples';
    Chart1[0].Add(12, 'January');
    Chart1[0].Add(17, 'February');

  The units Chart, Series and TeeProcs have the same classes, as Delphi's programs use them.  The mouse on a chart shows
  the values under it.  There is one axis of values (no right axis), no depth (View3D is kept) and no zoom. }

{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Types, Graphics, Controls, ExtCtrls;

const
  { a series' or a point's colour that the chart chooses }
  clTeeColor = TColor($20000000);

type
  ChartException = class(Exception);
  TChartValue = Double;

  TCustomChart = class;
  TChart = class;
  TChartSeries = class;
  TChartSeriesClass = class of TChartSeries;

  { a part of a chart, or of a series: when it changes the chart is drawn again }
  TChartPart = class(TPersistent)
  private
    FOwner: TObject;
    FVisible: Boolean;
    FFont: TFont;
    procedure SetVisible(Value: Boolean);
    procedure SetFont(Value: TFont);
  protected
    procedure Changed(Sender: TObject);
  public
    constructor Create(AOwner: TObject);
    destructor Destroy; override;
    property Visible: Boolean read FVisible write SetVisible;
    { its colour clWindowText: the chart's own, for its background }
    property Font: TFont read FFont write SetFont;
  end;

  TChartTitle = class(TChartPart)
  private
    FText: TStringList;
    FAlignment: TAlignment;
    function GetText: TStrings;
    procedure SetText(Value: TStrings);
    function GetCaption: string;
    procedure SetCaption(const Value: string);
    procedure SetAlignment(Value: TAlignment);
  public
    constructor Create(AOwner: TObject);
    destructor Destroy; override;
    property Text: TStrings read GetText write SetText;
    property Caption: string read GetCaption write SetCaption;
    property Alignment: TAlignment read FAlignment write SetAlignment;
  end;
  TChartAxisTitle = class(TChartTitle);

  TLegendAlignment = (laLeft, laRight, laTop, laBottom);
  TLegendStyle = (lsAuto, lsSeries, lsValues, lsLastValues);

  { which colour is which series, a pie's which slice; one series alone needs none (LegendStyle lsSeries: it has one) }
  TChartLegend = class(TChartPart)
  private
    FAlignment: TLegendAlignment;
    FStyle: TLegendStyle;
    procedure SetAlignment(Value: TLegendAlignment);
    procedure SetStyle(Value: TLegendStyle);
  public
    property Alignment: TLegendAlignment read FAlignment write SetAlignment;
    property LegendStyle: TLegendStyle read FStyle write SetStyle;
  end;

  TChartPen = class(TPen)
  private
    FVisible: Boolean;
    procedure SetVisible(Value: Boolean);
  public
    constructor Create;
    property Visible: Boolean read FVisible write SetVisible;
  end;

  TChartAxis = class(TChartPart)
  private
    FTitle: TChartAxisTitle;
    FGrid: TChartPen;
    FAutomatic, FAutoMax, FAutoMin: Boolean;
    FMinimum, FMaximum, FIncrement: Double;
    FFormat, FDateFormat: string;
    FLow, FHigh, FStep: Double;
    procedure SetAutomatic(Value: Boolean);
    procedure SetAutoMax(Value: Boolean);
    procedure SetAutoMin(Value: Boolean);
    procedure SetMinimum(Value: Double);
    procedure SetMaximum(Value: Double);
    procedure SetIncrement(Value: Double);
    procedure SetFormat(const Value: string);
    procedure SetDateFormat(const Value: string);
    procedure SetTitle(Value: TChartAxisTitle);
    procedure SetGrid(Value: TChartPen);
  public
    constructor Create(AOwner: TObject);
    destructor Destroy; override;
    procedure SetMinMax(AMin, AMax: Double);
    property Title: TChartAxisTitle read FTitle write SetTitle;
    { its lines; the left one's are the values' also when the bars go across }
    property Grid: TChartPen read FGrid write SetGrid;
    { from the least value to the greatest, bars and areas from 0 }
    property Automatic: Boolean read FAutomatic write SetAutomatic;
    property AutomaticMaximum: Boolean read FAutoMax write SetAutoMax;
    property AutomaticMinimum: Boolean read FAutoMin write SetAutoMin;
    property Minimum: Double read FMinimum write SetMinimum;
    property Maximum: Double read FMaximum write SetMaximum;
    { between two labels; 0: the chart's choice }
    property Increment: Double read FIncrement write SetIncrement;
    { FormatFloat's; FormatDateTime's for a list that is DateTime ('': by what there is) }
    property AxisValuesFormat: string read FFormat write SetFormat;
    property DateTimeFormat: string read FDateFormat write SetDateFormat;
  end;

  TChartValueList = class(TPersistent)
  private
    FSeries: TChartSeries;
    FValues: array of TChartValue;
    FName: string;
    FDateTime: Boolean;
    FOrder: Integer;
    function GetValue(Index: Integer): TChartValue;
    procedure SetValue(Index: Integer; Value: TChartValue);
    function GetCount: Integer;
    procedure SetDateTime(Value: Boolean);
  public
    constructor Create(ASeries: TChartSeries);
    function MaxValue: Double;
    function MinValue: Double;
    function Total: Double;
    property Value[Index: Integer]: TChartValue read GetValue write SetValue; default;
    property Count: Integer read GetCount;
    { the values are dates }
    property DateTime: Boolean read FDateTime write SetDateTime;
    { kept }
    property Name: string read FName write FName;
  end;

  TSeriesMarksStyle = (smsValue, smsPercent, smsLabel, smsLabelPercent, smsLabelValue, smsLegend, smsPercentTotal,
    smsLabelPercentTotal, smsXValue);

  { the values beside the points }
  TSeriesMarks = class(TChartPart)
  private
    FStyle: TSeriesMarksStyle;
    procedure SetStyle(Value: TSeriesMarksStyle);
  public
    property Style: TSeriesMarksStyle read FStyle write SetStyle;
  end;

  TSeriesPointer = class(TChartPart)
  private
    FSize: Integer;
    procedure SetSize(Value: Integer);
  public
    { half a point's width }
    property HorizSize: Integer read FSize write SetSize;
    property VertSize: Integer read FSize write SetSize;
  end;

  TOnGetMarkText = procedure(Sender: TChartSeries; ValueIndex: Integer; var MarkText: string) of object;

  TSeriesKind = (skLine, skArea, skPoint, skBar, skHorizBar, skPie);

  TChartSeries = class(TComponent)
  private
    FChart: TCustomChart;
    FTitle: string;
    FX, FY: TChartValueList;
    FLabels: TStringList;
    FColors: array of TColor;
    FColor: TColor;
    FSlot: Integer;
    FActive, FShowInLegend, FColorEach: Boolean;
    FMarks: TSeriesMarks;
    FFormat, FPercentFormat: string;
    FUpdating: Integer;
    FOnMark: TOnGetMarkText;
    procedure SetChart(Value: TCustomChart);
    procedure SetTitle(const Value: string);
    procedure SetActive(Value: Boolean);
    procedure SetShowInLegend(Value: Boolean);
    procedure SetColorEach(Value: Boolean);
    procedure SetSeriesColor(Value: TColor);
    function GetSeriesColor: TColor;
    procedure SetFormat(const Value: string);
    procedure SetPercentFormat(const Value: string);
    function GetX(Index: Integer): TChartValue;
    procedure SetX(Index: Integer; Value: TChartValue);
    function GetY(Index: Integer): TChartValue;
    procedure SetY(Index: Integer; Value: TChartValue);
    function GetLabel(Index: Integer): string;
    procedure SetLabel(Index: Integer; const Value: string);
    function GetPointColor(Index: Integer): TColor;
    procedure SetPointColor(Index: Integer; Value: TColor);
    procedure SetMarks(Value: TSeriesMarks);
    procedure SetXList(Value: TChartValueList);
    procedure SetYList(Value: TChartValueList);
    procedure Check(Index: Integer);
  protected
    class function Kind: TSeriesKind; virtual;
    procedure Changed;
    procedure SetName(const Value: TComponentName); override;
    procedure SetParentComponent(Value: TComponent); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    function GetParentComponent: TComponent; override;
    function HasParent: Boolean; override;
    { a value more: its index.  X is the one after the last, or 0 }
    function Add(const AValue: Double; const ALabel: string = ''; AColor: TColor = clTeeColor): Integer; virtual;
    function AddXY(const AXValue, AYValue: Double; const ALabel: string = ''; AColor: TColor = clTeeColor): Integer; virtual;
    function AddX(const AXValue: Double; const ALabel: string = ''; AColor: TColor = clTeeColor): Integer;
    function AddY(const AYValue: Double; const ALabel: string = ''; AColor: TColor = clTeeColor): Integer;
    procedure AddArray(const Values: array of Double);
    { a gap in the line }
    function AddNull(const ALabel: string = ''): Integer;
    function IsNull(Index: Integer): Boolean;
    procedure Delete(Index: Integer);
    procedure Clear;
    function Count: Integer;
    { many changes, drawn once }
    procedure BeginUpdate;
    procedure EndUpdate;
    procedure RefreshSeries;
    procedure Repaint;
    { some values to see something }
    procedure FillSampleValues(ACount: Integer = 6);
    function MaxYValue: Double;
    function MinYValue: Double;
    function MaxXValue: Double;
    function MinXValue: Double;
    { a point that a mouse at X, Y means; -1 none }
    function Clicked(X, Y: Integer): Integer;
    function GetMarkText(Index: Integer): string;
    property XValue[Index: Integer]: TChartValue read GetX write SetX;
    property YValue[Index: Integer]: TChartValue read GetY write SetY;
    property XLabel[Index: Integer]: string read GetLabel write SetLabel;
    property ValueColor[Index: Integer]: TColor read GetPointColor write SetPointColor;
  published
    property ParentChart: TCustomChart read FChart write SetChart;
    property Title: string read FTitle write SetTitle;
    property Active: Boolean read FActive write SetActive default True;
    property ShowInLegend: Boolean read FShowInLegend write SetShowInLegend default True;
    property SeriesColor: TColor read GetSeriesColor write SetSeriesColor;
    property ColorEachPoint: Boolean read FColorEach write SetColorEach;
    property Marks: TSeriesMarks read FMarks write SetMarks;
    property ValueFormat: string read FFormat write SetFormat;
    property PercentFormat: string read FPercentFormat write SetPercentFormat;
    property XValues: TChartValueList read FX write SetXList;
    property YValues: TChartValueList read FY write SetYList;
    property OnGetMarkText: TOnGetMarkText read FOnMark write FOnMark;
  end;

  TCustomSeries = class(TChartSeries)
  private
    FPen: TChartPen;
    FPointer: TSeriesPointer;
    FStairs: Boolean;
    procedure SetPen(Value: TChartPen);
    procedure SetPointer(Value: TSeriesPointer);
    procedure SetStairs(Value: Boolean);
    procedure PenChanged(Sender: TObject);
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
  published
    { its width; the colour is the series' }
    property LinePen: TChartPen read FPen write SetPen;
    property Pointer: TSeriesPointer read FPointer write SetPointer;
    property Stairs: Boolean read FStairs write SetStairs default False;
  end;

  TLineSeries = class(TCustomSeries);
  { its line, and a light fill from it down to 0 }
  TAreaSeries = class(TCustomSeries)
  protected
    class function Kind: TSeriesKind; override;
  end;
  TPointSeries = class(TCustomSeries)
  protected
    class function Kind: TSeriesKind; override;
  public
    constructor Create(AOwner: TComponent); override;
  end;

  TMultiBar = (mbNone, mbSide, mbStacked, mbStacked100);

  TCustomBarSeries = class(TChartSeries)
  private
    FMulti: TMultiBar;
    FPercent, FMost: Integer;
    procedure SetMulti(Value: TMultiBar);
    procedure SetPercent(Value: Integer);
    procedure SetMost(Value: Integer);
  public
    constructor Create(AOwner: TComponent); override;
  published
    { several series: beside each other, or one on the other.  It is the chart's: set for one it is for all }
    property MultiBar: TMultiBar read FMulti write SetMulti default mbSide;
    { how much of their place the bars take }
    property BarWidthPercent: Integer read FPercent write SetPercent default 70;
    { a bar is not wider than so many pixels; 0: as wide as there is place }
    property MaxBarWidth: Integer read FMost write SetMost default 24;
  end;
  TBarSeries = class(TCustomBarSeries)
  protected
    class function Kind: TSeriesKind; override;
  end;
  { from the left to the right; the values' axis is the lower one }
  THorizBarSeries = class(TCustomBarSeries)
  protected
    class function Kind: TSeriesKind; override;
  end;

  TPieOtherStyle = (poNone, poBelowPercent, poBelowValue);
  { the small slices as one }
  TPieOtherSlice = class(TPersistent)
  private
    FSeries: TChartSeries;
    FStyle: TPieOtherStyle;
    FText: string;
    FValue: Double;
    procedure SetStyle(Value: TPieOtherStyle);
    procedure SetText(const AText: string);
    procedure SetValue(AValue: Double);
  public
    property Style: TPieOtherStyle read FStyle write SetStyle;
    property Text: string read FText write SetText;
    property Value: Double read FValue write SetValue;
  end;

  TPieSeries = class(TChartSeries)
  private
    FOther: TPieOtherSlice;
    FHole, FRotation: Integer;
    FCircled: Boolean;
    procedure SetHole(Value: Integer);
    procedure SetRotation(Value: Integer);
    procedure SetOther(Value: TPieOtherSlice);
  protected
    class function Kind: TSeriesKind; override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
  published
    property OtherSlice: TPieOtherSlice read FOther write SetOther;
    { per cent of its radius: a ring }
    property DonutPercent: Integer read FHole write SetHole default 0;
    { degrees: where the first slice begins; 0 at the top }
    property RotationAngle: Integer read FRotation write SetRotation default 0;
    { it is a circle always }
    property Circled: Boolean read FCircled write FCircled;
  end;

  TChartClickSeries = procedure(Sender: TCustomChart; Series: TChartSeries; ValueIndex: Integer; Button: TMouseButton;
    Shift: TShiftState; X, Y: Integer) of object;
  TAxisOnGetLabel = procedure(Sender: TChartAxis; Series: TChartSeries; ValueIndex: Integer; var LabelText: string) of object;

  { where a value is drawn: what the mouse finds }
  TChartPlace = record
    Series: TChartSeries;
    Index: Integer;
    X1, Y1, X2, Y2: Double;
    { a slice: its angles }
    A1, A2: Double;
  end;

  TCustomChart = class(TPaintBox)
  private
    FSeries: TList;
    FTitle, FFoot: TChartTitle;
    FLegend: TChartLegend;
    FLeft, FBottom: TChartAxis;
    FView3D, FTips: Boolean;
    FPicture: TBitmap;
    FValid: Boolean;
    FPlaces: array of TChartPlace;
    FNPlaces: Integer;
    FPlot: TRect;
    FHotSeries: TChartSeries;
    FHotIndex: Integer;
    FHotX, FHotY: Integer;
    FOnClickSeries: TChartClickSeries;
    FOnAxisLabel: TAxisOnGetLabel;
    FOnAfterDraw: TNotifyEvent;
    { while it is drawn }
    FPix: array of LongWord;
    FW, FH: Integer;
    FCover: array of Single;
    FInk, FSoft, FGridInk, FBack: TColor;
    FDark: Boolean;
    function GetSeries(Index: Integer): TChartSeries;
    procedure SetView3D(Value: Boolean);
    procedure SetTitle(Value: TChartTitle);
    procedure SetFoot(Value: TChartTitle);
    procedure SetLegend(Value: TChartLegend);
    procedure SetLeft(Value: TChartAxis);
    procedure SetBottom(Value: TChartAxis);
    procedure Insert(S: TChartSeries);
    procedure Take(S: TChartSeries);
    { the drawing }
    procedure Poly(const P: array of Double; C: TColor; Alpha: Single = 1);
    procedure Box(X1, Y1, X2, Y2: Double; C: TColor);
    procedure Disc(X, Y, R: Double; C: TColor);
    procedure Stroke(X1, Y1, X2, Y2, W: Double; C: TColor);
    procedure Bar(X1, Y1, X2, Y2: Double; C: TColor; Round: Integer);
    procedure Place(S: TChartSeries; I: Integer; X1, Y1, X2, Y2: Double; A1: Double = 0; A2: Double = 0);
    function Slot(N: Integer): TColor;
    function PointColor(S: TChartSeries; I: Integer): TColor;
    function Ink(F: TFont; Soft: Boolean): TColor;
    procedure Render(W, H: Integer; Into: TBitmap);
    function PlaceOf(S: TChartSeries; I: Integer): Integer;
    procedure DrawTip;
    function Nearest(X, Y: Integer; Near: Boolean): Integer;
  protected
    procedure Notification(AComponent: TComponent; Operation: TOperation); override;
    procedure SetColor(Value: TColor); override;
    procedure MouseDown(Button: TMouseButton; Shift: TShiftState; X, Y: Integer); override;
    procedure MouseMove(Shift: TShiftState; X, Y: Integer); override;
    procedure MouseLeave; override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure Paint; override;
    { drawn again }
    procedure Changed;
    function AddSeries(ASeries: TChartSeries): TChartSeries; overload;
    function AddSeries(AClass: TChartSeriesClass): TChartSeries; overload;
    procedure RemoveSeries(ASeries: TChartSeries);
    procedure RemoveAllSeries;
    procedure FreeAllSeries;
    function SeriesCount: Integer;
    { a picture of it, in any size: the caller's }
    function TeeCreateBitmap(AWidth, AHeight: Integer): TBitmap;
    procedure SaveToBitmapFile(const FileName: string);
    procedure Draw(ACanvas: TCanvas; const R: TRect); reintroduce;
    property Series[Index: Integer]: TChartSeries read GetSeries; default;
    property SeriesList: TList read FSeries;
    { the axes' inside, as it was drawn }
    property ChartRect: TRect read FPlot;
  published
    property Title: TChartTitle read FTitle write SetTitle;
    property Foot: TChartTitle read FFoot write SetFoot;
    property Legend: TChartLegend read FLegend write SetLegend;
    property LeftAxis: TChartAxis read FLeft write SetLeft;
    property BottomAxis: TChartAxis read FBottom write SetBottom;
    { kept: it is flat }
    property View3D: Boolean read FView3D write SetView3D;
    { the mouse shows the values under it }
    property ShowTips: Boolean read FTips write FTips default True;
    property OnClickSeries: TChartClickSeries read FOnClickSeries write FOnClickSeries;
    property OnGetAxisLabel: TAxisOnGetLabel read FOnAxisLabel write FOnAxisLabel;
    property OnAfterDraw: TNotifyEvent read FOnAfterDraw write FOnAfterDraw;
  end;

  TChart = class(TCustomChart);

implementation

uses
  Math;

const
  { a colour for each series, in this order: they stay apart for colour-blind eyes too }
  Light: array[0..7] of LongWord = ($257DE0, $F47230, $00B894, $F2A600, $EE7FAC, $008A17, $6A4CE2, $EC4647);
  Dark: array[0..7] of LongWord = ($338CED, $E76624, $00A888, $D28E05, $E24D8B, $0AAC23, $9887EF, $EB6263);
  Rest = $8C8C8C;

function npc_put_pixels(C, Pixels: Pointer; W, H: Integer): Integer; external;

function OfRGB(P: LongWord): TColor;
begin
  Result := TColor(((P and $FF) shl 16) or (P and $FF00) or ((P shr 16) and $FF));
end;

{ A between B and C: Part of the way from B }
function Mix(B, C: TColor; Part: Single): TColor;
var
  X, Y: LongWord;

  function One(Shift: Integer): LongWord;
  begin
    Result := Round(((X shr Shift) and 255) * (1 - Part) + ((Y shr Shift) and 255) * Part) shl Shift;
  end;

begin
  X := ColorToRGB(B);
  Y := ColorToRGB(C);
  Result := TColor(One(0) or One(8) or One(16));
end;

{ --- the parts --- }

constructor TChartPen.Create;
begin
  inherited Create;
  FVisible := True;
end;

procedure TChartPen.SetVisible(Value: Boolean);
begin
  FVisible := Value;
  if Assigned(OnChange) then
    OnChange(Self);
end;

constructor TChartPart.Create(AOwner: TObject);
begin
  inherited Create;
  FOwner := AOwner;
  FVisible := True;
  FFont := TFont.Create;
  FFont.Color := clWindowText;
  FFont.OnChange := Changed;
end;

destructor TChartPart.Destroy;
begin
  FFont.Free;
  inherited Destroy;
end;

procedure TChartPart.Changed(Sender: TObject);
begin
  if FOwner is TCustomChart then
    TCustomChart(FOwner).Changed
  else if FOwner is TChartSeries then
    TChartSeries(FOwner).Changed
  else if FOwner is TChartPart then
    TChartPart(FOwner).Changed(Sender);
end;

procedure TChartPart.SetVisible(Value: Boolean);
begin
  FVisible := Value;
  Changed(Self);
end;

procedure TChartPart.SetFont(Value: TFont);
begin
  FFont.Assign(Value);
end;

constructor TChartTitle.Create(AOwner: TObject);
begin
  FText := TStringList.Create;
  inherited Create(AOwner);
  FAlignment := taCenter;
  FText.OnChange := Changed;
end;

destructor TChartTitle.Destroy;
begin
  FText.Free;
  inherited Destroy;
end;

function TChartTitle.GetText: TStrings;
begin
  Result := FText;
end;

procedure TChartTitle.SetText(Value: TStrings);
begin
  FText.Assign(Value);
end;

function TChartTitle.GetCaption: string;
begin
  Result := TrimRight(FText.Text);
end;

procedure TChartTitle.SetCaption(const Value: string);
begin
  FText.Text := Value;
end;

procedure TChartTitle.SetAlignment(Value: TAlignment);
begin
  FAlignment := Value;
  Changed(Self);
end;

procedure TChartLegend.SetAlignment(Value: TLegendAlignment);
begin
  FAlignment := Value;
  Changed(Self);
end;

procedure TChartLegend.SetStyle(Value: TLegendStyle);
begin
  FStyle := Value;
  Changed(Self);
end;

constructor TChartAxis.Create(AOwner: TObject);
begin
  inherited Create(AOwner);
  FTitle := TChartAxisTitle.Create(Self);
  FGrid := TChartPen.Create;
  FGrid.Color := clTeeColor;
  FGrid.OnChange := Changed;
  FAutomatic := True;
  FAutoMax := True;
  FAutoMin := True;
  FMaximum := 1;
end;

destructor TChartAxis.Destroy;
begin
  FTitle.Free;
  FGrid.Free;
  inherited Destroy;
end;

procedure TChartAxis.SetTitle(Value: TChartAxisTitle);
begin
  FTitle.Caption := Value.Caption;
end;

procedure TChartAxis.SetGrid(Value: TChartPen);
begin
  FGrid.Assign(Value);
end;

procedure TChartAxis.SetAutomatic(Value: Boolean);
begin
  FAutomatic := Value;
  FAutoMax := Value;
  FAutoMin := Value;
  Changed(Self);
end;

procedure TChartAxis.SetAutoMax(Value: Boolean);
begin
  FAutoMax := Value;
  FAutomatic := FAutoMax and FAutoMin;
  Changed(Self);
end;

procedure TChartAxis.SetAutoMin(Value: Boolean);
begin
  FAutoMin := Value;
  FAutomatic := FAutoMax and FAutoMin;
  Changed(Self);
end;

procedure TChartAxis.SetMinimum(Value: Double);
begin
  FMinimum := Value;
  Changed(Self);
end;

procedure TChartAxis.SetMaximum(Value: Double);
begin
  FMaximum := Value;
  Changed(Self);
end;

procedure TChartAxis.SetMinMax(AMin, AMax: Double);
begin
  FMinimum := AMin;
  FMaximum := AMax;
  Automatic := False;
end;

procedure TChartAxis.SetIncrement(Value: Double);
begin
  FIncrement := Value;
  Changed(Self);
end;

procedure TChartAxis.SetFormat(const Value: string);
begin
  FFormat := Value;
  Changed(Self);
end;

procedure TChartAxis.SetDateFormat(const Value: string);
begin
  FDateFormat := Value;
  Changed(Self);
end;

procedure TSeriesMarks.SetStyle(Value: TSeriesMarksStyle);
begin
  FStyle := Value;
  Changed(Self);
end;

procedure TSeriesPointer.SetSize(Value: Integer);
begin
  FSize := Value;
  Changed(Self);
end;

{ --- a list of values --- }

constructor TChartValueList.Create(ASeries: TChartSeries);
begin
  inherited Create;
  FSeries := ASeries;
end;

function TChartValueList.GetCount: Integer;
begin
  Result := Length(FValues);
end;

function TChartValueList.GetValue(Index: Integer): TChartValue;
begin
  FSeries.Check(Index);
  Result := FValues[Index];
end;

procedure TChartValueList.SetValue(Index: Integer; Value: TChartValue);
begin
  FSeries.Check(Index);
  FValues[Index] := Value;
  FSeries.Changed;
end;

procedure TChartValueList.SetDateTime(Value: Boolean);
begin
  FDateTime := Value;
  FSeries.Changed;
end;

function TChartValueList.MaxValue: Double;
var
  I: Integer;
  Any: Boolean;
begin
  Result := 0;
  Any := False;
  for I := 0 to High(FValues) do
    if not IsNan(FValues[I]) and (not Any or (FValues[I] > Result)) then
    begin
      Result := FValues[I];
      Any := True;
    end;
end;

function TChartValueList.MinValue: Double;
var
  I: Integer;
  Any: Boolean;
begin
  Result := 0;
  Any := False;
  for I := 0 to High(FValues) do
    if not IsNan(FValues[I]) and (not Any or (FValues[I] < Result)) then
    begin
      Result := FValues[I];
      Any := True;
    end;
end;

function TChartValueList.Total: Double;
var
  I: Integer;
begin
  Result := 0;
  for I := 0 to High(FValues) do
    if not IsNan(FValues[I]) then
      Result := Result + FValues[I];
end;

{ --- a series --- }

constructor TChartSeries.Create(AOwner: TComponent);
begin
  FX := TChartValueList.Create(Self);
  FY := TChartValueList.Create(Self);
  FX.Name := 'X';
  FY.Name := 'Y';
  FLabels := TStringList.Create;
  FMarks := TSeriesMarks.Create(Self);
  FMarks.FVisible := False;
  FActive := True;
  FShowInLegend := True;
  FColor := clTeeColor;
  FSlot := -1;
  FFormat := '#,##0.###';
  FPercentFormat := '##0.## %';
  inherited Create(AOwner);
end;

destructor TChartSeries.Destroy;
begin
  SetChart(nil);
  inherited Destroy;
  FMarks.Free;
  FLabels.Free;
  FX.Free;
  FY.Free;
end;

class function TChartSeries.Kind: TSeriesKind;
begin
  Result := skLine;
end;

procedure TChartSeries.Changed;
begin
  if (FChart <> nil) and (FUpdating = 0) then
    FChart.Changed;
end;

procedure TChartSeries.BeginUpdate;
begin
  Inc(FUpdating);
end;

procedure TChartSeries.EndUpdate;
begin
  Dec(FUpdating);
  Changed;
end;

procedure TChartSeries.RefreshSeries;
begin
  Changed;
end;

procedure TChartSeries.Repaint;
begin
  Changed;
end;

procedure TChartSeries.SetName(const Value: TComponentName);
begin
  inherited SetName(Value);
  Changed;
end;

function TChartSeries.GetParentComponent: TComponent;
begin
  Result := FChart;
end;

function TChartSeries.HasParent: Boolean;
begin
  Result := FChart <> nil;
end;

procedure TChartSeries.SetParentComponent(Value: TComponent);
begin
  if Value is TCustomChart then
    SetChart(TCustomChart(Value));
end;

procedure TChartSeries.SetChart(Value: TCustomChart);
begin
  if Value = FChart then
    Exit;
  if FChart <> nil then
    FChart.Take(Self);
  FChart := Value;
  if FChart <> nil then
    FChart.Insert(Self);
end;

procedure TChartSeries.SetTitle(const Value: string);
begin
  FTitle := Value;
  Changed;
end;

procedure TChartSeries.SetActive(Value: Boolean);
begin
  FActive := Value;
  Changed;
end;

procedure TChartSeries.SetShowInLegend(Value: Boolean);
begin
  FShowInLegend := Value;
  Changed;
end;

procedure TChartSeries.SetColorEach(Value: Boolean);
begin
  FColorEach := Value;
  Changed;
end;

procedure TChartSeries.SetSeriesColor(Value: TColor);
begin
  FColor := Value;
  Changed;
end;

function TChartSeries.GetSeriesColor: TColor;
begin
  Result := FColor;
  if (Result = clTeeColor) and (FChart <> nil) then
    Result := FChart.Slot(FSlot);
end;

procedure TChartSeries.SetFormat(const Value: string);
begin
  FFormat := Value;
  Changed;
end;

procedure TChartSeries.SetPercentFormat(const Value: string);
begin
  FPercentFormat := Value;
  Changed;
end;

procedure TChartSeries.SetMarks(Value: TSeriesMarks);
begin
  FMarks.Visible := Value.Visible;
  FMarks.Style := Value.Style;
end;

procedure TChartSeries.SetXList(Value: TChartValueList);
begin
  FX.FValues := Copy(Value.FValues, 0, Length(Value.FValues));
  FX.DateTime := Value.DateTime;
end;

procedure TChartSeries.SetYList(Value: TChartValueList);
begin
  FY.FValues := Copy(Value.FValues, 0, Length(Value.FValues));
  FY.DateTime := Value.DateTime;
end;

procedure TChartSeries.Check(Index: Integer);
begin
  if (Index < 0) or (Index >= Length(FY.FValues)) then
    raise ChartException.CreateFmt('Series value index out of bounds (%d)', [Index]);
end;

function TChartSeries.Count: Integer;
begin
  Result := Length(FY.FValues);
end;

function TChartSeries.AddXY(const AXValue, AYValue: Double; const ALabel: string = ''; AColor: TColor = clTeeColor): Integer;
var
  N: Integer;
begin
  N := Length(FY.FValues);
  SetLength(FX.FValues, N + 1);
  SetLength(FY.FValues, N + 1);
  SetLength(FColors, N + 1);
  FX.FValues[N] := AXValue;
  FY.FValues[N] := AYValue;
  FColors[N] := AColor;
  FLabels.Add(ALabel);
  Changed;
  Result := N;
end;

function TChartSeries.Add(const AValue: Double; const ALabel: string = ''; AColor: TColor = clTeeColor): Integer;
var
  N: Integer;
  X: Double;
begin
  N := Length(FX.FValues);
  X := 0;
  if N > 0 then
    X := FX.FValues[N - 1] + 1;
  Result := AddXY(X, AValue, ALabel, AColor);
end;

function TChartSeries.AddY(const AYValue: Double; const ALabel: string = ''; AColor: TColor = clTeeColor): Integer;
begin
  Result := Add(AYValue, ALabel, AColor);
end;

function TChartSeries.AddX(const AXValue: Double; const ALabel: string = ''; AColor: TColor = clTeeColor): Integer;
begin
  Result := AddXY(AXValue, Count, ALabel, AColor);
end;

procedure TChartSeries.AddArray(const Values: array of Double);
var
  I: Integer;
begin
  BeginUpdate;
  try
    for I := 0 to High(Values) do
      Add(Values[I]);
  finally
    EndUpdate;
  end;
end;

function TChartSeries.AddNull(const ALabel: string = ''): Integer;
begin
  Result := Add(NaN, ALabel);
end;

function TChartSeries.IsNull(Index: Integer): Boolean;
begin
  Check(Index);
  Result := IsNan(FY.FValues[Index]);
end;

procedure TChartSeries.Delete(Index: Integer);
var
  I: Integer;
begin
  Check(Index);
  for I := Index to Count - 2 do
  begin
    FX.FValues[I] := FX.FValues[I + 1];
    FY.FValues[I] := FY.FValues[I + 1];
    FColors[I] := FColors[I + 1];
  end;
  I := Count - 1;
  SetLength(FX.FValues, I);
  SetLength(FY.FValues, I);
  SetLength(FColors, I);
  FLabels.Delete(Index);
  Changed;
end;

procedure TChartSeries.Clear;
begin
  FX.FValues := nil;
  FY.FValues := nil;
  FColors := nil;
  FLabels.Clear;
  Changed;
end;

procedure TChartSeries.FillSampleValues(ACount: Integer = 6);
const
  Samples: array[0..7] of Integer = (42, 65, 38, 80, 57, 91, 48, 73);
var
  I: Integer;
begin
  BeginUpdate;
  try
    Clear;
    for I := 0 to ACount - 1 do
      Add(Samples[(I + Max(FSlot, 0) * 3) mod 8]);
  finally
    EndUpdate;
  end;
end;

function TChartSeries.GetX(Index: Integer): TChartValue;
begin
  Result := FX[Index];
end;

procedure TChartSeries.SetX(Index: Integer; Value: TChartValue);
begin
  FX[Index] := Value;
end;

function TChartSeries.GetY(Index: Integer): TChartValue;
begin
  Result := FY[Index];
end;

procedure TChartSeries.SetY(Index: Integer; Value: TChartValue);
begin
  FY[Index] := Value;
end;

function TChartSeries.GetLabel(Index: Integer): string;
begin
  Check(Index);
  Result := FLabels[Index];
end;

procedure TChartSeries.SetLabel(Index: Integer; const Value: string);
begin
  Check(Index);
  FLabels[Index] := Value;
  Changed;
end;

function TChartSeries.GetPointColor(Index: Integer): TColor;
begin
  Check(Index);
  if FChart <> nil then
    Result := FChart.PointColor(Self, Index)
  else
    Result := FColors[Index];
end;

procedure TChartSeries.SetPointColor(Index: Integer; Value: TColor);
begin
  Check(Index);
  FColors[Index] := Value;
  Changed;
end;

function TChartSeries.MaxYValue: Double;
begin
  Result := FY.MaxValue;
end;

function TChartSeries.MinYValue: Double;
begin
  Result := FY.MinValue;
end;

function TChartSeries.MaxXValue: Double;
begin
  Result := FX.MaxValue;
end;

function TChartSeries.MinXValue: Double;
begin
  Result := FX.MinValue;
end;

function TChartSeries.GetMarkText(Index: Integer): string;
var
  V, P, L, T: string;
  All: Double;
begin
  Check(Index);
  V := '';
  P := '';
  All := FY.Total;
  if not IsNan(FY.FValues[Index]) then
  begin
    if FY.DateTime then
      V := DateTimeToStr(FY.FValues[Index])
    else
      V := FormatFloat(FFormat, FY.FValues[Index]);
    if All <> 0 then
      P := FormatFloat(FPercentFormat, FY.FValues[Index] * 100 / All);
  end;
  L := FLabels[Index];
  if L = '' then
    L := V;
  T := FormatFloat(FFormat, All);
  case FMarks.Style of
    smsPercent: Result := P;
    smsLabel, smsLegend: Result := L;
    smsLabelPercent: Result := L + ' ' + P;
    smsLabelValue: Result := L + ' ' + V;
    smsPercentTotal: Result := P + ' of ' + T;
    smsLabelPercentTotal: Result := L + ' ' + P + ' of ' + T;
    smsXValue:
      if FX.DateTime then
        Result := DateTimeToStr(FX.FValues[Index])
      else
        Result := FormatFloat(FFormat, FX.FValues[Index]);
  else
    Result := V;
  end;
  if Assigned(FOnMark) then
    FOnMark(Self, Index, Result);
end;

function TChartSeries.Clicked(X, Y: Integer): Integer;
var
  N: Integer;
begin
  Result := -1;
  if FChart = nil then
    Exit;
  N := FChart.Nearest(X, Y, True);
  if (N >= 0) and (FChart.FPlaces[N].Series = Self) then
    Result := FChart.FPlaces[N].Index;
end;

{ --- the kinds --- }

constructor TCustomSeries.Create(AOwner: TComponent);
begin
  FPen := TChartPen.Create;
  FPen.Width := 2;
  FPointer := TSeriesPointer.Create(Self);
  FPointer.FSize := 4;
  FPointer.FVisible := False;
  inherited Create(AOwner);
  FPen.OnChange := PenChanged;
end;

destructor TCustomSeries.Destroy;
begin
  inherited Destroy;
  FPen.Free;
  FPointer.Free;
end;

procedure TCustomSeries.PenChanged(Sender: TObject);
begin
  Changed;
end;

procedure TCustomSeries.SetPen(Value: TChartPen);
begin
  FPen.Assign(Value);
end;

procedure TCustomSeries.SetPointer(Value: TSeriesPointer);
begin
  FPointer.HorizSize := Value.HorizSize;
  FPointer.Visible := Value.Visible;
end;

procedure TCustomSeries.SetStairs(Value: Boolean);
begin
  FStairs := Value;
  Changed;
end;

class function TAreaSeries.Kind: TSeriesKind;
begin
  Result := skArea;
end;

constructor TPointSeries.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FPointer.FVisible := True;
end;

class function TPointSeries.Kind: TSeriesKind;
begin
  Result := skPoint;
end;

constructor TCustomBarSeries.Create(AOwner: TComponent);
begin
  FMulti := mbSide;
  FPercent := 70;
  FMost := 24;
  inherited Create(AOwner);
end;

procedure TCustomBarSeries.SetMulti(Value: TMultiBar);
var
  I: Integer;
begin
  FMulti := Value;
  if FChart <> nil then
    for I := 0 to FChart.SeriesCount - 1 do
      if FChart[I] is TCustomBarSeries then
        TCustomBarSeries(FChart[I]).FMulti := Value;
  Changed;
end;

procedure TCustomBarSeries.SetPercent(Value: Integer);
begin
  FPercent := EnsureRange(Value, 1, 100);
  Changed;
end;

procedure TCustomBarSeries.SetMost(Value: Integer);
begin
  FMost := Max(Value, 0);
  Changed;
end;

class function TBarSeries.Kind: TSeriesKind;
begin
  Result := skBar;
end;

class function THorizBarSeries.Kind: TSeriesKind;
begin
  Result := skHorizBar;
end;

procedure TPieOtherSlice.SetStyle(Value: TPieOtherStyle);
begin
  FStyle := Value;
  FSeries.Changed;
end;

procedure TPieOtherSlice.SetText(const AText: string);
begin
  FText := AText;
  FSeries.Changed;
end;

procedure TPieOtherSlice.SetValue(AValue: Double);
begin
  FValue := AValue;
  FSeries.Changed;
end;

constructor TPieSeries.Create(AOwner: TComponent);
begin
  FOther := TPieOtherSlice.Create;
  FOther.FText := 'Other';
  inherited Create(AOwner);
  FOther.FSeries := Self;
  FMarks.FVisible := True;
  FMarks.FStyle := smsLabelPercent;
  FPercentFormat := '##0 %';
end;

destructor TPieSeries.Destroy;
begin
  inherited Destroy;
  FOther.Free;
end;

class function TPieSeries.Kind: TSeriesKind;
begin
  Result := skPie;
end;

procedure TPieSeries.SetHole(Value: Integer);
begin
  FHole := EnsureRange(Value, 0, 95);
  Changed;
end;

procedure TPieSeries.SetRotation(Value: Integer);
begin
  FRotation := Value;
  Changed;
end;

procedure TPieSeries.SetOther(Value: TPieOtherSlice);
begin
  FOther.FStyle := Value.FStyle;
  FOther.FText := Value.FText;
  FOther.Value := Value.FValue;
end;

{ --- the chart --- }

constructor TCustomChart.Create(AOwner: TComponent);
begin
  FSeries := TList.Create;
  FTitle := TChartTitle.Create(Self);
  FFoot := TChartTitle.Create(Self);
  FLegend := TChartLegend.Create(Self);
  FLegend.FAlignment := laRight;
  FLeft := TChartAxis.Create(Self);
  FBottom := TChartAxis.Create(Self);
  FBottom.FGrid.Visible := False;
  FPicture := TBitmap.Create;
  FTips := True;
  FHotIndex := -1;
  inherited Create(AOwner);
  FTitle.Font.Size := 11;
  FTitle.Font.Style := [fsBold];
  Color := clWhite;
  SetBounds(Left, Top, 400, 250);
end;

destructor TCustomChart.Destroy;
var
  I: Integer;
begin
  for I := FSeries.Count - 1 downto 0 do
    TChartSeries(FSeries[I]).FChart := nil;
  FSeries.Clear;
  inherited Destroy;
  FPicture.Free;
  FTitle.Free;
  FFoot.Free;
  FLegend.Free;
  FLeft.Free;
  FBottom.Free;
  FSeries.Free;
end;

procedure TCustomChart.Notification(AComponent: TComponent; Operation: TOperation);
begin
  inherited Notification(AComponent, Operation);
  if (Operation = opRemove) and (AComponent is TChartSeries) and (FSeries <> nil) and (FSeries.IndexOf(AComponent) >= 0) then
    TChartSeries(AComponent).SetChart(nil);
end;

procedure TCustomChart.Changed;
begin
  if csDestroying in ComponentState then
    Exit;
  FHotIndex := -1;
  FHotSeries := nil;
  if FValid then
  begin
    FValid := False;
    Invalidate;
  end;
end;

procedure TCustomChart.SetColor(Value: TColor);
begin
  inherited SetColor(Value);
  Changed;
end;

procedure TCustomChart.Insert(S: TChartSeries);
var
  I, N: Integer;
  Free_: Boolean;
begin
  { the first colour that no other one has: it keeps it, whatever comes and goes }
  N := -1;
  repeat
    Inc(N);
    Free_ := True;
    for I := 0 to FSeries.Count - 1 do
      Free_ := Free_ and (TChartSeries(FSeries[I]).FSlot <> N);
  until Free_;
  S.FSlot := N;
  FSeries.Add(S);
  S.FreeNotification(Self);
  Changed;
end;

procedure TCustomChart.Take(S: TChartSeries);
begin
  FSeries.Remove(S);
  Changed;
end;

function TCustomChart.AddSeries(ASeries: TChartSeries): TChartSeries;
begin
  ASeries.ParentChart := Self;
  Result := ASeries;
end;

function TCustomChart.AddSeries(AClass: TChartSeriesClass): TChartSeries;
begin
  Result := AddSeries(AClass.Create(Self));
end;

procedure TCustomChart.RemoveSeries(ASeries: TChartSeries);
begin
  if ASeries.FChart = Self then
    ASeries.ParentChart := nil;
end;

procedure TCustomChart.RemoveAllSeries;
begin
  while FSeries.Count > 0 do
    TChartSeries(FSeries[FSeries.Count - 1]).ParentChart := nil;
end;

procedure TCustomChart.FreeAllSeries;
begin
  while FSeries.Count > 0 do
    TChartSeries(FSeries[FSeries.Count - 1]).Free;
end;

function TCustomChart.SeriesCount: Integer;
begin
  Result := FSeries.Count;
end;

function TCustomChart.GetSeries(Index: Integer): TChartSeries;
begin
  Result := TChartSeries(FSeries[Index]);
end;

procedure TCustomChart.SetView3D(Value: Boolean);
begin
  FView3D := Value;
end;

procedure TCustomChart.SetTitle(Value: TChartTitle);
begin
  FTitle.Text := Value.Text;
end;

procedure TCustomChart.SetFoot(Value: TChartTitle);
begin
  FFoot.Text := Value.Text;
end;

procedure TCustomChart.SetLegend(Value: TChartLegend);
begin
  FLegend.Visible := Value.Visible;
  FLegend.Alignment := Value.Alignment;
end;

procedure TCustomChart.SetLeft(Value: TChartAxis);
begin
  FLeft.SetMinMax(Value.Minimum, Value.Maximum);
  FLeft.Automatic := Value.Automatic;
end;

procedure TCustomChart.SetBottom(Value: TChartAxis);
begin
  FBottom.SetMinMax(Value.Minimum, Value.Maximum);
  FBottom.Automatic := Value.Automatic;
end;

{ --- shapes with smooth edges, on FPix --- }

{ The inside of a polygon (x, y, x, y ...; even-odd), a pixel's colour by how much of it is inside }
procedure TCustomChart.Poly(const P: array of Double; C: TColor; Alpha: Single = 1);
const
  Lines = 5;
var
  N, I, J, K, Y, Y1, Y2, X1, X2, XA, XB, Lo, Hi: Integer;
  S, A, B, T: Double;
  X: array of Double;
  Cut: Integer;
  V: Single;
  D, R0, G0, B0, M: LongWord;
begin
  N := Length(P) div 2;
  if N < 3 then
    Exit;
  A := P[1];
  B := P[1];
  for I := 1 to N - 1 do
  begin
    A := Min(A, P[2 * I + 1]);
    B := Max(B, P[2 * I + 1]);
  end;
  Y1 := Max(0, Floor(EnsureRange(A, -10, FH + 10)));
  Y2 := Min(FH - 1, Floor(EnsureRange(B, -10, FH + 10)));
  SetLength(X, N);
  C := ColorToRGB(C);
  R0 := C and 255;
  G0 := (C shr 8) and 255;
  B0 := (C shr 16) and 255;
  for Y := Y1 to Y2 do
  begin
    Lo := FW;
    Hi := -1;
    for K := 0 to Lines - 1 do
    begin
      S := Y + (K + 0.5) / Lines;
      Cut := 0;
      J := N - 1;
      for I := 0 to N - 1 do
      begin
        if (P[2 * I + 1] <= S) <> (P[2 * J + 1] <= S) then
        begin
          T := P[2 * I] + (S - P[2 * I + 1]) * (P[2 * J] - P[2 * I]) / (P[2 * J + 1] - P[2 * I + 1]);
          { in order }
          X1 := Cut;
          while (X1 > 0) and (X[X1 - 1] > T) do
          begin
            X[X1] := X[X1 - 1];
            Dec(X1);
          end;
          X[X1] := T;
          Inc(Cut);
        end;
        J := I;
      end;
      I := 0;
      while I + 1 < Cut do
      begin
        A := Max(X[I], 0);
        B := Min(X[I + 1], FW);
        if B > A then
        begin
          XA := Trunc(A);
          XB := Min(Trunc(B), FW - 1);
          Lo := Min(Lo, XA);
          Hi := Max(Hi, XB);
          if XA = XB then
            FCover[XA] := FCover[XA] + (B - A)
          else
          begin
            FCover[XA] := FCover[XA] + (XA + 1 - A);
            for X2 := XA + 1 to XB - 1 do
              FCover[X2] := FCover[X2] + 1;
            FCover[XB] := FCover[XB] + (B - XB);
          end;
        end;
        Inc(I, 2);
      end;
    end;
    for I := Lo to Hi do
    begin
      V := FCover[I] / Lines * Alpha;
      FCover[I] := 0;
      if V <= 0 then
        Continue;
      M := Min(256, Round(V * 256));
      D := FPix[Y * FW + I];
      FPix[Y * FW + I] := $FF000000 or ((((D shr 16) and 255) * (256 - M) + R0 * M) shr 8) shl 16 or
        ((((D shr 8) and 255) * (256 - M) + G0 * M) shr 8) shl 8 or (((D and 255) * (256 - M) + B0 * M) shr 8);
    end;
  end;
end;

procedure TCustomChart.Box(X1, Y1, X2, Y2: Double; C: TColor);
begin
  Poly([X1, Y1, X2, Y1, X2, Y2, X1, Y2], C);
end;

procedure TCustomChart.Disc(X, Y, R: Double; C: TColor);
var
  P: array of Double;
  I, N: Integer;
begin
  N := EnsureRange(Round(R * 4), 12, 90);
  SetLength(P, 2 * N);
  for I := 0 to N - 1 do
  begin
    P[2 * I] := X + R * Cos(2 * Pi * I / N);
    P[2 * I + 1] := Y + R * Sin(2 * Pi * I / N);
  end;
  Poly(P, C);
end;

procedure TCustomChart.Stroke(X1, Y1, X2, Y2, W: Double; C: TColor);
var
  L, DX, DY: Double;
begin
  L := Hypot(X2 - X1, Y2 - Y1);
  if L = 0 then
    Exit;
  DX := (X2 - X1) / L * W / 2;
  DY := (Y2 - Y1) / L * W / 2;
  Poly([X1 - DY, Y1 + DX, X2 - DY, Y2 + DX, X2 + DY, Y2 - DX, X1 + DY, Y1 - DX], C);
end;

{ A bar; its end is round: 1 the top, 2 the bottom, 3 the right, 4 the left, 0 none }
procedure TCustomChart.Bar(X1, Y1, X2, Y2: Double; C: TColor; Round: Integer);
var
  P: array of Double;
  N: Integer;
  R: Double;

  procedure Put(X, Y: Double);
  begin
    P[N] := X;
    P[N + 1] := Y;
    Inc(N, 2);
  end;

  procedure Corner(X, Y, From: Double);
  var
    K: Integer;
  begin
    for K := 0 to 4 do
      Put(X + R * Cos((From + K * 22.5) * Pi / 180), Y + R * Sin((From + K * 22.5) * Pi / 180));
  end;

begin
  R := Min(4, Min(Abs(X2 - X1), Abs(Y2 - Y1)) / 2);
  if Round in [1, 2] then
    R := Min(R, Abs(Y2 - Y1))
  else
    R := Min(R, Abs(X2 - X1));
  SetLength(P, 60);
  N := 0;
  if Round in [1, 4] then
    Corner(X1 + R, Y1 + R, 180)
  else
    Put(X1, Y1);
  if Round in [1, 3] then
    Corner(X2 - R, Y1 + R, 270)
  else
    Put(X2, Y1);
  if Round in [2, 3] then
    Corner(X2 - R, Y2 - R, 0)
  else
    Put(X2, Y2);
  if Round in [2, 4] then
    Corner(X1 + R, Y2 - R, 90)
  else
    Put(X1, Y2);
  SetLength(P, N);
  Poly(P, C);
end;

{ --- the colours --- }

{ The Nth series' colour: after the eighth they are grey, as no more can be told apart }
function TCustomChart.Slot(N: Integer): TColor;
var
  C: LongWord;
begin
  C := ColorToRGB(Color);
  if (N < 0) or (N > 7) then
    Result := OfRGB(Rest)
  else if (C and 255) * 299 + ((C shr 8) and 255) * 587 + ((C shr 16) and 255) * 114 < 128000 then
    Result := OfRGB(Dark[N])
  else
    Result := OfRGB(Light[N]);
end;

function TCustomChart.PointColor(S: TChartSeries; I: Integer): TColor;
begin
  Result := clTeeColor;
  if I < Length(S.FColors) then
    Result := S.FColors[I];
  if Result = clTeeColor then
    if (S.Kind = skPie) or S.FColorEach then
      Result := Slot(I)
    else
      Result := S.SeriesColor;
end;

function TCustomChart.Ink(F: TFont; Soft: Boolean): TColor;
begin
  Result := F.Color;
  if Result = clWindowText then
    if Soft then
      Result := FSoft
    else
      Result := FInk;
end;

procedure TCustomChart.Place(S: TChartSeries; I: Integer; X1, Y1, X2, Y2: Double; A1: Double = 0; A2: Double = 0);
begin
  if FNPlaces = Length(FPlaces) then
    SetLength(FPlaces, FNPlaces * 2 + 16);
  FPlaces[FNPlaces].Series := S;
  FPlaces[FNPlaces].Index := I;
  FPlaces[FNPlaces].X1 := Min(X1, X2);
  FPlaces[FNPlaces].Y1 := Min(Y1, Y2);
  FPlaces[FNPlaces].X2 := Max(X1, X2);
  FPlaces[FNPlaces].Y2 := Max(Y1, Y2);
  FPlaces[FNPlaces].A1 := A1;
  FPlaces[FNPlaces].A2 := A2;
  Inc(FNPlaces);
end;

{ --- an axis' numbers --- }

{ 1, 2, 5, 10 ...: the next one that is not less }
function NiceStep(S: Double): Double;
var
  P: Double;
begin
  if (S <= 0) or IsNan(S) or IsInfinite(S) then
    Exit(1);
  P := Power(10, Floor(Log10(S)));
  if S <= P * 1.0000001 then
    Result := P
  else if S <= 2 * P * 1.0000001 then
    Result := 2 * P
  else if S <= 5 * P * 1.0000001 then
    Result := 5 * P
  else
    Result := 10 * P;
end;

{ As many days, hours, minutes as people count in }
function NiceTime(S: Double): Double;
const
  Steps: array[0..17] of Double = (1 / 86400, 5 / 86400, 15 / 86400, 30 / 86400, 1 / 1440, 5 / 1440, 15 / 1440, 30 / 1440,
    1 / 24, 3 / 24, 6 / 24, 12 / 24, 1, 2, 7, 14, 30, 91);
var
  I: Integer;
begin
  for I := 0 to High(Steps) do
    if S <= Steps[I] * 1.0000001 then
      Exit(Steps[I]);
  Result := Ceil(S / 365) * 365;
end;

{ The axis from Low to High with at most Most steps }
procedure Scale(A: TChartAxis; Low, High: Double; Most: Integer; Nice, Dates: Boolean);
begin
  if not A.AutomaticMinimum then
    Low := A.Minimum;
  if not A.AutomaticMaximum then
    High := A.Maximum;
  if High <= Low then
    if Low = 0 then
      High := 1
    else if A.AutomaticMinimum and (Low > 0) and Nice then
      Low := 0
    else
      High := Low + Max(1, Abs(Low) * 0.1);
  if Most < 1 then
    Most := 1;
  if A.Increment > 0 then
    A.FStep := A.Increment
  else if Dates then
    A.FStep := NiceTime((High - Low) / Most)
  else
    A.FStep := NiceStep((High - Low) / Most);
  { never more labels than there is place for }
  while (High - Low) / A.FStep > Most * 4 do
    A.FStep := A.FStep * 2;
  if Nice then
  begin
    if A.AutomaticMinimum then
      Low := Floor(Low / A.FStep + 1E-9) * A.FStep;
    if A.AutomaticMaximum then
      High := Ceil(High / A.FStep - 1E-9) * A.FStep;
  end;
  A.FLow := Low;
  A.FHigh := High;
end;

function AxisText(A: TChartAxis; V: Double; Dates: Boolean): string;
var
  F: string;
  D: Integer;
begin
  if Dates then
  begin
    F := A.DateTimeFormat;
    if F <> '' then
      Result := FormatDateTime(F, V)
    else if A.FStep >= 1 then
      Result := FormatDateTime('ddddd', V)
    else if A.FStep >= 1 / 1440 then
      Result := FormatDateTime('hh:nn', V)
    else
      Result := FormatDateTime('hh:nn:ss', V);
    Exit;
  end;
  F := A.AxisValuesFormat;
  if F = '' then
  begin
    F := '#,##0';
    D := 0;
    if A.FStep > 0 then
      D := EnsureRange(-Floor(Log10(A.FStep) + 1E-9), 0, 9);
    if D > 0 then
      F := F + '.' + StringOfChar('0', D);
  end;
  if Abs(V) < A.FStep * 1E-9 then
    V := 0;
  Result := FormatFloat(F, V);
end;

{ --- it is drawn --- }

type
  TTextAt = record
    X, Y: Integer;
    S: string;
    C: TColor;
    F: TFont;
  end;

procedure TCustomChart.Render(W, H: Integer; Into: TBitmap);
var
  T: TCanvas;
  Texts: array of TTextAt;
  NTexts: Integer;
  Area, Plot: TRect;
  I, J, K, N, X, Y, Wide, High_, Bars, Groups: Integer;
  S: TChartSeries;
  Pie: TPieSeries;
  Across, HasBars, Labels, Dates, YDates, Any: Boolean;
  XLow, XHigh, YLow, YHigh, V, Z, Slot_: Double;
  Stack: TMultiBar;
  Names: TStringList;
  Colors: array of TColor;
  ValueAxis, PlaceAxis: TChartAxis;
  L: string;

  procedure Text(AX, AY: Integer; const AText: string; C: TColor; F: TFont);
  begin
    if NTexts = Length(Texts) then
      SetLength(Texts, NTexts * 2 + 16);
    Texts[NTexts].X := AX;
    Texts[NTexts].Y := AY;
    Texts[NTexts].S := AText;
    Texts[NTexts].C := C;
    Texts[NTexts].F := F;
    Inc(NTexts);
  end;

  function Size(const AText: string; F: TFont): TSize;
  begin
    T.Font := F;
    Result := T.TextExtent(AText);
  end;

  { lines of text at the top (Down) or the bottom of Area, which gets smaller }
  procedure Heading(P: TChartTitle; Down, Soft: Boolean);
  var
    A, AX, AY: Integer;
    E: TSize;
  begin
    if not P.Visible or (P.Caption = '') then
      Exit;
    E := Size('Ag', P.Font);
    AY := Area.Top;
    if Down then
      Inc(Area.Top, P.Text.Count * E.cy + 6)
    else
    begin
      Dec(Area.Bottom, P.Text.Count * E.cy + 4);
      AY := Area.Bottom + 4;
    end;
    for A := 0 to P.Text.Count - 1 do
    begin
      E := Size(P.Text[A], P.Font);
      case P.Alignment of
        taLeftJustify: AX := Area.Left;
        taRightJustify: AX := Area.Right - E.cx;
      else
        AX := (Area.Left + Area.Right - E.cx) div 2;
      end;
      Text(AX, AY, P.Text[A], Ink(P.Font, Soft), P.Font);
      Inc(AY, E.cy);
    end;
  end;

  procedure DrawLegend;
  var
    A, AX, AY, Row: Integer;
    E: TSize;
  begin
    Wide := 0;
    Row := Size('Ag', FLegend.Font).cy + 4;
    for A := 0 to Names.Count - 1 do
      Wide := Max(Wide, Size(Names[A], FLegend.Font).cx);
    Inc(Wide, 16);
    case FLegend.Alignment of
      laLeft, laRight:
        begin
          Wide := Min(Wide, (Area.Right - Area.Left) div 3);
          AY := Max(Area.Top, (Area.Top + Area.Bottom - Row * Names.Count) div 2);
          if FLegend.Alignment = laLeft then
          begin
            AX := Area.Left;
            Inc(Area.Left, Wide + 12);
          end
          else
          begin
            AX := Area.Right - Wide;
            Dec(Area.Right, Wide + 12);
          end;
          for A := 0 to Names.Count - 1 do
          begin
            if AY + Row > Area.Bottom + 2 then
              Break;
            Bar(AX, AY + (Row - 10) div 2, AX + 10, AY + (Row - 10) div 2 + 10, Colors[A], 1);
            Text(AX + 16, AY + 2, Names[A], Ink(FLegend.Font, False), FLegend.Font);
            Inc(AY, Row);
          end;
        end;
    else
      begin
        { side by side, in as many rows as it takes }
        AX := Area.Left;
        N := 1;
        for A := 0 to Names.Count - 1 do
        begin
          E := Size(Names[A], FLegend.Font);
          if (AX > Area.Left) and (AX + 16 + E.cx > Area.Right) then
          begin
            Inc(N);
            AX := Area.Left;
          end;
          Inc(AX, 16 + E.cx + 14);
        end;
        if FLegend.Alignment = laTop then
        begin
          AY := Area.Top;
          Inc(Area.Top, N * Row + 6);
        end
        else
        begin
          Dec(Area.Bottom, N * Row + 2);
          AY := Area.Bottom + 4;
        end;
        AX := Area.Left;
        for A := 0 to Names.Count - 1 do
        begin
          E := Size(Names[A], FLegend.Font);
          if (AX > Area.Left) and (AX + 16 + E.cx > Area.Right) then
          begin
            Inc(AY, Row);
            AX := Area.Left;
          end;
          Bar(AX, AY + (Row - 10) div 2, AX + 10, AY + (Row - 10) div 2 + 10, Colors[A], 1);
          Text(AX + 16, AY + 2, Names[A], Ink(FLegend.Font, False), FLegend.Font);
          Inc(AX, 16 + E.cx + 14);
        end;
      end;
    end;
  end;

  procedure AddName(const AName: string; C: TColor);
  begin
    Names.Add(AName);
    SetLength(Colors, Names.Count);
    Colors[Names.Count - 1] := C;
  end;

  { a pie's slices: those that are too small as one, whose index is -1 }
  procedure DrawPie(P: TPieSeries);
  var
    A, Cnt, M, KX, KY, Side: Integer;
    Total, Value, Others, From, To_, CX, CY, R, R0, Gap, Mid: Double;
    Parts: array of Double;
    Index: array of Integer;
    Q: array of Double;
    C: TColor;
    Str: string;
    E: TSize;

    function Own(AIndex: Integer): Boolean;
    begin
      Result := True;
      case P.OtherSlice.Style of
        poBelowPercent: Result := P.FY.FValues[AIndex] * 100 / Total >= P.OtherSlice.Value;
        poBelowValue: Result := P.FY.FValues[AIndex] >= P.OtherSlice.Value;
      end;
    end;

  begin
    Total := 0;
    for A := 0 to P.Count - 1 do
      if P.FY.FValues[A] > 0 then
        Total := Total + P.FY.FValues[A];
    if Total <= 0 then
      Exit;
    SetLength(Parts, P.Count + 1);
    SetLength(Index, P.Count + 1);
    Cnt := 0;
    Others := 0;
    for A := 0 to P.Count - 1 do
      if P.FY.FValues[A] > 0 then
        if Own(A) then
        begin
          Parts[Cnt] := P.FY.FValues[A];
          Index[Cnt] := A;
          Inc(Cnt);
        end
        else
          Others := Others + P.FY.FValues[A];
    if Others > 0 then
    begin
      Parts[Cnt] := Others;
      Index[Cnt] := -1;
      Inc(Cnt);
    end;
    Side := Min(Plot.Right - Plot.Left, Plot.Bottom - Plot.Top);
    if P.Marks.Visible then
    begin
      { place for the texts around it }
      M := 0;
      for A := 0 to P.Count - 1 do
        M := Max(M, Size(P.GetMarkText(A), P.Marks.Font).cx);
      Side := Min(Min(Plot.Right - Plot.Left - 2 * M - 24, Plot.Bottom - Plot.Top - 2 * (Size('Ag', P.Marks.Font).cy + 10)), Side);
    end;
    R := Max(Side, 20) / 2;
    R0 := R * P.DonutPercent / 100;
    CX := (Plot.Left + Plot.Right) / 2;
    CY := (Plot.Top + Plot.Bottom) / 2;
    Value := 0;
    for A := 0 to Cnt - 1 do
    begin
      From := (Value / Total - 0.25) * 2 * Pi + P.RotationAngle * Pi / 180;
      Value := Value + Parts[A];
      To_ := (Value / Total - 0.25) * 2 * Pi + P.RotationAngle * Pi / 180;
      C := OfRGB(Rest);
      if Index[A] >= 0 then
        C := PointColor(P, Index[A]);
      M := Max(2, Ceil((To_ - From) * R / 3));
      SetLength(Q, 0);
      if R0 > 0 then
      begin
        SetLength(Q, 4 * (M + 1));
        for K := 0 to M do
        begin
          Mid := From + (To_ - From) * K / M;
          Q[2 * K] := CX + R * Cos(Mid);
          Q[2 * K + 1] := CY + R * Sin(Mid);
          Q[4 * M + 2 - 2 * K] := CX + R0 * Cos(Mid);
          Q[4 * M + 3 - 2 * K] := CY + R0 * Sin(Mid);
        end;
      end
      else
      begin
        SetLength(Q, 2 * (M + 2));
        for K := 0 to M do
        begin
          Mid := From + (To_ - From) * K / M;
          Q[2 * K] := CX + R * Cos(Mid);
          Q[2 * K + 1] := CY + R * Sin(Mid);
        end;
        Q[2 * M + 2] := CX;
        Q[2 * M + 3] := CY;
      end;
      Poly(Q, C);
      Place(P, Index[A], CX - R, CY - R, CX + R, CY + R, From, To_);
      if P.Marks.Visible and (To_ - From > 0.06) then
      begin
        if Index[A] >= 0 then
          Str := P.GetMarkText(Index[A])
        else
          Str := P.OtherSlice.Text + ' ' + FormatFloat(P.PercentFormat, Others * 100 / Total);
        E := Size(Str, P.Marks.Font);
        Mid := (From + To_) / 2;
        KX := Round(CX + (R + 8) * Cos(Mid));
        KY := Round(CY + (R + 8) * Sin(Mid));
        if Cos(Mid) < -0.2 then
          Dec(KX, E.cx)
        else if Cos(Mid) < 0.2 then
          Dec(KX, E.cx div 2);
        KY := Round(KY - E.cy / 2 + Sin(Mid) * E.cy / 2);
        Text(KX, KY, Str, Ink(P.Marks.Font, False), P.Marks.Font);
      end;
    end;
    { the background between the slices }
    if Cnt > 1 then
    begin
      Value := 0;
      Gap := 2;
      for A := 0 to Cnt - 1 do
      begin
        Mid := (Value / Total - 0.25) * 2 * Pi + P.RotationAngle * Pi / 180;
        Value := Value + Parts[A];
        Stroke(CX + R0 * Cos(Mid), CY + R0 * Sin(Mid), CX + (R + 1) * Cos(Mid), CY + (R + 1) * Sin(Mid), Gap, FBack);
      end;
    end;
  end;

  function PX(V: Double): Double;
  begin
    Result := Plot.Left + (V - FBottom.FLow) / (FBottom.FHigh - FBottom.FLow) * (Plot.Right - Plot.Left);
    Result := EnsureRange(Result, -20000, 20000);
  end;

  function PY(V: Double): Double;
  begin
    Result := Plot.Bottom - (V - FLeft.FLow) / (FLeft.FHigh - FLeft.FLow) * (Plot.Bottom - Plot.Top);
    Result := EnsureRange(Result, -20000, 20000);
  end;

  { where category V is, and value V, whichever axis they are on }
  function AtPlace(V: Double): Double;
  begin
    if Across then
      { the first one at the top }
      Result := Plot.Top + (V - FLeft.FLow) / (FLeft.FHigh - FLeft.FLow) * (Plot.Bottom - Plot.Top)
    else
      Result := PX(V);
  end;

  function AtValue(V: Double): Double;
  begin
    if Across then
      Result := PX(V)
    else
      Result := PY(V);
  end;

  function GridInk(A: TChartAxis): TColor;
  begin
    Result := FGridInk;
    if A.Grid.Color <> clTeeColor then
      Result := A.Grid.Color;
  end;

  { the labels of the places, those that there is place for; First: only how wide they are }
  procedure PlaceLabels(First: Boolean);
  var
    A, B, Last, At: Integer;
    Q: TChartSeries;
    E: TSize;
    Str: string;
    Value: Double;
    Seen: TStringList;
  begin
    Wide := 0;
    Last := -100000;
    if Labels then
    begin
      Seen := TStringList.Create;
      try
        for A := 0 to FSeries.Count - 1 do
        begin
          Q := TChartSeries(FSeries[A]);
          if not Q.Active or (Q.Kind = skPie) then
            Continue;
          for B := 0 to Q.Count - 1 do
          begin
            Str := FloatToStr(Q.FX.FValues[B]);
            if (Q.FLabels[B] = '') or (Seen.IndexOf(Str) >= 0) then
              Continue;
            Seen.Add(Str);
            Str := Q.FLabels[B];
            if Assigned(FOnAxisLabel) then
              FOnAxisLabel(PlaceAxis, Q, B, Str);
            E := Size(Str, PlaceAxis.Font);
            Wide := Max(Wide, E.cx);
            if First then
              Continue;
            At := Round(AtPlace(Q.FX.FValues[B]));
            if Across then
            begin
              if (At - E.cy div 2 < Last) and (At > Last - E.cy) then
                Continue;
              Text(Plot.Left - 8 - E.cx, At - E.cy div 2, Str, Ink(PlaceAxis.Font, True), PlaceAxis.Font);
              Last := At + E.cy div 2;
            end
            else
            begin
              if At - E.cx div 2 < Last + 6 then
                Continue;
              if (At - E.cx div 2 < 0) or (At + E.cx div 2 > W) then
                Continue;
              Text(At - E.cx div 2, Plot.Bottom + 6, Str, Ink(PlaceAxis.Font, True), PlaceAxis.Font);
              Last := At + E.cx div 2;
            end;
          end;
        end;
      finally
        Seen.Free;
      end;
      Exit;
    end;
    Value := Ceil(PlaceAxis.FLow / PlaceAxis.FStep - 1E-9) * PlaceAxis.FStep;
    while Value <= PlaceAxis.FHigh + PlaceAxis.FStep * 1E-6 do
    begin
      Str := AxisText(PlaceAxis, Value, Dates);
      if Assigned(FOnAxisLabel) then
        FOnAxisLabel(PlaceAxis, nil, -1, Str);
      E := Size(Str, PlaceAxis.Font);
      Wide := Max(Wide, E.cx);
      if not First then
      begin
        At := Round(AtPlace(Value));
        if FBottom.Grid.Visible then
          if Across then
            Box(Plot.Left, At, Plot.Right, At + 1, GridInk(FBottom))
          else
            Box(At, Plot.Top, At + 1, Plot.Bottom, GridInk(FBottom));
        if Across then
          Text(Plot.Left - 8 - E.cx, At - E.cy div 2, Str, Ink(PlaceAxis.Font, True), PlaceAxis.Font)
        else if At - E.cx div 2 >= Last + 6 then
        begin
          Text(EnsureRange(At - E.cx div 2, 0, Max(0, W - E.cx)), Plot.Bottom + 6, Str, Ink(PlaceAxis.Font, True), PlaceAxis.Font);
          Last := At + E.cx div 2;
        end;
      end;
      Value := Value + PlaceAxis.FStep;
    end;
  end;

  procedure ValueLabels(First: Boolean);
  var
    Value: Double;
    Str: string;
    E: TSize;
    At: Integer;
  begin
    Wide := 0;
    Value := Ceil(ValueAxis.FLow / ValueAxis.FStep - 1E-9) * ValueAxis.FStep;
    while Value <= ValueAxis.FHigh + ValueAxis.FStep * 1E-6 do
    begin
      if Stack = mbStacked100 then
        Str := AxisText(ValueAxis, Value, False) + ' %'
      else
        Str := AxisText(ValueAxis, Value, YDates);
      if Assigned(FOnAxisLabel) then
        FOnAxisLabel(ValueAxis, nil, -1, Str);
      E := Size(Str, ValueAxis.Font);
      Wide := Max(Wide, E.cx);
      if not First then
      begin
        At := Round(AtValue(Value));
        if FLeft.Grid.Visible then
          if Across then
            Box(At, Plot.Top, At + 1, Plot.Bottom, GridInk(FLeft))
          else
            Box(Plot.Left, At, Plot.Right, At + 1, GridInk(FLeft));
        if ValueAxis.Visible then
          if Across then
            Text(EnsureRange(At - E.cx div 2, 0, Max(0, W - E.cx - 2)), Plot.Bottom + 6, Str, Ink(ValueAxis.Font, True), ValueAxis.Font)
          else
            Text(Plot.Left - 8 - E.cx, At - E.cy div 2, Str, Ink(ValueAxis.Font, True), ValueAxis.Font);
      end;
      Value := Value + ValueAxis.FStep;
    end;
  end;

  { all bars of a place: beside each other, or stacked }
  procedure DrawBars;
  var
    A, B, D, Nth, Round_, TX, TY: Integer;
    Q, O: TChartSeries;
    Thick, One, At, V1, V2, Sum, P1, P2, B1, B2: Double;
    Str: string;
    E: TSize;
    Percent, Most: Integer;
    Last: Boolean;
  begin
    Nth := 0;
    Percent := 70;
    Most := 24;
    for A := 0 to FSeries.Count - 1 do
    begin
      Q := TChartSeries(FSeries[A]);
      if not Q.Active or not (Q.Kind in [skBar, skHorizBar]) then
        Continue;
      if Nth = 0 then
      begin
        Percent := TCustomBarSeries(Q).BarWidthPercent;
        Most := TCustomBarSeries(Q).MaxBarWidth;
      end;
      Inc(Nth);
    end;
    Groups := 1;
    if Stack = mbSide then
      Groups := Max(1, Nth);
    Thick := Abs(AtPlace(Slot_) - AtPlace(0)) * Percent / 100;
    One := (Thick - 2 * (Groups - 1)) / Groups;
    if (Most > 0) and (One > Most) then
      One := Most;
    One := Max(One, 1);
    Thick := One * Groups + 2 * (Groups - 1);
    Nth := 0;
    for A := 0 to FSeries.Count - 1 do
    begin
      Q := TChartSeries(FSeries[A]);
      if not Q.Active or not (Q.Kind in [skBar, skHorizBar]) then
        Continue;
      for B := 0 to Q.Count - 1 do
      begin
        if IsNan(Q.FY.FValues[B]) then
          Continue;
        V1 := 0;
        V2 := Q.FY.FValues[B];
        Last := True;
        if Stack in [mbStacked, mbStacked100] then
        begin
          { on those before it at the same place, which go the same way }
          Sum := 0;
          for D := 0 to FSeries.Count - 1 do
          begin
            O := TChartSeries(FSeries[D]);
            if not O.Active or not (O.Kind in [skBar, skHorizBar]) or (B >= O.Count) or IsNan(O.FY.FValues[B]) then
              Continue;
            Sum := Sum + Abs(O.FY.FValues[B]);
            if (D < A) and ((O.FY.FValues[B] < 0) = (V2 < 0)) then
              V1 := V1 + O.FY.FValues[B];
            if (D > A) and ((O.FY.FValues[B] < 0) = (V2 < 0)) and (O.FY.FValues[B] <> 0) then
              Last := False;
          end;
          V2 := V1 + V2;
          if (Stack = mbStacked100) and (Sum > 0) then
          begin
            V1 := V1 * 100 / Sum;
            V2 := V2 * 100 / Sum;
          end;
        end;
        At := AtPlace(Q.FX.FValues[B]) - Thick / 2;
        if Stack = mbSide then
          At := At + Nth * (One + 2);
        P1 := AtValue(V1);
        P2 := AtValue(V2);
        { the surface between two that are stacked }
        if (V1 <> 0) and (Abs(P2 - P1) > 3) then
          if P2 < P1 then
            P1 := P1 - 2
          else
            P1 := P1 + 2;
        { whole pixels: sharp sides }
        B1 := Round(At);
        B2 := Max(B1 + 1, Round(At + One));
        P1 := Round(P1);
        P2 := Round(P2);
        Round_ := 0;
        if Across then
        begin
          if Last then
            if P2 >= P1 then
              Round_ := 3
            else
              Round_ := 4;
          P1 := EnsureRange(P1, Plot.Left, Plot.Right);
          P2 := EnsureRange(P2, Plot.Left, Plot.Right);
          Bar(Min(P1, P2), B1, Max(P1, P2), B2, PointColor(Q, B), Round_);
          Place(Q, B, P1, B1, P2, B2);
        end
        else
        begin
          if Last then
            if P2 <= P1 then
              Round_ := 1
            else
              Round_ := 2;
          P1 := EnsureRange(P1, Plot.Top, Plot.Bottom);
          P2 := EnsureRange(P2, Plot.Top, Plot.Bottom);
          Bar(B1, Min(P1, P2), B2, Max(P1, P2), PointColor(Q, B), Round_);
          Place(Q, B, B1, P1, B2, P2);
        end;
        if Q.Marks.Visible then
        begin
          Str := Q.GetMarkText(B);
          E := Size(Str, Q.Marks.Font);
          if Across then
          begin
            TY := Round((B1 + B2 - E.cy) / 2);
            TX := Round(P2) + 4;
            if P2 < P1 then
              TX := Round(P2) - 4 - E.cx;
          end
          else
          begin
            TX := Round((B1 + B2 - E.cx) / 2);
            TY := Round(P2) - 2 - E.cy;
            if P2 > P1 then
              TY := Round(P2) + 2;
          end;
          { inside a stack there is no place beside it }
          if Last then
            Text(TX, TY, Str, Ink(Q.Marks.Font, False), Q.Marks.Font);
        end;
      end;
      Inc(Nth);
    end;
  end;

  procedure DrawLine(Q: TCustomSeries);
  var
    A, M: Integer;
    C: TColor;
    X0, Y0, X1, Y1, Zero, R, LW: Double;
    Has: Boolean;
    Fill: array of Double;
    Str: string;
    E: TSize;

    procedure Close_;
    begin
      if (Q.Kind = skArea) and (M > 2) then
      begin
        SetLength(Fill, M + 4);
        Fill[M] := Fill[M - 2];
        Fill[M + 1] := Zero;
        Fill[M + 2] := Fill[0];
        Fill[M + 3] := Zero;
        Poly(Fill, C, 0.15);
      end;
      M := 0;
    end;

    procedure Put(AX, AY: Double);
    begin
      if M + 2 > Length(Fill) then
        SetLength(Fill, M * 2 + 64);
      Fill[M] := AX;
      Fill[M + 1] := AY;
      Inc(M, 2);
    end;

  begin
    C := Q.SeriesColor;
    Zero := EnsureRange(PY(0), Plot.Top, Plot.Bottom);
    LW := Max(1, Q.LinePen.Width);
    if Q.Kind = skArea then
    begin
      M := 0;
      for A := 0 to Q.Count - 1 do
      begin
        if IsNan(Q.FY.FValues[A]) then
        begin
          Close_;
          Continue;
        end;
        X1 := PX(Q.FX.FValues[A]);
        Y1 := PY(Q.FY.FValues[A]);
        if Q.Stairs and (M > 0) then
          Put(X1, Fill[M - 1]);
        Put(X1, Y1);
      end;
      Close_;
    end;
    if (Q.Kind <> skPoint) and Q.LinePen.Visible then
    begin
      Has := False;
      X0 := 0;
      Y0 := 0;
      for A := 0 to Q.Count - 1 do
      begin
        if IsNan(Q.FY.FValues[A]) then
        begin
          Has := False;
          Continue;
        end;
        X1 := PX(Q.FX.FValues[A]);
        Y1 := PY(Q.FY.FValues[A]);
        if Has then
          if Q.Stairs then
          begin
            Stroke(X0, Y0, X1, Y0, LW, C);
            Disc(X1, Y0, LW / 2, C);
            Stroke(X1, Y0, X1, Y1, LW, C);
          end
          else
            Stroke(X0, Y0, X1, Y1, LW, C);
        { the joints are round }
        if LW > 1 then
          Disc(X1, Y1, LW / 2, C);
        X0 := X1;
        Y0 := Y1;
        Has := True;
      end;
    end;
    R := Max(1, Q.Pointer.HorizSize);
    for A := 0 to Q.Count - 1 do
      if not IsNan(Q.FY.FValues[A]) then
      begin
        X1 := PX(Q.FX.FValues[A]);
        Y1 := PY(Q.FY.FValues[A]);
        if Q.Pointer.Visible then
        begin
          Disc(X1, Y1, R + 2, FBack);
          Disc(X1, Y1, R, PointColor(Q, A));
        end;
        Place(Q, A, X1, Y1, X1, Y1);
        if Q.Marks.Visible then
        begin
          Str := Q.GetMarkText(A);
          E := Size(Str, Q.Marks.Font);
          Text(Round(X1) - E.cx div 2, Round(Y1 - R) - 4 - E.cy, Str, Ink(Q.Marks.Font, False), Q.Marks.Font);
        end;
      end;
  end;

var
  Kept: array of LongWord;
begin
  FNPlaces := 0;
  FW := W;
  FH := H;
  if (W < 1) or (H < 1) then
    Exit;
  Into.SetSize(W, H);
  T := Into.Canvas;
  NTexts := 0;
  N := ColorToRGB(Color);
  FDark := (N and 255) * 299 + ((N shr 8) and 255) * 587 + ((N shr 16) and 255) * 114 < 128000;
  FBack := TColor(N);
  if FDark then
  begin
    FInk := $EFEFEF;
    FSoft := $9C9C9C;
    FGridInk := Mix(FBack, clWhite, 0.14);
  end
  else
  begin
    FInk := $1A1A1A;
    FSoft := $666666;
    FGridInk := Mix(FBack, clBlack, 0.11);
  end;
  SetLength(FPix, W * H);
  SetLength(FCover, W + 2);
  N := Integer(LongWord($FF000000) or ((LongWord(FBack) and 255) shl 16) or (LongWord(FBack) and $FF00) or
    ((LongWord(FBack) shr 16) and 255));
  for I := 0 to W * H - 1 do
    FPix[I] := LongWord(N);

  Area := Rect(12, 10, W - 12, H - 10);
  Heading(FTitle, True, False);
  Heading(FFoot, False, True);

  { what there is }
  Pie := nil;
  Across := False;
  HasBars := False;
  Labels := False;
  Dates := False;
  YDates := False;
  Any := False;
  Bars := 0;
  Stack := mbSide;
  Names := TStringList.Create;
  try
    for I := 0 to FSeries.Count - 1 do
    begin
      S := TChartSeries(FSeries[I]);
      if not S.Active then
        Continue;
      if S.Kind = skPie then
      begin
        if Pie = nil then
          Pie := TPieSeries(S);
        Continue;
      end;
      if S.Count > 0 then
        Any := True;
      if S.Kind in [skBar, skHorizBar] then
      begin
        if Bars = 0 then
          Stack := TCustomBarSeries(S).MultiBar;
        Inc(Bars);
        HasBars := True;
        if S.Kind = skHorizBar then
          Across := True;
      end;
      if S.FX.DateTime then
        Dates := True;
      if S.FY.DateTime then
        YDates := True;
      for J := 0 to S.Count - 1 do
        if S.FLabels[J] <> '' then
        begin
          Labels := True;
          Break;
        end;
      if S.ShowInLegend then
      begin
        L := S.Title;
        if L = '' then
          L := S.Name;
        if L = '' then
          L := 'Series' + IntToStr(I + 1);
        AddName(L, S.SeriesColor);
      end;
    end;
    if Pie <> nil then
    begin
      { a pie is alone }
      Names.Clear;
      if Pie.ShowInLegend and not (Pie.Marks.Visible and (Pie.Marks.Style in [smsLabel, smsLabelPercent, smsLabelValue]) and
        (FLegend.LegendStyle = lsAuto)) then
        for I := 0 to Pie.Count - 1 do
          if Pie.FLabels[I] <> '' then
            AddName(Pie.FLabels[I], PointColor(Pie, I))
          else
            AddName(FormatFloat(Pie.ValueFormat, Pie.FY.FValues[I]), PointColor(Pie, I));
    end;
    if FLegend.Visible and ((Names.Count > 1) or ((Names.Count = 1) and (FLegend.LegendStyle = lsSeries))) then
      DrawLegend;
  finally
    Names.Free;
  end;

  if Pie <> nil then
  begin
    Plot := Area;
    DrawPie(Pie);
  end
  else if (Area.Right - Area.Left > 40) and (Area.Bottom - Area.Top > 40) then
  begin
    { how far the values go }
    XLow := 0;
    XHigh := 0;
    YLow := 0;
    YHigh := 0;
    K := 0;
    Slot_ := 1;
    for I := 0 to FSeries.Count - 1 do
    begin
      S := TChartSeries(FSeries[I]);
      if not S.Active or (S.Kind = skPie) then
        Continue;
      for J := 0 to S.Count - 1 do
      begin
        V := S.FX.FValues[J];
        if IsNan(V) then
          Continue;
        if K = 0 then
        begin
          XLow := V;
          XHigh := V;
        end;
        XLow := Min(XLow, V);
        XHigh := Max(XHigh, V);
        if (S.Kind in [skBar, skHorizBar]) and (J > 0) and (Abs(V - S.FX.FValues[J - 1]) > 0) then
          if (J = 1) and (Slot_ = 1) then
            Slot_ := Abs(V - S.FX.FValues[J - 1])
          else
            Slot_ := Min(Slot_, Abs(V - S.FX.FValues[J - 1]));
        Inc(K);
      end;
    end;
    K := 0;
    for I := 0 to FSeries.Count - 1 do
    begin
      S := TChartSeries(FSeries[I]);
      if not S.Active or (S.Kind = skPie) then
        Continue;
      for J := 0 to S.Count - 1 do
      begin
        V := S.FY.FValues[J];
        if IsNan(V) then
          Continue;
        if (S.Kind in [skBar, skHorizBar]) and (Stack in [mbStacked, mbStacked100]) then
        begin
          Z := 0;
          for N := 0 to I do
            if TChartSeries(FSeries[N]).Active and (TChartSeries(FSeries[N]).Kind in [skBar, skHorizBar]) and
              (J < TChartSeries(FSeries[N]).Count) and not IsNan(TChartSeries(FSeries[N]).FY.FValues[J]) and
              ((TChartSeries(FSeries[N]).FY.FValues[J] < 0) = (V < 0)) then
              Z := Z + TChartSeries(FSeries[N]).FY.FValues[J];
          V := Z;
        end;
        if K = 0 then
        begin
          YLow := V;
          YHigh := V;
        end;
        YLow := Min(YLow, V);
        YHigh := Max(YHigh, V);
        if S.Kind in [skBar, skHorizBar, skArea] then
        begin
          YLow := Min(YLow, 0);
          YHigh := Max(YHigh, 0);
        end;
        Inc(K);
      end;
    end;
    if Stack = mbStacked100 then
    begin
      if YHigh > 0 then
        YHigh := 100;
      if YLow < 0 then
        YLow := -100;
    end;
    if HasBars then
    begin
      XLow := XLow - Slot_ / 2;
      XHigh := XHigh + Slot_ / 2;
    end
    else if Labels and (XHigh > XLow) then
    begin
      { a margin for half a label }
      V := (XHigh - XLow) * 0.05;
      XLow := XLow - V;
      XHigh := XHigh + V;
    end;
    ValueAxis := FLeft;
    PlaceAxis := FBottom;
    if Across then
    begin
      ValueAxis := FBottom;
      PlaceAxis := FLeft;
    end;

    Plot := Area;
    High_ := Size('Ag', FBottom.Font).cy;
    { the axes' titles: the left one's over the axis, to be read without turning the head }
    if FLeft.Visible and FLeft.Title.Visible and (FLeft.Title.Caption <> '') then
    begin
      Text(Area.Left, Plot.Top, FLeft.Title.Caption, Ink(FLeft.Title.Font, True), FLeft.Title.Font);
      Inc(Plot.Top, Size(FLeft.Title.Caption, FLeft.Title.Font).cy + 2);
    end;
    if FBottom.Visible then
    begin
      if FBottom.Title.Visible and (FBottom.Title.Caption <> '') then
      begin
        Dec(Plot.Bottom, Size(FBottom.Title.Caption, FBottom.Title.Font).cy + 2);
        I := Plot.Bottom + 2;
      end
      else
        I := -1;
      Dec(Plot.Bottom, High_ + 6);
    end
    else
      I := -1;
    { half a label over the highest line }
    Inc(Plot.Top, High_ div 2 + 2);

    if Across then
      Scale(ValueAxis, YLow, YHigh, (Plot.Right - Plot.Left) div 80, True, YDates)
    else
      Scale(ValueAxis, YLow, YHigh, EnsureRange((Plot.Bottom - Plot.Top) div 40, 2, 8), True, YDates);
    { (bars begin half a place before the first one: that is no round number) }
    if Across then
      Scale(PlaceAxis, XLow, XHigh, (Plot.Bottom - Plot.Top) div 30, False, Dates)
    else
      Scale(PlaceAxis, XLow, XHigh, (Plot.Right - Plot.Left) div 80, False, Dates);
    if HasBars and (PlaceAxis.Increment <= 0) and not Dates and (PlaceAxis.FStep < 1) then
      PlaceAxis.FStep := 1;
    if FLeft.Visible then
    begin
      if Across then
        PlaceLabels(True)
      else
        ValueLabels(True);
      Inc(Plot.Left, Min(Wide, (Area.Right - Area.Left) div 2) + 8);
    end;
    Dec(Plot.Right, 8);
    if I >= 0 then
      Text((Plot.Left + Plot.Right - Size(FBottom.Title.Caption, FBottom.Title.Font).cx) div 2, I, FBottom.Title.Caption,
        Ink(FBottom.Title.Font, True), FBottom.Title.Font);

    { the grid and the labels, then what is in the plot, and nothing of that outside }
    Kept := Copy(FPix, 0, Length(FPix));
    ValueLabels(False);
    if PlaceAxis.Visible and Any then
      PlaceLabels(False);
    if HasBars then
      DrawBars;
    for J := 1 to 3 do
      for I := 0 to FSeries.Count - 1 do
      begin
        S := TChartSeries(FSeries[I]);
        if S.Active and (((J = 1) and (S.Kind = skArea)) or ((J = 2) and (S.Kind = skLine)) or ((J = 3) and (S.Kind = skPoint))) then
          DrawLine(TCustomSeries(S));
      end;
    for Y := 0 to H - 1 do
      for X := 0 to W - 1 do
        if (X < Plot.Left - 7) or (Y < Plot.Top - 7) or (X > Plot.Right + 7) or (Y > Plot.Bottom + 7) then
          FPix[Y * W + X] := Kept[Y * W + X];
    { where the values begin }
    if (ValueAxis.FLow <= 0) and (ValueAxis.FHigh >= 0) then
    begin
      K := Round(AtValue(0));
      if Across then
        Box(K, Plot.Top, K + 1, Plot.Bottom, FSoft)
      else
        Box(Plot.Left, K, Plot.Right, K + 1, FSoft);
    end;
  end;
  FPlot := Plot;
  npc_put_pixels(T.Handle, @FPix[0], W, H);
  T.Brush.Style := bsClear;
  for I := 0 to NTexts - 1 do
  begin
    T.Font := Texts[I].F;
    T.Font.Color := Texts[I].C;
    T.TextOut(Texts[I].X, Texts[I].Y, Texts[I].S);
  end;
  FPix := nil;
  FCover := nil;
end;

function TCustomChart.TeeCreateBitmap(AWidth, AHeight: Integer): TBitmap;
begin
  Result := TBitmap.Create;
  Render(AWidth, AHeight, Result);
  { what the mouse finds is the control's }
  FValid := False;
  Invalidate;
end;

procedure TCustomChart.SaveToBitmapFile(const FileName: string);
var
  B: TBitmap;
begin
  B := TeeCreateBitmap(Width, Height);
  try
    B.SaveToFile(FileName);
  finally
    B.Free;
  end;
end;

procedure TCustomChart.Draw(ACanvas: TCanvas; const R: TRect);
var
  B: TBitmap;
begin
  B := TeeCreateBitmap(R.Right - R.Left, R.Bottom - R.Top);
  try
    ACanvas.Draw(R.Left, R.Top, B);
  finally
    B.Free;
  end;
end;

procedure TCustomChart.Paint;
begin
  if not FValid or (FPicture.Width <> Width) or (FPicture.Height <> Height) then
  begin
    Render(Width, Height, FPicture);
    FValid := True;
  end;
  Canvas.Draw(0, 0, FPicture);
  if FHotIndex >= 0 then
    DrawTip;
  if Assigned(FOnAfterDraw) then
    FOnAfterDraw(Self);
  inherited Paint;
end;

{ --- the mouse --- }

function TCustomChart.PlaceOf(S: TChartSeries; I: Integer): Integer;
begin
  for Result := 0 to FNPlaces - 1 do
    if (FPlaces[Result].Series = S) and (FPlaces[Result].Index = I) then
      Exit;
  Result := -1;
end;

{ The value the mouse means, a place of FPlaces: on a bar, a slice; near a point (Near), or the one that is nearest to it
  across; -1 none }
function TCustomChart.Nearest(X, Y: Integer; Near: Boolean): Integer;
var
  I: Integer;
  D, Best, A, R: Double;
  S: TChartSeries;
begin
  Result := -1;
  Best := 1E30;
  for I := FNPlaces - 1 downto 0 do
  begin
    S := FPlaces[I].Series;
    case S.Kind of
      skPie:
        begin
          D := Hypot(X - (FPlaces[I].X1 + FPlaces[I].X2) / 2, Y - (FPlaces[I].Y1 + FPlaces[I].Y2) / 2);
          R := (FPlaces[I].X2 - FPlaces[I].X1) / 2;
          if (D > R) or (D < R * TPieSeries(S).DonutPercent / 100) then
            Continue;
          A := ArcTan2(Y - (FPlaces[I].Y1 + FPlaces[I].Y2) / 2, X - (FPlaces[I].X1 + FPlaces[I].X2) / 2);
          while A < FPlaces[I].A1 do
            A := A + 2 * Pi;
          while A - 2 * Pi >= FPlaces[I].A1 do
            A := A - 2 * Pi;
          if A < FPlaces[I].A2 then
            Exit(I);
        end;
      skBar, skHorizBar:
        { its place is a little larger than it is }
        if (X >= FPlaces[I].X1 - 2) and (X <= FPlaces[I].X2 + 2) and (Y >= FPlaces[I].Y1 - 4) and (Y <= FPlaces[I].Y2 + 4) then
          Exit(I);
    else
      begin
        D := Hypot(X - FPlaces[I].X1, Y - FPlaces[I].Y1);
        if Near and (D > 10) then
          Continue;
        if not Near then
          { across first }
          D := Abs(X - FPlaces[I].X1) * 1000 + Abs(Y - FPlaces[I].Y1);
        if D < Best then
        begin
          Best := D;
          Result := I;
        end;
      end;
    end;
  end;
  if (Result >= 0) and not Near and not PtInRect(FPlot, Point(X, Y)) then
    Result := -1;
end;

{ What the mouse is on, in a box beside it: all lines' values of that place }
procedure TCustomChart.DrawTip;
var
  P, I, X, Y, W, Row, N: Integer;
  S, Q: TChartSeries;
  Head: string;
  Lines: TStringList;
  Colors: array of TColor;
  Ink_, Soft: TColor;
  Value, L: string;
  Dark_: Boolean;
  C: LongWord;
begin
  P := PlaceOf(FHotSeries, FHotIndex);
  if P < 0 then
    Exit;
  S := FHotSeries;
  C := ColorToRGB(Color);
  Dark_ := (C and 255) * 299 + ((C shr 8) and 255) * 587 + ((C shr 16) and 255) * 114 < 128000;
  Ink_ := $1A1A1A;
  Soft := $B0B0B0;
  if Dark_ then
  begin
    Ink_ := $EFEFEF;
    Soft := $606060;
  end;
  Lines := TStringList.Create;
  try
    Head := S.FLabels[FHotIndex];
    if Head = '' then
      if S.FX.DateTime then
        Head := DateTimeToStr(S.FX.FValues[FHotIndex])
      else if S.Kind <> skPie then
        Head := FormatFloat('#,##0.###', S.FX.FValues[FHotIndex]);
    for I := 0 to FNPlaces - 1 do
    begin
      Q := FPlaces[I].Series;
      if not ((I = P) or ((S.Kind in [skLine, skArea]) and (Q.Kind in [skLine, skArea]) and (FPlaces[I].X1 = FPlaces[P].X1))) then
        Continue;
      if Q.FY.DateTime then
        Value := DateTimeToStr(Q.FY.FValues[FPlaces[I].Index])
      else
        Value := FormatFloat(Q.ValueFormat, Q.FY.FValues[FPlaces[I].Index]);
      if (Q.Kind = skPie) and (Q.FY.Total <> 0) then
        Value := Value + ' (' + FormatFloat(Q.PercentFormat, Q.FY.FValues[FPlaces[I].Index] * 100 / Q.FY.Total) + ')';
      L := Q.Title;
      if (L <> '') and (Q.Kind <> skPie) then
        Value := Value + '  ' + L;
      Lines.Add(Value);
      N := Lines.Count;
      SetLength(Colors, N);
      Colors[N - 1] := PointColor(Q, FPlaces[I].Index);
    end;
    Canvas.Font := FLegend.Font;
    Canvas.Font.Color := Ink_;
    Row := Canvas.TextHeight('Ag') + 2;
    W := 0;
    if Head <> '' then
      W := Canvas.TextWidth(Head);
    for I := 0 to Lines.Count - 1 do
      W := Max(W, Canvas.TextWidth(Lines[I]) + 14);
    Inc(W, 16);
    N := Row * (Lines.Count + Ord(Head <> '')) + 10;
    { a line down through the points, and a ring around each }
    if S.Kind in [skLine, skArea] then
    begin
      X := Round(FPlaces[P].X1);
      Canvas.Brush.Style := bsSolid;
      Canvas.Brush.Color := Soft;
      Canvas.FillRect(Rect(X, FPlot.Top, X + 1, FPlot.Bottom));
      for I := 0 to FNPlaces - 1 do
        if (FPlaces[I].Series.Kind in [skLine, skArea]) and (FPlaces[I].X1 = FPlaces[P].X1) then
        begin
          Canvas.Pen.Color := Color;
          Canvas.Pen.Width := 2;
          Canvas.Brush.Color := PointColor(FPlaces[I].Series, FPlaces[I].Index);
          Canvas.Ellipse(X - 5, Round(FPlaces[I].Y1) - 5, X + 6, Round(FPlaces[I].Y1) + 6);
        end;
      Canvas.Pen.Width := 1;
    end;
    X := FHotX + 14;
    if X + W > Width then
      X := FHotX - 10 - W;
    Y := FHotY - N - 8;
    if Y < 0 then
      Y := FHotY + 18;
    X := Max(0, Min(X, Width - W));
    Y := Max(0, Min(Y, Height - N));
    Canvas.Brush.Style := bsSolid;
    Canvas.Brush.Color := Color;
    Canvas.Pen.Color := Soft;
    Canvas.RoundRect(X, Y, X + W, Y + N, 6, 6);
    Inc(Y, 5);
    Canvas.Brush.Style := bsClear;
    if Head <> '' then
    begin
      Canvas.TextOut(X + 8, Y, Head);
      Inc(Y, Row);
    end;
    for I := 0 to Lines.Count - 1 do
    begin
      Canvas.Brush.Style := bsSolid;
      Canvas.Brush.Color := Colors[I];
      Canvas.FillRect(Rect(X + 8, Y + Row div 2 - 5, X + 16, Y + Row div 2 + 3));
      Canvas.Brush.Style := bsClear;
      Canvas.TextOut(X + 22, Y, Lines[I]);
      Inc(Y, Row);
    end;
  finally
    Lines.Free;
  end;
end;

procedure TCustomChart.MouseMove(Shift: TShiftState; X, Y: Integer);
var
  N: Integer;
  S: TChartSeries;
  I: Integer;
begin
  inherited MouseMove(Shift, X, Y);
  if not FTips then
    Exit;
  N := Nearest(X, Y, True);
  if N < 0 then
    N := Nearest(X, Y, False);
  S := nil;
  I := -1;
  if N >= 0 then
  begin
    S := FPlaces[N].Series;
    I := FPlaces[N].Index;
  end;
  if (S = FHotSeries) and (I = FHotIndex) then
    Exit;
  FHotSeries := S;
  FHotIndex := I;
  FHotX := X;
  FHotY := Y;
  Invalidate;
end;

procedure TCustomChart.MouseLeave;
begin
  inherited MouseLeave;
  if FHotIndex < 0 then
    Exit;
  FHotIndex := -1;
  FHotSeries := nil;
  Invalidate;
end;

procedure TCustomChart.MouseDown(Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
var
  N: Integer;
begin
  inherited MouseDown(Button, Shift, X, Y);
  if not Assigned(FOnClickSeries) then
    Exit;
  N := Nearest(X, Y, True);
  if (N >= 0) and (FPlaces[N].Index >= 0) then
    FOnClickSeries(Self, FPlaces[N].Series, FPlaces[N].Index, Button, Shift, X, Y);
end;

end.
