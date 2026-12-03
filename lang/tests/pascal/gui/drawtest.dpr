program DrawTest;
{ P13: interactive drawing (drawform.pas) }

uses
  Forms, Controls, DrawForm, PbForm;

begin
  Application.Initialize;
  Application.CreateForm(TDrawF, DrawF);
  Application.CreateForm(TPbf, Pbf);
  WriteLn('paint box: ', Assigned(Pbf.pb.OnPaint), ' ', Assigned(Pbf.pb.OnMouseDown), ' ', Assigned(Pbf.pb.OnMouseUp), ' ', Assigned(Pbf.pb.OnMouseMove), ' ', Pbf.Canvas <> nil);
  Pbf.pb.NPEvent(neMouseDown);
  Pbf.pb.NPEvent(neMouseUp);
  Application.Run;
end.
