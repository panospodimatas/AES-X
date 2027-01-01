program Studio;

uses
  Vcl.Forms,
  Main in 'Main.pas' {StudioForm};

begin
  Application.Initialize;
  Application.CreateForm(TStudioForm, StudioForm);
  Application.Run;
end.
