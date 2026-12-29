{ What one expression does, it does from left to right: on every C compiler (Atari's GCC takes a call's arguments
  from the right) }
program order;
{$mode delphi}
uses SysUtils;
type
  TRec = record a, b: Integer; end;
  TObj = class
    v: Integer;
    function Next(const s: string): string;
    function Sum(a, b, c: Integer): Integer;
    property P[i: Integer]: Integer read v;
  end;
var
  n: Integer;
  o: TObj;
  ar: array[0..20] of Integer;
function Nxt: Integer;
begin Inc(n); Nxt := n; end;
function St(const x: string): string;
begin Inc(n); St := x + IntToStr(n); end;
procedure Three(a, b, c: Integer; const d: string);
begin WriteLn(a, ' ', b, ' ', c, ' ', d); end;
function TObj.Next(const s: string): string;
begin Inc(v); Next := s + IntToStr(v); end;
function TObj.Sum(a, b, c: Integer): Integer;
begin Sum := a * 100 + b * 10 + c; end;
procedure Open_(const x: array of const);
var i: Integer;
begin
  for i := 0 to High(x) do if x[i].VType = vtInteger then Write(x[i].VInteger, ' ') else Write('? ');
  WriteLn;
end;
begin
  WriteLn(St('a') + St('b') + St('c'));
  WriteLn(Nxt - Nxt * Nxt, ' ', Nxt div Nxt, ' ', Nxt / Nxt:0:3);
  Three(Nxt, Nxt, Nxt, St('d'));
  o := TObj.Create;
  WriteLn(o.Next('x') + o.Next('y'), ' ', o.Sum(Nxt - n + 1, Nxt - n + 2, Nxt - n + 3));
  n := 0;
  ar[Nxt] := Nxt;
  WriteLn(ar[1], ar[2]);
  WriteLn(Format('%d %d %s', [Nxt, Nxt, St('e')]));
  Open_([Nxt, Nxt, Nxt]);
  WriteLn(Copy(St('abcdef'), Nxt - n + 2, Nxt - n + 3));
  WriteLn(St('a') < St('b'), ' ', Nxt < Nxt, ' ', Pos(St(''), St('zz11')));
end.
