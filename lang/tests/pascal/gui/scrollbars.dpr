program ScrollBars;
{ A13 V7: TScrollBar and TLine in Pascal (scrollform.pas) }

uses
  Forms, ScrollForm;

begin
  Application.Initialize;
  Application.CreateForm(TScrolls, Scrolls);
  Application.Run;
end.
