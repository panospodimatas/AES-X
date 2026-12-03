program Login;
{ P4: Application, CreateForm and Run with a form from a .nform }

uses
  Forms, LoginForm;

begin
  Application.Initialize;
  Application.CreateForm(TLogin, LoginForm.Login);
  WriteLn('main: ', Application.MainForm.Caption, ' ', Application.MainForm = LoginForm.Login);
  Application.Run;
end.
