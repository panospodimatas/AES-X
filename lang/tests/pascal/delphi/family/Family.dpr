program Family;

uses
  Vcl.Forms,
  Base in 'Base.pas' {BaseDialog},
  Address in 'Address.pas' {AddressFrame: TFrame},
  Street in 'Street.pas' {StreetFrame: TFrame},
  Person in 'Person.pas' {PersonDialog},
  Worker in 'Worker.pas' {WorkerDialog};

{$R *.res}

begin
  Application.Initialize;
  Application.MainFormOnTaskbar := True;
  Application.CreateForm(TPersonDialog, PersonDialog);
  Application.CreateForm(TWorkerDialog, WorkerDialog);
  PersonDialog.Report;
  WorkerDialog.Report;
  Application.Run;
end.
