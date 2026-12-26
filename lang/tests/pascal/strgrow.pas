program strgrow;

{ SetLength on a string: growing it piece by piece (300,000 times: quadratic, it took hours on the Atari), shrinking,
  a string two variables hold, and text read or moved into a string behind its back, then cut to its length }

uses
  SysUtils, Classes;

procedure Grow;
var
  S: string;
  I, Sum: Integer;
begin
  S := '';
  for I := 1 to 300000 do
  begin
    SetLength(S, I);
    S[I] := Chr(Ord('a') + I mod 26);
  end;
  Sum := 0;
  for I := 1 to Length(S) do
    Sum := (Sum * 31 + Ord(S[I])) and $FFFFFF;
  WriteLn('grown: ', Length(S), ' ', Sum, ' ', Copy(S, 1, 8), ' ', Copy(S, 299993, 8));
  while Length(S) > 5 do
    SetLength(S, Length(S) - 1);
  WriteLn('shrunk: ', Length(S), ' ', S);
end;

procedure Shared;
var
  A, B: string;
begin
  A := 'one two three' + IntToStr(4);
  B := A;
  SetLength(A, 7);
  WriteLn(A, '|', B, '|');
  B := A;
  SetLength(B, 9);
  B[8] := '!';
  B[9] := '?';
  WriteLn(A, '|', B, '|');
  SetLength(B, 0);
  WriteLn(A, '|', B, '|', Length(B));
  A := 'a constant';
  SetLength(A, 3);
  WriteLn(A, '|', PChar(A), '|');
end;

procedure Behind;
const
  { Greek, in UTF-8 }
  Text = #$CE#$9A#$CE#$B1#$CE#$BB#$CE#$B7#$CE#$BC#$CE#$AD#$CF#$81#$CE +
    #$B1', '#$CE#$BA#$CF#$8C#$CF#$83#$CE#$BC#$CE#$B5;
var
  S, T, Text1: string;
  M: TStringStream;
  N, I: Integer;
begin
  Text1 := Text;
  { read into a longer string, then cut }
  M := TStringStream.Create(Text);
  SetLength(S, 1000);
  N := M.Read(S[1], 1000);
  M.Free;
  SetLength(S, N);
  WriteLn(N, ' ', S = Text, ' ', Pos(',', S), ' ', Length(S + '!'));
  { moved in after the last SetLength }
  SetLength(T, Length(Text));
  Move(Text1[1], T[1], Length(Text));
  WriteLn(T = Text);
  { in pieces that part a character }
  T := '';
  I := 1;
  while I <= Length(Text) do
  begin
    N := 3;
    if I + N - 1 > Length(Text) then
      N := Length(Text) - I + 1;
    SetLength(T, Length(T) + N);
    Move(Text1[I], T[Length(T) - N + 1], N);
    Inc(I, N);
  end;
  WriteLn(T = Text);
end;

begin
  Grow;
  Shared;
  Behind;
end.
