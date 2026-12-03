program CompsTest;
{ P11: the components in Pascal (compsform.pas) }

uses
  Forms, CompsForm;

begin
  Application.Initialize;
  Application.CreateForm(TComps, Comps);
  Application.Run;
end.
