unit DrawForm;
{ P13: interactive drawing. Pen.Mode and CopyMode on a bitmap (XOR twice gives the picture
  back), CopyRect; a form with no controls draws on itself (its Canvas, Color, size, and
  FormPaint, FormMouseDown ... bound by their names); a paint box's pbPaint and pbMouseDown
  bound by theirs, and a mouse event's way to its handler (run hidden: no window shows,
  nobody moves the mouse) }

interface

uses
  SysUtils, Classes, Types, Graphics, Controls, ExtCtrls, Forms;

type
  TDrawF = class(TForm)
    procedure FormCreate(Sender: TObject);
    procedure FormPaint(Sender: TObject);
    procedure FormMouseDown(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
    procedure FormMouseMove(Sender: TObject; Shift: TShiftState; X, Y: Integer);
    procedure FormKeyDown(Sender: TObject; var Key: Word; Shift: TShiftState);
  end;

  { a form of the program's own, no .nform: it draws on itself too }
  TPlain = class(TForm)
  end;

var
  DrawF: TDrawF;

function ShiftText(Shift: TShiftState): string;

implementation

{$R drawform.nform}

function Hex(C: TColor): string;
begin
  Result := IntToHex(C, 6);
end;

function ShiftText(Shift: TShiftState): string;
begin
  Result := '';
  if ssShift in Shift then Result := Result + 'Shift ';
  if ssCtrl in Shift then Result := Result + 'Ctrl ';
  if ssLeft in Shift then Result := Result + 'Left ';
  if ssDouble in Shift then Result := Result + 'Double ';
  Result := '[' + Trim(Result) + ']';
end;

procedure TDrawF.FormCreate(Sender: TObject);
var
  B, S: TBitmap;
  P: TPlain;
begin
  { Pen.Mode on a white bitmap }
  B := TBitmap.Create;
  try
    B.SetSize(20, 20);
    B.Canvas.Pen.Mode := pmXor;
    B.Canvas.Pen.Color := clRed;
    B.Canvas.MoveTo(0, 5);
    B.Canvas.LineTo(20, 5);
    Write('xor: ', Hex(B.Canvas.Pixels[3, 5]), ' ', Hex(B.Canvas.Pixels[3, 6]));
    B.Canvas.MoveTo(0, 5);
    B.Canvas.LineTo(20, 5);
    WriteLn(' again: ', Hex(B.Canvas.Pixels[3, 5]));
    B.Canvas.Pen.Mode := pmNot;
    B.Canvas.Brush.Color := clBlue;
    B.Canvas.Rectangle(0, 10, 10, 20);
    Write('not: ', Hex(B.Canvas.Pixels[0, 10]), ' ', Hex(B.Canvas.Pixels[5, 15]));
    B.Canvas.Pen.Mode := pmCopy;
    B.Canvas.Brush.Color := clLime;
    B.Canvas.FillRect(Rect(10, 10, 20, 20));
    B.Canvas.Pen.Mode := pmMask;
    B.Canvas.Pen.Color := clYellow;
    B.Canvas.MoveTo(10, 12);
    B.Canvas.LineTo(20, 12);
    Write(' mask: ', Hex(B.Canvas.Pixels[15, 12]));
    B.Canvas.Pen.Mode := pmMerge;
    B.Canvas.Pen.Color := clRed;
    B.Canvas.MoveTo(10, 14);
    B.Canvas.LineTo(20, 14);
    WriteLn(' merge: ', Hex(B.Canvas.Pixels[15, 14]));
    B.Canvas.Pen.Mode := pmCopy;
    { CopyMode: another bitmap drawn on it }
    S := TBitmap.Create;
    try
      S.SetSize(4, 4);
      S.Canvas.Brush.Color := clRed;
      S.Canvas.FillRect(Rect(0, 0, 4, 4));
      B.Canvas.Brush.Color := clWhite;
      B.Canvas.FillRect(Rect(0, 0, 20, 10));
      B.Canvas.CopyMode := cmSrcInvert;
      B.Canvas.Draw(0, 0, S);
      Write('invert: ', Hex(B.Canvas.Pixels[1, 1]));
      B.Canvas.Draw(0, 0, S);
      Write(' again: ', Hex(B.Canvas.Pixels[1, 1]));
      B.Canvas.CopyMode := cmSrcAnd;
      B.Canvas.Draw(4, 0, S);
      Write(' and: ', Hex(B.Canvas.Pixels[5, 1]));
      B.Canvas.CopyMode := cmDstInvert;
      B.Canvas.Draw(8, 0, S);
      Write(' dst: ', Hex(B.Canvas.Pixels[9, 1]));
      B.Canvas.CopyMode := cmBlackness;
      B.Canvas.StretchDraw(Rect(12, 0, 20, 2), S);
      WriteLn(' black: ', Hex(B.Canvas.Pixels[13, 1]), ' ', Hex(B.Canvas.Pixels[13, 3]));
      { CopyRect: a part of S, stretched; of B itself }
      B.Canvas.CopyMode := cmSrcCopy;
      S.Canvas.Brush.Color := clBlue;
      S.Canvas.FillRect(Rect(2, 0, 4, 4));
      B.Canvas.CopyRect(Rect(0, 0, 8, 8), S.Canvas, Rect(1, 0, 3, 2));
      Write('copyrect: ', Hex(B.Canvas.Pixels[1, 1]), ' ', Hex(B.Canvas.Pixels[6, 6]));
      B.Canvas.CopyRect(Rect(10, 0, 14, 4), B.Canvas, Rect(0, 0, 4, 4));
      WriteLn(' self: ', Hex(B.Canvas.Pixels[11, 1]), ' clip: ', B.Canvas.ClipRect.Right, 'x', B.Canvas.ClipRect.Bottom);
    finally
      S.Free;
    end;
  finally
    B.Free;
  end;
  { this form: no controls, it draws on itself }
  WriteLn('form: ', Canvas <> nil, ' ', Assigned(OnPaint), ' ', Assigned(OnMouseDown), ' ', Assigned(OnMouseMove), ' ', Assigned(OnKeyDown), ' ', Assigned(OnMouseUp));
  Color := clWhite;
  ClientWidth := 240;
  ClientHeight := 160;
  WriteLn('size: ', ClientWidth, 'x', ClientHeight, ' ', Width, ' ', Hex(Color));
  P := TPlain.Create(Self);
  WriteLn('plain: ', P.Canvas <> nil, ' ', P.ClientWidth > 0);
  { what OnMouseDown gets: the mouse as npgui has it (none moved it: the left button at 0, 0) }
  NPEvent(neMouseDown);
  NPEvent(neMouseMove);
end;

procedure TDrawF.FormPaint(Sender: TObject);
begin
  Canvas.TextOut(4, 4, 'Draw');
end;

procedure TDrawF.FormMouseDown(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  WriteLn('form down: ', Ord(Button), ' ', ShiftText(Shift), ' ', X, ',', Y);
end;

procedure TDrawF.FormMouseMove(Sender: TObject; Shift: TShiftState; X, Y: Integer);
begin
  WriteLn('form move: ', ShiftText(Shift), ' ', X, ',', Y);
end;

procedure TDrawF.FormKeyDown(Sender: TObject; var Key: Word; Shift: TShiftState);
begin
  if Key = VK_ESCAPE then
    Close;
end;

end.
