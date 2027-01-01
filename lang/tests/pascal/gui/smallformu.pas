unit smallformu;
{ smallform's form: panels that place what is in them, a header's sections, a hot key, a combo box with pictures }

interface

uses
  SysUtils, Classes, Graphics, Controls, Forms, StdCtrls, ExtCtrls, ComCtrls, Menus;

type
  TSmallForm = class(TForm)
    Flow: TFlowPanel;
    One: TButton;
    Two: TButton;
    Three: TPanel;
    Grid: TGridPanel;
    Name1: TPanel;
    Text1: TEdit;
    Wide: TMemo;
    Header: THeaderControl;
    Key: THotKey;
    Box: TComboBoxEx;
    Pics: TImageList;
    procedure HeaderSectionClick(HeaderControl: THeaderControl; Section: THeaderSection);
    procedure HeaderSectionResize(HeaderControl: THeaderControl; Section: THeaderSection);
    procedure KeyChange(Sender: TObject);
    procedure BoxChange(Sender: TObject);
    procedure BoxSelect(Sender: TObject);
    procedure FormCreate(Sender: TObject);
  end;

var
  SmallForm: TSmallForm;

implementation

{$R *.xfm}

procedure TSmallForm.FormCreate(Sender: TObject);
const
  Colors: array[0..2] of TColor = (clRed, clLime, clBlue);
var
  B: TBitmap;
  I: Integer;
begin
  for I := 0 to 2 do
  begin
    B := TBitmap.Create;
    B.SetSize(16, 16);
    B.Canvas.Brush.Color := Colors[I];
    B.Canvas.FillRect(Rect(0, 0, 16, 16));
    Pics.Add(B, nil);
    B.Free;
  end;
  Box.Images := Pics;
  Header.Images := Pics;
end;

procedure TSmallForm.HeaderSectionClick(HeaderControl: THeaderControl; Section: THeaderSection);
begin
  WriteLn('click ', Section.Text, ' ', Section.Index);
end;

procedure TSmallForm.HeaderSectionResize(HeaderControl: THeaderControl; Section: THeaderSection);
begin
  WriteLn('resize ', Section.Text, ' ', Section.Width);
end;

procedure TSmallForm.KeyChange(Sender: TObject);
begin
  WriteLn('key ', ShortCutToText(Key.HotKey));
end;

procedure TSmallForm.BoxChange(Sender: TObject);
begin
  WriteLn('change ', Box.Text);
end;

procedure TSmallForm.BoxSelect(Sender: TObject);
begin
  WriteLn('select ', Box.ItemIndex, ' ', Box.ItemsEx[Box.ItemIndex].Caption);
end;

end.
