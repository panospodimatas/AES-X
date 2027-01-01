program monitors;
// not: web (a page has no threads)
{ TMonitor }
uses SysUtils, Classes;
type
  TBox = class
    Items: array of Integer; Done: Boolean;
  end;
var
  Box: TBox; N, I, Sum, Got: Integer; T: array[0..3] of TThread; C: TThread;
begin
  Box := TBox.Create; N := 0; Sum := 0; Got := 0;
  for I := 0 to 3 do T[I] := TThread.CreateAnonymousThread(procedure var K: Integer; begin
      for K := 1 to 20000 do begin TMonitor.Enter(Box); try TMonitor.Enter(Box); N := N + 1; TMonitor.Exit(Box); finally TMonitor.Exit(Box); end; end; end);
  for I := 0 to 3 do begin T[I].FreeOnTerminate := False; T[I].Start; end;
  for I := 0 to 3 do begin T[I].WaitFor; T[I].Free; end;
  WriteLn('n ', N);
  C := TThread.CreateAnonymousThread(procedure begin
    System.TMonitor.Enter(Box);
    repeat
      while (Length(Box.Items) = 0) and not Box.Done do TMonitor.Wait(Box, INFINITE);
      while Length(Box.Items) > 0 do begin Inc(Sum, Box.Items[High(Box.Items)]); Inc(Got); SetLength(Box.Items, Length(Box.Items) - 1); end;
    until Box.Done and (Length(Box.Items) = 0);
    TMonitor.Exit(Box);
  end);
  C.FreeOnTerminate := False; C.Start;
  for I := 1 to 1000 do begin MonitorEnter(Box); Box.Items := Box.Items + [I]; MonitorPulse(Box); MonitorExit(Box); end;
  TMonitor.Enter(Box); Box.Done := True; TMonitor.PulseAll(Box); TMonitor.Exit(Box);
  C.WaitFor; C.Free; WriteLn(Got, ' ', Sum);
  TMonitor.Enter(Box); WriteLn(TMonitor.Wait(Box, 20)); 
  C := TThread.CreateAnonymousThread(procedure begin Got := Ord(TMonitor.TryEnter(Box)) * 10 + Ord(TMonitor.Enter(Box, 30)); end);
  C.FreeOnTerminate := False; C.Start; C.WaitFor; C.Free; WriteLn(Got);
  TMonitor.Exit(Box); WriteLn(CPUCount >= 1);
  Box.Free;
end.
