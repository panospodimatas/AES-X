{ hidden: 1 }
{ the everyday properties and events from a form file (membersform.pas) }
program membersfile;

uses
  Forms, MembersForm;

begin
  Application.Initialize;
  Application.CreateForm(TMembers, Members);
  Application.Run;
end.
