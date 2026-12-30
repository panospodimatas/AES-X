unit Address;

interface

uses
  Windows, Messages, SysUtils, Classes, Graphics, Controls, Forms, StdCtrls;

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

{$R *.xfm}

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
