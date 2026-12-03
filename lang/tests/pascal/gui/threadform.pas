unit ThreadForm;
{ P16: a thread's Synchronize and Queue run in the form's main loop, which a thread wakes }

interface

uses
  SysUtils, Classes, Controls, StdCtrls, Forms;

type
  TStepper = class(TThread)
  private
    FStep: Integer;
    procedure Show;
    procedure Finish;
  protected
    procedure Execute; override;
  end;

  TWorker = class(TForm)
    Status: TLabel;
    procedure FormCreate(Sender: TObject);
    procedure FormClose(Sender: TObject; var Action: TCloseAction);
  private
    FThread: TStepper;
  end;

var
  Worker: TWorker;

implementation

{$R *.nform}

procedure TStepper.Show;
begin
  Worker.Status.Caption := IntToStr(FStep);
  WriteLn('sync ', Worker.Status.Caption, ' on the main thread: ', GetCurrentThreadId = MainThreadID);
end;

procedure TStepper.Finish;
begin
  Worker.Close;
end;

procedure TStepper.Execute;
var
  I: Integer;
begin
  for I := 1 to 3 do
  begin
    FStep := I;
    Synchronize(Show);
    Sleep(10);
  end;
  Queue(Finish);
end;

procedure TWorker.FormCreate(Sender: TObject);
begin
  WriteLn('create');
  FThread := TStepper.Create(False);
end;

procedure TWorker.FormClose(Sender: TObject; var Action: TCloseAction);
begin
  WriteLn('close');
  FThread.Free;
end;

end.
