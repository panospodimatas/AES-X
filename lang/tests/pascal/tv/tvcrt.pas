{$MODE TP}
{ Turbo Pascal's Crt: colours, a window that scrolls, ReadLn on the screen, ReadKey's extended keys }
program tvcrt;
uses Crt;
var
  Name: string;
  C: Char;
  I: Integer;
begin
  ClrScr;
  TextColor(Yellow);
  TextBackground(Blue);
  GotoXY(10, 2);
  Write(' Crt on gxPascal ');
  NormVideo;
  Window(5, 5, 40, 9);
  TextBackground(Cyan);
  ClrScr;
  for I := 1 to 7 do
    WriteLn('line ', I);
  Window(1, 1, ScreenWidth, ScreenHeight);
  NormVideo;
  GotoXY(1, 12);
  Write('Your name: ');
  ReadLn(Name);
  WriteLn('Hello, ', Name, '!');
  Write('A key: ');
  C := ReadKey;
  if C = #0 then
    WriteLn('extended ', Ord(ReadKey))
  else
    WriteLn('''', C, '''');
  WriteLn('at ', WhereX, ',', WhereY);
end.
