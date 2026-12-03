unit LoginForm;
{ P4: a form from its .nform: fields, events, FormCreate }

interface

uses
  SysUtils, Classes, Controls, StdCtrls, Forms, Dialogs;

type
  TLogin = class(TForm)
    User: TEdit;
    Password: TEdit;
    Remember: TCheckBox;
    Cancel: TButton;
    OK: TButton;
    procedure FormCreate(Sender: TObject);
    procedure FormShow(Sender: TObject);
    procedure OKClick(Sender: TObject);
    procedure UserChange(Sender: TObject);
    procedure RememberClick(Sender: TObject);
  end;

var
  Login: TLogin;

implementation

{$R *.nform}

procedure TLogin.FormCreate(Sender: TObject);
begin
  WriteLn('create: ', Caption, ' [', OK.Caption, '] [', Cancel.Caption, '] ', Remember.Checked);
  User.Text := 'panos';
  Remember.Checked := True;
  Password.Text := 'secret';
  WriteLn('names: ', User.Name, ' ', OK.Name, ' ', ComponentCount);
  OK.Click;
end;

procedure TLogin.FormShow(Sender: TObject);
begin
  WriteLn('show');
end;

procedure TLogin.UserChange(Sender: TObject);
begin
  WriteLn('user: ', (Sender as TEdit).Text);
end;

procedure TLogin.RememberClick(Sender: TObject);
begin
  WriteLn('remember: ', Remember.Checked);
end;

procedure TLogin.OKClick(Sender: TObject);
begin
  WriteLn('ok: ', User.Text, '/', Password.Text, ' ', Sender = OK);
  OK.Enabled := False;
  ShowMessage('Welcome, ' + User.Text);
  if MessageDlg('Remember?', mtConfirmation, mbYesNo, 0) = mrYes then
    WriteLn('yes');
end;

end.
