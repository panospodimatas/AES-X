{ hidden: 5000 }
program Timers;
{ P4: Application.Run's loop, timers, the end of the program }

uses
  Forms, TimerForm;

begin
  Application.Initialize;
  Application.CreateForm(TTicker, Ticker);
  Application.Run;
  WriteLn('run returns');
end.
