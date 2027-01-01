unit Diagnostics;
{ gxPascal's RTL: Delphi's System.Diagnostics -- TStopwatch, which measures how long something takes.  Its ticks are of
  100 nanoseconds on every system (how fine they move is the system's clock's: a 200th of a second on the Atari).
  Written from Delphi's documentation. }

{$MODE DELPHI}

interface

uses
  TimeSpan;

type
  TStopwatch = record
  private
    FElapsed: Int64;
    FStart: Int64;
    FRunning: Boolean;
    function GetElapsedTicks: Int64;
    function GetElapsedMilliseconds: Int64;
    function GetElapsed: TTimeSpan;
    class function GetFrequency: Int64; static;
    class function GetIsHighResolution: Boolean; static;
  public
    class function Create: TStopwatch; static;
    class function StartNew: TStopwatch; static;
    { the clock itself, in ticks }
    class function GetTimeStamp: Int64; static;
    procedure Reset;
    procedure Start;
    procedure Stop;
    property Elapsed: TTimeSpan read GetElapsed;
    property ElapsedMilliseconds: Int64 read GetElapsedMilliseconds;
    property ElapsedTicks: Int64 read GetElapsedTicks;
    property IsRunning: Boolean read FRunning;
    class property Frequency: Int64 read GetFrequency;
    class property IsHighResolution: Boolean read GetIsHighResolution;
  end;

implementation

function np_io_clock: Int64; external;

class function TStopwatch.Create: TStopwatch;
begin
  Result.Reset;
end;

class function TStopwatch.StartNew: TStopwatch;
begin
  Result.Reset;
  Result.Start;
end;

class function TStopwatch.GetTimeStamp: Int64;
begin
  Result := np_io_clock;
end;

class function TStopwatch.GetFrequency: Int64;
begin
  Result := 10000000;
end;

class function TStopwatch.GetIsHighResolution: Boolean;
begin
{$IFDEF TOS}
  Result := False;
{$ELSE}
  Result := True;
{$ENDIF}
end;

procedure TStopwatch.Reset;
begin
  FElapsed := 0;
  FStart := 0;
  FRunning := False;
end;

procedure TStopwatch.Start;
begin
  if FRunning then
    Exit;
  FRunning := True;
  FStart := GetTimeStamp;
end;

procedure TStopwatch.Stop;
begin
  if not FRunning then
    Exit;
  FElapsed := FElapsed + GetTimeStamp - FStart;
  FRunning := False;
end;

function TStopwatch.GetElapsedTicks: Int64;
begin
  Result := FElapsed;
  if FRunning then
    Result := Result + GetTimeStamp - FStart;
end;

function TStopwatch.GetElapsedMilliseconds: Int64;
begin
  Result := GetElapsedTicks div 10000;
end;

function TStopwatch.GetElapsed: TTimeSpan;
begin
  Result := TTimeSpan.FromTicks(GetElapsedTicks);
end;

end.
