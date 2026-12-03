unit Grids;
{ gxPascal's Grids: TStringGrid and TDrawGrid: rows and columns of text, or that the
  program draws; the components' classes (ncgrids.inc, ncompgen's from the descriptors
  in src/ncomp/ncdesc.c). A draw grid's OnDrawCell is Delphi's: the cell, its rectangle
  in the grid, and Canvas draws in it while it runs. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  Classes, Types, Graphics, Controls;

type
  TGridDrawStates = (gdSelected, gdFocused, gdFixed);
  TGridDrawState = set of TGridDrawStates;
  TDrawCellEvent = procedure(Sender: TObject; ACol, ARow: Longint; Rect: TRect; State: TGridDrawState) of object;

{$DEFINE NC_OWN_TDrawGrid}
{$I ncgrids.inc}

type
  TDrawGrid = class(TCustomDrawGrid)
  private
    FCanvas: TCanvas;
    FOnDrawCellEv: TDrawCellEvent;
  protected
    procedure DoOther(Event: Integer); override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    procedure NPAttach(ABind: Pointer); override;
    procedure DrawCell(ACol, ARow: Longint; ARect: TRect; AState: TGridDrawState); virtual;
    property Canvas: TCanvas read FCanvas;
    property OnDrawCell: TDrawCellEvent read FOnDrawCellEv write FOnDrawCellEv;
  end;

implementation

{$I ncgrids_imp.inc}

{ TDrawGrid }

constructor TDrawGrid.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FCanvas := TCanvas.Create;
end;

destructor TDrawGrid.Destroy;
begin
  inherited Destroy;
  FCanvas.Free;
end;

procedure TDrawGrid.NPAttach(ABind: Pointer);
begin
  inherited NPAttach(ABind);
  npg_canvas_attach(ABind, FCanvas.Handle);
end;

procedure TDrawGrid.DrawCell(ACol, ARow: Longint; ARect: TRect; AState: TGridDrawState);
begin
  if Assigned(FOnDrawCellEv) then
    FOnDrawCellEv(Self, ACol, ARow, ARect, AState);
end;

procedure TDrawGrid.DoOther(Event: Integer);
var
  C, R: Integer;
  Box: array[0..3] of Integer;
  State: TGridDrawState;
begin
  if Event <> neDrawCell then
  begin
    inherited DoOther(Event);
    Exit;
  end;
  if npg_canvas_begin(NCBind, @C, @R, @Box[0]) = 0 then
    Exit;
  try
    State := [];
    if (C < FixedCols) or (R < FixedRows) then
      Include(State, gdFixed);
    if (C = Col) and (R = Row) then
      Include(State, gdSelected);
    FCanvas.NPSetClip(Rect(Box[0], Box[1], Box[2], Box[3]), True);
    DrawCell(C, R, Rect(Box[0], Box[1], Box[2], Box[3]), State);
  finally
    FCanvas.NPSetClip(Rect(0, 0, 0, 0), False);
    npg_canvas_end(NCBind);
  end;
end;

end.
