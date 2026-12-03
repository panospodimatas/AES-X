{
  AESBuilder
  Crt: Turbo Pascal's Crt unit, on Windows, Linux and GemX. The program gets the
  console's screen (nprt's npcon.c, as Video's), and Write, WriteLn, Read and ReadLn on
  Output and Input go through it: the window, the colours, the cursor. When the program
  ends the screen goes back, and what was on it is written to the console the program
  was started in.
}
unit Crt;

{$MODE FPC}

interface

const
  { text modes }
  BW40 = 0;
  CO40 = 1;
  BW80 = 2;
  CO80 = 3;
  Mono = 7;
  Font8x8 = 256;
  C40 = CO40;
  C80 = CO80;

  { colours }
  Black = 0;
  Blue = 1;
  Green = 2;
  Cyan = 3;
  Red = 4;
  Magenta = 5;
  Brown = 6;
  LightGray = 7;
  DarkGray = 8;
  LightBlue = 9;
  LightGreen = 10;
  LightCyan = 11;
  LightRed = 12;
  LightMagenta = 13;
  Yellow = 14;
  White = 15;
  Blink = 128;

var
  CheckBreak: Boolean;
  CheckEOF: Boolean;
  DirectVideo: Boolean;
  CheckSnow: Boolean;
  LastMode: Word;
  TextAttr: Byte;
  WindMin: Word;
  WindMax: Word;
  ScreenWidth: Word;
  ScreenHeight: Word;

procedure AssignCrt(var F: Text);
function KeyPressed: Boolean;
function ReadKey: Char;
procedure TextMode(Mode: Integer);
procedure Window(X1, Y1, X2, Y2: Byte);
procedure GotoXY(X, Y: Byte);
function WhereX: Byte;
function WhereY: Byte;
procedure ClrScr;
procedure ClrEol;
procedure InsLine;
procedure DelLine;
procedure TextColor(Color: Byte);
procedure TextBackground(Color: Byte);
procedure LowVideo;
procedure HighVideo;
procedure NormVideo;
procedure Delay(MS: Word);
procedure Sound(Hz: Word);
procedure NoSound;
procedure CursorOn;
procedure CursorOff;
procedure CursorBig;

implementation

function np_con_init(var Cols, Rows: LongInt): LongInt; external name 'np_con_init';
procedure np_con_done; external name 'np_con_done';
procedure np_con_echo; external name 'np_con_echo';
procedure np_con_update(Buf: Pointer; Cols, Rows: LongInt); external name 'np_con_update';
procedure np_con_cursor(X, Y, CurType: LongInt); external name 'np_con_cursor';
function np_con_key(Wait: LongInt): Cardinal; external name 'np_con_key';
function np_con_peekkey: Cardinal; external name 'np_con_peekkey';
procedure np_con_sleep(Ms: LongInt); external name 'np_con_sleep';
procedure np_text_hook(var T: Text; Put, Get: Pointer); external name 'np_text_hook';

var
  Screen: PWord;            { the cells: the character in the low byte, the colours in the high one }
  CurX, CurY: Integer;      { the cursor, 0-based, on the whole screen }
  CurType: Integer;
  NormAttr: Byte;
  PendingScan: Byte;        { ReadKey's second half of an extended key }
  Opened: Boolean;
  LineBuf: string;          { ReadLn's line, read and edited on the screen }
  LinePos: Integer;
  LineReady: Boolean;

function WMinX: Integer;
begin
  WMinX := Lo(WindMin);
end;

function WMinY: Integer;
begin
  WMinY := Hi(WindMin);
end;

function WMaxX: Integer;
begin
  WMaxX := Lo(WindMax);
end;

function WMaxY: Integer;
begin
  WMaxY := Hi(WindMax);
end;

procedure Show;
begin
  np_con_update(Screen, ScreenWidth, ScreenHeight);
  np_con_cursor(CurX, CurY, CurType);
end;

procedure SetCell(X, Y: Integer; C: Char; A: Byte);
begin
  (Screen + Y * ScreenWidth + X)^ := Ord(C) or (Word(A) shl 8);
end;

{ the window's lines from Top down move up by one; its last line is blank }
procedure ScrollUp(Top: Integer);
var
  X, Y: Integer;
begin
  for Y := Top to WMaxY - 1 do
    for X := WMinX to WMaxX do
      (Screen + Y * ScreenWidth + X)^ := (Screen + (Y + 1) * ScreenWidth + X)^;
  for X := WMinX to WMaxX do
    SetCell(X, WMaxY, ' ', TextAttr);
end;

{ the window's lines from Top down move down by one; Top is blank }
procedure ScrollDown(Top: Integer);
var
  X, Y: Integer;
begin
  for Y := WMaxY downto Top + 1 do
    for X := WMinX to WMaxX do
      (Screen + Y * ScreenWidth + X)^ := (Screen + (Y - 1) * ScreenWidth + X)^;
  for X := WMinX to WMaxX do
    SetCell(X, Top, ' ', TextAttr);
end;

procedure NewLine;
begin
  CurX := WMinX;
  if CurY < WMaxY then
    Inc(CurY)
  else
    ScrollUp(WMinY);
end;

procedure PutChar(C: Char);
begin
  case C of
    #7: ;
    #8: if CurX > WMinX then Dec(CurX);
    #10: NewLine;
    #13: CurX := WMinX;
  else
    begin
      SetCell(CurX, CurY, C, TextAttr);
      Inc(CurX);
      if CurX > WMaxX then
        NewLine;
    end;
  end;
end;

{ Output's device: the text written, UTF-8, as code page 437's characters }
procedure CrtPut(S: PChar; N: PtrInt);
var
  I: PtrInt;
  C: Byte;
begin
  I := 0;
  while I < N do
  begin
    C := Byte(S[I]);
    if C < $80 then
      PutChar(Char(C))
    else
      PutChar('?');
    Inc(I);
  end;
  Show;
end;

{ Input's device: a line edited on the screen, given out a character at a time }
function CrtGet: LongInt;
var
  K: Cardinal;
  Ch: Char;
begin
  if not LineReady then
  begin
    LineBuf := '';
    repeat
      Show;
      K := np_con_key(1);
      Ch := Char(K and $FF);
      if Ch = #8 then
      begin
        if Length(LineBuf) > 0 then
        begin
          Delete(LineBuf, Length(LineBuf), 1);
          if CurX > WMinX then
            Dec(CurX);
          SetCell(CurX, CurY, ' ', TextAttr);
        end;
      end
      else if (Ch >= ' ') and (Length(LineBuf) < 255) then
      begin
        LineBuf := LineBuf + Ch;
        PutChar(Ch);
      end;
    until Ch = #13;
    NewLine;
    Show;
    LineBuf := LineBuf + #10;
    LinePos := 1;
    LineReady := True;
  end;
  CrtGet := Ord(LineBuf[LinePos]);
  Inc(LinePos);
  if LinePos > Length(LineBuf) then
    LineReady := False;
end;

procedure AssignCrt(var F: Text);
begin
  np_text_hook(F, @CrtPut, @CrtGet);
end;

function KeyPressed: Boolean;
begin
  Show;
  KeyPressed := (PendingScan <> 0) or (np_con_peekkey <> 0);
end;

function ReadKey: Char;
var
  K: Cardinal;
begin
  if PendingScan <> 0 then
  begin
    ReadKey := Char(PendingScan);
    PendingScan := 0;
    Exit;
  end;
  Show;
  K := np_con_key(1);
  if ((K and $FF) = 0) or ((K and $FF) = $E0) then
  begin
    { an extended key: #0, then its scan code }
    PendingScan := (K shr 8) and $FF;
    ReadKey := #0;
  end
  else
    ReadKey := Char(K and $FF);
end;

procedure Window(X1, Y1, X2, Y2: Byte);
begin
  if (X1 < 1) or (Y1 < 1) or (X1 > X2) or (Y1 > Y2) or (X2 > ScreenWidth) or (Y2 > ScreenHeight) then
    Exit;
  WindMin := (X1 - 1) or ((Y1 - 1) shl 8);
  WindMax := (X2 - 1) or ((Y2 - 1) shl 8);
  CurX := X1 - 1;
  CurY := Y1 - 1;
  Show;
end;

procedure TextMode(Mode: Integer);
begin
  LastMode := Mode;
  Window(1, 1, ScreenWidth, ScreenHeight);
  TextAttr := LightGray;
  NormAttr := LightGray;
  ClrScr;
end;

procedure GotoXY(X, Y: Byte);
begin
  if (X < 1) or (Y < 1) or (WMinX + X - 1 > WMaxX) or (WMinY + Y - 1 > WMaxY) then
    Exit;
  CurX := WMinX + X - 1;
  CurY := WMinY + Y - 1;
  Show;
end;

function WhereX: Byte;
begin
  WhereX := CurX - WMinX + 1;
end;

function WhereY: Byte;
begin
  WhereY := CurY - WMinY + 1;
end;

procedure ClrScr;
var
  X, Y: Integer;
begin
  for Y := WMinY to WMaxY do
    for X := WMinX to WMaxX do
      SetCell(X, Y, ' ', TextAttr);
  CurX := WMinX;
  CurY := WMinY;
  Show;
end;

procedure ClrEol;
var
  X: Integer;
begin
  for X := CurX to WMaxX do
    SetCell(X, CurY, ' ', TextAttr);
  Show;
end;

procedure InsLine;
begin
  ScrollDown(CurY);
  Show;
end;

procedure DelLine;
begin
  ScrollUp(CurY);
  Show;
end;

procedure TextColor(Color: Byte);
begin
  TextAttr := (TextAttr and $70) or (Color and $8F);
end;

procedure TextBackground(Color: Byte);
begin
  TextAttr := (TextAttr and $8F) or ((Color and $07) shl 4);
end;

procedure LowVideo;
begin
  TextAttr := TextAttr and $F7;
end;

procedure HighVideo;
begin
  TextAttr := TextAttr or $08;
end;

procedure NormVideo;
begin
  TextAttr := NormAttr;
end;

procedure Delay(MS: Word);
begin
  Show;
  np_con_sleep(MS);
end;

procedure Sound(Hz: Word);
begin
end;

procedure NoSound;
begin
end;

procedure CursorOn;
begin
  CurType := 1;
  Show;
end;

procedure CursorOff;
begin
  CurType := 0;
  Show;
end;

procedure CursorBig;
begin
  CurType := 2;
  Show;
end;

procedure CrtOpen;
var
  C, R: LongInt;
begin
  if np_con_init(C, R) = 0 then
  begin
    C := 80;
    R := 25;
  end
  else
    Opened := True;
  ScreenWidth := C;
  ScreenHeight := R;
  GetMem(Screen, C * R * SizeOf(Word));
  LastMode := CO80;
  TextAttr := LightGray;
  NormAttr := LightGray;
  CurType := 1;
  WindMin := 0;
  WindMax := (C - 1) or ((R - 1) shl 8);
  CheckBreak := True;
  CheckEOF := False;
  DirectVideo := True;
  ClrScr;
  if Opened then
  begin
    AssignCrt(Output);
    AssignCrt(Input);
  end;
end;

initialization
  CrtOpen;
finalization
  if Opened then
  begin
    Show;
    np_text_hook(Output, nil, nil);
    np_text_hook(Input, nil, nil);
    np_con_done;
    np_con_echo;
  end;
end.
