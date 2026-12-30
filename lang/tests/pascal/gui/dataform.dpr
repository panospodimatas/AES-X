program DataForm;
{ A13: data controls and a component of the program's own in a form file (dataformu.pas) }

uses
  Forms, DataFormU;

begin
  Application.Initialize;
  Application.CreateForm(TMain, Main);
  Application.Run;
end.
