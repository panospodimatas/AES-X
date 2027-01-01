program ownfield;
{ a field of a function's record: the record released }
{$MODE DELPHI}
uses SysUtils;
type
  TIn = record S: string; function Up: string; end;
  TG = record V: string; A: array[0..2] of string; I: TIn; D: array of string; end;
  TA = array[0..2] of string;
function TIn.Up: string; begin Result := UpperCase(S); end;
function Mk(N: Integer): TG; begin Result.V := 'v' + IntToStr(N); Result.A[1] := 'a' + Result.V; Result.I.S := 'i' + Result.V; SetLength(Result.D, 2); Result.D[1] := 'd' + Result.V; end;
function Ar(N: Integer): TA; begin Result[2] := 'z' + IntToStr(N); end;
function Rec(N: Integer): string; begin if N = 0 then Result := '' else Result := Mk(N).V + Rec(N - 1) + Mk(N + 10).I.S; end;
var I: Integer; S: string;
begin
  for I := 1 to 2 do
  begin
    S := Mk(I).V;
    WriteLn(S, ' ', Mk(I).A[1], ' ', Mk(I).I.S, ' ', Mk(I).I.Up, ' ', Mk(I).D[1], ' ', Ar(I)[2], ' ', Length(Mk(I).D), ' ', Mk(1).V + Mk(2).V);
  end;
  WriteLn(Rec(3));
end.
