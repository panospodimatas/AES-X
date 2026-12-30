program Finder;

uses
  Vcl.Forms,
  Main in 'Main.pas' {FinderForm};

{$R *.res}

begin
  Application.Initialize;
  Application.MainFormOnTaskbar := True;
  Application.CreateForm(TFinderForm, FinderForm);
  Application.Run;
end.
