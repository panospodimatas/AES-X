unit framespart;

interface

uses
  SysUtils, Classes, Controls, StdCtrls, Forms;

type
  TPart = class(TFrame)
    Edit1: TEdit;
    Button1: TButton;
    Label1: TLabel;
    procedure Button1Click(Sender: TObject);
  public
    Count: Integer;
    constructor Create(AOwner: TComponent); override;
  end;

implementation

{$R *.xfm}

constructor TPart.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  Count := 100;
end;

procedure TPart.Button1Click(Sender: TObject);
begin
  Inc(Count);
  WriteLn(Name, ': ', Edit1.Text, ' ', Count, ' ', (Sender as TButton).Caption, ', owner ', TButton(Sender).Owner.Name);
end;

end.
