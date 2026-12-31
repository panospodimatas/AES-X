unit Address;

interface

uses
  System.Classes, Vcl.Controls, Vcl.Forms, Vcl.StdCtrls;

type
  TAddressFrame = class(TFrame)
    Town: TEdit;
    Show: TButton;
    procedure ShowClick(Sender: TObject);
  end;

implementation

{$R *.dfm}

procedure TAddressFrame.ShowClick(Sender: TObject);
begin
  WriteLn(Name, ' (', ClassName, '): ', Town.Text);
end;

end.
