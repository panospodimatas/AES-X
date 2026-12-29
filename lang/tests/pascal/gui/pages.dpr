program Pages;
{ A13 V7: an .xfm's controls as Delphi's Controls and Pages (pagesform.pas) }

uses
  Forms, PagesForm;

begin
  Application.Initialize;
  Application.CreateForm(TPaged, Paged);
  Application.Run;
end.
