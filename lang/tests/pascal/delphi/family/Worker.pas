unit Worker;

interface

uses
  System.SysUtils, System.Classes, Vcl.Controls, Vcl.Forms, Vcl.StdCtrls, Vcl.ExtCtrls, Vcl.WinXPanels, Base, Address, Street, Person;

type
  TWorkerDialog = class(TPersonDialog)
    procedure CancelClick(Sender: TObject);
  protected
    function Kind: string; override;
  end;

var
  WorkerDialog: TWorkerDialog;

implementation

{$R *.dfm}

function TWorkerDialog.Kind: string;
begin
  Result := 'Worker';
end;

procedure TWorkerDialog.CancelClick(Sender: TObject);
begin
  WriteLn('no way out');
  inherited;
end;

end.
