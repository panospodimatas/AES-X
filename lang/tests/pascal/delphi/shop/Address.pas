unit Address;

interface

uses
  Winapi.Windows, Winapi.Messages, System.SysUtils, System.Classes, Vcl.Graphics, Vcl.Controls, Vcl.Forms, Vcl.StdCtrls;

type
  TAddressFrame = class(TFrame)
    Label1: TLabel;
    edStreet: TEdit;
    edTown: TEdit;
    btClear: TButton;
    procedure btClearClick(Sender: TObject);
  public
    function Text: string;
  end;

implementation

{$R *.dfm}

procedure TAddressFrame.btClearClick(Sender: TObject);
begin
  edStreet.Clear;
  edTown.Clear;
end;

function TAddressFrame.Text: string;
begin
  Result := Label1.Caption + ' ' + edStreet.Text + ', ' + edTown.Text;
end;

end.
