program Lists;
{ A13: a tree view's nodes, a list view's rows and columns, a status bar's panels as Delphi's objects (listsform.pas) }

uses
  Forms, ListsForm;

begin
  Application.Initialize;
  Application.CreateForm(TListed, Listed);
  Application.Run;
end.
