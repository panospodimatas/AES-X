unit Main;

interface

uses
  Winapi.Windows, System.SysUtils, System.Classes, Vcl.Graphics, Vcl.Controls, Vcl.Forms, Vcl.Dialogs, Vcl.ExtCtrls,
  Vcl.MPlayer, Vcl.Imaging.GIFImg, VclTee.TeeGDIPlus, VCLTee.TeEngine, VCLTee.Series, VCLTee.TeeProcs, VCLTee.Chart;

type
  TStudioForm = class(TForm)
    Image1: TImage;
    Chart1: TChart;
    Series1: TBarSeries;
    Series2: TLineSeries;
    MediaPlayer1: TMediaPlayer;
    TaskDialog1: TTaskDialog;
    procedure FormCreate(Sender: TObject);
    procedure Chart1ClickSeries(Sender: TCustomChart; Series: TChartSeries; ValueIndex: Integer; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
    procedure Series2GetMarkText(Sender: TChartSeries; ValueIndex: Integer; var MarkText: string);
    procedure MediaPlayer1Click(Sender: TObject; Button: TMPBtnType; var DoDefault: Boolean);
    procedure TaskDialog1ButtonClicked(Sender: TObject; AModalResult: TModalResult; var CanClose: Boolean);
  end;

var
  StudioForm: TStudioForm;

implementation

{$R *.dfm}

procedure TStudioForm.FormCreate(Sender: TObject);
var
  G: TGIFImage;
begin
  G := Image1.Picture.Graphic as TGIFImage;
  WriteLn('the GIF: ', G.Images.Count, ' ', G.Width, ' ', IntToHex(G.Canvas.Pixels[1, 1], 6));
  Series1.Add(12, 'January');
  Series1.Add(17, 'February');
  Series2.Add(20);
  Series2.Add(30);
  WriteLn('the chart: ', Chart1.SeriesCount, ' ', Chart1.Title.Text.Count, ' ', Chart1.LeftAxis.Maximum:0:0, ' ',
    Chart1.LeftAxis.Automatic, ' ', Chart1[0].Title, ' ', Series1.MultiBar = mbStacked, ' ', Series1.SeriesColor = clRed, ' ',
    Series2.LinePen.Width, ' ', Series2.Pointer.Visible, ' ', Series2.GetMarkText(1));
  WriteLn('the player: ', btRecord in MediaPlayer1.VisibleButtons, ' ', MediaPlayer1.AutoRewind, ' ', MediaPlayer1.Width, ' ',
    Ord(MediaPlayer1.Mode));
  WriteLn('its buttons: ', MediaPlayer1.ControlCount, ' ', MediaPlayer1.Controls[0].Visible, ' ', MediaPlayer1.Controls[8].Visible);
  WriteLn('the first button: ', TaskDialog1.Buttons[0].Caption, ', ',
    TTaskDialogButtonItem(TaskDialog1.Buttons[0]).CommandLinkHint);
  if TaskDialog1.Execute then
    WriteLn('asked: ', TaskDialog1.ModalResult);
end;

procedure TStudioForm.Chart1ClickSeries(Sender: TCustomChart; Series: TChartSeries; ValueIndex: Integer;
  Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
  ShowMessage(Series.Title);
end;

procedure TStudioForm.Series2GetMarkText(Sender: TChartSeries; ValueIndex: Integer; var MarkText: string);
begin
  MarkText := MarkText + ' t';
end;

procedure TStudioForm.MediaPlayer1Click(Sender: TObject; Button: TMPBtnType; var DoDefault: Boolean);
begin
  DoDefault := Button <> btStop;
end;

procedure TStudioForm.TaskDialog1ButtonClicked(Sender: TObject; AModalResult: TModalResult; var CanClose: Boolean);
begin
  WriteLn('button ', AModalResult);
end;

end.
