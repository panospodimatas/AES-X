unit Person;

interface

uses
  System.SysUtils, System.Classes, Vcl.Controls, Vcl.Forms, Vcl.StdCtrls, Vcl.ExtCtrls, Vcl.WinXPanels, Base, Address, Street;

type
  TPersonDialog = class(TBaseDialog)
    Home: TStreetFrame;
    Married: TCheckBox;
    procedure MarriedClick(Sender: TObject);
  protected
    function Kind: string; override;
  public
    procedure Report; override;
  end;

var
  PersonDialog: TPersonDialog;

implementation

{$R *.dfm}

function TPersonDialog.Kind: string;
begin
  Result := 'Person';
end;

procedure TPersonDialog.MarriedClick(Sender: TObject);
begin
  WriteLn(Kind, ': married ', BoolToStr(Married.Checked, True));
end;

procedure TPersonDialog.Report;
begin
  inherited;
  WriteLn('married at ', Married.Left, ',', Married.Top);
  Married.Checked := not Married.Checked;
  Home.Show.Click;
end;

end.
