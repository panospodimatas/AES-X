program Contacts;

uses
  Forms,
  Main in 'Main.pas' {MainForm},
  About in 'About.pas' {AboutBox};

begin
  Application.Initialize;
  Application.MainFormOnTaskbar := True;
  Application.Title := 'Contacts';
  Application.CreateForm(TMainForm, MainForm);
  Application.CreateForm(TAboutBox, AboutBox);
  Application.Run;
end.
