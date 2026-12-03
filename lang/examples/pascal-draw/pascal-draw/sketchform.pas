unit SketchForm;
{ A form with no controls draws on itself. The left button draws freehand; the right
  button stretches a rectangle (drawn with pmNotXor, so drawing it again takes it away)
  and leaves it as you let go; the keys 1 to 4 pick the pen's colour, Delete clears.
  What the mouse draws stays on the form's canvas; OnPaint adds the help line. }

interface

uses
  SysUtils, Classes, Types, Graphics, Controls, Forms;

type
  TSketch = class(TForm)
    procedure FormCreate(Sender: TObject);
    procedure FormPaint(Sender: TObject);
    procedure FormMouseDown(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
    procedure FormMouseMove(Sender: TObject; Shift: TShiftState; X, Y: Integer);
    procedure FormMouseUp(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
    procedure FormKeyDown(Sender: TObject; var Key: Word; Shift: TShiftState);
  private
    FOrigin, FCorner: TPoint;
    FStretching: Boolean;
    FColor: TColor;
    procedure Band;
  end;

var
  Sketch: TSketch;

implementation

{$R sketchform.nform}

procedure TSketch.FormCreate(Sender: TObject);
begin
  Color := clWhite;
  FColor := clNavy;
end;

procedure TSketch.FormPaint(Sender: TObject);
begin
  Canvas.Font.Color := clGray;
  Canvas.Brush.Style := bsClear;
  Canvas.TextOut(8, ClientHeight - 20, 'Left: draw   Right: rectangle   1-4: colour   Delete: clear');
end;

{ the rectangle being stretched: drawn again, it goes }
procedure TSketch.Band;
begin
  Canvas.Pen.Mode := pmNotXor;
  Canvas.Pen.Color := clBlack;
  Canvas.Pen.Style := psDot;
  Canvas.Brush.Style := bsClear;
  Canvas.Rectangle(FOrigin.X, FOrigin.Y, FCorner.X, FCorner.Y);
  Canvas.Pen.Mode := pmCopy;
  Canvas.Pen.Style := psSolid;
end;

procedure TSketch.FormMouseDown(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  if Button = mbLeft then
  begin
    Canvas.Pen.Color := FColor;
    Canvas.Pen.Width := 2;
    Canvas.MoveTo(X, Y);
  end
  else if Button = mbRight then
  begin
    FOrigin := Point(X, Y);
    FCorner := FOrigin;
    FStretching := True;
    Band;
  end;
end;

procedure TSketch.FormMouseMove(Sender: TObject; Shift: TShiftState; X, Y: Integer);
begin
  if ssLeft in Shift then
    Canvas.LineTo(X, Y)
  else if FStretching then
  begin
    Band;
    FCorner := Point(X, Y);
    Band;
  end;
end;

procedure TSketch.FormMouseUp(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  if (Button = mbRight) and FStretching then
  begin
    Band;
    FStretching := False;
    Canvas.Pen.Color := FColor;
    Canvas.Pen.Width := 1;
    Canvas.Brush.Style := bsSolid;
    Canvas.Brush.Color := clYellow;
    Canvas.Rectangle(FOrigin.X, FOrigin.Y, X, Y);
  end;
end;

procedure TSketch.FormKeyDown(Sender: TObject; var Key: Word; Shift: TShiftState);
begin
  case Key of
    Ord('1'): FColor := clNavy;
    Ord('2'): FColor := clRed;
    Ord('3'): FColor := clGreen;
    Ord('4'): FColor := clPurple;
    VK_DELETE:
      begin
        Canvas.Brush.Style := bsSolid;
        Canvas.Brush.Color := Color;
        Canvas.FillRect(Rect(0, 0, ClientWidth, ClientHeight));
      end;
  end;
end;

end.
