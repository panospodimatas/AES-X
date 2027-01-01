program timespans;
{ TTimeSpan and TStopwatch }
uses System.SysUtils, System.TimeSpan, System.Diagnostics;
var
  A, B: TTimeSpan;
  S: string;
  W: TStopwatch;
  D: TDateTime;
begin
  A := TTimeSpan.Create(1, 2, 3, 4, 5);
  S := A;
  WriteLn(S, ' ', A.Days, ' ', A.Hours, ' ', A.Minutes, ' ', A.Seconds, ' ', A.Milliseconds, ' ', A.TotalHours:0:4);
  B := TTimeSpan.FromMinutes(90.5);
  WriteLn(B.ToString, ' ', (A + B).ToString, ' ', (B - A).ToString, ' ', (-B).ToString, ' ', A > B, ' ', A = A, ' ', B.Negate.Duration.ToString);
  WriteLn(TTimeSpan.Parse('3.04:05:06.5').Ticks, ' ', TTimeSpan.TryParse('25:00', A), ' ', TTimeSpan.Parse('-00:00:01').TotalSeconds:0:1, ' ', TTimeSpan.Parse('2').ToString);
  D := EncodeDate(2027, 1, 1);
  WriteLn(FormatDateTime('yyyy-mm-dd hh:nn', D + TTimeSpan.FromHours(30)), ' ', TTimeSpan.Subtract(D + 1.5, D).ToString, ' ', TTimeSpan.Zero.ToString);
  W := TStopwatch.StartNew;
  Sleep(60);
  W.Stop;
  WriteLn(W.ElapsedMilliseconds >= 50, ' ', W.ElapsedMilliseconds < 1000, ' ', W.IsRunning, ' ', W.Elapsed.TotalMilliseconds > 49, ' ', TStopwatch.Frequency);
end.
