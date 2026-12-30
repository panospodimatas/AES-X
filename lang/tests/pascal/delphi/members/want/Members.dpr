program Members;

uses
  Forms,
  Main in 'Main.pas' {Members};

begin
  Application.Initialize;
  Application.CreateForm(TMembers, Main.Members);
  Application.Run;
end.
