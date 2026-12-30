unit About;

{ A Delphi 7 form: its About.dfm is binary }

interface

uses
  Windows, SysUtils, Classes, Graphics, Forms, Controls, StdCtrls, Buttons,
  ExtCtrls;

type
  TAboutBox = class(TForm)
    ProgramIcon: TImage;
    ProductName: TLabel;
    Version: TLabel;
    Bevel1: TBevel;
    OKButton: TButton;
    procedure OKButtonClick(Sender: TObject);
  private
    { Private declarations }
  public
    { Public declarations }
  end;

var
  AboutBox: TAboutBox;

implementation

{$R *.xfm}

procedure TAboutBox.OKButtonClick(Sender: TObject);
begin
  Close;
end;

end.
