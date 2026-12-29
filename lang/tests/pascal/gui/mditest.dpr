program MdiTest;
{ A13 V7: an MDI form and its children (Delphi's): shown as they are made, MDIChildren, ActiveMDIChild, a child closed is
  minimized, one that does not close keeps the MDI form }

{$mode delphi}

uses
  Forms, MdiForm, MdiSheet;

begin
  Application.Initialize;
  Application.CreateForm(TDesk, Desk);
  Application.Run;
end.
