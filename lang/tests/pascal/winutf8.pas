program winutf8;
// not: linux freebsd netbsd gemx web tos

{ the Windows unit makes the A functions take and give UTF-8 (the program's code page is UTF-8) }

uses Windows;
var S: AnsiString; B: array[0..259] of Char; W: array[0..259] of WideChar; h: HWND;
begin
  WriteLn(GetACP);
  S := 'Καλημέρα ☺ é';
  h := CreateWindowEx(0, 'STATIC', PChar(S), 0, 0, 0, 10, 10, 0, 0, 0, nil);
  WriteLn(h <> 0);
  GetWindowText(h, B, 260); WriteLn(B = S, ' ', B);
  GetWindowTextW(h, W, 260); WriteLn(W = S, ' ', Length(W));
  DestroyWindow(h);
end.
