program SketchDemo;
{ Drawing with the mouse on a form (sketchform.pas) }

uses
  Forms, SketchForm;

begin
  Application.Initialize;
  Application.CreateForm(TSketch, Sketch);
  Application.Run;
end.
