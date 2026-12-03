program ShortStr;
{$MODE TP}
type
  Name = string[10];
var
  S: string;
  N: Name;
  I: Integer;
  W: Word;

function Greet(const Who: string): string;
begin
  Greet := 'Hi ' + Who;
end;

procedure Pad(var S: string; Len: Integer);
begin
  while Length(S) < Len do
    S := S + '.';
end;

begin
  S := 'Turbo';
  N := 'A rather long name';
  WriteLn(N, ' ', Length(N), ' ', Ord(N[0]));
  WriteLn(Greet(S));
  Pad(S, 8);
  WriteLn(S);
  I := 32767;
  I := I + 1;
  WriteLn(I);
  W := 65535;
  Inc(W);
  WriteLn(W, ' ', SizeOf(Integer), ' ', MaxInt);
  S := Copy('abcdef', 2, 3) + N;
  WriteLn(S);
  Delete(S, 1, 2);
  WriteLn(S);
end.
