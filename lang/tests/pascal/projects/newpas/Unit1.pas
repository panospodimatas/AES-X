unit Unit1;

{ Form1's layout is Unit1.nform (the form designer): a field here for each
  control it names, a method for each of its events. }

interface

uses
  SysUtils, Classes, Controls, StdCtrls, Forms, Dialogs;

type
  TForm1 = class(TForm)
    greeting: TLabel;
    ok: TButton;
    procedure okClick(Sender: TObject);
  end;

var
  Form1: TForm1;

implementation

{$R *.nform}

procedure TForm1.okClick(Sender: TObject);
begin
  ShowMessage(greeting.Caption);
end;

end.
