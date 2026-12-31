unit Street;

interface

uses
  System.Classes, Vcl.Controls, Vcl.Forms, Vcl.StdCtrls, Address;

type
  TStreetFrame = class(TAddressFrame)
    Road: TEdit;
    procedure ShowClick(Sender: TObject);
  end;

implementation

{$R *.dfm}

procedure TStreetFrame.ShowClick(Sender: TObject);
begin
  inherited;
  WriteLn('  ', Road.Text);
end;

end.
