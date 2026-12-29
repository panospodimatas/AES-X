unit ScrollForm;
{ A13 V7: a scroll bar and a line, of the form }

interface

uses
  SysUtils, Classes, Graphics, Controls, StdCtrls, ExtCtrls, Forms;

type
  TScrolls = class(TForm)
    upright: TScrollBar;
    slant: TLine;
    procedure FormCreate(Sender: TObject);
    procedure moved(Sender: TObject);
  end;

var
  Scrolls: TScrolls;

implementation

{$R *.xfm}

procedure TScrolls.FormCreate(Sender: TObject);

  procedure Ends;
  begin
    WriteLn(slant.X1:0:0, ' ', slant.Y1:0:0, ' ', slant.X2:0:0, ' ', slant.Y2:0:0, ' ', slant.Pen.Width, ' ', slant.Pen.Color, ' ', slant.BorderStyle);
  end;

begin
  WriteLn(upright.Min, ' ', upright.Max, ' ', upright.SmallChange, ' ', upright.LargeChange, ' ', upright.Position);
  upright.Position := 20;
  upright.Position := 20;
  upright.Position := 90;             { (held at Max) }
  upright.PageSize := 10;
  upright.Position := 50;             { (Max less a page, and one: Delphi's) }
  upright.SmallChange := 3;
  WriteLn(upright.PageSize, ' ', upright.SmallChange, ' ', upright.Position);
  Ends;
  slant.X1 := 300;
  slant.Y2 := 220;
  slant.Pen.Width := 1;
  slant.Pen.Color := clBlue;
  slant.BorderStyle := 2;
  slant.Visible := False;
  Ends;
end;

procedure TScrolls.moved(Sender: TObject);
begin
  WriteLn('moved ', (Sender as TScrollBar).Position);
end;

end.
