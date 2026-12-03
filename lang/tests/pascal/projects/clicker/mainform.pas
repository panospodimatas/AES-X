unit MainForm;

interface

uses
  SysUtils, Classes, Controls, StdCtrls, Forms;

type
  TMain = class(TForm)
    Count: TLabel;
    Add: TButton;
    procedure FormCreate(Sender: TObject);
    procedure AddClick(Sender: TObject);
  private
    FClicks: Integer;
  end;

var
  Main: TMain;

implementation

{$R *.nform}

procedure TMain.FormCreate(Sender: TObject);
begin
  WriteLn('create: ', Caption, ', ', Add.Caption);
  Add.Click;
  Add.Click;
end;

procedure TMain.AddClick(Sender: TObject);
begin
  Inc(FClicks);
  Count.Caption := IntToStr(FClicks);
  WriteLn('clicks ', Count.Caption);
end;

end.
