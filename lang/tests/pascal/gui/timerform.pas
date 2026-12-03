unit TimerForm;
{ P4: timers tick in the loop; an exception that leaves a handler shows and the
  program goes on; the main form's Close ends the program }

interface

uses
  SysUtils, Classes, Controls, StdCtrls, ExtCtrls, Forms;

type
  TTicker = class(TForm)
    Count: TLabel;
    Tick: TTimer;
    procedure FormCreate(Sender: TObject);
    procedure FormClose(Sender: TObject; var Action: TCloseAction);
    procedure FormDestroy(Sender: TObject);
    procedure TickTimer(Sender: TObject);
  private
    FFirst: TTimer;
    FTicks: Integer;
    procedure FirstTimer(Sender: TObject);
  end;

var
  Ticker: TTicker;

implementation

{$R *.nform}

procedure TTicker.FormCreate(Sender: TObject);
begin
  WriteLn('create: ', Tick.Enabled, ' ', Tick.Interval);
  { a timer the code makes, which starts the .nform's }
  FFirst := TTimer.Create(Self);
  FFirst.Interval := 10;
  FFirst.OnTimer := FirstTimer;
end;

procedure TTicker.FirstTimer(Sender: TObject);
begin
  WriteLn('first');
  FFirst.Enabled := False;
  Tick.Enabled := True;
end;

procedure TTicker.TickTimer(Sender: TObject);
begin
  Inc(FTicks);
  Count.Caption := IntToStr(FTicks);
  WriteLn('tick ', Count.Caption);
  if FTicks = 2 then
    raise Exception.Create('boom');
  if FTicks = 3 then
    raise EAbort.Create('quiet');
  if FTicks = 4 then
  begin
    Tick.Enabled := False;
    Close;
  end;
end;

procedure TTicker.FormClose(Sender: TObject; var Action: TCloseAction);
begin
  WriteLn('close');
end;

procedure TTicker.FormDestroy(Sender: TObject);
begin
  WriteLn('destroy ', FTicks);
end;

end.
