unit CanvasForm;
{ P12: Graphics' canvases. A bitmap's pixels after lines, rectangles, ellipses, polygons,
  text, pixels and another bitmap drawn on it; its file (PNG) saved and loaded again;
  the canvases of a paint box, a picture box, an image and a draw grid (run hidden:
  nothing is drawn on a window, their canvases keep what they draw) }

interface

uses
  SysUtils, Classes, Types, Graphics, Controls, ExtCtrls, Grids, Forms;

type
  TCanvas1 = class(TForm)
    paint: TPaintBox;
    box: TPictureBox;
    photo: TImage;
    board: TDrawGrid;
    procedure FormCreate(Sender: TObject);
    procedure paintPaint(Sender: TObject);
    procedure boardDrawCell(Sender: TObject; ACol, ARow: Longint; Rect: TRect; State: TGridDrawState);
  end;

var
  Canvas1: TCanvas1;

implementation

{$R canvasform.nform}

function Hex(C: TColor): string;
begin
  Result := IntToHex(C, 6);
end;

procedure TCanvas1.FormCreate(Sender: TObject);
var
  B, S, L: TBitmap;
  T: TSize;
  F: string;
begin
  paint.OnPaint := paintPaint;
  board.OnDrawCell := boardDrawCell;
  { a bitmap: white, then what is drawn on it }
  B := TBitmap.Create;
  try
    B.SetSize(40, 30);
    WriteLn('bitmap: ', B.Width, 'x', B.Height, ' ', B.Empty, ' ', Hex(B.Canvas.Pixels[5, 5]));
    B.Canvas.Brush.Color := clRed;
    B.Canvas.FillRect(Rect(0, 0, 10, 10));
    B.Canvas.Pen.Color := clBlue;
    B.Canvas.Brush.Color := clLime;
    B.Canvas.Rectangle(10, 0, 20, 10);
    B.Canvas.MoveTo(0, 20);
    B.Canvas.LineTo(39, 20);
    B.Canvas.Pixels[30, 25] := clYellow;
    B.Canvas.Brush.Color := clNavy;
    B.Canvas.Ellipse(20, 0, 40, 20);
    WriteLn('fill: ', Hex(B.Canvas.Pixels[5, 5]), ' rect: ', Hex(B.Canvas.Pixels[15, 5]), ' ', Hex(B.Canvas.Pixels[10, 5]));
    WriteLn('line: ', Hex(B.Canvas.Pixels[20, 20]), ' pixel: ', Hex(B.Canvas.Pixels[30, 25]), ' ellipse: ', Hex(B.Canvas.Pixels[30, 10]), ' ', Hex(B.Canvas.Pixels[21, 1]));
    WriteLn('pen: ', B.Canvas.PenPos.X, ',', B.Canvas.PenPos.Y, ' outside: ', B.Canvas.Pixels[50, 5]);
    { text: its size, and it draws }
    B.Canvas.Font.Size := 10;
    B.Canvas.Font.Color := clBlack;
    B.Canvas.Brush.Style := bsClear;
    T := B.Canvas.TextExtent('Hello');
    WriteLn('text: ', T.cx > 15, ' ', T.cy > 8, ' ', B.Canvas.TextWidth('') = 0, ' ', B.Canvas.TextWidth('WW') > B.Canvas.TextWidth('ii'));
    { a polygon }
    B.Canvas.Brush.Color := clFuchsia;
    B.Canvas.Pen.Style := psClear;
    B.Canvas.Polygon([Point(0, 22), Point(10, 22), Point(10, 29), Point(0, 29)]);
    WriteLn('polygon: ', Hex(B.Canvas.Pixels[5, 25]));
    { another bitmap on it, and stretched }
    S := TBitmap.Create;
    try
      S.SetSize(4, 4);
      S.Canvas.Brush.Color := clTeal;
      S.Canvas.FillRect(Rect(0, 0, 4, 4));
      B.Canvas.Draw(12, 22, S);
      B.Canvas.StretchDraw(Rect(20, 22, 28, 30), S);
      WriteLn('draw: ', Hex(B.Canvas.Pixels[13, 23]), ' ', Hex(B.Canvas.Pixels[26, 28]));
    finally
      S.Free;
    end;
    { its file }
    F := ExtractFilePath(ParamStr(0)) + 'canvas.png';
    B.SaveToFile(F);
    L := TBitmap.Create;
    try
      L.LoadFromFile(F);
      WriteLn('file: ', L.Width, 'x', L.Height, ' ', Hex(L.Canvas.Pixels[5, 5]), ' ', Hex(L.Canvas.Pixels[30, 25]));
      L.Assign(B);
      L.Width := 50;
      WriteLn('assign: ', L.Width, 'x', L.Height, ' ', Hex(L.Canvas.Pixels[15, 5]), ' ', Hex(L.Canvas.Pixels[45, 5]));
    finally
      L.Free;
    end;
    try
      B.LoadFromFile(F + '.none');
    except
      on E: EInvalidGraphic do
        WriteLn('load: ', E.ClassName);
    end;
  finally
    B.Free;
  end;
  WriteLn('colours: ', Hex(RGB(1, 2, 3)), ' ', GetBValue(RGB(1, 2, 3)), ' ', Hex(ColorToRGB(clBtnFace)), ' ', Hex(ColorToRGB(clRed)));
  { the controls' canvases }
  paint.Canvas.Pen.Color := clRed;
  paint.Canvas.MoveTo(0, 0);
  paint.Canvas.LineTo(10, 10);
  box.Canvas.Rectangle(1, 1, 20, 20);
  photo.Picture.Bitmap.SetSize(64, 48);
  photo.Canvas.Brush.Color := clGreen;
  photo.Canvas.FillRect(Rect(0, 0, 32, 24));
  WriteLn('image: ', photo.Picture.Width, 'x', photo.Picture.Height, ' ', Hex(photo.Canvas.Pixels[1, 1]), ' ', Hex(photo.Canvas.Pixels[40, 40]));
  WriteLn('controls: ', paint.Canvas <> nil, ' ', box.Canvas <> nil, ' ', board.Canvas <> nil, ' ', Assigned(board.OnDrawCell));
end;

procedure TCanvas1.paintPaint(Sender: TObject);
var
  C: TCanvas;
begin
  { only on a shown window: each shape with its own pen and brush }
  C := paint.Canvas;
  C.Ellipse(0, 0, 20, 20);
  C.Pen.Color := clBlack;
  C.Pen.Width := 1;
  C.Brush.Color := clYellow;
  C.Rectangle(24, 2, 44, 18);
  C.Pen.Color := clBlue;
  C.Pen.Width := 3;
  C.Brush.Color := clAqua;
  C.RoundRect(48, 2, 78, 18, 8, 8);
  C.Pen.Width := 1;
  C.Pen.Color := clMaroon;
  C.Pen.Style := psDash;
  C.Brush.Style := bsClear;
  C.Rectangle(82, 2, 116, 18);
  C.Pen.Style := psSolid;
  C.Brush.Style := bsSolid;
  C.Brush.Color := clLime;
  C.Pie(0, 24, 30, 54, 30, 39, 15, 24);
  C.Brush.Color := clFuchsia;
  C.Chord(34, 24, 64, 54, 64, 39, 34, 39);
  C.Arc(68, 24, 98, 54, 98, 39, 68, 39);
  C.Pen.Color := clGreen;
  C.Polyline([Point(100, 24), Point(116, 30), Point(100, 36), Point(116, 42)]);
  C.Brush.Color := clRed;
  C.Polygon([Point(100, 46), Point(116, 46), Point(108, 56)]);
  C.Brush.Style := bsClear;
  C.Font.Color := clNavy;
  C.Font.Style := [fsBold];
  C.TextOut(2, 60, 'Paint box');
end;

procedure TCanvas1.boardDrawCell(Sender: TObject; ACol, ARow: Longint; Rect: TRect; State: TGridDrawState);
begin
  board.Canvas.Brush.Color := RGB(ACol * 80, ARow * 120, 200);
  board.Canvas.FillRect(Rect);
  board.Canvas.TextOut(Rect.Left + 2, Rect.Top + 2, IntToStr(ACol) + ',' + IntToStr(ARow));
end;

end.
