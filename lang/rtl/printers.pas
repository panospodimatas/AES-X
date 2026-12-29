unit Printers;
{ gxPascal's Printers: Delphi's Printer -- BeginDoc, what is drawn on Printer.Canvas,
  NewPage, EndDoc (or Abort) -- and AssignPrn, on AESXCL's printing.

  The printers are the system's: Windows's; CUPS's on Linux and the BSDs; GemX's; the
  browser's own print on a web page; and on every system the last one, "PDF file". That
  one's file is Printer.FileName (gxPascal's own); any other printer's job goes there too
  while it is set. Without it "PDF file" asks the user, and BeginDoc raises EAbort when
  they give none.

  The canvas is in the printer's pixels, PageWidth x PageHeight, XDPI and YDPI of them an
  inch (GetDeviceCaps(Printer.Handle, LOGPIXELSX) in Delphi); a font's Size is points on
  paper. What is drawn between BeginDoc and EndDoc is printed; before it the canvas only
  measures. No pixel can be read back. A page is drawn whole and then handed over, so
  Orientation and the paper may change right after NewPage too: they are the page's. Not
  here: Handle, GetPrinter and SetPrinter (Windows's own structures). }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Classes, Types, Graphics, Forms;

type
  EPrinter = class(Exception);

  TPrinterOrientation = (poPortrait, poLandscape);
  TPrinterCapability = (pcCopies, pcOrientation, pcCollation);
  TPrinterCapabilities = set of TPrinterCapability;

  TPrinter = class(TObject)
  private
    FCanvas: TCanvas;
    FPrinters: TStringList;
    FTitle: string;
    FFileName: string;
    FPageNumber: Integer;
    FPrinting: Boolean;
    FAborted: Boolean;
    FPageSet: Boolean;
    procedure CheckPrinting(Value: Boolean);
    procedure SetSetting(What, Value: Integer);
    procedure Resized;
    function GetCanvas: TCanvas;
    function GetCapabilities: TPrinterCapabilities;
    function GetCopies: Integer;
    procedure SetCopies(Value: Integer);
    function GetOrientation: TPrinterOrientation;
    procedure SetOrientation(Value: TPrinterOrientation);
    function GetPageHeight: Integer;
    function GetPageWidth: Integer;
    function GetPrinterIndex: Integer;
    procedure SetPrinterIndex(Value: Integer);
    function GetPrinterName: string;
    procedure SetPrinterName(const Value: string);
    function GetPrinters: TStrings;
    function GetDPI: Integer;
    function GetPaper: Integer;
    procedure SetPaper(Value: Integer);
  public
    constructor Create;
    destructor Destroy; override;
    procedure BeginDoc;
    procedure NewPage;
    procedure EndDoc;
    { the job is thrown away: nothing of it is printed }
    procedure Abort;
    { the system's printers asked for again }
    procedure Refresh;
    property Aborted: Boolean read FAborted;
    property Canvas: TCanvas read GetCanvas;
    property Capabilities: TPrinterCapabilities read GetCapabilities;
    property Copies: Integer read GetCopies write SetCopies;
    property Orientation: TPrinterOrientation read GetOrientation write SetOrientation;
    property PageHeight: Integer read GetPageHeight;
    property PageWidth: Integer read GetPageWidth;
    property PageNumber: Integer read FPageNumber;
    { -1 written: the default printer }
    property PrinterIndex: Integer read GetPrinterIndex write SetPrinterIndex;
    property Printing: Boolean read FPrinting;
    property Printers: TStrings read GetPrinters;
    property Title: string read FTitle write FTitle;
    { gxPascal's own (Lazarus has FileName, PrinterName, XDPI and YDPI too) }
    property FileName: string read FFileName write FFileName;
    property PrinterName: string read GetPrinterName write SetPrinterName;
    property XDPI: Integer read GetDPI;
    property YDPI: Integer read GetDPI;
    { Windows's number of the paper: 1 Letter, 5 Legal, 8 A3, 9 A4, 11 A5 ... }
    property PaperSize: Integer read GetPaper write SetPaper;
  end;

function Printer: TPrinter;
{ another TPrinter from now on; the one before is the caller's to free }
function SetPrinter(NewPrinter: TPrinter): TPrinter;
{ F written to the printer after Rewrite, by Printer.Canvas's Font, page after page;
  CloseFile ends the job }
procedure AssignPrn(var F: Text);

implementation

const
  { gxpprint.c's PP_ }
  ppPaper = 0;
  ppOrientation = 1;
  ppCopies = 2;
  ppDPI = 7;
  ppPageW = 8;
  ppPageH = 9;

function npp_refresh: Integer; external;
function npp_name(I: Integer): string; external;
function npp_index: Integer; external;
function npp_select(I: Integer): Integer; external;
function npp_get(What: Integer): Integer; external;
function npp_set(What, Value: Integer): Integer; external;
procedure npp_canvas(C: Pointer); external;
function npp_begin(const Title, FileName: string): Integer; external;
function npp_page: Integer; external;
function npp_end(Keep: Integer): Integer; external;
procedure npp_free; external;
procedure np_text_hook(var T: Text; Put, Get: Pointer); external name 'np_text_hook';
procedure np_text_events(var T: Text; Event: Pointer); external name 'np_text_events';

var
  FPrinter: TPrinter = nil;

{ TPrinter }

constructor TPrinter.Create;
begin
  inherited Create;
  FPrinters := TStringList.Create;
end;

destructor TPrinter.Destroy;
begin
  if FPrinting then
    EndDoc;
  FCanvas.Free;
  FPrinters.Free;
  inherited Destroy;
end;

procedure TPrinter.CheckPrinting(Value: Boolean);
begin
  if FPrinting <> Value then
    if Value then
      raise EPrinter.Create('Printer is not currently printing')
    else
      raise EPrinter.Create('Printing in progress');
end;

{ the page is another size: its canvas's, and its font's pixels an inch }
procedure TPrinter.Resized;
begin
  if FCanvas <> nil then
  begin
    FCanvas.NPSetClip(Rect(0, 0, PageWidth, PageHeight), True);
    FCanvas.Font.PixelsPerInch := XDPI;
  end;
end;

procedure TPrinter.SetSetting(What, Value: Integer);
begin
  if FPrinting and not FPageSet then
    CheckPrinting(False);
  if npp_set(What, Value) = 0 then
    raise EPrinter.Create('The printer has not that setting');
  Resized;
end;

function TPrinter.GetCanvas: TCanvas;
begin
  if FCanvas = nil then
    FCanvas := TCanvas.Create;
  npp_canvas(FCanvas.Handle);
  { (TPrintDialog may have chosen another printer) }
  if (FCanvas.ClipRect.Right <> PageWidth) or (FCanvas.ClipRect.Bottom <> PageHeight) or (FCanvas.Font.PixelsPerInch <> XDPI) then
    Resized;
  FPageSet := False;
  Result := FCanvas;
end;

procedure TPrinter.BeginDoc;
var
  T: string;
begin
  CheckPrinting(False);
  GetCanvas;
  T := FTitle;
  if T = '' then
    T := Application.Title;
  case npp_begin(T, FFileName) of
    0: raise EPrinter.Create('The printer cannot print');
    -1: SysUtils.Abort;
  end;
  FPrinting := True;
  FAborted := False;
  FPageNumber := 1;
  FPageSet := True;
  FCanvas.PenPos := Point(0, 0);
end;

procedure TPrinter.NewPage;
begin
  CheckPrinting(True);
  if npp_page = 0 then
  begin
    Abort;
    raise EPrinter.Create('The page was not printed');
  end;
  Inc(FPageNumber);
  FPageSet := True;
  FCanvas.PenPos := Point(0, 0);
end;

procedure TPrinter.EndDoc;
var
  Ok: Boolean;
begin
  CheckPrinting(True);
  Ok := npp_page <> 0;
  FPrinting := False;
  FPageNumber := 0;
  if (npp_end(1) = 0) or not Ok then
    raise EPrinter.Create('The job was not printed');
end;

procedure TPrinter.Abort;
begin
  CheckPrinting(True);
  FPrinting := False;
  FAborted := True;
  FPageNumber := 0;
  npp_end(0);
end;

procedure TPrinter.Refresh;
begin
  CheckPrinting(False);
  npp_refresh;
  FPrinters.Clear;
end;

function TPrinter.GetCapabilities: TPrinterCapabilities;
begin
  Result := [pcCopies, pcOrientation];
end;

function TPrinter.GetCopies: Integer;
begin
  Result := npp_get(ppCopies);
end;

procedure TPrinter.SetCopies(Value: Integer);
begin
  CheckPrinting(False);
  if Value < 1 then
    Value := 1;
  npp_set(ppCopies, Value);
end;

function TPrinter.GetOrientation: TPrinterOrientation;
begin
  if npp_get(ppOrientation) = 2 then
    Result := poLandscape
  else
    Result := poPortrait;
end;

procedure TPrinter.SetOrientation(Value: TPrinterOrientation);
begin
  SetSetting(ppOrientation, Ord(Value) + 1);
end;

function TPrinter.GetPageHeight: Integer;
begin
  Result := npp_get(ppPageH);
end;

function TPrinter.GetPageWidth: Integer;
begin
  Result := npp_get(ppPageW);
end;

function TPrinter.GetDPI: Integer;
begin
  Result := npp_get(ppDPI);
end;

function TPrinter.GetPaper: Integer;
begin
  Result := npp_get(ppPaper);
end;

procedure TPrinter.SetPaper(Value: Integer);
begin
  SetSetting(ppPaper, Value);
end;

function TPrinter.GetPrinterIndex: Integer;
begin
  Result := npp_index;
end;

procedure TPrinter.SetPrinterIndex(Value: Integer);
begin
  CheckPrinting(False);
  if npp_select(Value) = 0 then
    raise EPrinter.Create('There is no such printer');
  Resized;
end;

function TPrinter.GetPrinterName: string;
begin
  Result := npp_name(npp_index);
end;

procedure TPrinter.SetPrinterName(const Value: string);
var
  I: Integer;
begin
  for I := 0 to Printers.Count - 1 do
    if FPrinters[I] = Value then
    begin
      PrinterIndex := I;
      Exit;
    end;
  raise EPrinter.CreateFmt('There is no printer "%s"', [Value]);
end;

function TPrinter.GetPrinters: TStrings;
var
  I: Integer;
begin
  if FPrinters.Count = 0 then
  begin
    I := 0;
    while (I = 0) or (npp_name(I) <> '') do
    begin
      FPrinters.Add(npp_name(I));
      Inc(I);
    end;
  end;
  Result := FPrinters;
end;

function Printer: TPrinter;
begin
  if FPrinter = nil then
    FPrinter := TPrinter.Create;
  Result := FPrinter;
end;

function SetPrinter(NewPrinter: TPrinter): TPrinter;
begin
  Result := FPrinter;
  FPrinter := NewPrinter;
end;

{ AssignPrn's text: a line as long as it fits, then the next; a form feed is a new page }

var
  PrnLine: string;
  PrnTop: Integer;

procedure PrnOut(const S: string);
var
  H: Integer;
begin
  H := Printer.Canvas.TextHeight('Zg');
  if PrnTop + H > Printer.PageHeight then
  begin
    Printer.NewPage;
    PrnTop := 0;
  end;
  if S <> '' then
    Printer.Canvas.TextOut(0, PrnTop, S);
  Inc(PrnTop, H);
end;

{ S's first characters as many as fit, whole ones (UTF-8), their bytes }
function PrnFits(const S: string): Integer;
var
  Lo, Hi, Mid, W: Integer;
begin
  Result := Length(S);
  W := Printer.PageWidth;
  if Printer.Canvas.TextWidth(S) <= W then
    Exit;
  Lo := 1;
  Hi := Length(S);
  while Lo < Hi do
  begin
    Mid := (Lo + Hi + 1) div 2;
    if Printer.Canvas.TextWidth(Copy(S, 1, Mid)) <= W then
      Lo := Mid
    else
      Hi := Mid - 1;
  end;
  while (Lo > 1) and (Lo < Length(S)) and (Ord(S[Lo + 1]) and $C0 = $80) do
    Dec(Lo);
  while (Lo < Length(S)) and (Ord(S[Lo + 1]) and $C0 = $80) do
    Inc(Lo);
  Result := Lo;
end;

procedure PrnFlush;
var
  N: Integer;
begin
  repeat
    N := PrnFits(PrnLine);
    PrnOut(Copy(PrnLine, 1, N));
    Delete(PrnLine, 1, N);
  until PrnLine = '';
end;

procedure PrnPut(P: PAnsiChar; N: PtrInt);
var
  I: PtrInt;
  J: Integer;
begin
  for I := 0 to N - 1 do
    case P[I] of
      #13: ;
      #10: PrnFlush;
      #9:
        for J := Length(PrnLine) mod 8 to 7 do
          PrnLine := PrnLine + ' ';
      #12:
        begin
          if PrnLine <> '' then
            PrnFlush;
          Printer.NewPage;
          PrnTop := 0;
        end;
    else
      PrnLine := PrnLine + P[I];
    end;
end;

{ Rewrite(F) and CloseFile(F) }
procedure PrnEvent(Opened: Integer);
begin
  if Opened <> 0 then
  begin
    PrnLine := '';
    PrnTop := 0;
    Printer.BeginDoc;
  end
  else if Printer.Printing then
  begin
    if PrnLine <> '' then
      PrnFlush;
    Printer.EndDoc;
  end;
end;

procedure AssignPrn(var F: Text);
begin
  Assign(F, '');
  np_text_hook(F, @PrnPut, nil);
  np_text_events(F, @PrnEvent);
end;

initialization

finalization
  FPrinter.Free;
  FPrinter := nil;
  npp_free;
end.
