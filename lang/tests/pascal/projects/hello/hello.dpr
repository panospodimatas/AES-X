program Hello;
{ P5: a console program nbuild builds: a unit in a folder of the project, the RTL's SysUtils }

uses
  SysUtils, Greet;

begin
  WriteLn(Greeting('nbuild'));
  {$IFDEF MSWINDOWS}
  WriteLn('windows');
  {$ENDIF}
  {$IFDEF CPUX64}
  WriteLn('the target''s CPU');
  {$ENDIF}
  {$IFDEF CPUX86}
  WriteLn('the target''s CPU');
  {$ENDIF}
  {$IFDEF CPUARM64}
  WriteLn('the target''s CPU');
  {$ENDIF}
  {$IFDEF CPUARM}
  WriteLn('the target''s CPU');
  {$ENDIF}
  {$IFDEF CPURISCV}
  WriteLn('the target''s CPU');
  {$ENDIF}
  {$IFDEF CPUWASM32}
  WriteLn('the target''s CPU');
  {$ENDIF}
  {$IFDEF CPUM68K}
  WriteLn('the target''s CPU');
  {$ENDIF}
  WriteLn(Format('%d units', [2]));
end.
