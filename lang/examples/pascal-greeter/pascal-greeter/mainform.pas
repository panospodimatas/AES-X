unit MainForm;

{ The form's layout is mainform.nform (the form designer): a field here for
  each control it names, a method for each of its events. }

interface

uses
  SysUtils, Classes, Controls, StdCtrls, Forms, Dialogs;

type
  TMain = class(TForm)
    who: TEdit;
    greeting: TLabel;
    greet: TButton;
    quit: TButton;
    procedure FormCreate(Sender: TObject);
    procedure whoChange(Sender: TObject);
    procedure greetClick(Sender: TObject);
    procedure quitClick(Sender: TObject);
  private
    FGreetings: Integer;
  end;

var
  Main: TMain;

implementation

{$R *.nform}

procedure TMain.FormCreate(Sender: TObject);
begin
  greet.Enabled := False;
end;

procedure TMain.whoChange(Sender: TObject);
begin
  greet.Enabled := Trim(who.Text) <> '';
end;

procedure TMain.greetClick(Sender: TObject);
begin
  Inc(FGreetings);
  greeting.Caption := Format('Hello, %s! (%d)', [Trim(who.Text), FGreetings]);
end;

procedure TMain.quitClick(Sender: TObject);
begin
  if MessageDlg('Close the greeter?', mtConfirmation, [mbYes, mbNo], 0) = mrYes then
    Close;
end;

end.
