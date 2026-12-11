{ hidden: 5000 }
// not: web (a page has no threads: BeginThread raises EThread)
program ThreadsGui;
{ P16: a thread in a form program: Synchronize and Queue run in the form's loop }

uses
  Forms, ThreadForm;

begin
  Application.Initialize;
  Application.CreateForm(TWorker, Worker);
  Application.Run;
  WriteLn('run returns');
end.
