program Finder;

uses
  Forms,
  Main in 'Main.pas' {FinderForm};

begin
  Application.Initialize;
  Application.MainFormOnTaskbar := True;
  Application.CreateForm(TFinderForm, FinderForm);
  Application.Run;
end.
