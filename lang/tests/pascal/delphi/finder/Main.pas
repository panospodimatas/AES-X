unit Main;

interface

uses
  Winapi.Windows, Winapi.Messages, System.SysUtils, System.Variants, System.Classes, Vcl.Graphics,
  Vcl.Controls, Vcl.Forms, Vcl.Dialogs, Vcl.StdCtrls, Vcl.ExtCtrls, Vcl.Menus, Vcl.ExtDlgs,
  Vcl.Samples.Spin, Vcl.WinXCtrls, System.ImageList, Vcl.ImgList;

type
  TFinderForm = class(TForm)
    SpinEdit1: TSpinEdit;
    SearchBox1: TSearchBox;
    ButtonedEdit1: TButtonedEdit;
    LinkLabel1: TLinkLabel;
    TrayIcon1: TTrayIcon;
    PopupMenu1: TPopupMenu;
    Quit1: TMenuItem;
    ImageList1: TImageList;
    OpenPictureDialog1: TOpenPictureDialog;
    SavePictureDialog1: TSavePictureDialog;
    procedure FormCreate(Sender: TObject);
    procedure SpinEdit1Change(Sender: TObject);
    procedure SearchBox1InvokeSearch(Sender: TObject);
    procedure ButtonedEdit1RightButtonClick(Sender: TObject);
    procedure LinkLabel1LinkClick(Sender: TObject; const Link: string; LinkType: TSysLinkType);
    procedure TrayIcon1DblClick(Sender: TObject);
    procedure Quit1Click(Sender: TObject);
  end;

var
  FinderForm: TFinderForm;

implementation

{$R *.dfm}

procedure TFinderForm.FormCreate(Sender: TObject);
begin
  WriteLn('spin ', SpinEdit1.Value, ' of ', SpinEdit1.MinValue, '..', SpinEdit1.MaxValue, ' by ', SpinEdit1.Increment);
  SpinEdit1.Value := 400;
  WriteLn('search: ', SearchBox1.TextHint, ', ', SearchBox1.Text);
  SearchBox1.InvokeSearch;
  WriteLn('buttons: ', ButtonedEdit1.LeftButton.Visible, ' ', ButtonedEdit1.RightButton.Visible, ' ',
    ButtonedEdit1.RightButton.ImageIndex, ' ', ButtonedEdit1.RightButton.Hint, ' ', ButtonedEdit1.Images = ImageList1);
  ButtonedEdit1.RightButtonClick;
  WriteLn(LinkLabel1.Caption);
  WriteLn('tray: ', TrayIcon1.Hint, ', icon ', TrayIcon1.Icon.Width, ' x ', TrayIcon1.Icon.Height, ' ',
    IntToHex(TrayIcon1.Icon.Canvas.Pixels[0, 0], 6), ', ', TrayIcon1.BalloonTitle, ' ', Ord(TrayIcon1.BalloonFlags),
    ' ', TrayIcon1.PopupMenu = PopupMenu1);
  WriteLn(OpenPictureDialog1.Filter);
  WriteLn(SavePictureDialog1.DefaultExt);
end;

procedure TFinderForm.SpinEdit1Change(Sender: TObject);
begin
  WriteLn('now ', SpinEdit1.Value);
end;

procedure TFinderForm.SearchBox1InvokeSearch(Sender: TObject);
begin
  WriteLn('searching for ', SearchBox1.Text);
end;

procedure TFinderForm.ButtonedEdit1RightButtonClick(Sender: TObject);
begin
  WriteLn('cleared ', ButtonedEdit1.Text);
  ButtonedEdit1.Clear;
end;

procedure TFinderForm.LinkLabel1LinkClick(Sender: TObject; const Link: string; LinkType: TSysLinkType);
begin
  if LinkType = sltURL then
    WriteLn('open ', Link);
end;

procedure TFinderForm.TrayIcon1DblClick(Sender: TObject);
begin
  Show;
  Application.BringToFront;
end;

procedure TFinderForm.Quit1Click(Sender: TObject);
begin
  Close;
end;

end.
