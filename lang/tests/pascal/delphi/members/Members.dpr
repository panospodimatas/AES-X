program Members;

uses
  Forms,
  Main in 'Main.pas' {Members};

{$R *.res}

begin
  Application.Initialize;
  Application.CreateForm(TMembers, Main.Members);
  Application.Run;
end.
