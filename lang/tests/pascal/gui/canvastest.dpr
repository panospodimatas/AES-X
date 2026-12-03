program CanvasTest;
{ P12: Graphics' canvases (canvasform.pas) }

uses
  Forms, CanvasForm;

begin
  Application.Initialize;
  Application.CreateForm(TCanvas1, Canvas1);
  Application.Run;
end.
