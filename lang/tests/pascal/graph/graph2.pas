{ The Graph unit with Crt: ReadKey while the window is open (a test's keys are npcon's
  script), two pages, an image moved by XOR, a picture per "dump" }
program Graph2;

{$MODE FPC}

uses Graph, Crt;

var
  Gd, Gm: SmallInt;
  C: Char;
  X, Y, N: Integer;
  Buf: Pointer;
  Size: LongInt;

procedure Status(const S: String);
begin
  SetFillStyle(SolidFill, Blue);
  Bar(0, GetMaxY - 20, GetMaxX, GetMaxY);
  SetColor(Yellow);
  OutTextXY(4, GetMaxY - 14, S);
end;

begin
  Gd := VGA;
  Gm := VGAMed;
  InitGraph(Gd, Gm, '');
  { page 1 drawn while page 0 shows }
  SetActivePage(1);
  SetFillStyle(CloseDotFill, LightMagenta);
  Bar(0, 0, GetMaxX, GetMaxY);
  SetActivePage(0);
  SetColor(LightGreen);
  Circle(20, 20, 12);
  SetFillStyle(SolidFill, LightGreen);
  FloodFill(20, 20, LightGreen);
  Size := ImageSize(8, 8, 32, 32);
  GetMem(Buf, Size);
  GetImage(8, 8, 32, 32, Buf^);
  X := 8;
  Y := 8;
  N := 0;
  Status('Arrows move, P a page, Esc ends');
  repeat
    C := ReadKey;
    if C = #0 then
    begin
      C := ReadKey;
      PutImage(X, Y, Buf^, XORPut);
      case C of
        #72: Dec(Y, 10);
        #80: Inc(Y, 10);
        #75: Dec(X, 10);
        #77: Inc(X, 10);
      end;
      PutImage(X, Y, Buf^, XORPut);
      Inc(N);
    end
    else if UpCase(C) = 'P' then
    begin
      SetVisualPage(1);
      ReadKey;
      SetVisualPage(0);
    end;
    Status('Moves: ' + Chr(48 + N div 10) + Chr(48 + N mod 10));
  until C = #27;
  FreeMem(Buf, Size);
  CloseGraph;
end.
