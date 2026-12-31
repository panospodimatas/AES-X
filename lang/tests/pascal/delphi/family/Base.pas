unit Base;

interface

uses
  Winapi.Windows, System.SysUtils, System.Classes, Vcl.Controls, Vcl.Forms, Vcl.StdCtrls, Vcl.ExtCtrls, Vcl.WinXPanels;

type
  TBaseDialog = class(TForm)
    Bottom: TPanel;
    Ok: TButton;
    Cancel: TButton;
    Stack: TStackPanel;
    Title: TLabel;
    NameEdit: TEdit;
    procedure FormCreate(Sender: TObject);
    procedure OkClick(Sender: TObject);
    procedure CancelClick(Sender: TObject);
  protected
    function Kind: string; virtual; abstract;
  public
    procedure Report; virtual;
  end;

implementation

{$R *.dfm}

procedure TBaseDialog.FormCreate(Sender: TObject);
begin
  Title.Caption := Kind;
end;

procedure TBaseDialog.OkClick(Sender: TObject);
begin
  WriteLn(Kind, ': OK ', NameEdit.Text);
end;

procedure TBaseDialog.CancelClick(Sender: TObject);
begin
  WriteLn(Kind, ': cancel');
end;

procedure TBaseDialog.Report;
begin
  WriteLn(Name, ' "', Caption, '" ', ClientWidth, 'x', ClientHeight, ' ', Title.Caption, ' ', Title.Left, ',', Title.Top, ' ', NameEdit.Left, ',',
    NameEdit.Top, ' ', NameEdit.Width);
  Ok.Click;
  Cancel.Click;
end;

end.
