{$MODE FPC}
{ the Video, Keyboard and Mouse units: a box in code page 437, keys as the BIOS gave them }
program tvvideo;
uses Video, Keyboard, Mouse;

procedure Put(X, Y: Integer; const S: string; Attr: Byte);
var I: Integer;
begin
  for I := 1 to Length(S) do
    VideoBuf^[Y * ScreenWidth + X + I - 1] := Ord(S[I]) or (Attr shl 8);
end;

var
  K: TKeyEvent;
  N: Integer;
  S: string;
begin
  InitVideo;
  InitKeyboard;
  InitMouse;
  Put(2, 1, #201#205#205#205#205#205#205#187, $1F);
  Put(2, 2, #186'Video'#32#186, $1F);
  Put(2, 3, #200#205#205#205#205#205#205#188, $1F);
  Put(2, 5, 'size ' , $07);
  Str(ScreenWidth, S);
  Put(7, 5, S, $07);
  UpdateScreen(False);
  N := 0;
  repeat
    K := GetKeyEvent;
    Inc(N);
    Str(GetKeyEventCode(K), S);
    Put(2, 6 + N, 'key ' + S + '    ', $0E);
    UpdateScreen(False);
  until GetKeyEventCode(K) = $2D00; { Alt+X }
  DoneMouse;
  DoneKeyboard;
  DoneVideo;
  WriteLn('done after ', N, ' keys');
end.
