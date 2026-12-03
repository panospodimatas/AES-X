unit Main;

{ A Delphi 10 form as Delphi writes it: dfmimport makes it gxPascal's }

interface

uses
  SysUtils, Classes, Controls, Forms, Dialogs, StdCtrls, ExtCtrls, Menus,
  ComCtrls;

type
  TMainForm = class(TForm)
    // MainMenu1: TMainMenu; (dfmimport: no gxPascal control)
    File1: TMenuItem;
    Save1: TMenuItem;
    N1: TMenuItem;
    Exit1: TMenuItem;
    Help1: TMenuItem;
    About1: TMenuItem;
    LblName: TLabel;
    LblCity: TLabel;
    EdName: TEdit;
    CbCity: TComboBox;
    // GrpContact: TGroupBox; (dfmimport: no gxPascal control)
    ChkMail: TCheckBox;
    ChkPhone: TCheckBox;
    RgKind: array[0..2] of TRadioButton;
    LstContacts: TListBox;
    TbVolume: TTrackBar;
    // PnlButtons: TPanel; (dfmimport: no gxPascal control)
    BtnAdd: TButton;
    BtnClose: TButton;
    StatusBar1: TLabel;
    Timer1: TTimer;
    // OpenDialog1: TOpenDialog; (dfmimport: no gxPascal control)
    procedure FormCreate(Sender: TObject);
    procedure FormResize(Sender: TObject);
    procedure EdNameChange(Sender: TObject);
    procedure EdNameKeyPress(Sender: TObject; var Key: Char);
    procedure BtnAddClick(Sender: TObject);
    procedure BtnCloseClick(Sender: TObject);
    procedure Timer1Timer(Sender: TObject);
    procedure Save1Click(Sender: TObject);
    procedure Exit1Click(Sender: TObject);
    procedure About1Click(Sender: TObject);
  private
    { Private declarations }
    FAdded: Integer;
  public
    { Public declarations }
  end;

var
  MainForm: TMainForm;

implementation

uses
  About;

{$R *.nform}

procedure TMainForm.FormCreate(Sender: TObject);
begin
  WriteLn('create: ', Caption);
  WriteLn('name: ', EdName.Text, ', city: ', CbCity.ItemIndex);
  WriteLn('mail: ', ChkMail.Checked, ', phone: ', ChkPhone.Checked);
  WriteLn('contacts: ', LstContacts.Items.Count);
  FAdded := 0;
end;

procedure TMainForm.FormResize(Sender: TObject);
begin
end;

procedure TMainForm.EdNameChange(Sender: TObject);
begin
  BtnAdd.Enabled := Trim(EdName.Text) <> '';
end;

procedure TMainForm.EdNameKeyPress(Sender: TObject; var Key: Char);
begin
  if Key = #13 then
    BtnAddClick(Sender);
end;

procedure TMainForm.BtnAddClick(Sender: TObject);
begin
  LstContacts.Items.Add(EdName.Text);
  Inc(FAdded);
  WriteLn('added ', EdName.Text, ': ', LstContacts.Items.Count);
end;

procedure TMainForm.BtnCloseClick(Sender: TObject);
begin
  Close;
end;

procedure TMainForm.Timer1Timer(Sender: TObject);
begin
  Timer1.Enabled := False;
  BtnAddClick(nil);
  WriteLn('about: ', AboutBox.Caption);
  BtnCloseClick(nil);
end;

procedure TMainForm.Save1Click(Sender: TObject);
begin
  ShowMessage('Saved');
end;

procedure TMainForm.Exit1Click(Sender: TObject);
begin
  Close;
end;

procedure TMainForm.About1Click(Sender: TObject);
begin
  AboutBox.Show;
end;

end.
