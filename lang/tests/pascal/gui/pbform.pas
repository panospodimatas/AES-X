unit PbForm;
{ P13: a paint box's pbPaint, pbMouseDown and pbMouseUp, bound by their names (drawtest) }

interface

uses
  SysUtils, Classes, Types, Graphics, Controls, ExtCtrls, Forms;

type
  TPbf = class(TForm)
    pb: TPaintBox;
    procedure pbPaint(Sender: TObject);
    procedure pbMouseDown(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
    procedure pbMouseUp(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
  end;

var
  Pbf: TPbf;

implementation

uses
  DrawForm;

{$R pbform.nform}

procedure TPbf.pbPaint(Sender: TObject);
begin
  pb.Canvas.Rectangle(0, 0, 10, 10);
end;

procedure TPbf.pbMouseDown(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  WriteLn('paint box down: ', Ord(Button), ' ', ShiftText(Shift), ' ', X, ',', Y);
end;

procedure TPbf.pbMouseUp(Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  WriteLn('paint box up: ', Ord(Button));
end;

end.
